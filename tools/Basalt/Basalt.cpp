#include "plugin.hpp"
#include "BasaltVoice.hpp"

using namespace BasaltDSP;

struct Basalt : Module {
	enum ParamId {
		FREQ_PARAM, SPREAD_PARAM, TONE_PARAM, SHAPE_PARAM,
		PUNCH_PARAM, DECAY_PARAM, FOLD_PARAM,
		RANGE_PARAM, TRIG_PARAM, MODE_PARAM,
		PARAMS_LEN
	};
	enum InputId {
		PITCH_INPUT, SPREAD_INPUT, TONE_INPUT, SHAPE_INPUT,
		PUNCH_INPUT, DECAY_INPUT, FOLD_INPUT, TRIG_INPUT,
		INPUTS_LEN
	};
	enum OutputId { OUT_OUTPUT, OUTPUTS_LEN };
	enum LightId { LIGHTS_LEN };

	static constexpr int CONTROL_DIV = 32;   // ~1.5 kHz a 48 kHz

	Voice voice;
	Control ctl;
	dsp::SchmittTrigger trigIn, trigBtn;
	int controlCounter = 0;
	bool firstUpdate = true;

	Basalt() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
		initLUT();

		// 20 Hz .. 1 kHz, courbe exponentielle (affichage : 20 * 50^x)
		configParam(FREQ_PARAM, 0.f, 1.f, 0.4f, "Frequency", " Hz", 50.f, 20.f);
		configParam(SPREAD_PARAM, 0.f, 1.f, 0.5f, "Spread", "%", 0.f, 100.f);
		configParam(TONE_PARAM, 0.f, 1.f, 0.4f, "Tone", "%", 0.f, 100.f);
		configParam(SHAPE_PARAM, 0.f, 1.f, 0.f, "Shape", "%", 0.f, 100.f);
		configParam(PUNCH_PARAM, 0.f, 1.f, 0.5f, "Punch", "%", 0.f, 100.f);
		// 10 ms .. 3 s (affichage : 0.01 * 300^x)
		configParam(DECAY_PARAM, 0.f, 1.f, 0.4f, "Decay", " s", 300.f, 0.01f);
		configParam(FOLD_PARAM, 0.f, 1.f, 0.f, "Fold", "%", 0.f, 100.f);

		configSwitch(RANGE_PARAM, 0.f, 2.f, 1.f, "Range", {"Low (-1 oct)", "Mid", "High (+2 oct)"});
		configSwitch(MODE_PARAM, 0.f, 2.f, 0.f, "Mode", {"Add", "FM", "Metal"});
		configButton(TRIG_PARAM, "Trigger");

		configInput(PITCH_INPUT, "Pitch (1V/oct)");
		configInput(SPREAD_INPUT, "Spread CV");
		configInput(TONE_INPUT, "Tone CV");
		configInput(SHAPE_INPUT, "Shape CV");
		configInput(PUNCH_INPUT, "Punch CV");
		configInput(DECAY_INPUT, "Decay CV");
		configInput(FOLD_INPUT, "Fold CV");
		configInput(TRIG_INPUT, "Trigger");
		configOutput(OUT_OUTPUT, "Audio");
	}

	void onSampleRateChange(const SampleRateChangeEvent& e) override {
		controlCounter = 0;
		firstUpdate = true;
	}

	void onReset() override {
		voice = Voice();
		controlCounter = 0;
		firstUpdate = true;
	}

	// knob + CV (+-5 V = +-50 %), borne a [0,1]
	float mod(int param, int input) {
		return clamp(params[param].getValue() + inputs[input].getVoltage() * 0.1f, 0.f, 1.f);
	}

	void updateControl(float sr) {
		static const float RANGE_OCT[3] = {-1.f, 0.f, 2.f};
		Settings s;
		int range = clamp((int) params[RANGE_PARAM].getValue(), 0, 2);
		float v = params[FREQ_PARAM].getValue() * 5.643856f      // log2(50)
		        + inputs[PITCH_INPUT].getVoltage() + RANGE_OCT[range];
		s.freqHz = clamp(20.f * std::exp2(v), 1.f, 12000.f);
		s.spread = mod(SPREAD_PARAM, SPREAD_INPUT);
		s.tone   = mod(TONE_PARAM, TONE_INPUT);
		s.shape  = mod(SHAPE_PARAM, SHAPE_INPUT);
		s.punch  = mod(PUNCH_PARAM, PUNCH_INPUT);
		s.decay  = mod(DECAY_PARAM, DECAY_INPUT);
		s.fold   = mod(FOLD_PARAM, FOLD_INPUT);
		s.mode   = clamp((int) params[MODE_PARAM].getValue(), 0, 2);

		makeControl(s, sr, ctl);
		// snap si voix inactive : pas de rampe depuis d'anciennes valeurs
		voice.setControl(ctl, CONTROL_DIV, firstUpdate || voice.idle());
		firstUpdate = false;
	}

	void process(const ProcessArgs& args) override {
		if (controlCounter <= 0) {
			updateControl(args.sampleRate);
			controlCounter = CONTROL_DIV;
		}
		controlCounter--;

		// Triggers : a chaque echantillon (pas de jitter)
		bool t = trigIn.process(inputs[TRIG_INPUT].getVoltage(), 0.1f, 1.5f);
		t |= trigBtn.process(params[TRIG_PARAM].getValue(), 0.1f, 1.f);
		if (t) voice.trigger();

		outputs[OUT_OUTPUT].setVoltage(5.f * voice.process(args.sampleTime));
	}
};

struct BasaltWidget : ModuleWidget {
	BasaltWidget(Basalt* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/Basalt.svg")));

		// Panel 10 HP = 50.8 x 128.5 mm. Coordonnees en mm (voir Basalt.svg).
		const float C1 = 10.f, C2 = 25.4f, C3 = 40.8f;   // 3 colonnes
		const float L = 13.5f, R = 37.3f;                 // grille 2x2

		addParam(createParamCentered<RoundBigBlackKnob>(mm2px(Vec(L, 20.f)), module, Basalt::FREQ_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(R, 20.f)), module, Basalt::SPREAD_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(L, 37.5f)), module, Basalt::TONE_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(R, 37.5f)), module, Basalt::SHAPE_PARAM));

		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(C1, 55.f)), module, Basalt::PUNCH_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(C2, 55.f)), module, Basalt::DECAY_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(C3, 55.f)), module, Basalt::FOLD_PARAM));

		addParam(createParamCentered<CKSSThree>(mm2px(Vec(C1, 72.f)), module, Basalt::RANGE_PARAM));
		addParam(createParamCentered<VCVButton>(mm2px(Vec(C2, 72.f)), module, Basalt::TRIG_PARAM));
		addParam(createParamCentered<CKSSThree>(mm2px(Vec(C3, 72.f)), module, Basalt::MODE_PARAM));

		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(C1, 95.f)), module, Basalt::PITCH_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(C2, 95.f)), module, Basalt::SPREAD_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(C3, 95.f)), module, Basalt::TONE_INPUT));

		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(C1, 106.5f)), module, Basalt::SHAPE_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(C2, 106.5f)), module, Basalt::PUNCH_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(C3, 106.5f)), module, Basalt::DECAY_INPUT));

		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(C1, 118.f)), module, Basalt::TRIG_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(C2, 118.f)), module, Basalt::FOLD_INPUT));
		addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(C3, 118.f)), module, Basalt::OUT_OUTPUT));
	}
};

Model* modelBasalt = createModel<Basalt, BasaltWidget>("Basalt");
