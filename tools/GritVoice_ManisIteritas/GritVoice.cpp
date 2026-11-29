#include "plugin.hpp"
#include "dsp/GritDSP.hpp"

using namespace grit;

struct GritVoice : Module {
	enum ParamId {
		PITCH_PARAM, MODE_PARAM, FOLD_PARAM, DEPTH_PARAM, DECAY_PARAM, LPF_PARAM, BASH_PARAM,
		PARAMS_LEN
	};
	enum InputId {
		VOCT_INPUT, TRIG_INPUT, FOLD_INPUT, DEPTH_INPUT, DECAY_INPUT, LPF_INPUT,
		INPUTS_LEN
	};
	enum OutputId {
		AUDIO_OUTPUT, ENV_OUTPUT,
		OUTPUTS_LEN
	};

	// --- ratios / amplitudes constants
	static constexpr float PM_RATIO[NUM_PARTIALS] = {3.f, 2.f, 1.f, 2.7639f, 1.41421f, 1.f};

	dsp::SchmittTrigger trig;
	Env env;
	Osc6 osc;
	SVF svf;
	Rng rng;

	float sampleRate = 48000.f;
	float invSr = 1.f / 48000.f;

	// pitch envelope (mode Liquid)
	float pEnv = 0.f;
	float pEnvCoef = 0.99f;
	float lastDecay = -1.f;

	// control-rate cache
	int ctrlCount = 0;
	int mode = 0;
	float foldGain = 1.f;
	float comp = 1.f;
	float pmIndex = 0.f;

	// depth (random detune)
	float detune[NUM_PARTIALS] = {};
	float detuneTarget[NUM_PARTIALS] = {};
	int detuneCount = 0;

	// amplitude tables (precomputed in constructor)
	float ampSkin[NUM_PARTIALS];
	float ampLiquid[NUM_PARTIALS];

