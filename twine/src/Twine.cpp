// Twine : oscillateur macro (moteurs Plaits / Palette + banques FM DX7 SysEx embarquees).
// Module Rack 2 monophonique. NON compile contre le Rack SDK dans l'environnement de
// developpement : voir twine/README.md.
#include <rack.hpp>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>

#include "ModelSelector.hpp"
#include "PaletteVoice.hpp"
#include "generated_syx_banks.hpp"

using namespace rack;

extern Plugin* pluginInstance;   // defini dans plugin.cpp du plugin NotTooOld_dev

namespace {

const int kBlockSize = 12;       // taille de bloc de Plaits (48 kHz)
const int kNumLeds = 8;

inline int Quantize(float v01, int n) {
  int i = (int)std::floor(v01 * (float)n);
  return i < 0 ? 0 : (i >= n ? n - 1 : i);
}

inline int BankCount(int mode) {
  return mode == twine::MODE_FM ? twine::kFmBankCount : twine::kClassicBankCount;
}

inline int SoundCount(int mode, int bank) {
  return mode == twine::MODE_FM ? twine::kFmPatchesPerBank : twine::kClassicBankSizes[bank];
}

}  // namespace


struct Twine : Module {
	enum ParamId {
		MODE_PARAM,
		BANK_PARAM,
		SOUND_PARAM,
		OCTAVE_PARAM,
		FREQ_PARAM,
		HARMONICS_PARAM,
		TIMBRE_PARAM,
		MORPH_PARAM,
		TIMBRE_CV_PARAM,
		FREQ_CV_PARAM,
		MORPH_CV_PARAM,
		DECAY_PARAM,
		LPG_COLOUR_PARAM,
		// Ajoutes ensuite : en fin de liste pour ne pas decaler les identifiants des patchs existants.
		MODEL_CV_PARAM,
		HARMONICS_CV_PARAM,
		PARAMS_LEN
	};
	enum InputId {
		MODEL_INPUT,
		TIMBRE_INPUT,
		FM_INPUT,
		MORPH_INPUT,
		HARMONICS_INPUT,
		TRIG_INPUT,
		LEVEL_INPUT,
		VOCT_INPUT,
		INPUTS_LEN
	};
	enum OutputId {
		OUT_OUTPUT,
		AUX_OUTPUT,
		OUTPUTS_LEN
	};
	enum LightId {
		ENUMS(SOUND_LIGHT, kNumLeds),
		LIGHTS_LEN
	};

	std::unique_ptr<twine::PaletteVoice> voice;
	twine::ModelSelector selector;
	twine::Controls controls;

	dsp::SampleRateConverter<2> outputSrc;
	dsp::DoubleRingBuffer<dsp::Frame<2>, 256> outputBuffer;

	// Options (menu contextuel, sauvegardees dans le patch)
	bool lowCpu = false;          // pas de rééchantillonnage (pitch compense)
	bool fmDetuneWide = false;    // Harmonics en FM : fin (0..+0,5 demi-ton) ou large (0..+12)
	int cvScale = twine::kCvFullRange10V;

	// Etat lu par l'afficheur (ecrit par le thread audio)
	std::atomic<int> displayMode{0};
	std::atomic<int> displayBank{0};
	std::atomic<int> displaySound{0};

	float triPhase = 0.f;

	Twine();

	int currentMode() { return params[MODE_PARAM].getValue() > 0.5f ? twine::MODE_FM : twine::MODE_CLASSIC; }

	void process(const ProcessArgs& args) override;

	json_t* dataToJson() override {
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "lowCpu", json_boolean(lowCpu));
		json_object_set_new(rootJ, "fmDetuneWide", json_boolean(fmDetuneWide));
		json_object_set_new(rootJ, "cvScale", json_integer(cvScale));
		return rootJ;
	}

	void dataFromJson(json_t* rootJ) override {
		json_t* j = json_object_get(rootJ, "lowCpu");
		if (j) lowCpu = json_boolean_value(j);
		j = json_object_get(rootJ, "fmDetuneWide");
		if (j) fmDetuneWide = json_boolean_value(j);
		j = json_object_get(rootJ, "cvScale");
		if (j) {
			int v = (int) json_integer_value(j);
			cvScale = (v == twine::kCvOneVoltPerStep) ? twine::kCvOneVoltPerStep : twine::kCvFullRange10V;
		}
	}
};


