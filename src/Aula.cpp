// AULA - module VCV Rack (et MetaModule via l'adaptateur Rack du SDK 4ms).
// Le DSP est dans src/dsp/ et ne depend pas de Rack.
#include "plugin.hpp"
#include "AulaLayout.hpp"
#include "dsp/AulaEngine.hpp"
#include "dsp/Aula_ParamMap.hpp"

#if defined(METAMODULE) || defined(AULA_METAMODULE)
static constexpr int kDefaultQuality = aula::QUALITY_ECO;
#else
static constexpr int kDefaultQuality = aula::QUALITY_STANDARD;
#endif

static const int kModRateSyncBeats[4] = {1, 2, 4, 8};

// Affiche la valeur d'un bouton normalise (0..1) dans son unite physique.
struct CurveQuantity : ParamQuantity {
	int spec = 0;
	float getDisplayValue() override {
		const aula::ParamSpec& s = aula::kParamSpecs[spec];
		return s.curve.map(getValue()) * s.displayMul;
	}
	void setDisplayValue(float d) override {
		const aula::ParamSpec& s = aula::kParamSpecs[spec];
		setValue(s.curve.unmap(d / s.displayMul));
	}
	std::string getDisplayValueString() override;
	std::string getUnit() override;
};

struct Aula : Module {
	enum ParamId {
		CONT_PARAM,
		MODE_PARAM = CONT_PARAM + aula::NUM_CONTINUOUS,
		FREEZE_PARAM,
		CLEAR_PARAM,
		ATTEN_PARAM,
		PARAMS_LEN = ATTEN_PARAM + aula::NUM_CONTINUOUS
	};
	enum InputId {
		CV_INPUT,
		IN_L_INPUT = CV_INPUT + aula::NUM_CONTINUOUS,
		IN_R_INPUT,
		MODE_CV_INPUT,
		FREEZE_INPUT,
		CLEAR_INPUT,
		CLOCK_INPUT,
		INPUTS_LEN
	};
	enum OutputId { OUT_L_OUTPUT, OUT_R_OUTPUT, OUTPUTS_LEN };
	enum LightId {
		MODE_LIGHT,
		FREEZE_LIGHT = MODE_LIGHT + aula::NUM_MODES,
		CLEAR_LIGHT,
		CLOCK_LIGHT,
		LIGHTS_LEN
	};

	aula::Engine engine;
	aula::Controls ctl;
	float engineRate = 0.f;
	int counter = 0;

	// Options du menu (sauvegardees dans le patch)
	int quality = kDefaultQuality;
	bool freezeToggleMode = false;
	bool freezeToggled = false;
	int modRateSync = 0; // 0 = libre, sinon index+1 dans kModRateSyncBeats
	bool inputPad = false;

	// Controles logiques
	dsp::SchmittTrigger clockTrig, freezeTrig, clearTrig;
	dsp::BooleanTrigger clearButtonTrig;
	dsp::PulseGenerator clockPulse, clearPulse;
	bool freezeGate = false;

	// Horloge
	uint32_t samplesSinceClock = 0;
	float periods[3] = {};
	int periodCount = 0, periodIdx = 0;
	float clockPeriod = 0.5f; // s
	bool clockActive = false;

	Aula() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
		for (int i = 0; i < aula::NUM_CONTINUOUS; i++) {
			const aula::ParamSpec& s = aula::kParamSpecs[i];
			CurveQuantity* q = configParam<CurveQuantity>(CONT_PARAM + i, 0.f, 1.f, s.curve.unmap(s.defaultPhys), s.name, s.unit);
			q->spec = i;
			configParam(ATTEN_PARAM + i, -1.f, 1.f, 0.f, std::string(s.name) + " CV amount", "%", 0.f, 100.f);
			configInput(CV_INPUT + i, std::string(s.name) + " CV");
		}
		configSwitch(MODE_PARAM, 0.f, aula::NUM_MODES - 1, 0.f, "Mode",
		             {"Room", "Chamber", "Hall", "Plate Bright", "Plate Dark", "Ambient"});
		configSwitch(FREEZE_PARAM, 0.f, 1.f, 0.f, "Freeze", {"Off", "On"});
		configButton(CLEAR_PARAM, "Clear");

