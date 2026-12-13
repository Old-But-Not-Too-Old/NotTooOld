// Acid303 - voix de basse acid (sans séquenceur), compatible VCV Rack 2.6 / 4ms MetaModule SDK 2.4
//
// Contraintes MetaModule respectées :
//  - aucune allocation dynamique ni verrou dans process()
//  - uniquement des widgets standard de la bibliothèque Rack (pas de dessin NanoVG personnalisé)
//  - DSP en float, monophonique, mises à jour des coefficients à cadence réduite (1 échantillon sur 8)

#include "plugin.hpp"
#include <cmath>

namespace {

constexpr float kPi = 3.14159265358979f;

// --- Constantes de réglage du son (à ajuster à l'oreille) ---
constexpr float kAttackTime    = 0.003f;   // MEG : attaque fixe (s)
constexpr float kDecayMin      = 0.2f;     // Decay min (s) et Decay fixe sous accent
constexpr float kDecayTauDiv   = 3.f;      // tau = temps de decay / 3 (~95 % de chute au temps affiché)
constexpr float kAccDecayTau   = 0.20f;    // décharge du condensateur d'accent (s)
constexpr float kAccCharge     = 0.45f;    // part de charge ajoutée à chaque pas accentué (effet "wow")
constexpr float kEnvOctaves    = 4.5f;     // excursion max de l'Env Mod (octaves)
constexpr float kAccOctaves    = 2.5f;     // excursion max du sweep d'accent (octaves)
constexpr float kCutoffMin     = 40.f;     // Hz
constexpr float kCutoffRatio   = 62.5f;    // 2500 / 40
constexpr float kCutoffMaxHz   = 12000.f;  // plafond après modulations
constexpr float kMaxResonance  = 3.5f;     // < 4 : pas d'auto-oscillation
constexpr float kFbHpFreq      = 100.f;    // condensateur de couplage dans la boucle de résonance (Hz)
constexpr float kTapC4         = 0.4f;     // sortie = 0.4*y4 + 0.6*y3 -> pente asymptotique 18 dB/oct
constexpr float kTapC3         = 0.6f;
constexpr float kSqThreshold   = 0.2f;     // seuil du waveshaper -> rapport cyclique ~40/60
constexpr float kSqDrive       = 8.f;      // raideur/arrondi des fronts de l'onde carrée
constexpr float kSqDc          = 0.2f;     // recentrage de la composante continue
constexpr float kMakeup        = 1.25f;    // compensation du gain perdu par la saturation
constexpr float kAntiDenormal  = 1e-18f;
constexpr int   kControlDiv    = 8;

inline float fastTanh(float x) {
    if (x > 3.f)  return 1.f;
    if (x < -3.f) return -1.f;
    float x2 = x * x;
    return x * (27.f + x2) / (27.f + 9.f * x2);
}

inline float polyBlep(float t, float dt) {
    if (t < dt) {
        t /= dt;
        return t + t - t * t - 1.f;
    }
    if (t > 1.f - dt) {
        t = (t - 1.f) / dt;
        return t * t + t + t + 1.f;
    }
    return 0.f;
}

} // namespace

struct Acid303 : Module {
    enum ParamId {
        TUNING_PARAM,
        CUTOFF_PARAM,
        RESONANCE_PARAM,
        ENVMOD_PARAM,
        DECAY_PARAM,
        ACCENT_PARAM,
        SLIDETIME_PARAM,
        WAVEFORM_PARAM,
        VOLUME_PARAM,
        CUTOFF_CV_PARAM,
        RES_CV_PARAM,
        ENVMOD_CV_PARAM,
        SLIDETIME_CV_PARAM,
        PARAMS_LEN
    };
    enum InputId {
        VOCT_INPUT,
        GATE_INPUT,
        ACCENT_INPUT,
        SLIDE_INPUT,
        CUTOFF_CV_INPUT,
        RES_CV_INPUT,
        ENVMOD_CV_INPUT,
        SLIDETIME_CV_INPUT,
        INPUTS_LEN
    };
    enum OutputId {
        OUT_OUTPUT,
        ENV_OUTPUT,
        OUTPUTS_LEN
    };
    enum LightId {
        LIGHTS_LEN
    };

    // Déclencheurs
    dsp::SchmittTrigger gateTrig;
    dsp::SchmittTrigger slideTrig;

    // VCO
    float phase = 0.f;
    float dt = 0.f;               // incrément de phase (f / sr)

    // Slide
    float pitchSmooth = 0.f;      // V/Oct après slew
    float slideCoef = 1.f;