// Info-bulles : nom de la banque / du son au lieu d'un pourcentage.
struct TwineBankQuantity : ParamQuantity {
	std::string getDisplayValueString() override {
		Twine* m = dynamic_cast<Twine*>(module);
		if (!m) return "";
		const int mode = m->currentMode();
		const int bank = Quantize(getValue(), BankCount(mode));
		char buf[64];
		if (mode == twine::MODE_FM)
			std::snprintf(buf, sizeof(buf), "%d/%d %.48s", bank + 1, twine::kFmBankCount, fm6banks::kBankNames[bank]);
		else
			std::snprintf(buf, sizeof(buf), "%d/%d", bank + 1, twine::kClassicBankCount);
		return buf;
	}
};

struct TwineSoundQuantity : ParamQuantity {
	std::string getDisplayValueString() override {
		Twine* m = dynamic_cast<Twine*>(module);
		if (!m) return "";
		const int mode = m->currentMode();
		const int bank = Quantize(m->params[Twine::BANK_PARAM].getValue(), BankCount(mode));
		const int n = SoundCount(mode, bank);
		const int s = Quantize(getValue(), n);
		char buf[96];
		if (mode == twine::MODE_FM)
			std::snprintf(buf, sizeof(buf), "%d: %s", s + 1, fm6banks::kPatchNames[bank][s]);
		else
			std::snprintf(buf, sizeof(buf), "%d: %s", s + 1,
			              twine::kClassicEngineNames[bank * twine::kClassicEnginesPerBank + s]);
		return buf;
	}
};


Twine::Twine() {
	config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);

	configSwitch(MODE_PARAM, 0.f, 1.f, 0.f, "Mode", {"Classic engines", "FM 6-op (SysEx banks)"});
	configParam<TwineBankQuantity>(BANK_PARAM, 0.f, 1.f, 0.f, "Bank");
	configParam<TwineSoundQuantity>(SOUND_PARAM, 0.f, 1.f, 0.f, "Sound");
	configParam(OCTAVE_PARAM, -2.f, 2.f, 0.f, "Octave", " oct");
	getParamQuantity(OCTAVE_PARAM)->snapEnabled = true;
	configParam(FREQ_PARAM, -0.5f, 0.5f, 0.f, "Frequency (fine)", " semitones", 0.f, 12.f);
	configParam(HARMONICS_PARAM, 0.f, 1.f, 0.5f, "Harmonics (FM: modulator detune)", "%", 0.f, 100.f);
	configParam(TIMBRE_PARAM, 0.f, 1.f, 0.5f, "Timbre", "%", 0.f, 100.f);
	configParam(MORPH_PARAM, 0.f, 1.f, 0.5f, "Morph", "%", 0.f, 100.f);
	configParam(TIMBRE_CV_PARAM, -1.f, 1.f, 0.f, "Timbre CV");
	configParam(FREQ_CV_PARAM, -1.f, 1.f, 0.f, "Frequency (FM) CV");
	configParam(MORPH_CV_PARAM, -1.f, 1.f, 0.f, "Morph CV");
	// Defaut a 100 % : un patch enregistre avant l'ajout de ces attenuverteurs garde son comportement.
	configParam(MODEL_CV_PARAM, -1.f, 1.f, 1.f, "Model CV", "%", 0.f, 100.f);
	configParam(HARMONICS_CV_PARAM, -1.f, 1.f, 1.f, "Harmonics CV", "%", 0.f, 100.f);
	configParam(DECAY_PARAM, 0.f, 1.f, 0.5f, "Lowpass gate decay", "%", 0.f, 100.f);
	configParam(LPG_COLOUR_PARAM, 0.f, 1.f, 0.5f, "Lowpass gate response", "%", 0.f, 100.f);

	configInput(MODEL_INPUT, "Sound (within the active bank)");
	configInput(TIMBRE_INPUT, "Timbre");
	configInput(FM_INPUT, "FM");
	configInput(MORPH_INPUT, "Morph");
	configInput(HARMONICS_INPUT, "Harmonics");
	configInput(TRIG_INPUT, "Trigger");
	configInput(LEVEL_INPUT, "Level");
	configInput(VOCT_INPUT, "Pitch (1V/oct)");

	configOutput(OUT_OUTPUT, "Main");
	configOutput(AUX_OUTPUT, "Auxiliary");

	voice.reset(new twine::PaletteVoice());
}


