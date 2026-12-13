// AULA Live - version 10 HP pour le jeu en direct (MetaModule en priorite).
// Meme moteur qu'AULA ; Color regroupe les reglages de couleur (voir dsp/LiveMap.hpp).
#include "plugin.hpp"
#include "AulaLayoutLive.hpp"
#include "dsp/AulaEngine.hpp"
#include "dsp/Aula_LiveMap.hpp"

#if defined(METAMODULE) || defined(AULA_METAMODULE)
static constexpr int kLiveDefaultQuality = aula::QUALITY_ECO;
#else
static constexpr int kLiveDefaultQuality = aula::QUALITY_STANDARD;
#endif

// Bouton normalise (0..1) affiche dans l'unite d'un parametre d'AULA.
struct LiveCurveQuantity : ParamQuantity {
	int spec = 0;
	float getDisplayValue() override {
		const aula::ParamSpec& s = aula::kParamSpecs[spec];
		return s.curve.map(getValue()) * s.displayMul;
	}
	void setDisplayValue(float d) override {
		const aula::ParamSpec& s = aula::kParamSpecs[spec];
		setValue(s.curve.unmap(d / s.displayMul));
	}
};

struct AulaLive : Module {
	enum ParamId { MODE_PARAM, MIX_PARAM, DECAY_PARAM, SIZE_PARAM, PREDELAY_PARAM, COLOR_PARAM, FREEZE_PARAM, PARAMS_LEN };
	enum InputId { IN_L_INPUT, IN_R_INPUT, DECAY_CV_INPUT, SIZE_CV_INPUT, MIX_CV_INPUT, COLOR_CV_INPUT, FREEZE_INPUT, CLEAR_INPUT, INPUTS_LEN };
	enum OutputId { OUT_L_OUTPUT, OUT_R_OUTPUT, OUTPUTS_LEN };
	enum LightId { MODE_LIGHT, FREEZE_LIGHT = MODE_LIGHT + aula::NUM_LIVE_MODES, CLEAR_LIGHT, LIGHTS_LEN };

	aula::Engine engine;
	aula::LiveFront front;
	float engineRate = 0.f;
	int counter = 0;

	// Options du menu (sauvegardees)
	int quality = kLiveDefaultQuality;
	bool freezeToggleMode = false;
	bool freezeToggled = false;
	bool inputPad = false;

	dsp::SchmittTrigger freezeTrig, clearTrig;
	dsp::PulseGenerator clearPulse;
	bool freezeGate = false;

	AulaLive() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
		configSwitch(MODE_PARAM, 0.f, aula::NUM_LIVE_MODES - 1, 0.f, "Mode", {"Room", "Hall", "Plate", "Ambient"});
		configCurve(MIX_PARAM, aula::P_MIX);
		configCurve(DECAY_PARAM, aula::P_DECAY);
		configCurve(SIZE_PARAM, aula::P_SIZE);
		configCurve(PREDELAY_PARAM, aula::P_PREDELAY);
		configParam(COLOR_PARAM, -1.f, 1.f, 0.f, "Color (warm / bright)", "%", 0.f, 100.f);
		configSwitch(FREEZE_PARAM, 0.f, 1.f, 0.f, "Freeze", {"Off", "On"});

