// 8 LFO Friends - VCV Rack 2 / 4ms MetaModule
// Code volontairement en C++11, sans allocation ni appel couteux dans process().

#include "plugin.hpp"

namespace {

const int NUM_LFO = 8;
const int PARAMS_PER_LFO = 4;
const int CTRL_DIV = 16;           // recalcul des parametres tous les 16 samples (3 kHz a 48 kHz)

// Ratios clock : 1/32 ... 1 ... 32 (index 5 = x1)
const float RATIOS[11] = {
	1.f / 32.f, 1.f / 16.f, 1.f / 8.f, 1.f / 4.f, 1.f / 2.f, 1.f,
	2.f, 4.f, 8.f, 16.f, 32.f
};

const float FREQ_MIN_HZ = 0.02f;
const float FREQ_OCTAVES = 14.28771f;   // log2(400 / 0.02)
const float FREQ_MAX_HZ = 2000.f;       // garde-fou si CV tres haute
const float MAX_PHASE_STEP = 0.125f;    // 45 degres = 1/8 de cycle

// xorshift32 -> [-1, 1)
inline float nextRand(uint32_t& s) {
	s ^= s << 13;
	s ^= s >> 17;
	s ^= s << 5;
	return (float)(int32_t)s * (1.f / 2147483648.f);
}

// sin(2*pi*x), x dans [0,1) - approximation parabolique (erreur < 0.1 %)
inline float parabolicSin(float x) {
	x *= 2.f;
	float sgn = 1.f;
	if (x >= 1.f) {
		x -= 1.f;
		sgn = -1.f;
	}
	float y = 4.f * x * (1.f - x);
	y = y * (0.775f + 0.225f * y);
	return sgn * y;
}

} // namespace


struct LfoFriends : Module {
	enum ParamId {
		FREQ_ATT_PARAM,
		CURVE_PARAM,
		CURVE_ATT_PARAM,
		PHASE_PARAM,
		PHASE_ATT_PARAM,
		LFO_PARAM_START,
		PARAMS_LEN = LFO_PARAM_START + NUM_LFO * PARAMS_PER_LFO
	};
	// offsets au sein d'un LFO
	enum LfoParam { LP_WAVE, LP_FREQ, LP_OFFSET, LP_INTENSITY };

	enum InputId {
		CLOCK_INPUT,
		RESET_INPUT,
		FREQ_CV_INPUT,
		CURVE_CV_INPUT,
		PHASE_CV_INPUT,
		INPUTS_LEN
	};
	enum OutputId {
		// sortie i : 2*i, sortie inversee : 2*i+1
		OUTPUTS_LEN = NUM_LFO * 2
	};

	struct Lfo {
		// etat
		float phase = 0.f;
		float lastEff = 0.f;
		float rPrev = 0.f, rNext = 0.f, rCur = 0.f;
		uint32_t rng = 1u;
		int clkCount = 0;
		// cache control-rate
		float inc = 0.f;
		float off = 0.f;
		int divMod = 1;
		float amp = 5.f;
		float ofs = 0.f;
		float r = 0.5f, invR = 2.f, invF = 2.f;
		float wTri = 1.f, wSine = 0.f, wRand = 0.f;
	};

	Lfo lfo[NUM_LFO];

	dsp::SchmittTrigger clkTrig;
	dsp::SchmittTrigger rstTrig;
	uint32_t clkSamples = 0;
	bool clkHasPrev = false;
	bool clkLocked = false;
	float clockFreq = 2.f;      // Hz (120 BPM par defaut)

	int ctrlCount = CTRL_DIV;   // force un calcul au premier sample
	float curveK = 0.f;         // coefficient de courbe, [-0.95, 0.95]
	float curveA = 1.f;         // 1 - k