    // Enveloppes
    bool  attacking = false;
    float env = 0.f;              // MEG
    float attackInc = 0.01f;
    float decayCoef = 0.999f;
    float accEnv = 0.f;           // condensateur d'accent
    float accDecayCoef = 0.999f;
    float accentVel = 0.f;        // accent verrouillé au front montant du gate
    float accentAmt = 0.f;        // accentVel * potentiomètre Accent
    float vca = 0.f;
    float vcaAtk = 0.1f, vcaRel = 0.01f;

    // Filtre (4 étages TPT, retour de résonance filtré par un passe-haut)
    float s1 = 0.f, s2 = 0.f, s3 = 0.f, s4 = 0.f;
    float fbLp = 0.f;
    float fbHpCoef = 0.f;
    float G = 0.f, Gm = 1.f;      // G = g/(1+g), Gm = 1-G
    float G2 = 0.f, G3 = 0.f, G4 = 0.f;
    float k = 0.f;

    int ctrlCount = 0;

    Acid303() {
        config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);

        configParam(TUNING_PARAM, -7.f, 7.f, 0.f, "Tuning", " semitones");
        configParam(CUTOFF_PARAM, 0.f, 1.f, 0.5f, "Cutoff", " Hz", kCutoffRatio, kCutoffMin);
        configParam(RESONANCE_PARAM, 0.f, 1.f, 0.3f, "Resonance", "%", 0.f, 100.f);
        configParam(ENVMOD_PARAM, 0.f, 1.f, 0.5f, "Env mod", "%", 0.f, 100.f);
        configParam(DECAY_PARAM, 0.f, 1.f, 0.3f, "Decay", " s", 10.f, kDecayMin);   // 0.2 s .. 2 s
        configParam(ACCENT_PARAM, 0.f, 1.f, 0.5f, "Accent", "%", 0.f, 100.f);
        configParam(SLIDETIME_PARAM, 0.f, 0.5f, 0.06f, "Slide time", " ms", 0.f, 1000.f);
        configSwitch(WAVEFORM_PARAM, 0.f, 1.f, 0.f, "Waveform", {"Saw", "Square"});
        configParam(VOLUME_PARAM, 0.f, 1.f, 0.7f, "Volume", "%", 0.f, 100.f);
        configParam(CUTOFF_CV_PARAM, -1.f, 1.f, 0.f, "Cutoff CV", "%", 0.f, 100.f);
        configParam(RES_CV_PARAM, -1.f, 1.f, 0.f, "Resonance CV", "%", 0.f, 100.f);
        configParam(ENVMOD_CV_PARAM, -1.f, 1.f, 0.f, "Env mod CV", "%", 0.f, 100.f);
        configParam(SLIDETIME_CV_PARAM, -1.f, 1.f, 0.f, "Slide time CV", "%", 0.f, 100.f);

        configInput(VOCT_INPUT, "V/Oct");
        configInput(GATE_INPUT, "Gate");
        configInput(ACCENT_INPUT, "Accent");
        configInput(SLIDE_INPUT, "Slide");
        configInput(CUTOFF_CV_INPUT, "Cutoff CV");
        configInput(RES_CV_INPUT, "Resonance CV");
        configInput(ENVMOD_CV_INPUT, "Env mod CV");
        configInput(SLIDETIME_CV_INPUT, "Slide time CV");