		configInput(IN_L_INPUT, "Left");
		configInput(IN_R_INPUT, "Right (normalled to left)");
		configInput(DECAY_CV_INPUT, "Decay CV (+/-5 V = +/- half range)");
		configInput(SIZE_CV_INPUT, "Size CV (+/-5 V = +/- half range)");
		configInput(MIX_CV_INPUT, "Mix CV (+/-5 V = +/- half range)");
		configInput(COLOR_CV_INPUT, "Color CV (+/-5 V = +/- half range)");
		configInput(FREEZE_INPUT, "Freeze gate");
		configInput(CLEAR_INPUT, "Clear trigger");
		configOutput(OUT_L_OUTPUT, "Left");
		configOutput(OUT_R_OUTPUT, "Right");
		configBypass(IN_L_INPUT, OUT_L_OUTPUT);
		configBypass(IN_R_INPUT, OUT_R_OUTPUT);
	}

	void configCurve(int id, int spec) {
		const aula::ParamSpec& s = aula::kParamSpecs[spec];
		LiveCurveQuantity* q = configParam<LiveCurveQuantity>(id, 0.f, 1.f, s.curve.unmap(s.defaultPhys), s.name, s.unit);
		q->spec = spec;
	}

	void onReset(const ResetEvent& e) override {
		Module::onReset(e);
		quality = kLiveDefaultQuality;
		freezeToggleMode = false;
		freezeToggled = false;
		inputPad = false;
		engine.requestClear();
	}

	void onSampleRateChange(const SampleRateChangeEvent& e) override {
		readControls();
		engine.setControls(aula::liveToControls(front));
		engine.setSampleRate(e.sampleRate);
		engineRate = e.sampleRate;
	}

	// Bouton normalise + CV : +/-5 V deplacent de +/- une demi-course.
	float knobPlusCv(int param, int input) {
		float v = params[param].getValue();
		if (inputs[input].isConnected())
			v += inputs[input].getVoltage() * 0.1f;
		return clamp(v, 0.f, 1.f);
	}

	void readControls() {
		front.mode = clamp((int)std::round(params[MODE_PARAM].getValue()), 0, aula::NUM_LIVE_MODES - 1);
		front.mix = aula::kParamSpecs[aula::P_MIX].curve.map(knobPlusCv(MIX_PARAM, MIX_CV_INPUT));
		front.decay = aula::kParamSpecs[aula::P_DECAY].curve.map(knobPlusCv(DECAY_PARAM, DECAY_CV_INPUT));
		front.size = aula::kParamSpecs[aula::P_SIZE].curve.map(knobPlusCv(SIZE_PARAM, SIZE_CV_INPUT));
		front.predelayMs = aula::kParamSpecs[aula::P_PREDELAY].curve.map(params[PREDELAY_PARAM].getValue());
		float color = params[COLOR_PARAM].getValue();
		if (inputs[COLOR_CV_INPUT].isConnected())
			color += inputs[COLOR_CV_INPUT].getVoltage() * 0.2f; // demi-course de -1..1 = 1
		front.color = clamp(color, -1.f, 1.f);
		front.freeze = params[FREEZE_PARAM].getValue() > 0.5f || freezeGate;
		front.quality = clamp(quality, 0, aula::NUM_QUALITIES - 1);
	}

	void processTriggers() {
		bool edge = freezeTrig.process(inputs[FREEZE_INPUT].getVoltage(), 0.1f, 1.f);
		if (freezeToggleMode) {
			if (edge)
				freezeToggled = !freezeToggled;
			freezeGate = freezeToggled;
		}
		else {
			freezeGate = inputs[FREEZE_INPUT].isConnected() && freezeTrig.isHigh();
		}
		if (clearTrig.process(inputs[CLEAR_INPUT].getVoltage(), 0.1f, 1.f)) {
			engine.requestClear();
			clearPulse.trigger(0.1f);
		}
	}

	void updateLights(float dt) {
		int active = engine.activeMode();
		for (int i = 0; i < aula::NUM_LIVE_MODES; i++)
			lights[MODE_LIGHT + i].setBrightness(aula::kLiveToEngineMode[i] == active ? 1.f : 0.f);
		lights[FREEZE_LIGHT].setBrightness(front.freeze ? 1.f : 0.f);
		bool clr = clearPulse.process(dt) || engine.isClearing();
		lights[CLEAR_LIGHT].setBrightness(clr ? 1.f : 0.f);
	}

	void process(const ProcessArgs& args) override {
		if (args.sampleRate != engineRate) {
			readControls();
			engine.setControls(aula::liveToControls(front));
			engine.setSampleRate(args.sampleRate);
			engineRate = args.sampleRate;
		}
		if (counter == 0) {
			processTriggers();
			readControls();
			engine.setControls(aula::liveToControls(front));
			updateLights(aula::Engine::kBlock * args.sampleTime);
		}
		counter = (counter + 1) & (aula::Engine::kBlock - 1);

		float inL = inputs[IN_L_INPUT].getVoltage();
		float inR = inputs[IN_R_INPUT].isConnected() ? inputs[IN_R_INPUT].getVoltage() : inL;
		if (inputPad) {
			inL *= 0.5f;
			inR *= 0.5f;
		}
		float outL, outR;
		engine.process(inL, inR, outL, outR);
		outputs[OUT_L_OUTPUT].setVoltage(outL);
		outputs[OUT_R_OUTPUT].setVoltage(outR);
	}

	json_t* dataToJson() override {
		json_t* root = json_object();
		json_object_set_new(root, "quality", json_integer(quality));
		json_object_set_new(root, "freezeToggleMode", json_boolean(freezeToggleMode));
		json_object_set_new(root, "freezeToggled", json_boolean(freezeToggled));
		json_object_set_new(root, "inputPad", json_boolean(inputPad));
		return root;
	}

	void dataFromJson(json_t* root) override {
		json_t* j;
		if ((j = json_object_get(root, "quality")))
			quality = clamp((int)json_integer_value(j), 0, aula::NUM_QUALITIES - 1);
		if ((j = json_object_get(root, "freezeToggleMode")))
			freezeToggleMode = json_boolean_value(j);
		if ((j = json_object_get(root, "freezeToggled")))
			freezeToggled = json_boolean_value(j);
		if ((j = json_object_get(root, "inputPad")))
			inputPad = json_boolean_value(j);
	}
};