	LfoFriends() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, 0);

		configParam(FREQ_ATT_PARAM, -1.f, 1.f, 0.f, "Freq CV amount");
		configParam(CURVE_PARAM, -1.f, 1.f, 0.f, "Curve (log / lin / exp)");
		configParam(CURVE_ATT_PARAM, -1.f, 1.f, 0.f, "Curve CV amount");
		configParam(PHASE_PARAM, 0.f, 1.f, 0.f, "Phase shift (0-45 deg per LFO)");
		configParam(PHASE_ATT_PARAM, -1.f, 1.f, 0.f, "Phase CV amount");

		configInput(CLOCK_INPUT, "Clock");
		configInput(RESET_INPUT, "Reset");
		configInput(FREQ_CV_INPUT, "Freq CV");
		configInput(CURVE_CV_INPUT, "Curve CV");
		configInput(PHASE_CV_INPUT, "Phase CV");

		for (int i = 0; i < NUM_LFO; i++) {
			std::string n = "LFO " + std::to_string(i + 1) + " ";
			int b = LFO_PARAM_START + i * PARAMS_PER_LFO;
			configParam(b + LP_WAVE, 0.f, 1.f, 0.75f, n + "waveform");
			configParam(b + LP_FREQ, 0.f, 1.f, 0.5f, n + "frequency / ratio");
			configParam(b + LP_OFFSET, -5.f, 5.f, 0.f, n + "offset", " V");
			configParam(b + LP_INTENSITY, 0.f, 1.f, 1.f, n + "level");
			configOutput(i * 2, n + "out");
			configOutput(i * 2 + 1, n + "inverted out");

			lfo[i].rng = 0x1234567u + (uint32_t)(i + 1) * 0x9E3779B9u;
			lfo[i].rNext = nextRand(lfo[i].rng);
		}
	}

	void updateControl(float sampleTime, bool clkConn) {
		// --- globaux ---
		float freqCV = inputs[FREQ_CV_INPUT].getVoltage() * params[FREQ_ATT_PARAM].getValue();

		float curve = params[CURVE_PARAM].getValue()
			+ inputs[CURVE_CV_INPUT].getVoltage() * params[CURVE_ATT_PARAM].getValue() * 0.2f; // 5 V = pleine echelle
		curve = math::clamp(curve, -1.f, 1.f);
		curveK = curve * 0.95f;     // >0 : exp, <0 : log
		curveA = 1.f - curveK;

		float ph = params[PHASE_PARAM].getValue()
			+ inputs[PHASE_CV_INPUT].getVoltage() * params[PHASE_ATT_PARAM].getValue() * 0.1f; // 10 V = pleine echelle
		ph = math::clamp(ph, 0.f, 1.f);
		float phaseStep = ph * MAX_PHASE_STEP;

		// --- par LFO ---
		for (int i = 0; i < NUM_LFO; i++) {
			Lfo& l = lfo[i];
			int b = LFO_PARAM_START + i * PARAMS_PER_LFO;

			// frequence
			float knob = params[b + LP_FREQ].getValue();
			float inc;
			if (clkConn) {
				int idx = (int)std::floor(knob * 10.f + freqCV + 0.5f);   // 1 V = 1 cran
				idx = math::clamp(idx, 0, 10);
				l.divMod = (idx < 5) ? (1 << (5 - idx)) : 1;
				inc = clockFreq * RATIOS[idx] * sampleTime;
			}
			else {
				float f = FREQ_MIN_HZ * std::exp2(FREQ_OCTAVES * knob + freqCV);
				if (f > FREQ_MAX_HZ) f = FREQ_MAX_HZ;
				inc = f * sampleTime;
			}
			if (inc > 0.45f) inc = 0.45f;
			l.inc = inc;

			l.off = (float)i * phaseStep;

			// forme d'onde : [0,0.5] rampDown->tri->rampUp ; [0.5,0.75] rampUp->sin ; [0.75,1] sin->random
			float W = params[b + LP_WAVE].getValue();
			float r;
			if (W < 0.5f) {
				r = math::clamp(2.f * W, 0.001f, 0.999f);
				l.wTri = 1.f; l.wSine = 0.f; l.wRand = 0.f;
			}
			else if (W < 0.75f) {
				r = 0.999f;
				float m = (W - 0.5f) * 4.f;
				l.wTri = 1.f - m; l.wSine = m; l.wRand = 0.f;
			}
			else {
				r = 0.999f;
				float m = (W - 0.75f) * 4.f;
				l.wTri = 0.f; l.wSine = 1.f - m; l.wRand = m;
			}
			l.r = r;
			l.invR = 1.f / r;
			l.invF = 1.f / (1.f - r);

			// niveau : P1 (5 V) * P2, + P3
			l.amp = 5.f * params[b + LP_INTENSITY].getValue();
			l.ofs = params[b + LP_OFFSET].getValue();
		}
	}

	void process(const ProcessArgs& args) override {
		// ---- clock : mesure de la periode ----
		const bool clkConn = inputs[CLOCK_INPUT].isConnected();
		bool clkEdge = false;
		if (clkConn) {
			if (clkSamples < 0xFFFFFF00u) clkSamples++;
			clkEdge = clkTrig.process(inputs[CLOCK_INPUT].getVoltage());
			if (clkEdge) {
				if (clkHasPrev && clkSamples > 0) {
					float measured = args.sampleRate / (float)clkSamples;
					if (!clkLocked || measured > clockFreq * 1.5f || measured < clockFreq * 0.66f)
						clockFreq = measured;                       // premier tempo ou gros changement
					else
						clockFreq += 0.5f * (measured - clockFreq); // lissage
					clkLocked = true;
				}
				clkHasPrev = true;
				clkSamples = 0;
			}
		}
		else {
			clkHasPrev = false;
		}

		const bool doReset = rstTrig.process(inputs[RESET_INPUT].getVoltage());
		const bool doSync = clkEdge && clkLocked;

		// ---- control rate ----
		if (++ctrlCount >= CTRL_DIV) {
			ctrlCount = 0;
			updateControl(args.sampleTime, clkConn);
		}

		const float k = curveK;
		const float a = curveA;

		// ---- audio rate ----
		for (int i = 0; i < NUM_LFO; i++) {
			Lfo& l = lfo[i];

			l.phase += l.inc;
			if (l.phase >= 1.f) l.phase -= 1.f;

			if (doReset) {
				l.phase = 0.f;
				l.clkCount = 0;
			}
			else if (doSync) {
				if (++l.clkCount >= l.divMod) {
					l.clkCount = 0;
					l.phase = 0.f;
				}
			}

			float eff = l.phase + l.off;
			if (eff >= 1.f) eff -= 1.f;

			// nouveau segment de smooth random (cycle termine ou reset) : on repart de la valeur courante
			if (eff < l.lastEff || doReset) {
				l.rPrev = (l.wRand > 0.f) ? l.rCur : l.rNext;
				l.rNext = nextRand(l.rng);
			}
			l.lastEff = eff;

			float w = 0.f;

			if (l.wTri > 0.f) {
				float x = (eff < l.r) ? eff * l.invR : (1.f - eff) * l.invF;
				float v = x * a / (1.f - k * x);      // courbe log/lin/exp, f(0)=0, f(1)=1
				w += l.wTri * (2.f * v - 1.f);
			}
			if (l.wSine > 0.f) {
				float p = eff + 0.75f;                // -cos : demarre au minimum, pic a 0.5
				if (p >= 1.f) p -= 1.f;
				w += l.wSine * parabolicSin(p);
			}
			if (l.wRand > 0.f) {
				float sm = eff * eff * (3.f - 2.f * eff);
				float cur = l.rPrev + (l.rNext - l.rPrev) * sm;
				l.rCur = cur;
				w += l.wRand * cur;
			}

			float y = l.amp * w + l.ofs;              // |amp*w| <= 5, |ofs| <= 5 -> jamais hors +/-10 V
			outputs[i * 2].setVoltage(y);
			outputs[i * 2 + 1].setVoltage(-y);
		}
	}
};


