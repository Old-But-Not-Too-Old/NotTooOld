#include "plugin.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace {

constexpr float kDefaultSampleRate = 48000.f;
constexpr int kControlBlockSize = 16;
constexpr float kDenormalGuard = 1e-18f;
constexpr float kEnvFloor = 1e-6f;
constexpr float kMaxPreDelaySec = 0.5f;   // 500 ms
constexpr float kMaxFdnLineSec = 1.35f;  // Marge étendue pour Size jusqu'à 2.2x + LFO
// constexpr float kMaxFdnLineSec = 0.65f;  // Marge pour Size originale + modulation LFO
constexpr float kMaxAllPassSec = 0.02f;  // 20 ms max par all-pass

// Longueurs mutuellement premières calibrées à 48 kHz
constexpr std::array<int, 4> kBaseAllPassSamples = {137, 199, 263, 331};
constexpr std::array<int, 4> kBaseFdnSamples     = {1427, 1879, 2357, 2909};

// Décalages additionnels (en échantillons à 48 kHz) pour les taps L/R
constexpr int kTapLeftBOffset  = 173;
constexpr int kTapRightAOffset = 89;
constexpr int kTapRightBOffset = 227;

// Multiplicateurs/diviseurs d'horloge (de /12 à x12)
constexpr std::array<float, 23> kClockRatios = {
    1.f / 12.f, 1.f / 10.f, 1.f / 8.f, 1.f / 7.f, 1.f / 6.f, 1.f / 5.f,
    1.f / 4.f,  1.f / 3.f,  3.f / 8.f, 1.f / 2.f, 2.f / 3.f, 3.f / 4.f,
    1.f,        4.f / 3.f,  3.f / 2.f, 2.f,       3.f,       4.f,
    5.f,        6.f,        8.f,       10.f,      12.f
};

inline float fastTanh(float x) {
    const float clamped = clamp(x, -4.f, 4.f);
    const float x2 = clamped * clamped;
    return clamped * (27.f + x2) / (27.f + 9.f * x2);
}

inline float onePoleCoeffFromHz(float hz, float sr) {
    const float clampedHz = clamp(hz, 5.f, 0.45f * sr);
    return 1.f - std::exp(-2.f * float(M_PI) * clampedHz / sr);
}

struct DelayLine {
    std::vector<float> buf;
    int writeIdx = 0;

    void resizeForMax(int maxSamples) {
        const int sz = std::max(16, maxSamples + 8);
        buf.assign(sz, 0.f);
        writeIdx = 0;
    }

    void clear() {
        std::fill(buf.begin(), buf.end(), 0.f);
        writeIdx = 0;
    }

    inline void push(float x) {
        const int sz = static_cast<int>(buf.size());
        buf[writeIdx] = x;
        writeIdx++;
        if (writeIdx >= sz) {
            writeIdx = 0;
        }
    }

    inline float readLinear(float delaySamples) const {
        const int sz = static_cast<int>(buf.size());
        const float maxD = static_cast<float>(sz - 3);
        const float d = clamp(delaySamples, 1.f, maxD);

        float readPos = static_cast<float>(writeIdx) - d;
        while (readPos < 0.f) {
            readPos += static_cast<float>(sz);
        }
        while (readPos >= static_cast<float>(sz)) {
            readPos -= static_cast<float>(sz);
        }

        int i0 = static_cast<int>(readPos);
        if (i0 >= sz) i0 -= sz;
        int i1 = i0 + 1;
        if (i1 >= sz) i1 = 0;

        const float frac = readPos - static_cast<float>(i0);
        return buf[i0] + frac * (buf[i1] - buf[i0]);
    }
};

struct AllPassStage {
    std::vector<float> buf;
    int writeIdx = 0;

    void resizeForMax(int maxSamples) {
        buf.assign(std::max(16, maxSamples + 4), 0.f);
        writeIdx = 0;
    }

