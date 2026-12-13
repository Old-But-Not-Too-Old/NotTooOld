// GrooveDrums - séquenceur de patterns de batterie classiques (house, tech-house, minimal, techno)
// pour VCV Rack / 4ms MetaModule.
// Spec : docs/Specs/GrooveDrums_Specs.md. Moteur : GrooveEngine.hpp, patterns : GrooveBanks.hpp.
#include "plugin.hpp"
#include "GrooveEngine.hpp"
#include "GrooveDrumsLayout.hpp"  // généré par tools/GrooveDrums/make_panel.py

#include <cmath>
#include <string>

using namespace rack;
using groove::NUM_INSTR;
using groove::NUM_VOICES;
using groove::NUM_STYLES;
using groove::NUM_VARIANTS;

static const char* const INSTR_NAMES[NUM_INSTR] = {"Kick", "Snare", "Clap", "Hats"};
static const char* const VOICE_NAMES[NUM_VOICES] = {"Kick", "Snare", "Clap", "Closed hat", "Open hat"};

struct GrooveDrums;

// Affiche le nom de la variante du style courant.
struct VariantQuantity : ParamQuantity {
	int instr = 0;
	std::string getDisplayValueString() override;
};

struct GrooveDrums : Module {
	enum ParamId {
		STYLE_PARAM,
		TEMPO_PARAM,
		RATE_PARAM,
		HUMANIZE_PARAM,
		ENUMS(VARIANT_PARAM, NUM_INSTR),
		ENUMS(VARIATION_PARAM, NUM_INSTR),
		ENUMS(SHIFT_PARAM, NUM_INSTR),
		ENUMS(LEN_PARAM, NUM_INSTR),
		ENUMS(GATE_PARAM, NUM_INSTR),
		PARAMS_LEN
	};
	enum InputId {
		CLOCK_INPUT,
		RESET_INPUT,
		FILL_INPUT,
		STYLE_CV_INPUT,
		ENUMS(VAR_CV_INPUT, NUM_INSTR),
		INPUTS_LEN
	};
	enum OutputId {
		ENUMS(GATE_OUTPUT, NUM_VOICES),
		ENUMS(ACC_OUTPUT, NUM_VOICES),
		OUTPUTS_LEN
	};
	enum LightId {
		CLOCK_LIGHT,
		ENUMS(VOICE_LIGHT, NUM_VOICES),
		LIGHTS_LEN
	};

	static constexpr int PARAM_POLL = 16;

	groove::Engine engine;
	groove::Clock clock;
	dsp::SchmittTrigger clockTrig, resetTrig, fillTrig;
	int pollCounter = 0;
	float clockLed = 0.f;

