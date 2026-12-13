#include "plugin.hpp"
#include "KickDsp.hpp"

struct Kick4 : Module {
	enum ParamId {
		MODEL_PARAM,
		PITCH_PARAM,
		LENGTH_PARAM,
		SUSTAIN_PARAM,
		ATTACK_PARAM,
		TONE_PARAM,
		DRIVE_PARAM,
		LEVEL_PARAM,
		PITCH_ATT_PARAM,
		LENGTH_ATT_PARAM,
		TONE_ATT_PARAM,
		DRIVE_ATT_PARAM,
		PARAMS_LEN
	};
	enum InputId {
		TRIG_INPUT,
		VOCT_INPUT,
		ACCENT_INPUT,
		CV_PITCH_INPUT,
		CV_LENGTH_INPUT,
		CV_TONE_INPUT,
		CV_DRIVE_INPUT,
		INPUTS_LEN
	};
	enum OutputId {
		OUT_L_OUTPUT,
		OUT_R_OUTPUT,
		OUTPUTS_LEN
	};
	enum LightId {
		TRIG_LIGHT,
		MODEL_LIGHT, // 4 voyants consécutifs
		LIGHTS_LEN = MODEL_LIGHT + 4
	};

	static const int CTRL_DIV = 8; // mise à jour des paramètres tous les 8 échantillons

	kick::KickProcessor processor;
	dsp::SchmittTrigger trigSchmitt;
	float sr = 0.f;
	int ctrlCount = 0;
	float trigLight = 0.f;

	Kick4() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);

		configSwitch(MODEL_PARAM, 0.f, 3.f, 0.f, "Model",
			{"FM 2-op", "Wavetable", "808 resonator", "Hybrid body + transient"});
		// Affichage exponentiel : valeur = multiplier * base^x
		configParam(PITCH_PARAM, 0.f, 1.f, 0.398f, "Pitch", " Hz", 10.f, 20.f);   // 20..200 Hz
		configParam(LENGTH_PARAM, 0.f, 1.f, 0.542f, "Length", " ms", 50.f, 30.f); // 30 ms..1.5 s
		configParam(SUSTAIN_PARAM, 0.f, 1.f, 0.4f, "Sustain", "%", 0.f, 100.f);
		configParam(ATTACK_PARAM, 0.f, 1.f, 0.5f, "Attack", "%", 0.f, 100.f);
		configParam(TONE_PARAM, 0.f, 1.f, 0.5f, "Tone", "%", 0.f, 100.f);
		configParam(DRIVE_PARAM, 0.f, 1.f, 0.f, "Drive", "%", 0.f, 100.f);
		configParam(LEVEL_PARAM, 0.f, 1.f, 0.8f, "Level", "%", 0.f, 100.f);

		configParam(PITCH_ATT_PARAM, -1.f, 1.f, 0.f, "Pitch CV amount", "%", 0.f, 100.f);
		configParam(LENGTH_ATT_PARAM, -1.f, 1.f, 0.f, "Length CV amount", "%", 0.f, 100.f);
		configParam(TONE_ATT_PARAM, -1.f, 1.f, 0.f, "Tone CV amount", "%", 0.f, 100.f);
		configParam(DRIVE_ATT_PARAM, -1.f, 1.f, 0.f, "Drive CV amount", "%", 0.f, 100.f);

		configInput(TRIG_INPUT, "Trigger");
		configInput(VOCT_INPUT, "V/Oct");
		configInput(ACCENT_INPUT, "Accent (0-10 V)");
		configInput(CV_PITCH_INPUT, "Pitch CV");
		configInput(CV_LENGTH_INPUT, "Length CV");
		configInput(CV_TONE_INPUT, "Tone CV");
		configInput(CV_DRIVE_INPUT, "Drive CV");

		configOutput(OUT_L_OUTPUT, "Left");
		configOutput(OUT_R_OUTPUT, "Right");
	}

	// Knob (0..1) + CV atténué (±5 V à fond = ±0.5), borné à 0..1
	float modulated(int paramId, int attId, int cvId) {
		float x = params[paramId].getValue();
		if (inputs[cvId].isConnected())
			x += params[attId].getValue() * inputs[cvId].getVoltage() * 0.1f;
		return math::clamp(x, 0.f, 1.f);
	}

	void refresh() {
		kick::KickParams p;

		float pitchN = modulated(PITCH_PARAM, PITCH_ATT_PARAM, CV_PITCH_INPUT);
		float f = 20.f * std::pow(10.f, pitchN) * std::exp2(inputs[VOCT_INPUT].getVoltage());
		p.freq = math::clamp(f, 8.f, 2000.f);

		float lenN = modulated(LENGTH_PARAM, LENGTH_ATT_PARAM, CV_LENGTH_INPUT);
		p.length = 0.03f * std::pow(50.f, lenN);

		p.tone = modulated(TONE_PARAM, TONE_ATT_PARAM, CV_TONE_INPUT);
		p.sustain = params[SUSTAIN_PARAM].getValue();
		p.attack = params[ATTACK_PARAM].getValue();

		if (inputs[ACCENT_INPUT].isConnected()) {
			p.vel = math::clamp(inputs[ACCENT_INPUT].getVoltage() * 0.1f, 0.f, 1.f);
			p.ampScale = 0.6f + 0.6f * p.vel;
		}
		else {
			p.vel = 0.667f;
			p.ampScale = 1.f;
		}

		p.model = (int) (params[MODEL_PARAM].getValue() + 0.5f);
		float drive = modulated(DRIVE_PARAM, DRIVE_ATT_PARAM, CV_DRIVE_INPUT);

		processor.setParams(p, drive, params[LEVEL_PARAM].getValue());

		for (int i = 0; i < 4; i++)
			lights[MODEL_LIGHT + i].setBrightness(i == p.model ? 1.f : 0.f);
	}

	void process(const ProcessArgs& args) override {
		if (args.sampleRate != sr) {
			sr = args.sampleRate;
			processor.setSampleRate(sr);
			refresh();
		}

		bool trig = trigSchmitt.process(inputs[TRIG_INPUT].getVoltage(), 0.1f, 2.f);
		if (trig) {
			refresh();
			processor.trigger();
			trigLight = 1.f;
			ctrlCount = 0;
		}
		else if (++ctrlCount >= CTRL_DIV) {
			ctrlCount = 0;
			refresh();
		}

		float l, r;
		processor.process(l, r);
		outputs[OUT_L_OUTPUT].setVoltage(5.f * l);
		outputs[OUT_R_OUTPUT].setVoltage(5.f * r);

		trigLight = std::max(0.f, trigLight - args.sampleTime * 15.f);
		lights[TRIG_LIGHT].setBrightness(trigLight);
	}
};