struct AulaLiveWidget : ModuleWidget {
	AulaLiveWidget(AulaLive* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/AulaLive.svg")));
		using namespace aula_live_panel;
		auto at = [](P p) { return mm2px(Vec(p.x, p.y)); };

		addParam(createParamCentered<RoundBlackSnapKnob>(at(MODE_KNOB), module, AulaLive::MODE_PARAM));
		for (int i = 0; i < aula::NUM_LIVE_MODES; i++) {
			addChild(createLightCentered<SmallLight<YellowLight>>(at(MODE_LED[i]), module, AulaLive::MODE_LIGHT + i));
		}
		addParam(createParamCentered<RoundLargeBlackKnob>(at(KNOB_MIX), module, AulaLive::MIX_PARAM));
		addParam(createParamCentered<RoundLargeBlackKnob>(at(KNOB_DECAY), module, AulaLive::DECAY_PARAM));
		addParam(createParamCentered<RoundLargeBlackKnob>(at(KNOB_SIZE), module, AulaLive::SIZE_PARAM));
		addParam(createParamCentered<RoundLargeBlackKnob>(at(KNOB_PREDELAY), module, AulaLive::PREDELAY_PARAM));
		addParam(createParamCentered<RoundBigBlackKnob>(at(COLOR_KNOB), module, AulaLive::COLOR_PARAM));
		addParam(createLightParamCentered<VCVLightLatch<MediumSimpleLight<YellowLight>>>(
		    at(FREEZE_BTN), module, AulaLive::FREEZE_PARAM, AulaLive::FREEZE_LIGHT));

		addInput(createInputCentered<PJ301MPort>(at(CV_DECAY), module, AulaLive::DECAY_CV_INPUT));
		addInput(createInputCentered<PJ301MPort>(at(CV_SIZE), module, AulaLive::SIZE_CV_INPUT));
		addInput(createInputCentered<PJ301MPort>(at(CV_MIX), module, AulaLive::MIX_CV_INPUT));
		addInput(createInputCentered<PJ301MPort>(at(CV_COLOR), module, AulaLive::COLOR_CV_INPUT));
		addInput(createInputCentered<PJ301MPort>(at(FREEZE_GATE), module, AulaLive::FREEZE_INPUT));
		addInput(createInputCentered<PJ301MPort>(at(CLEAR_TRIG), module, AulaLive::CLEAR_INPUT));
		addChild(createLightCentered<SmallLight<WhiteLight>>(at(CLEAR_LED), module, AulaLive::CLEAR_LIGHT));
		addInput(createInputCentered<PJ301MPort>(at(IO_IN_L), module, AulaLive::IN_L_INPUT));
		addInput(createInputCentered<PJ301MPort>(at(IO_IN_R), module, AulaLive::IN_R_INPUT));
		addOutput(createOutputCentered<PJ301MPort>(at(IO_OUT_L), module, AulaLive::OUT_L_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(at(IO_OUT_R), module, AulaLive::OUT_R_OUTPUT));
	}

	void appendContextMenu(Menu* menu) override {
		AulaLive* module = getModule<AulaLive>();
		if (!module)
			return;
		menu->addChild(new MenuSeparator);
		menu->addChild(createIndexPtrSubmenuItem("Quality", {"Eco (MetaModule)", "Standard", "High"}, &module->quality));
		menu->addChild(createBoolPtrMenuItem("Freeze input toggles", "", &module->freezeToggleMode));
		menu->addChild(createBoolPtrMenuItem("Input pad -6 dB", "", &module->inputPad));
	}
};

Model* modelAulaLive = createModel<AulaLive, AulaLiveWidget>("AulaLive");