void Twine::process(const ProcessArgs& args) {
	// Un bloc de 12 echantillons a 48 kHz est rendu chaque fois que le tampon de sortie est vide.
	if (outputBuffer.empty()) {
		// --- Selection : mode, banque, son (+ CV Model dans la banque active) ---
		const int mode = currentMode();
		const int bank = Quantize(params[BANK_PARAM].getValue(), BankCount(mode));
		const int n = SoundCount(mode, bank);
		const int knob = Quantize(params[SOUND_PARAM].getValue(), n);
		const float modelCv = inputs[MODEL_INPUT].getVoltage() * params[MODEL_CV_PARAM].getValue();
		const int sound = selector.process(knob, modelCv,
		                                   inputs[MODEL_INPUT].isConnected(), n,
		                                   (twine::CvScale) cvScale);
		displayMode = mode;
		displayBank = bank;
		displaySound = sound;

		// --- Parametres (conversions volts -> unites Plaits, comme Audible Instruments) ---
		float pitch = params[OCTAVE_PARAM].getValue() + params[FREQ_PARAM].getValue();
		if (lowCpu)
			pitch += std::log2(48000.f * args.sampleTime);

		twine::Controls& c = controls;
		c.mode = mode;
		c.bank = bank;
		c.sound = sound;
		c.note = 60.f + pitch * 12.f;
		c.harmonics = params[HARMONICS_PARAM].getValue();
		c.timbre = params[TIMBRE_PARAM].getValue();
		c.morph = params[MORPH_PARAM].getValue();
		c.frequencyAmount = params[FREQ_CV_PARAM].getValue();
		c.timbreAmount = params[TIMBRE_CV_PARAM].getValue();
		c.morphAmount = params[MORPH_CV_PARAM].getValue();
		c.decay = params[DECAY_PARAM].getValue();
		c.lpgColour = params[LPG_COLOUR_PARAM].getValue();
		c.fmDetuneWide = fmDetuneWide;

		c.noteCv = inputs[VOCT_INPUT].getVoltage() * 12.f;
		c.frequencyCv = inputs[FM_INPUT].getVoltage() * 6.f;
		c.harmonicsCv = inputs[HARMONICS_INPUT].getVoltage() / 5.f * params[HARMONICS_CV_PARAM].getValue();
		c.timbreCv = inputs[TIMBRE_INPUT].getVoltage() / 8.f;
		c.morphCv = inputs[MORPH_INPUT].getVoltage() / 8.f;
		c.trigger = inputs[TRIG_INPUT].getVoltage() / 3.f;    // declenche vers 0,7 V
		c.level = inputs[LEVEL_INPUT].getVoltage() / 8.f;
		c.frequencyPatched = inputs[FM_INPUT].isConnected();
		c.timbrePatched = inputs[TIMBRE_INPUT].isConnected();
		c.morphPatched = inputs[MORPH_INPUT].isConnected();
		c.triggerPatched = inputs[TRIG_INPUT].isConnected();
		c.levelPatched = inputs[LEVEL_INPUT].isConnected();

		// --- DSP ---
		float out[kBlockSize], aux[kBlockSize];
		voice->render(c, out, aux, kBlockSize);

		dsp::Frame<2> frames[kBlockSize];
		for (int i = 0; i < kBlockSize; i++) {
			frames[i].samples[0] = out[i];
			frames[i].samples[1] = aux[i];
		}

		// Rack a 48 kHz (cas du MetaModule) : copie directe, aucun rééchantillonnage.
		if (lowCpu || (int) args.sampleRate == 48000) {
			int len = std::min((int) outputBuffer.capacity(), kBlockSize);
			std::memcpy(outputBuffer.endData(), frames, len * sizeof(frames[0]));
			outputBuffer.endIncr(len);
		}
		else {
			outputSrc.setRates(48000, (int) args.sampleRate);
			int inLen = kBlockSize;
			int outLen = outputBuffer.capacity();
			outputSrc.process(frames, &inLen, outputBuffer.endData(), &outLen);
			outputBuffer.endIncr(outLen);
		}

		// --- LED : position du son dans le groupe de 8 (pulse pendant un changement) ---
		triPhase += 2.f * args.sampleTime * kBlockSize;
		if (triPhase >= 1.f)
			triPhase -= 1.f;
		const float tri = (triPhase < 0.5f) ? triPhase * 2.f : (1.f - triPhase) * 2.f;
		const int active = sound % kNumLeds;
		for (int i = 0; i < kNumLeds; i++) {
			float b = (i == active) ? 1.f : 0.f;
			if (i == active && voice->switching())
				b = tri;
			lights[SOUND_LIGHT + i].setBrightness(b);
		}
	}

	if (!outputBuffer.empty()) {
		dsp::Frame<2> f = outputBuffer.shift();
		// Ampli inverseur en sortie, comme Plaits / Audible Instruments.
		outputs[OUT_OUTPUT].setVoltage(-f.samples[0] * 5.f);
		outputs[AUX_OUTPUT].setVoltage(-f.samples[1] * 5.f);
	}
}