struct Kick4Widget : ModuleWidget {
	Kick4Widget(Kick4* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/Kick4.svg")));

		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

		// Positions (mm) — identiques à POS dans tools/gen_panel.py
		for (int i = 0; i < 4; i++)
			addChild(createLightCentered<SmallLight<GreenLight>>(mm2px(Vec(15.f + 10.f * i, 12.8f)), module, Kick4::MODEL_LIGHT + i));

		addParam(createParamCentered<RoundBlackSnapKnob>(mm2px(Vec(11.f, 25.f)), module, Kick4::MODEL_PARAM));
		addParam(createParamCentered<RoundLargeBlackKnob>(mm2px(Vec(30.5f, 25.f)), module, Kick4::PITCH_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(51.f, 25.f)), module, Kick4::LENGTH_PARAM));

		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(11.f, 47.f)), module, Kick4::SUSTAIN_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(30.5f, 47.f)), module, Kick4::ATTACK_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(51.f, 47.f)), module, Kick4::TONE_PARAM));

		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(11.f, 69.f)), module, Kick4::DRIVE_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(30.5f, 69.f)), module, Kick4::LEVEL_PARAM));
		addChild(createLightCentered<MediumLight<RedLight>>(mm2px(Vec(51.f, 69.f)), module, Kick4::TRIG_LIGHT));

		addParam(createParamCentered<Trimpot>(mm2px(Vec(9.f, 85.f)), module, Kick4::PITCH_ATT_PARAM));
		addParam(createParamCentered<Trimpot>(mm2px(Vec(23.f, 85.f)), module, Kick4::LENGTH_ATT_PARAM));
		addParam(createParamCentered<Trimpot>(mm2px(Vec(38.f, 85.f)), module, Kick4::TONE_ATT_PARAM));
		addParam(createParamCentered<Trimpot>(mm2px(Vec(52.f, 85.f)), module, Kick4::DRIVE_ATT_PARAM));

		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(9.f, 96.f)), module, Kick4::CV_PITCH_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(23.f, 96.f)), module, Kick4::CV_LENGTH_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(38.f, 96.f)), module, Kick4::CV_TONE_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(52.f, 96.f)), module, Kick4::CV_DRIVE_INPUT));

		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(6.5f, 115.f)), module, Kick4::TRIG_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(16.5f, 115.f)), module, Kick4::VOCT_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(28.5f, 115.f)), module, Kick4::ACCENT_INPUT));
		addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(41.5f, 115.f)), module, Kick4::OUT_L_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(53.f, 115.f)), module, Kick4::OUT_R_OUTPUT));
	}
};

Model* modelKick4 = createModel<Kick4, Kick4Widget>("Kick4");