struct LfoFriendsWidget : ModuleWidget {
	LfoFriendsWidget(LfoFriends* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/LfoFriends.svg")));   // 162.56 x 128.5 mm (32 HP)

		// ---- globaux (coordonnees en mm, identiques au SVG) ----
		const float gy = 24.5f;
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(27.56f, gy)), module, LfoFriends::CLOCK_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(40.56f, gy)), module, LfoFriends::RESET_INPUT));

		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(56.56f, gy)), module, LfoFriends::FREQ_CV_INPUT));
		addParam(createParamCentered<Trimpot>(mm2px(Vec(69.56f, gy)), module, LfoFriends::FREQ_ATT_PARAM));

		addParam(createParamCentered<RoundSmallBlackKnob>(mm2px(Vec(85.56f, gy)), module, LfoFriends::CURVE_PARAM));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(98.56f, gy)), module, LfoFriends::CURVE_CV_INPUT));
		addParam(createParamCentered<Trimpot>(mm2px(Vec(111.56f, gy)), module, LfoFriends::CURVE_ATT_PARAM));

		addParam(createParamCentered<RoundSmallBlackKnob>(mm2px(Vec(127.56f, gy)), module, LfoFriends::PHASE_PARAM));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(140.56f, gy)), module, LfoFriends::PHASE_CV_INPUT));
		addParam(createParamCentered<Trimpot>(mm2px(Vec(153.56f, gy)), module, LfoFriends::PHASE_ATT_PARAM));

		// ---- 8 LFO (colonnes de 18 mm, premiere colonne a x = 27.56f) ----
		const float knobY[4] = {54.0f, 66.5f, 79.0f, 91.5f};   // wave, freq, offset, level
		for (int i = 0; i < NUM_LFO; i++) {
			float x = 27.56f + 18.f * (float)i;
			int b = LfoFriends::LFO_PARAM_START + i * PARAMS_PER_LFO;
			for (int j = 0; j < 4; j++)
				addParam(createParamCentered<RoundSmallBlackKnob>(mm2px(Vec(x, knobY[j])), module, b + j));
			addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(x, 108.5f)), module, i * 2));
			addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(x, 120.5f)), module, i * 2 + 1));
		}
	}
};


Model* modelLfoFriends = createModel<LfoFriends, LfoFriendsWidget>("LfoFriends");