        configOutput(OUT_OUTPUT, "Audio");
        configOutput(ENV_OUTPUT, "Envelope");
    }

    void onReset() override {
        phase = 0.f; pitchSmooth = 0.f;
        attacking = false; env = 0.f; accEnv = 0.f; accentVel = 0.f; accentAmt = 0.f; vca = 0.f;
        s1 = s2 = s3 = s4 = fbLp = 0.f;
        ctrlCount = 0;
    }

    // Cadence réduite : calcul des fréquences, coefficients d'enveloppe et de filtre
    void updateControl(float sr) {
        // Hauteur (0 V = C4)
        float tune = params[TUNING_PARAM].getValue() / 12.f;
        float freq = dsp::FREQ_C4 * std::exp2(pitchSmooth + tune);
        freq = clamp(freq, 8.f, 4000.f);
        dt = clamp(freq / sr, 0.f, 0.45f);

        // Slide : constante de temps (potentiomètre + CV, 1 V = 50 ms pleine atténuation)
        float st = params[SLIDETIME_PARAM].getValue()
                 + inputs[SLIDETIME_CV_INPUT].getVoltage() * params[SLIDETIME_CV_PARAM].getValue() * 0.05f;
        st = clamp(st, 0.f, 0.5f);
        slideCoef = (st < 1e-4f) ? 1.f : 1.f - std::exp(-1.f / (st * sr));

        // Enveloppes
        attackInc = 1.f / (kAttackTime * sr);
        float decayTime = kDecayMin * std::exp2(params[DECAY_PARAM].getValue() * 3.3219281f); // 0.2..2 s
        decayTime += (kDecayMin - decayTime) * accentVel;        // accent -> decay court fixe (~200 ms)
        decayCoef = std::exp(-kDecayTauDiv / (decayTime * sr));
        accDecayCoef = std::exp(-1.f / (kAccDecayTau * sr));
        vcaAtk = 1.f - std::exp(-1.f / (0.0005f * sr));
        vcaRel = 1.f - std::exp(-1.f / (0.003f * sr));
        accentAmt = accentVel * params[ACCENT_PARAM].getValue();

        // Résonance
        float res = clamp(params[RESONANCE_PARAM].getValue()
                        + inputs[RES_CV_INPUT].getVoltage() * params[RES_CV_PARAM].getValue() * 0.1f, 0.f, 1.f);
        k = res * kMaxResonance;

        // Cutoff : base exponentielle + CV (1 V/oct) + Env Mod + sweep d'accent
        float envMod = clamp(params[ENVMOD_PARAM].getValue()
                           + inputs[ENVMOD_CV_INPUT].getVoltage() * params[ENVMOD_CV_PARAM].getValue() * 0.1f, 0.f, 1.f);
        float oct = inputs[CUTOFF_CV_INPUT].getVoltage() * params[CUTOFF_CV_PARAM].getValue()
                  + envMod * kEnvOctaves * env
                  + accentAmt * kAccOctaves * accEnv;
        float fc = kCutoffMin * std::exp2(params[CUTOFF_PARAM].getValue() * 5.9657842f + oct);
        fc = clamp(fc, 20.f, std::fmin(kCutoffMaxHz, 0.45f * sr));

        float g = std::tan(kPi * fc / sr);
        G = g / (1.f + g);
        Gm = 1.f - G;
        G2 = G * G; G3 = G2 * G; G4 = G2 * G2;
        fbHpCoef = 1.f - std::exp(-2.f * kPi * kFbHpFreq / sr);
    }

    void process(const ProcessArgs& args) override {
        const float sr = args.sampleRate;

        // --- Gate / Accent : enveloppe déclenchée uniquement sur front montant (legato géré par le gate externe)
        bool trig = gateTrig.process(inputs[GATE_INPUT].getVoltage(), 0.1f, 1.f);
        bool gate = gateTrig.isHigh();
        slideTrig.process(inputs[SLIDE_INPUT].getVoltage(), 0.5f, 1.f);
        bool slide = slideTrig.isHigh();

        if (trig) {
            float acc = clamp(inputs[ACCENT_INPUT].getVoltage() * 0.1f, 0.f, 1.f);
            accentVel = (acc > 0.05f) ? acc : 0.f;
            if (accentVel > 0.f)
                accEnv += (1.f - accEnv) * kAccCharge * accentVel;   // accumulation d'un pas à l'autre
            attacking = true;
            ctrlCount = 0;   // recalcul immédiat (decay raccourci par l'accent)
        }

        if (ctrlCount == 0)
            updateControl(sr);
        ctrlCount = (ctrlCount + 1) & (kControlDiv - 1);

        // --- Slide : slew exponentiel sur V/Oct tant que Slide est actif
        float target = inputs[VOCT_INPUT].getVoltage();
        if (slide && slideCoef < 1.f)
            pitchSmooth += (target - pitchSmooth) * slideCoef;
        else
            pitchSmooth = target;

        // --- Enveloppes
        if (attacking) {
            env += attackInc;
            if (env >= 1.f) { env = 1.f; attacking = false; }
        }
        else {
            env *= decayCoef;
        }
        accEnv *= accDecayCoef;

        float vcaTarget = gate ? 1.f : 0.f;
        vca += (vcaTarget - vca) * (gate ? vcaAtk : vcaRel);

        // --- VCO : saw PolyBLEP, carrée = waveshaper asymétrique appliqué à la saw
        phase += dt;
        if (phase >= 1.f) phase -= 1.f;
        float saw = 2.f * phase - 1.f - polyBlep(phase, dt);
        float osc = saw;
        if (params[WAVEFORM_PARAM].getValue() > 0.5f)
            osc = fastTanh(kSqDrive * (saw - kSqThreshold)) + kSqDc;

        // --- VCF : échelle de 4 étages, retour de résonance via passe-haut (couplage), sortie y3/y4 (18 dB/oct)
        float S = G3 * Gm * s1 + G2 * Gm * s2 + G * Gm * s3 + Gm * s4;
        float x = osc + k * fbLp;
        float y4lin = (G4 * x + S) / (1.f + k * G4);        // résolution instantanée de la boucle
        float u = fastTanh(x - k * y4lin) + kAntiDenormal;   // saturation organique à forte résonance

        float v1 = (u  - s1) * G; float y1 = v1 + s1; s1 = y1 + v1;
        float v2 = (y1 - s2) * G; float y2 = v2 + s2; s2 = y2 + v2;
        float v3 = (y2 - s3) * G; float y3 = v3 + s3; s3 = y3 + v3;
        float v4 = (y3 - s4) * G; float y4 = v4 + s4; s4 = y4 + v4;
        fbLp += fbHpCoef * (y4 - fbLp);

        float filt = kTapC4 * y4 + kTapC3 * y3;

        // --- VCA + accent
        float gain = 1.f + 0.5f * accentAmt * (0.4f + 0.6f * accEnv);
        float volume = params[VOLUME_PARAM].getValue();
        outputs[OUT_OUTPUT].setVoltage(clamp(filt * kMakeup * vca * gain * volume * 5.f, -10.f, 10.f));

        // --- Sortie enveloppe (0..10 V, pics d'accent inclus)
        outputs[ENV_OUTPUT].setVoltage(10.f * clamp(env + 0.5f * accentAmt * accEnv, 0.f, 1.f));
    }
};