    void clear() {
        std::fill(buf.begin(), buf.end(), 0.f);
        writeIdx = 0;
    }

    inline float process(float x, int delaySamples, float g) {
        const int sz = static_cast<int>(buf.size());
        const int d = clamp(delaySamples, 1, sz - 2);
        int rIdx = writeIdx - d;
        if (rIdx < 0) rIdx += sz;

        const float delayed = buf[rIdx];
        const float v = x + g * delayed + kDenormalGuard;
        buf[writeIdx] = v;

        writeIdx++;
        if (writeIdx >= sz) writeIdx = 0;

        return delayed - g * v;
    }
};

struct OnePoleLP {
    float z = 0.f;
    float alpha = 1.f;

    void clear() { z = 0.f; }

    inline float process(float x) {
        z += alpha * (x - z) + kDenormalGuard;
        return z;
    }
};

struct TiltFilter {
    float lpPivot = 0.f;
    float alphaPivot = 0.1f;
    float tiltGain = 0.f;
    float compGain = 1.f;

    void clear() {
        lpPivot = 0.f;
        compGain = 1.f;
    }

    void updateCoeffs(float tiltNorm, float sr) {
        const float t = clamp(tiltNorm, -1.f, 1.f);
        // Subtil près de 0, plus marqué vers -1 (grave) et +1 (aigu)
        tiltGain = t * (0.55f + 0.65f * t * t);
        compGain = 1.f / (1.f + 0.25f * std::fabs(tiltGain));
        alphaPivot = onePoleCoeffFromHz(900.f, sr);
    }

    inline float process(float x) {
        lpPivot += alphaPivot * (x - lpPivot) + kDenormalGuard;
        const float low = lpPivot;
        const float high = x - lpPivot;
        // tiltGain > 0 : aigu renforcé / grave creusé ; tiltGain < 0 : grave renforcé / aigu creusé
        const float lowScale  = clamp(1.f - tiltGain * 0.85f, 0.15f, 2.2f);
        const float highScale = clamp(1.f + tiltGain * 1.15f, 0.15f, 2.2f);
        return (low * lowScale + high * highScale) * compGain;
    }
};

} // namespace

struct ErbeFDN : Module {
    enum ParamId {
        SIZE_PARAM,
        PRE_DELAY_PARAM,
        DECAY_PARAM,
        ABSORB_PARAM,
        SPEED_PARAM,
        DEPTH_PARAM,
        TILT_PARAM,
        MIX_PARAM,
        REV_BUTTON_PARAM,
        PARAMS_LEN
    };

    enum InputId {
        SIZE_CV_INPUT,
        PRE_DELAY_CV_INPUT,
        DECAY_CV_INPUT,
        ABSORB_CV_INPUT,
        SPEED_CV_INPUT,
        DEPTH_CV_INPUT,
        TILT_CV_INPUT,
        MIX_CV_INPUT,
        REV_TRIG_INPUT,
        TEMPO_CLOCK_INPUT,
        AUDIO_IN_INPUT,
        INPUTS_LEN
    };

    enum OutputId {
        AUDIO_OUT_L_OUTPUT,
        AUDIO_OUT_R_OUTPUT,
        ENV_CV_OUTPUT,
        OUTPUTS_LEN
    };

    enum LightId {
        REV_LIGHT,
        ENV_LIGHT,
        LIGHTS_LEN
    };

    DelayLine preDelayLine;
    std::array<AllPassStage, 4> allPassStages;
    std::array<DelayLine, 4> fdnLines;
    std::array<OnePoleLP, 4> fdnDamping;
    std::array<float, 4> smoothedDelays = {1427.f, 1879.f, 2357.f, 2909.f};

    TiltFilter tiltL;
    TiltFilter tiltR;

    bool reverseActive = false;
    float reversePhase = 0.f;
    float reverseWindow = 0.f;
    float lastClockPeriodSec = 0.5f;
    float clockTimerSec = 0.f;
    bool clockSeen = false;