	GrooveDrums() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);

		std::vector<std::string> styleNames;
		for (int s = 0; s < NUM_STYLES; ++s) styleNames.push_back(groove::STYLES[s].name);
		configSwitch(STYLE_PARAM, 0.f, NUM_STYLES - 1, 0.f, "Style", styleNames);
		configParam(TEMPO_PARAM, 30.f, 240.f, 124.f, "Tempo", " BPM");
		std::vector<std::string> rateNames;
		for (int r = 0; r < groove::Clock::NUM_RATES; ++r) rateNames.push_back(groove::Clock::rateLabel(r));
		configSwitch(RATE_PARAM, 0.f, groove::Clock::NUM_RATES - 1, 2.f, "Clock rate (external clock)", rateNames);
		configParam(HUMANIZE_PARAM, 0.f, 1.f, 0.f, "Humanize", "%", 0.f, 100.f);

		for (int i = 0; i < NUM_INSTR; ++i) {
			const std::string n = INSTR_NAMES[i];
			VariantQuantity* vq = configParam<VariantQuantity>(VARIANT_PARAM + i, 0.f, NUM_VARIANTS - 1, 0.f, n + " variant");
			vq->instr = i;
			vq->snapEnabled = true;
			configParam(VARIATION_PARAM + i, 0.f, 1.f, 0.f, n + " variation", "%", 0.f, 100.f);
			configParam(SHIFT_PARAM + i, -15.f, 15.f, 0.f, n + " shift", " steps");
			getParamQuantity(SHIFT_PARAM + i)->snapEnabled = true;
			configParam(LEN_PARAM + i, 0.f, 64.f, 0.f, n + " length (0 = auto)", " steps");
			getParamQuantity(LEN_PARAM + i)->snapEnabled = true;
			configParam(GATE_PARAM + i, 0.05f, 0.95f, 0.25f, n + " gate length", "%", 0.f, 100.f);
			configInput(VAR_CV_INPUT + i, n + " variation CV (±5 V)");
		}
		for (int v = 0; v < NUM_VOICES; ++v) {
			configOutput(GATE_OUTPUT + v, std::string(VOICE_NAMES[v]) + " gate");
			configOutput(ACC_OUTPUT + v, std::string(VOICE_NAMES[v]) + " accent");
		}
		configInput(CLOCK_INPUT, "Clock (16th notes at x1)");
		configInput(RESET_INPUT, "Reset");
		configInput(FILL_INPUT, "Fill trigger");
		configInput(STYLE_CV_INPUT, "Style CV (0-10 V)");

		engine.seed = random::u32();
		readParams();
		engine.reset();
		clock.reset();
	}

	void readParams() {
		int style = (int)std::round(params[STYLE_PARAM].getValue());
		if (inputs[STYLE_CV_INPUT].isConnected())
			style += (int)std::round(inputs[STYLE_CV_INPUT].getVoltage() * 0.4f);
		engine.styleParam = clamp(style, 0, NUM_STYLES - 1);
		engine.humanize = clamp(params[HUMANIZE_PARAM].getValue(), 0.f, 1.f);

		for (int i = 0; i < NUM_INSTR; ++i) {
			groove::TrackParams& t = engine.track[i];
			t.variant = clamp((int)std::round(params[VARIANT_PARAM + i].getValue()), 0, NUM_VARIANTS - 1);
			float var = params[VARIATION_PARAM + i].getValue();
			if (inputs[VAR_CV_INPUT + i].isConnected())
				var += inputs[VAR_CV_INPUT + i].getVoltage() * 0.2f;
			t.variation = clamp(var, 0.f, 1.f);
			t.shift = clamp((int)std::round(params[SHIFT_PARAM + i].getValue()), -15, 15);
			t.len = clamp((int)std::round(params[LEN_PARAM + i].getValue()), 0, 64);
			t.gate = clamp(params[GATE_PARAM + i].getValue(), 0.05f, 0.95f);
		}
	}

	void onReset(const ResetEvent& e) override {
		Module::onReset(e);
		readParams();
		engine.reset();
		clock.reset();
	}

	void process(const ProcessArgs& args) override {
		if (--pollCounter < 0) {
			pollCounter = PARAM_POLL;
			readParams();
		}

		if (resetTrig.process(inputs[RESET_INPUT].getVoltage(), 0.1f, 1.f)) {
			engine.reset();
			clock.reset();
		}
		if (fillTrig.process(inputs[FILL_INPUT].getVoltage(), 0.1f, 1.f)) engine.triggerFill();

		const bool extConnected = inputs[CLOCK_INPUT].isConnected();
		const bool extEdge = extConnected && clockTrig.process(inputs[CLOCK_INPUT].getVoltage(), 0.1f, 1.f);
		const int rate = (int)std::round(params[RATE_PARAM].getValue());
		if (clock.process(args.sampleTime, extConnected, extEdge, params[TEMPO_PARAM].getValue(), rate)) {
			engine.tick(clock.stepPeriod);
			clockLed = 0.03f;
		}
		engine.process(args.sampleTime);

		for (int v = 0; v < NUM_VOICES; ++v) {
			outputs[GATE_OUTPUT + v].setVoltage(engine.gateOut(v) ? 10.f : 0.f);
			outputs[ACC_OUTPUT + v].setVoltage(engine.accentOut(v) ? 10.f : 0.f);
			lights[VOICE_LIGHT + v].setBrightnessSmooth(engine.ledOn(v) ? 1.f : 0.f, args.sampleTime);
		}
		if (clockLed > 0.f) clockLed -= args.sampleTime;
		lights[CLOCK_LIGHT].setBrightnessSmooth(clockLed > 0.f ? 1.f : 0.f, args.sampleTime);
	}

	json_t* dataToJson() override {
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "seed", json_integer((json_int_t)engine.seed));
		return rootJ;
	}

	void dataFromJson(json_t* rootJ) override {
		json_t* seedJ = json_object_get(rootJ, "seed");
		if (json_is_integer(seedJ)) engine.seed = (uint32_t)json_integer_value(seedJ);
	}
};

std::string VariantQuantity::getDisplayValueString() {
	GrooveDrums* m = dynamic_cast<GrooveDrums*>(module);
	const int v = clamp((int)std::round(getValue()), 0, NUM_VARIANTS - 1);
	const int style = m ? m->engine.styleParam : 0;
	return std::to_string(v + 1) + " - " + groove::STYLES[style].pat[instr][v].name;
}