struct Acid303Widget : ModuleWidget {
    Acid303Widget(Acid303* module) {
        setModule(module);
        setPanel(createPanel(asset::plugin(pluginInstance, "res/Acid303.svg")));

        // Coordonnées en mm, identiques à celles du calque "components" du SVG
        // Sorties
        addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(11.99f, 21.1f)), module, Acid303::OUT_OUTPUT));
        addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(48.97f, 21.1f)), module, Acid303::ENV_OUTPUT));

        // Entrées note / gate
        addInput(createInputCentered<PJ301MPort>(mm2px(Vec(10.08f, 35.5f)), module, Acid303::VOCT_INPUT));
        addInput(createInputCentered<PJ301MPort>(mm2px(Vec(23.68f, 35.5f)), module, Acid303::GATE_INPUT));
        addInput(createInputCentered<PJ301MPort>(mm2px(Vec(37.28f, 35.5f)), module, Acid303::ACCENT_INPUT));
        addInput(createInputCentered<PJ301MPort>(mm2px(Vec(50.88f, 35.5f)), module, Acid303::SLIDE_INPUT));

        // Atténuateurs + entrées CV
        addParam(createParamCentered<Trimpot>(mm2px(Vec(10.08f, 50.0f)), module, Acid303::CUTOFF_CV_PARAM));
        addParam(createParamCentered<Trimpot>(mm2px(Vec(23.68f, 50.0f)), module, Acid303::RES_CV_PARAM));
        addParam(createParamCentered<Trimpot>(mm2px(Vec(37.28f, 50.0f)), module, Acid303::ENVMOD_CV_PARAM));
        addParam(createParamCentered<Trimpot>(mm2px(Vec(50.88f, 50.0f)), module, Acid303::SLIDETIME_CV_PARAM));
        addInput(createInputCentered<PJ301MPort>(mm2px(Vec(10.08f, 61.8f)), module, Acid303::CUTOFF_CV_INPUT));
        addInput(createInputCentered<PJ301MPort>(mm2px(Vec(23.68f, 61.8f)), module, Acid303::RES_CV_INPUT));
        addInput(createInputCentered<PJ301MPort>(mm2px(Vec(37.28f, 61.8f)), module, Acid303::ENVMOD_CV_INPUT));
        addInput(createInputCentered<PJ301MPort>(mm2px(Vec(50.88f, 61.8f)), module, Acid303::SLIDETIME_CV_INPUT));

        // Potentiomètres principaux
        addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(11.99f, 80.3f)), module, Acid303::TUNING_PARAM));
        addParam(createParamCentered<RoundLargeBlackKnob>(mm2px(Vec(30.48f, 80.3f)), module, Acid303::CUTOFF_PARAM));
        addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(48.97f, 80.3f)), module, Acid303::RESONANCE_PARAM));
        addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(11.99f, 97.3f)), module, Acid303::ENVMOD_PARAM));
        addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(30.48f, 97.3f)), module, Acid303::DECAY_PARAM));
        addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(48.97f, 97.3f)), module, Acid303::ACCENT_PARAM));
        addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(11.99f, 114.3f)), module, Acid303::SLIDETIME_PARAM));
        addParam(createParamCentered<CKSS>(mm2px(Vec(27.48f, 114.3f)), module, Acid303::WAVEFORM_PARAM));
        addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(48.97f, 114.3f)), module, Acid303::VOLUME_PARAM));
    }
};

Model* modelAcid303 = createModel<Acid303, Acid303Widget>("Acid303");