// ---------------------------------------------------------------------------------------------
// Interface
// ---------------------------------------------------------------------------------------------

// Les libelles de facade sont dans res/Twine.svg (textes convertis en chemins).
// Les positions ci-dessous (TwineWidget) doivent rester synchronisees avec ce SVG.

// Ecran : nom de la banque et du son courants.
struct TwineDisplay : TransparentWidget {
	Twine* module = NULL;

	void draw(const DrawArgs& args) override {
		nvgBeginPath(args.vg);
		nvgRoundedRect(args.vg, 0.f, 0.f, box.size.x, box.size.y, 2.f);
		nvgFillColor(args.vg, nvgRGB(0x0c, 0x12, 0x10));
		nvgFill(args.vg);

		std::shared_ptr<Font> font = APP->window->loadFont(asset::system("res/fonts/ShareTechMono-Regular.ttf"));
		if (!font) return;

		char line1[64], line2[96];
		if (module) {
			const int mode = module->displayMode;
			const int bank = module->displayBank;
			const int sound = module->displaySound;
			if (mode == twine::MODE_FM) {
				std::snprintf(line1, sizeof(line1), "FM %02d %s", bank + 1, fm6banks::kBankNames[bank]);
				std::snprintf(line2, sizeof(line2), "%02d %s", sound + 1, fm6banks::kPatchNames[bank][sound]);
			}
			else {
				const int idx = bank * twine::kClassicEnginesPerBank + sound;
				std::snprintf(line1, sizeof(line1), "CLASSIC %02d/%02d  %s", bank + 1,
				              twine::kClassicBankCount, twine::kClassicEngineFamilies[idx]);
				std::snprintf(line2, sizeof(line2), "%d %s", sound + 1, twine::kClassicEngineNames[idx]);
			}
		}
		else {
			std::snprintf(line1, sizeof(line1), "CLASSIC 01/%02d", twine::kClassicBankCount);
			std::snprintf(line2, sizeof(line2), "1 %s", twine::kClassicEngineNames[0]);
		}

		nvgFontFaceId(args.vg, font->handle);
		nvgFillColor(args.vg, nvgRGB(0x7f, 0xff, 0xa8));
		nvgTextAlign(args.vg, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		nvgFontSize(args.vg, 9.f);
		nvgText(args.vg, 4.f, box.size.y * 0.30f, line1, NULL);
		nvgFontSize(args.vg, 12.f);
		nvgText(args.vg, 4.f, box.size.y * 0.70f, line2, NULL);
	}
};


struct TwineWidget : ModuleWidget {
	TwineWidget(Twine* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/Twine.svg")));

		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

		TwineDisplay* display = new TwineDisplay();
		display->module = module;
		display->box.pos = mm2px(Vec(5.f, 12.f));
		display->box.size = mm2px(Vec(61.12f, 12.f));
		addChild(display);

		// Section 1 : selection du son
		addParam(createParamCentered<CKSS>(mm2px(Vec(9.f, 36.f)), module, Twine::MODE_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(26.f, 36.f)), module, Twine::BANK_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(43.f, 36.f)), module, Twine::SOUND_PARAM));
		addParam(createParamCentered<RoundSmallBlackKnob>(mm2px(Vec(59.f, 36.f)), module, Twine::OCTAVE_PARAM));