    dsp::SchmittTrigger revTrig;
    dsp::SchmittTrigger revButtonTrig;
    dsp::SchmittTrigger clockTrig;

    float lfoPhase = 0.f;
    float lfoInc = 0.f;
    float envFollower = 0.f;

    float smoothedSizeScale = 0.5f;
    float smoothedPreDelaySec = 0.05f;
    float smoothedDecay = 0.78f;
    float smoothedDepth = 0.15f;
    float smoothedWetGain = 0.5f;
    float smoothedDryGain = 0.866f;
    float allPassGain = 0.4f;

    int blockCounter = 0;
    float currentSampleRate = kDefaultSampleRate;

    ErbeFDN() {
        config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);

        configParam(SIZE_PARAM, 0.f, 1.f, 0.5f, "Size");
        configParam(PRE_DELAY_PARAM, 0.007f, 0.5f, 0.03f, "Pre-Delay", " s");
        configParam(DECAY_PARAM, 0.f, 1.25f, 0.65f, "Decay");
        configParam(ABSORB_PARAM, 0.f, 1.f, 0.5f, "Absorb");
        configParam(SPEED_PARAM, 0.05f, 12.f, 1.2f, "Speed", " Hz");
        configParam(DEPTH_PARAM, 0.f, 1.f, 0.15f, "Depth");
        configParam(TILT_PARAM, -1.f, 1.f, 0.f, "Tilt");
        configParam(MIX_PARAM, 0.f, 1.f, 0.5f, "Mix");
        configButton(REV_BUTTON_PARAM, "Reverse");

        configInput(SIZE_CV_INPUT, "Size CV");
        configInput(PRE_DELAY_CV_INPUT, "Pre-Delay CV");
        configInput(DECAY_CV_INPUT, "Decay CV");
        configInput(ABSORB_CV_INPUT, "Absorb CV");
        configInput(SPEED_CV_INPUT, "Speed CV");
        configInput(DEPTH_CV_INPUT, "Depth CV");
        configInput(TILT_CV_INPUT, "Tilt CV");
        configInput(MIX_CV_INPUT, "Mix CV");
        configInput(REV_TRIG_INPUT, "Reverse Gate / Trig");
        configInput(TEMPO_CLOCK_INPUT, "Tempo Clock");
        configInput(AUDIO_IN_INPUT, "Mono Audio In");

        configOutput(AUDIO_OUT_L_OUTPUT, "Out L");
        configOutput(AUDIO_OUT_R_OUTPUT, "Out R");
        configOutput(ENV_CV_OUTPUT, "FDN Envelope CV");