	GritVoice() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, 0);
		configParam(PITCH_PARAM, -2.f, 2.f, 0.f, "Pitch", " oct");
		configSwitch(MODE_PARAM, 0.f, 2.f, 0.f, "Mode", {"Skin", "Liquid", "Metal"});
		configParam(FOLD_PARAM, 0.f, 1.f, 0.2f, "Fold", "%", 0.f, 100.f);
		configParam(DEPTH_PARAM, 0.f, 1.f, 0.f, "Depth", "%", 0.f, 100.f);
		configParam(DECAY_PARAM, 0.f, 1.f, 0.3f, "Decay (max = drone)", "%", 0.f, 100.f);
		configParam(LPF_PARAM, 0.f, 1.f, 0.8f, "Low-pass", "%", 0.f, 100.f);
		configParam(BASH_PARAM, -1.f, 1.f, 0.f, "Bash (env amount)", "%", 0.f, 100.f);

		configInput(VOCT_INPUT, "V/Oct");
		configInput(TRIG_INPUT, "Trigger");
		configInput(FOLD_INPUT, "Fold CV");
		configInput(DEPTH_INPUT, "Depth CV");
		configInput(DECAY_INPUT, "Decay CV");
		configInput(LPF_INPUT, "Low-pass CV");
		configOutput(AUDIO_OUTPUT, "Audio");
		configOutput(ENV_OUTPUT, "Envelope");

		float sumS = 0.f, sumL = 0.f;
		for (int k = 0; k < NUM_PARTIALS; k++) {
			ampSkin[k] = 1.f / (float)(k + 1);
			ampLiquid[k] = 1.f / std::sqrt((float)(k + 1));   // plus brillant
			sumS += ampSkin[k];
			sumL += ampLiquid[k];
		}
		for (int k = 0; k < NUM_PARTIALS; k++) {
			ampSkin[k] /= sumS;
			ampLiquid[k] /= sumL;
		}
		setSampleRate(48000.f);
	}

	void setSampleRate(float sr) {
		sampleRate = sr;
		invSr = 1.f / sr;
		env.atk = 1.f - std::exp(-invSr / 0.0005f);   // attaque ~0.5 ms
		lastDecay = -1.f;
	}

	void onSampleRateChange(const SampleRateChangeEvent& e) override {
		setSampleRate(e.sampleRate);
	}

	void onReset() override {
		env = Env();
		osc = Osc6();
		svf = SVF();
		pEnv = 0.f;
		lastDecay = -1.f;
		setSampleRate(sampleRate);
	}

	static inline float clamp01(float x) {
		return x < 0.f ? 0.f : (x > 1.f ? 1.f : x);
	}

	// Appele tous les CTRL_RATE echantillons
	void updateControl() {
		const float e = env.v;
		const float bash = params[BASH_PARAM].getValue();
		const float mod = bash * e;   // bipolaire

		const float foldAmt  = clamp01(params[FOLD_PARAM].getValue()  + 0.1f * inputs[FOLD_INPUT].getVoltage()  + mod);
		const float depthAmt = clamp01(params[DEPTH_PARAM].getValue() + 0.1f * inputs[DEPTH_INPUT].getVoltage() + mod);
		const float lpfAmt   = clamp01(params[LPF_PARAM].getValue()   + 0.1f * inputs[LPF_INPUT].getVoltage()   + mod);
		const float decayAmt = clamp01(params[DECAY_PARAM].getValue() + 0.1f * inputs[DECAY_INPUT].getVoltage());

		mode = (int)(params[MODE_PARAM].getValue() + 0.5f);

		// --- decay (recalcule seulement s'il change)
		if (std::fabs(decayAmt - lastDecay) > 1e-4f) {
			lastDecay = decayAmt;
			const float t = 0.004f * std::exp2(9.f * decayAmt);       // 4 ms .. ~2 s
			env.dec = std::exp(-invSr / t);
			pEnvCoef = std::exp(-invSr / (0.01f + 0.1f * t));
			env.drone = decayAmt >= 0.97f;
		}

		// --- pitch
		const float pitchBase = params[PITCH_PARAM].getValue() + inputs[VOCT_INPUT].getVoltage();
		const float f0 = 261.6256f * std::exp2(pitchBase);
		const float pitchEnvOct = (mode == 1) ? 3.f * pEnv : 0.f;
		float inc0 = f0 * invSr * (pitchEnvOct > 0.f ? std::exp2(pitchEnvOct) : 1.f);
		if (inc0 > MAX_INC) inc0 = MAX_INC;
		if (inc0 < 1e-5f) inc0 = 1e-5f;

		// --- depth : desaccord pseudo-aleatoire lent par partiel
		if (--detuneCount <= 0) {
			detuneCount = 128;   // ~43 ms a 48k / CTRL_RATE 16
			for (int k = 0; k < NUM_PARTIALS; k++) detuneTarget[k] = rng.bipolar();
		}
		const float dAmt = 0.03f * depthAmt;
		for (int k = 0; k < NUM_PARTIALS; k++) {
			detune[k] += (detuneTarget[k] - detune[k]) * 0.01f;
		}

		if (mode < 2) {
			const float* a = (mode == 0) ? ampSkin : ampLiquid;
			for (int k = 0; k < NUM_PARTIALS; k++) {
				float inc = inc0 * (float)(k + 1) * (1.f + dAmt * detune[k]);
				osc.amp[k] = (inc < MAX_INC) ? a[k] : 0.f;   // coupe les partiels > Nyquist
				osc.inc[k] = (inc < MAX_INC) ? inc : MAX_INC;
			}
			pmIndex = 0.f;
		}
		else {
			for (int k = 0; k < NUM_PARTIALS; k++) {
				float inc = inc0 * PM_RATIO[k] * (1.f + dAmt * detune[k]);
				osc.inc[k] = (inc < MAX_INC) ? inc : MAX_INC;
			}
			pmIndex = 0.05f + 0.6f * foldAmt;   // en tours
		}

		// --- wavefolder
		const float foldMax = (mode == 2) ? 3.f : 7.f;
		foldGain = 1.f + foldMax * foldAmt * foldAmt;
		comp = 1.f / (1.f + 0.03f * (foldGain - 1.f));

		// --- LPF suiveur de pitch : fc = f0 * 2^(7.5*lpf - 1.5)
		float fc = f0 * std::exp2(7.5f * lpfAmt - 1.5f);
		const float fcMax = 0.45f * sampleRate < 18000.f ? 0.45f * sampleRate : 18000.f;
		if (fc > fcMax) fc = fcMax;
		if (fc < 20.f) fc = 20.f;
		svf.set(std::tan(3.14159265f * fc * invSr), 1.2f);
	}

	void process(const ProcessArgs& args) override {
		if (args.sampleRate != sampleRate)
			setSampleRate(args.sampleRate);

		if (trig.process(inputs[TRIG_INPUT].getVoltage(), 0.1f, 2.f)) {
			env.trigger();
			pEnv = 1.f;
		}

		if (ctrlCount == 0) {
			updateControl();
			ctrlCount = CTRL_RATE;
		}
		ctrlCount--;

		// --- audio
		float x = (mode < 2) ? osc.processAdd() : osc.processPM(pmIndex);
		x = fold(x * foldGain) * comp;
		x = svf.lp(x);

		const float e = env.process();
		pEnv *= pEnvCoef;
		if (pEnv < 1e-5f) pEnv = 0.f;

		outputs[AUDIO_OUTPUT].setVoltage(5.f * x * e);
		outputs[ENV_OUTPUT].setVoltage(10.f * e);
	}
};

constexpr float GritVoice::PM_RATIO[NUM_PARTIALS];

struct GritVoiceWidget : ModuleWidget {
	GritVoiceWidget(GritVoice* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/GritVoice.svg")));

		// Coordonnees en mm (panneau 12HP = 60.96 x 128.5)
		const float c1 = 11.f, c2 = 30.48f, c3 = 49.96f;

		addParam(createParamCentered<CKSSThree>(mm2px(Vec(10.f, 22.f)), module, GritVoice::MODE_PARAM));
		addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(38.f, 22.f)), module, GritVoice::ENV_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(51.f, 22.f)), module, GritVoice::AUDIO_OUTPUT));

		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(c1, 46.f)), module, GritVoice::PITCH_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(c2, 46.f)), module, GritVoice::FOLD_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(c3, 46.f)), module, GritVoice::DEPTH_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(c1, 72.f)), module, GritVoice::DECAY_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(c2, 72.f)), module, GritVoice::LPF_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(c3, 72.f)), module, GritVoice::BASH_PARAM));

		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(c1, 98.f)), module, GritVoice::VOCT_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(c2, 98.f)), module, GritVoice::TRIG_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(c3, 98.f)), module, GritVoice::FOLD_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(c1, 115.f)), module, GritVoice::DEPTH_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(c2, 115.f)), module, GritVoice::DECAY_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(c3, 115.f)), module, GritVoice::LPF_INPUT));
	}
};

Model* modelGritVoice = createModel<GritVoice, GritVoiceWidget>("GritVoice");