		for (int i = 0; i < kNumLeds; i++) {
			addChild(createLightCentered<SmallLight<GreenLight>>(
				mm2px(Vec(12.f + 6.7f * i, 44.8f)), module, Twine::SOUND_LIGHT + i));
		}

		// Section 2 : controles principaux (grille 2 x 2, tous de la meme taille)
		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(14.5f, 60.3f)), module, Twine::FREQ_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(37.5f, 60.3f)), module, Twine::HARMONICS_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(14.5f, 77.5f)), module, Twine::TIMBRE_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(37.5f, 77.5f)), module, Twine::MORPH_PARAM));

		// Section 3 : lowpass gate
		addParam(createParamCentered<RoundSmallBlackKnob>(mm2px(Vec(59.31f, 60.3f)), module, Twine::DECAY_PARAM));
		addParam(createParamCentered<RoundSmallBlackKnob>(mm2px(Vec(59.31f, 77.5f)), module, Twine::LPG_COLOUR_PARAM));

		// Section 4 : un attenuverteur au-dessus de chaque entree CV, puis les entrees / sorties
		addParam(createParamCentered<Trimpot>(mm2px(Vec(9.f, 97.f)), module, Twine::MODEL_CV_PARAM));
		addParam(createParamCentered<Trimpot>(mm2px(Vec(21.5f, 97.f)), module, Twine::TIMBRE_CV_PARAM));
		addParam(createParamCentered<Trimpot>(mm2px(Vec(34.f, 97.f)), module, Twine::FREQ_CV_PARAM));
		addParam(createParamCentered<Trimpot>(mm2px(Vec(46.5f, 97.f)), module, Twine::MORPH_CV_PARAM));
		addParam(createParamCentered<Trimpot>(mm2px(Vec(59.f, 97.f)), module, Twine::HARMONICS_CV_PARAM));

		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(9.f, 108.f)), module, Twine::MODEL_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(21.5f, 108.f)), module, Twine::TIMBRE_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(34.f, 108.f)), module, Twine::FM_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(46.5f, 108.f)), module, Twine::MORPH_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(59.f, 108.f)), module, Twine::HARMONICS_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(9.f, 120.5f)), module, Twine::TRIG_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(21.5f, 120.5f)), module, Twine::LEVEL_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(34.f, 120.5f)), module, Twine::VOCT_INPUT));
		addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(46.5f, 120.5f)), module, Twine::OUT_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(59.f, 120.5f)), module, Twine::AUX_OUTPUT));
	}

	void appendContextMenu(Menu* menu) override {
		Twine* module = dynamic_cast<Twine*>(this->module);
		if (!module) return;

		menu->addChild(new MenuSeparator);
		menu->addChild(createIndexPtrSubmenuItem("Model CV scale",
			{"10 V = whole bank", "1 V per sound"}, &module->cvScale));
		menu->addChild(createBoolPtrMenuItem("FM mode: wide Harmonics detune (0..+12 semitones)", "",
			&module->fmDetuneWide));
		menu->addChild(createBoolPtrMenuItem("Low CPU (disable resampling)", "", &module->lowCpu));
	}
};


Model* modelTwine = createModel<Twine, TwineWidget>("Twine");