        onSampleRateChange();
    }

    void onSampleRateChange() override {
        currentSampleRate = std::max(8000.f, APP->engine->getSampleRate());

        const int maxPreDelaySamples = static_cast<int>(std::ceil(kMaxPreDelaySec * currentSampleRate));
        preDelayLine.resizeForMax(maxPreDelaySamples);

        const int maxApSamples = static_cast<int>(std::ceil(kMaxAllPassSec * currentSampleRate));
        for (auto& ap : allPassStages) {
            ap.resizeForMax(maxApSamples);
            ap.clear();
        }

        const int maxFdnSamples = static_cast<int>(std::ceil(kMaxFdnLineSec * currentSampleRate));
        const float srScale = currentSampleRate / kDefaultSampleRate;
        for (int i = 0; i < 4; ++i) {
            fdnLines[i].resizeForMax(maxFdnSamples);
            fdnLines[i].clear();
            fdnDamping[i].clear();
            smoothedDelays[i] = kBaseFdnSamples[i] * srScale * 0.5f;
        }

        tiltL.clear();
        tiltR.clear();
        envFollower = 0.f;
        blockCounter = 0;
        updateControlBlock(currentSampleRate);
    }

    void updateControlBlock(float sr) {
        const float sizeNorm = clamp(params[SIZE_PARAM].getValue() + inputs[SIZE_CV_INPUT].getVoltage() * 0.1f, 0.f, 1.f);
        // smoothedSizeScale = 0.015f * std::pow(1.f / 0.015f, sizeNorm); (original)
        // De ~0.015 (très compact / métallique) jusqu'à 2.2 (grand espace / queue large)
        smoothedSizeScale = 0.015f * std::pow(2.2f / 0.015f, sizeNorm);
        smoothedPreDelaySec = clamp(params[PRE_DELAY_PARAM].getValue() + inputs[PRE_DELAY_CV_INPUT].getVoltage() * 0.05f, 0.007f, 0.5f);

        // Plage Decay élargie :
        // - [0.0 .. 1.0] : courbe progressive vers 0.992 (réverbe courte -> longue traînée audible sur toute la course)
        // - [1.0 .. 1.25] : zone rouge d'emballement / feedback de 0.992 à 1.12
        const float decayRaw = clamp(params[DECAY_PARAM].getValue() + inputs[DECAY_CV_INPUT].getVoltage() * 0.125f, 0.f, 1.25f);
        if (decayRaw <= 1.f) {
            const float curved = std::pow(decayRaw, 0.42f);
            smoothedDecay = curved * 0.992f;
        } else {
            const float over = (decayRaw - 1.f) / 0.25f; // [0..1] dans la zone rouge
            smoothedDecay = 0.992f + over * 0.128f;
        }

        const float absorb = clamp(params[ABSORB_PARAM].getValue() + inputs[ABSORB_CV_INPUT].getVoltage() * 0.1f, 0.f, 1.f);
        allPassGain = clamp(absorb * 2.f, 0.f, 1.f) * 0.75f;
        const float dampNorm = clamp((absorb - 0.5f) * 2.f, 0.f, 1.f);
        const float dampHz = 12000.f * std::pow(350.f / 12000.f, dampNorm);
        const float dampAlpha = onePoleCoeffFromHz(dampHz, sr);
        for (int i = 0; i < 4; ++i) {
            fdnDamping[i].alpha = dampAlpha;
        }

        smoothedDepth = clamp(params[DEPTH_PARAM].getValue() + inputs[DEPTH_CV_INPUT].getVoltage() * 0.1f, 0.f, 1.f);

        float lfoHz = clamp(params[SPEED_PARAM].getValue() + inputs[SPEED_CV_INPUT].getVoltage() * 1.2f, 0.05f, 12.f);
        if (inputs[TEMPO_CLOCK_INPUT].isConnected() && clockSeen && lastClockPeriodSec > 1e-4f) {
            const float speedNorm = clamp(params[SPEED_PARAM].getValue() / 12.f, 0.f, 1.f);
            const int idx = clamp(static_cast<int>(speedNorm * (kClockRatios.size() - 1)), 0, static_cast<int>(kClockRatios.size() - 1));
            lfoHz = clamp((1.f / lastClockPeriodSec) * kClockRatios[idx], 0.05f, 24.f);
        }
        lfoInc = lfoHz / sr;

        const float tiltNorm = clamp(params[TILT_PARAM].getValue() + inputs[TILT_CV_INPUT].getVoltage() * 0.1f, -1.f, 1.f);
        tiltL.updateCoeffs(tiltNorm, sr);
        tiltR.updateCoeffs(tiltNorm, sr);

        const float mix = clamp(params[MIX_PARAM].getValue() + inputs[MIX_CV_INPUT].getVoltage() * 0.1f, 0.f, 1.f);
        smoothedDryGain = std::cos(mix * float(M_PI_2));
        smoothedWetGain = std::sin(mix * float(M_PI_2));
    }

    void process(const ProcessArgs& args) override {
        const float sr = args.sampleRate;
        if (sr != currentSampleRate) {
            currentSampleRate = sr;
        }
        const float dt = args.sampleTime;

        if (inputs[TEMPO_CLOCK_INPUT].isConnected()) {
            if (clockSeen) {
                clockTimerSec += dt;
            }
            if (clockTrig.process(inputs[TEMPO_CLOCK_INPUT].getVoltage())) {
                if (clockSeen && clockTimerSec > 0.01f && clockTimerSec < 10.f) {
                    lastClockPeriodSec = clockTimerSec;
                }
                clockTimerSec = 0.f;
                clockSeen = true;
            }
        }

        const bool trigHit = inputs[REV_TRIG_INPUT].isConnected() && revTrig.process(inputs[REV_TRIG_INPUT].getVoltage());
        const bool btnHit = revButtonTrig.process(params[REV_BUTTON_PARAM].getValue());
        const bool gateHeld = inputs[REV_TRIG_INPUT].isConnected() && (inputs[REV_TRIG_INPUT].getVoltage() > 2.f);

        if (trigHit || btnHit) {
            reverseActive = !reverseActive;
            if (reverseActive) {
                reversePhase = 0.f;
            }
        } else if (inputs[REV_TRIG_INPUT].isConnected()) {
            reverseActive = gateHeld;
        }

        if (blockCounter == 0) {
            updateControlBlock(sr);
        }
        blockCounter++;
        if (blockCounter >= kControlBlockSize) {
            blockCounter = 0;
        }

        const bool inConnected = inputs[AUDIO_IN_INPUT].isConnected();
        const float dryIn = inConnected ? inputs[AUDIO_IN_INPUT].getVoltage() : 0.f;

        if (!inConnected && envFollower < kEnvFloor && !reverseActive) {
            outputs[AUDIO_OUT_L_OUTPUT].setVoltage(0.f);
            outputs[AUDIO_OUT_R_OUTPUT].setVoltage(0.f);
            outputs[ENV_CV_OUTPUT].setVoltage(0.f);
            lights[REV_LIGHT].setBrightness(0.f);
            lights[ENV_LIGHT].setBrightness(0.f);
            return;
        }

        preDelayLine.push(dryIn);
        const float preDelaySamples = clamp(smoothedPreDelaySec * sr, 1.f, static_cast<float>(preDelayLine.buf.size() - 3));
        const float forwardTap = preDelayLine.readLinear(preDelaySamples);

        const float targetRevWin = reverseActive ? 1.f : 0.f;
        reverseWindow += 0.005f * (targetRevWin - reverseWindow);

        float revTap = forwardTap;
        if (reverseWindow > 1e-4f) {
            reversePhase += 1.f / std::max(64.f, preDelaySamples);
            if (reversePhase >= 1.f) {
                reversePhase -= 1.f;
            }
            const float revDelaySamples = clamp((1.f - reversePhase) * preDelaySamples + 1.f, 1.f, preDelaySamples);
            revTap = preDelayLine.readLinear(revDelaySamples);
        }
        const float delayedIn = forwardTap * (1.f - reverseWindow) + revTap * reverseWindow;

        const float srScale = sr / kDefaultSampleRate;
        float diffused = delayedIn;
        for (int i = 0; i < 4; ++i) {
            const int apLen = static_cast<int>(std::round(kBaseAllPassSamples[i] * srScale));
            diffused = allPassStages[i].process(diffused, apLen, allPassGain);
        }

        lfoPhase += lfoInc;
        if (lfoPhase >= 1.f) {
            lfoPhase -= 1.f;
        }
        const float phaseA = lfoPhase;
        float phaseB = lfoPhase + 0.25f;
        if (phaseB >= 1.f) phaseB -= 1.f;
        const float lfoA = std::sin(2.f * float(M_PI) * phaseA);
        const float lfoB = std::sin(2.f * float(M_PI) * phaseB);
        const std::array<float, 4> lfoVals = {lfoA, lfoB, -lfoA, -lfoB};

        std::array<float, 4> fdnOut = {0.f, 0.f, 0.f, 0.f};
        for (int i = 0; i < 4; ++i) {
            const float baseTarget = kBaseFdnSamples[i] * srScale * smoothedSizeScale;
            const float modSamples = lfoVals[i] * smoothedDepth * (35.f * srScale) * std::sqrt(std::max(0.05f, smoothedSizeScale));
            const float targetDelay = clamp(baseTarget + modSamples, 4.f, static_cast<float>(fdnLines[i].buf.size() - 4));

            smoothedDelays[i] += 0.02f * (targetDelay - smoothedDelays[i]);
            fdnOut[i] = fdnLines[i].readLinear(smoothedDelays[i]);
        }

        const float s01 = fdnOut[0] + fdnOut[1];
        const float d01 = fdnOut[0] - fdnOut[1];
        const float s23 = fdnOut[2] + fdnOut[3];
        const float d23 = fdnOut[2] - fdnOut[3];

        const std::array<float, 4> hadamard = {
            0.5f * (s01 + s23),
            0.5f * (d01 + d23),
            0.5f * (s01 - s23),
            0.5f * (d01 - d23)
        };

        const float feedScale = 0.25f * diffused;
        for (int i = 0; i < 4; ++i) {
            const float damped = fdnDamping[i].process(hadamard[i]);
            const float loopSig = damped * smoothedDecay + feedScale + kDenormalGuard;
            const float safeLoop = fastTanh(loopSig * 0.25f) * 4.f;
            fdnLines[i].push(safeLoop);
        }

        const float wetL = 0.5f * (fdnOut[0] + fdnLines[2].readLinear(smoothedDelays[2] + kTapLeftBOffset * srScale));
        const float wetR = 0.5f * (fdnLines[1].readLinear(smoothedDelays[1] + kTapRightAOffset * srScale)
                                 - 0.7f * fdnLines[3].readLinear(smoothedDelays[3] + kTapRightBOffset * srScale));

        // Tilt appliqué sur le signal Wet, puis mix Dry/Wet et limiteur de sortie léger
        const float tiltedWetL = tiltL.process(wetL) * smoothedWetGain;
        const float tiltedWetR = tiltR.process(wetR) * smoothedWetGain;

        const float mixL = tiltedWetL + dryIn * smoothedDryGain;
        const float mixR = tiltedWetR + dryIn * smoothedDryGain;

        const float outL = fastTanh(mixL * 0.2f) * 5.f;
        const float outR = fastTanh(mixR * 0.2f) * 5.f;

        outputs[AUDIO_OUT_L_OUTPUT].setVoltage(clamp(outL, -10.f, 10.f));
        outputs[AUDIO_OUT_R_OUTPUT].setVoltage(clamp(outR, -10.f, 10.f));

        const float energy = 0.25f * (std::fabs(fdnOut[0]) + std::fabs(fdnOut[1]) + std::fabs(fdnOut[2]) + std::fabs(fdnOut[3]));
        const float envCoeff = (energy > envFollower) ? 0.05f : 0.002f;
        envFollower += envCoeff * (energy - envFollower) + kDenormalGuard;
        const float envCv = clamp(envFollower * 2.f, 0.f, 10.f);

        outputs[ENV_CV_OUTPUT].setVoltage(envCv);
        lights[REV_LIGHT].setBrightness(reverseActive ? 1.f : 0.f);
        lights[ENV_LIGHT].setBrightness(clamp(envCv / 10.f, 0.f, 1.f));
    }
};