		configInput(IN_L_INPUT, "Left");
		configInput(IN_R_INPUT, "Right (normalled to left)");
		configInput(MODE_CV_INPUT, "Mode CV (0-10 V, 6 steps)");
		configInput(FREEZE_INPUT, "Freeze gate");
		configInput(CLEAR_INPUT, "Clear trigger");
		configInput(CLOCK_INPUT, "Clock");
		configOutput(OUT_L_OUTPUT, "Left");
		configOutput(OUT_R_OUTPUT, "Right");
		configBypass(IN_L_INPUT, OUT_L_OUTPUT);
		configBypass(IN_R_INPUT, OUT_R_OUTPUT);
	}

	void onReset(const ResetEvent& e) override {
		Module::onReset(e);
		quality = kDefaultQuality;
		freezeToggleMode = false;
		freezeToggled = false;
		modRateSync = 0;
		inputPad = false;
		engine.requestClear();
	}

	void onSampleRateChange(const SampleRateChangeEvent& e) override {
		readControls();
		engine.setControls(ctl);
		engine.setSampleRate(e.sampleRate); // alloue les buffers (hors thread audio)
		engineRate = e.sampleRate;
	}

	// Lit les boutons et les CV, remplit ctl (appele tous les 16 echantillons).
	void readControls() {
		float norm[aula::NUM_CONTINUOUS];
		float phys[aula::NUM_CONTINUOUS];
		for (int i = 0; i < aula::NUM_CONTINUOUS; i++) {
			float v = params[CONT_PARAM + i].getValue();
			if (inputs[CV_INPUT + i].isConnected())
				v += inputs[CV_INPUT + i].getVoltage() * 0.2f * params[ATTEN_PARAM + i].getValue();
			v = clamp(v, 0.f, 1.f);
			norm[i] = v;
			phys[i] = aula::kParamSpecs[i].curve.map(v);
		}
		ctl.mix = phys[aula::P_MIX];
		ctl.decay = phys[aula::P_DECAY];
		ctl.size = phys[aula::P_SIZE];
		ctl.earlySize = phys[aula::P_EARLY_SIZE];
		ctl.earlyLate = phys[aula::P_EARLY_LATE];
		ctl.diffusion = phys[aula::P_DIFFUSION];
		ctl.modDepth = phys[aula::P_MOD_DEPTH];
		ctl.width = phys[aula::P_WIDTH];
		ctl.lowCut = phys[aula::P_LOW_CUT];
		ctl.highCut = phys[aula::P_HIGH_CUT];
		ctl.bassMult = phys[aula::P_BASS_MULT];
		ctl.highDamp = phys[aula::P_HIGH_DAMP];
		ctl.crossover = phys[aula::P_CROSSOVER];

		if (clockActive) {
			int d = aula::divisionIndex(norm[aula::P_PREDELAY]);
			ctl.predelayMs = std::min(500.f, aula::kDivisionBeats[d] * clockPeriod * 1000.f);
		}
		else {
			ctl.predelayMs = phys[aula::P_PREDELAY];
		}

		if (modRateSync > 0 && clockActive)
			ctl.modRate = 1.f / (kModRateSyncBeats[modRateSync - 1] * clockPeriod);
		else
			ctl.modRate = phys[aula::P_MOD_RATE];

		int m = (int)std::round(params[MODE_PARAM].getValue());
		if (inputs[MODE_CV_INPUT].isConnected())
			m += (int)(clamp(inputs[MODE_CV_INPUT].getVoltage(), 0.f, 10.f) * (aula::NUM_MODES / 10.f));
		ctl.mode = clamp(m, 0, aula::NUM_MODES - 1);
		ctl.quality = clamp(quality, 0, aula::NUM_QUALITIES - 1);
		ctl.freeze = params[FREEZE_PARAM].getValue() > 0.5f || freezeGate;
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

		bool buttonEdge = clearButtonTrig.process(params[CLEAR_PARAM].getValue() > 0.5f);
		bool inputEdge = clearTrig.process(inputs[CLEAR_INPUT].getVoltage(), 0.1f, 1.f);
		if (buttonEdge || inputEdge) {
			engine.requestClear();
			clearPulse.trigger(0.1f);
		}
	}

	void processClock(float sampleTime) {
		if (!inputs[CLOCK_INPUT].isConnected()) {
			clockActive = false;
			periodCount = 0;
			samplesSinceClock = 0;
			return;
		}
		if (samplesSinceClock < 0xFFFFFF00u)
			samplesSinceClock++;
		if (clockTrig.process(inputs[CLOCK_INPUT].getVoltage(), 0.1f, 1.f)) {
			float p = samplesSinceClock * sampleTime;
			if (p > 0.005f && p < 2.f) {
				periods[periodIdx] = p;
				periodIdx = (periodIdx + 1) % 3;
				periodCount = std::min(periodCount + 1, 3);
				float sum = 0.f;
				for (int k = 0; k < periodCount; k++)
					sum += periods[k];
				clockPeriod = sum / periodCount;
			}
			samplesSinceClock = 0;
			clockPulse.trigger(0.03f);
		}
		clockActive = periodCount > 0 && samplesSinceClock * sampleTime < 2.f;
	}

	void updateLights(float dt) {
		for (int i = 0; i < aula::NUM_MODES; i++)
			lights[MODE_LIGHT + i].setBrightness(engine.activeMode() == i ? 1.f : 0.f);
		lights[FREEZE_LIGHT].setBrightness(ctl.freeze ? 1.f : 0.f);
		bool clr = clearPulse.process(dt) || engine.isClearing();
		lights[CLEAR_LIGHT].setBrightness(clr ? 1.f : 0.f);
		lights[CLOCK_LIGHT].setBrightness(clockPulse.process(dt) ? 1.f : 0.f);
	}

	void process(const ProcessArgs& args) override {
		if (args.sampleRate != engineRate) {
			// Filet de securite si onSampleRateChange n'a pas ete appele.
			readControls();
			engine.setControls(ctl);
			engine.setSampleRate(args.sampleRate);
			engineRate = args.sampleRate;
		}

		processClock(args.sampleTime);

		if (counter == 0) {
			processTriggers();
			readControls();
			engine.setControls(ctl);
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
		json_object_set_new(root, "modRateSync", json_integer(modRateSync));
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
		if ((j = json_object_get(root, "modRateSync")))
			modRateSync = clamp((int)json_integer_value(j), 0, 4);
		if ((j = json_object_get(root, "inputPad")))
			inputPad = json_boolean_value(j);
	}
};