struct GrooveDrumsWidget : ModuleWidget {
	GrooveDrumsWidget(GrooveDrums* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/GrooveDrums.svg")));

		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

		namespace L = groove_layout;
		auto mm = [](L::Pos p) { return mm2px(Vec(p.x, p.y)); };
		using M = GrooveDrums;

		// Global
		addParam(createParamCentered<RoundSmallBlackKnob>(mm(L::TEMPO), module, M::TEMPO_PARAM));
		addChild(createLightCentered<SmallLight<YellowLight>>(mm(L::CLOCK_LED), module, M::CLOCK_LIGHT));
		addParam(createParamCentered<RoundBlackKnob>(mm(L::STYLE), module, M::STYLE_PARAM));
		addParam(createParamCentered<Trimpot>(mm(L::HUMANIZE), module, M::HUMANIZE_PARAM));
		addParam(createParamCentered<Trimpot>(mm(L::RATE), module, M::RATE_PARAM));
		addInput(createInputCentered<PJ301MPort>(mm(L::STYLE_CV), module, M::STYLE_CV_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm(L::FILL), module, M::FILL_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm(L::CLOCK), module, M::CLOCK_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm(L::RESET), module, M::RESET_INPUT));

		// Instruments
		const L::Pos variant[NUM_INSTR] = {L::KICK_VARIANT, L::SNARE_VARIANT, L::CLAP_VARIANT, L::HATS_VARIANT};
		const L::Pos variation[NUM_INSTR] = {L::KICK_VARIATION, L::SNARE_VARIATION, L::CLAP_VARIATION, L::HATS_VARIATION};
		const L::Pos shift[NUM_INSTR] = {L::KICK_SHIFT, L::SNARE_SHIFT, L::CLAP_SHIFT, L::HATS_SHIFT};
		const L::Pos len[NUM_INSTR] = {L::KICK_LEN, L::SNARE_LEN, L::CLAP_LEN, L::HATS_LEN};
		const L::Pos gate[NUM_INSTR] = {L::KICK_GATELEN, L::SNARE_GATELEN, L::CLAP_GATELEN, L::HATS_GATELEN};
		const L::Pos varCv[NUM_INSTR] = {L::KICK_VAR_CV, L::SNARE_VAR_CV, L::CLAP_VAR_CV, L::HATS_VAR_CV};
		for (int i = 0; i < NUM_INSTR; ++i) {
			addParam(createParamCentered<RoundSmallBlackKnob>(mm(variant[i]), module, M::VARIANT_PARAM + i));
			addParam(createParamCentered<RoundBlackKnob>(mm(variation[i]), module, M::VARIATION_PARAM + i));
			addParam(createParamCentered<Trimpot>(mm(shift[i]), module, M::SHIFT_PARAM + i));
			addParam(createParamCentered<Trimpot>(mm(len[i]), module, M::LEN_PARAM + i));
			addParam(createParamCentered<Trimpot>(mm(gate[i]), module, M::GATE_PARAM + i));
			addInput(createInputCentered<PJ301MPort>(mm(varCv[i]), module, M::VAR_CV_INPUT + i));
		}

		// Voix : Kick, Snare, Clap, CH, OH
		const L::Pos led[NUM_VOICES] = {L::KICK_LED, L::SNARE_LED, L::CLAP_LED, L::CH_LED, L::OH_LED};
		const L::Pos gateOut[NUM_VOICES] = {L::KICK_GATE_OUT, L::SNARE_GATE_OUT, L::CLAP_GATE_OUT, L::CH_GATE_OUT, L::OH_GATE_OUT};
		const L::Pos accOut[NUM_VOICES] = {L::KICK_ACC_OUT, L::SNARE_ACC_OUT, L::CLAP_ACC_OUT, L::CH_ACC_OUT, L::OH_ACC_OUT};
		for (int v = 0; v < NUM_VOICES; ++v) {
			addChild(createLightCentered<SmallLight<GreenLight>>(mm(led[v]), module, M::VOICE_LIGHT + v));
			addOutput(createOutputCentered<PJ301MPort>(mm(gateOut[v]), module, M::GATE_OUTPUT + v));
			addOutput(createOutputCentered<PJ301MPort>(mm(accOut[v]), module, M::ACC_OUTPUT + v));
		}
	}

	void appendContextMenu(Menu* menu) override {
		GrooveDrums* module = dynamic_cast<GrooveDrums*>(this->module);
		if (!module) return;
		menu->addChild(new MenuSeparator());
		menu->addChild(createMenuItem("New variation seed", "", [=]() { module->engine.seed = random::u32(); }));
	}
};

Model* modelGrooveDrums = createModel<GrooveDrums, GrooveDrumsWidget>("GrooveDrums");