struct ErbeFDNWidget : ModuleWidget {
    ErbeFDNWidget(ErbeFDN* module) {
        setModule(module);
        setPanel(createPanel(asset::plugin(pluginInstance, "res/erbeFDN_panel.svg")));

        addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, 0)));
        addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
        addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
        addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

        // Coordonnées strictement synchronisées avec erbe_verb_panel.svg (101.60 mm x 128.50 mm)
        addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(14.00f, 26.00f)), module, ErbeFDN::PRE_DELAY_PARAM));
        addParam(createParamCentered<RoundLargeBlackKnob>(mm2px(Vec(38.50f, 26.00f)), module, ErbeFDN::SIZE_PARAM));
        addParam(createParamCentered<RoundLargeBlackKnob>(mm2px(Vec(63.10f, 26.00f)), module, ErbeFDN::DECAY_PARAM));
        addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(87.60f, 26.00f)), module, ErbeFDN::ABSORB_PARAM));
        addParam(createParamCentered<RoundSmallBlackKnob>(mm2px(Vec(15.00f, 52.00f)), module, ErbeFDN::SPEED_PARAM));
        addParam(createParamCentered<RoundSmallBlackKnob>(mm2px(Vec(38.90f, 52.00f)), module, ErbeFDN::DEPTH_PARAM));
        addParam(createParamCentered<RoundSmallBlackKnob>(mm2px(Vec(62.70f, 52.00f)), module, ErbeFDN::TILT_PARAM));
        addParam(createParamCentered<RoundSmallBlackKnob>(mm2px(Vec(86.60f, 52.00f)), module, ErbeFDN::MIX_PARAM));
        addParam(createParamCentered<LEDButton>(mm2px(Vec(38.90f, 68.50f)), module, ErbeFDN::REV_BUTTON_PARAM));

        addChild(createLightCentered<MediumLight<RedLight>>(mm2px(Vec(38.90f, 68.50f)), module, ErbeFDN::REV_LIGHT));
        addChild(createLightCentered<SmallLight<GreenLight>>(mm2px(Vec(62.70f, 68.50f)), module, ErbeFDN::ENV_LIGHT));

        addInput(createInputCentered<PJ301MPort>(mm2px(Vec(13.00f, 84.50f)), module, ErbeFDN::SIZE_CV_INPUT));
        addInput(createInputCentered<PJ301MPort>(mm2px(Vec(31.90f, 84.50f)), module, ErbeFDN::PRE_DELAY_CV_INPUT));
        addInput(createInputCentered<PJ301MPort>(mm2px(Vec(50.80f, 84.50f)), module, ErbeFDN::DECAY_CV_INPUT));
        addInput(createInputCentered<PJ301MPort>(mm2px(Vec(69.70f, 84.50f)), module, ErbeFDN::ABSORB_CV_INPUT));
        addInput(createInputCentered<PJ301MPort>(mm2px(Vec(88.60f, 84.50f)), module, ErbeFDN::SPEED_CV_INPUT));
        addInput(createInputCentered<PJ301MPort>(mm2px(Vec(13.00f, 99.50f)), module, ErbeFDN::DEPTH_CV_INPUT));
        addInput(createInputCentered<PJ301MPort>(mm2px(Vec(31.90f, 99.50f)), module, ErbeFDN::TILT_CV_INPUT));
        addInput(createInputCentered<PJ301MPort>(mm2px(Vec(50.80f, 99.50f)), module, ErbeFDN::MIX_CV_INPUT));
        addInput(createInputCentered<PJ301MPort>(mm2px(Vec(69.70f, 99.50f)), module, ErbeFDN::REV_TRIG_INPUT));
        addInput(createInputCentered<PJ301MPort>(mm2px(Vec(88.60f, 99.50f)), module, ErbeFDN::TEMPO_CLOCK_INPUT));
        addInput(createInputCentered<PJ301MPort>(mm2px(Vec(15.00f, 115.00f)), module, ErbeFDN::AUDIO_IN_INPUT));

        addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(44.00f, 115.00f)), module, ErbeFDN::AUDIO_OUT_L_OUTPUT));
        addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(66.30f, 115.00f)), module, ErbeFDN::AUDIO_OUT_R_OUTPUT));
        addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(88.60f, 115.00f)), module, ErbeFDN::ENV_CV_OUTPUT));
    }
};

Model* modelErbeFDN = createModel<ErbeFDN, ErbeFDNWidget>("ErbeFDN");