std::string CurveQuantity::getDisplayValueString() {
	Aula* m = static_cast<Aula*>(module);
	if (spec == aula::P_PREDELAY && m && m->clockActive)
		return aula::kDivisionNames[aula::divisionIndex(getValue())];
	return ParamQuantity::getDisplayValueString();
}

std::string CurveQuantity::getUnit() {
	Aula* m = static_cast<Aula*>(module);
	if (spec == aula::P_PREDELAY && m && m->clockActive)
		return "";
	return ParamQuantity::getUnit();
}

struct AulaWidget : ModuleWidget {
	AulaWidget(Aula* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/Aula.svg")));
		using namespace aula_panel;
		auto at = [](P p) { return mm2px(Vec(p.x, p.y)); };

		addParam(createParamCentered<RoundLargeBlackKnob>(at(BIG_MIX), module, Aula::CONT_PARAM + aula::P_MIX));
		addParam(createParamCentered<RoundLargeBlackKnob>(at(BIG_DECAY), module, Aula::CONT_PARAM + aula::P_DECAY));
		addParam(createParamCentered<RoundLargeBlackKnob>(at(BIG_SIZE), module, Aula::CONT_PARAM + aula::P_SIZE));
		addParam(createParamCentered<RoundLargeBlackKnob>(at(BIG_PREDELAY), module, Aula::CONT_PARAM + aula::P_PREDELAY));
		addChild(createLightCentered<SmallLight<GreenLight>>(at(CLOCK_LED), module, Aula::CLOCK_LIGHT));

		addParam(createParamCentered<RoundSmallBlackKnob>(at(SMALL_EARLY_SIZE), module, Aula::CONT_PARAM + aula::P_EARLY_SIZE));
		addParam(createParamCentered<RoundSmallBlackKnob>(at(SMALL_EARLY_LATE), module, Aula::CONT_PARAM + aula::P_EARLY_LATE));
		addParam(createParamCentered<RoundSmallBlackKnob>(at(SMALL_DIFFUSION), module, Aula::CONT_PARAM + aula::P_DIFFUSION));
		addParam(createParamCentered<RoundSmallBlackKnob>(at(SMALL_MOD_RATE), module, Aula::CONT_PARAM + aula::P_MOD_RATE));
		addParam(createParamCentered<RoundSmallBlackKnob>(at(SMALL_MOD_DEPTH), module, Aula::CONT_PARAM + aula::P_MOD_DEPTH));
		addParam(createParamCentered<RoundSmallBlackKnob>(at(SMALL_WIDTH), module, Aula::CONT_PARAM + aula::P_WIDTH));
		addParam(createParamCentered<RoundSmallBlackKnob>(at(SMALL_LOW_CUT), module, Aula::CONT_PARAM + aula::P_LOW_CUT));
		addParam(createParamCentered<RoundSmallBlackKnob>(at(SMALL_HIGH_CUT), module, Aula::CONT_PARAM + aula::P_HIGH_CUT));
		addParam(createParamCentered<RoundSmallBlackKnob>(at(SMALL_BASS_MULT), module, Aula::CONT_PARAM + aula::P_BASS_MULT));
		addParam(createParamCentered<RoundSmallBlackKnob>(at(SMALL_HIGH_DAMP), module, Aula::CONT_PARAM + aula::P_HIGH_DAMP));
		addParam(createParamCentered<RoundSmallBlackKnob>(at(SMALL_CROSSOVER), module, Aula::CONT_PARAM + aula::P_CROSSOVER));

		addParam(createParamCentered<RoundBlackSnapKnob>(at(MODE_KNOB), module, Aula::MODE_PARAM));
		for (int i = 0; i < aula::NUM_MODES; i++) {
			Vec p = mm2px(Vec(MODE_LED_X, MODE_LED_Y0 + i * MODE_LED_DY));
			addChild(createLightCentered<SmallLight<YellowLight>>(p, module, Aula::MODE_LIGHT + i));
		}
		addParam(createLightParamCentered<VCVLightLatch<MediumSimpleLight<YellowLight>>>(
		    at(FREEZE_BTN), module, Aula::FREEZE_PARAM, Aula::FREEZE_LIGHT));
		addParam(createLightParamCentered<VCVLightButton<MediumSimpleLight<WhiteLight>>>(
		    at(CLEAR_BTN), module, Aula::CLEAR_PARAM, Aula::CLEAR_LIGHT));

		for (int i = 0; i < aula::NUM_CONTINUOUS; i++) {
			addParam(createParamCentered<Trimpot>(at(CV_TRIM[i]), module, Aula::ATTEN_PARAM + i));
			addInput(createInputCentered<PJ301MPort>(at(CV_JACK[i]), module, Aula::CV_INPUT + i));
		}

		addInput(createInputCentered<PJ301MPort>(at(IO_IN_L), module, Aula::IN_L_INPUT));
		addInput(createInputCentered<PJ301MPort>(at(IO_IN_R), module, Aula::IN_R_INPUT));
		addInput(createInputCentered<PJ301MPort>(at(IO_MODE_CV), module, Aula::MODE_CV_INPUT));
		addInput(createInputCentered<PJ301MPort>(at(IO_FREEZE_GATE), module, Aula::FREEZE_INPUT));
		addInput(createInputCentered<PJ301MPort>(at(IO_CLEAR_TRIG), module, Aula::CLEAR_INPUT));
		addInput(createInputCentered<PJ301MPort>(at(IO_CLOCK), module, Aula::CLOCK_INPUT));
		addOutput(createOutputCentered<PJ301MPort>(at(IO_OUT_L), module, Aula::OUT_L_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(at(IO_OUT_R), module, Aula::OUT_R_OUTPUT));
	}

	void appendContextMenu(Menu* menu) override {
		Aula* module = getModule<Aula>();
		if (!module)
			return;
		menu->addChild(new MenuSeparator);
		menu->addChild(createIndexPtrSubmenuItem("Quality", {"Eco (MetaModule)", "Standard", "High"}, &module->quality));
		menu->addChild(createBoolPtrMenuItem("Freeze input toggles", "", &module->freezeToggleMode));
		menu->addChild(createIndexPtrSubmenuItem("Sync mod rate to clock",
		                                         {"Off", "1 beat", "2 beats", "4 beats", "8 beats"}, &module->modRateSync));
		menu->addChild(createBoolPtrMenuItem("Input pad -6 dB", "", &module->inputPad));
	}
};

Model* modelAula = createModel<Aula, AulaWidget>("Aula");
