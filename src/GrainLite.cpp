// GrainLite - synthèse granulaire mono-piste, sortie stéréo, pour VCV Rack 2 / 4ms MetaModule
// Squelette v0.1 : tout est fonctionnel sur le papier, mais à compiler, tester et profiler.
//
// Règles MetaModule respectées :
//  - aucune allocation dans process() (tout est alloué dans le constructeur)
//  - aucun fichier, thread, widget custom, ni dataToJson
//  - pas de random:: ni std::rand : PRNG xorshift32 maison
//  - fonctions coûteuses (exp2, cos, sin) uniquement au lancement d'un grain ou au control rate

#include "plugin.hpp"
#include <array>
#include <vector>
#include <cmath>
#include <algorithm>

namespace {

// ---- Constantes de compilation (leviers de réglage CPU) ----------------------------
constexpr int   NUM_GRAINS     = 12;          // 12 -> 8 -> 6 si le CPU est trop chargé
constexpr int   CONTROL_DIV    = 16;          // control rate = SR / 16 (essayer 32 ou 64)
constexpr int   BUF_BITS       = 19;          // 2^19 = 524288 samples = ~10.9 s @ 48 kHz (2 Mo en float)
constexpr int   BUF_SIZE       = 1 << BUF_BITS;
constexpr int   BUF_MASK       = BUF_SIZE - 1;
constexpr float MAX_WINDOW_S   = 8.f;         // fenêtre / enregistrement max, en secondes
constexpr int   MIN_SAMPLE_LEN = 1024;        // en dessous, le mode SAMPLE reste muet
constexpr float GUARD          = 64.f;        // marge de sécurité à la tête d'écriture (samples)
constexpr float TIMING_JITTER  = 0.25f;       // jitter de l'intervalle d'émission (0..1)
constexpr float MAX_SPAN       = float(BUF_SIZE / 2); // étendue source max d'un grain (samples)
constexpr float HALF_PI        = 1.57079632679f;

// Mapping exponentiel 0..1 -> lo..hi
inline float expMap(float x, float lo, float hi) {
	return lo * std::exp2(x * std::log2(hi / lo));
}

// Soft clip rationnel (approx. tanh), entrée/sortie en volts, plafond ~ +/-5 V
inline float softClip(float v) {
	float n = std::fmax(-3.f, std::fmin(3.f, v * 0.2f));
	float n2 = n * n;
	return 5.f * n * (27.f + n2) / (27.f + 9.f * n2);
}

struct Grain {
	bool  active  = false;
	bool  reverse = false;
	int   base    = 0;          // index de départ dans le buffer (entier => pas de perte de précision)
	int   wrapLen = BUF_SIZE;   // longueur de la région lue (BUF_SIZE en LIVE, recLen en SAMPLE)
	float t       = 0.f;        // position relative accumulée dans la source (samples, >= 0)
	float ratio   = 1.f;        // incrément de lecture (pitch)
	float span    = 0.f;        // étendue source totale parcourue = len * ratio
	float phase   = 0.f;        // phase d'enveloppe 0..1
	float envInc  = 0.f;        // 1 / len
	float invFade = 2.f;        // 1 / fraction de fade (forme de l'enveloppe)
	float gL      = 0.707f;
	float gR      = 0.707f;
};

} // namespace

struct GrainLite : Module {
	enum ParamId {
		POSITION_PARAM, SIZE_PARAM, DENSITY_PARAM, PITCH_PARAM,
		SCATTER_PARAM, PITCH_RND_PARAM, REVERSE_PARAM, SHAPE_PARAM,
		WINDOW_PARAM, SPREAD_PARAM, MIX_PARAM, MODE_PARAM,
		FREEZE_PARAM, REC_PARAM,
		POS_ATT_PARAM, SIZE_ATT_PARAM, DENS_ATT_PARAM,
		PARAMS_LEN
	};
	enum InputId {
		AUDIO_INPUT, POS_CV_INPUT, SIZE_CV_INPUT, DENS_CV_INPUT,
		VOCT_INPUT, TRIG_INPUT, FREEZE_INPUT, REC_INPUT,
		INPUTS_LEN
	};
	enum OutputId { OUT_L_OUTPUT, OUT_R_OUTPUT, OUTPUTS_LEN };
	enum LightId  { REC_LIGHT, FREEZE_LIGHT, GRAIN_LIGHT, LIGHTS_LEN };

	// ---- État ----
	std::vector<float>             buf;
	std::array<Grain, NUM_GRAINS>  grains;

	int   head        = 0;      // prochain index d'écriture (LIVE)
	int   recPos      = 0;      // curseur d'enregistrement (SAMPLE)
	int   recLen      = 0;      // longueur enregistrée (SAMPLE)
	bool  recActive   = false;
	bool  sampleMode  = false;
	bool  frozen      = false;
	int   ctrlCounter = 0;
	int   activeCount = 0;
	float emitPhase     = 0.f;
	float emitThreshold = 1.f;
	uint32_t rng      = 0x1234ABCDu;

	dsp::SchmittTrigger trigSchmitt;

	// Valeurs calculées au control rate
	float sampleRate   = 48000.f;
	float position     = 0.5f;
	float scatter      = 0.f;
	float pitchVolts   = 0.f;
	float pitchRnd     = 0.f;
	float reverseProb  = 0.f;
	float invFade      = 2.f;
	float spread       = 0.f;
	float mix          = 1.f;
	float densityRate  = 10.f / 48000.f;  // grains / sample
	float lenSamples   = 4800.f;
	float windowSamples = 48000.f;
	float outGain      = 1.f;
	int   maxRec       = BUF_SIZE;

	GrainLite() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);

		configParam(POSITION_PARAM, 0.f, 1.f, 0.5f, "Position", "%", 0.f, 100.f);
		// Exponentiels : valeur affichée = multiplier * base^param
		configParam(SIZE_PARAM,    0.f, 1.f, 0.4f, "Grain size", " ms", 200.f, 5.f);     // 5 ms .. 1 s
		configParam(DENSITY_PARAM, 0.f, 1.f, 0.5f, "Density", " grains/s", 100.f, 1.f);  // 1 .. 100
		configParam(PITCH_PARAM,  -24.f, 24.f, 0.f, "Pitch", " st");
		configParam(SCATTER_PARAM,  0.f, 1.f, 0.f, "Position scatter", "%", 0.f, 100.f);
		configParam(PITCH_RND_PARAM, 0.f, 1.f, 0.f, "Pitch random", " oct");
		configParam(REVERSE_PARAM,  0.f, 1.f, 0.f, "Reverse probability", "%", 0.f, 100.f);
		configParam(SHAPE_PARAM,    0.f, 1.f, 0.3f, "Envelope shape (bell -> flat)", "%", 0.f, 100.f);
		configParam(WINDOW_PARAM,   0.f, 1.f, 0.6f, "Live window", " ms", 160.f, 50.f);  // 50 ms .. 8 s
		configParam(SPREAD_PARAM,   0.f, 1.f, 0.5f, "Stereo spread", "%", 0.f, 100.f);
		configParam(MIX_PARAM,      0.f, 1.f, 1.f, "Dry/wet", "%", 0.f, 100.f);
		configSwitch(MODE_PARAM,    0.f, 1.f, 0.f, "Mode", {"Live", "Sample"});
		configSwitch(FREEZE_PARAM,  0.f, 1.f, 0.f, "Freeze (live)", {"Off", "On"});
		configSwitch(REC_PARAM,     0.f, 1.f, 0.f, "Record (sample)", {"Off", "On"});
		configParam(POS_ATT_PARAM,  -1.f, 1.f, 1.f, "Position CV amount", "%", 0.f, 100.f);
		configParam(SIZE_ATT_PARAM, -1.f, 1.f, 1.f, "Size CV amount", "%", 0.f, 100.f);
		configParam(DENS_ATT_PARAM, -1.f, 1.f, 1.f, "Density CV amount", "%", 0.f, 100.f);

		configInput(AUDIO_INPUT, "Audio");
		configInput(POS_CV_INPUT, "Position CV");
		configInput(SIZE_CV_INPUT, "Size CV");
		configInput(DENS_CV_INPUT, "Density CV");
		configInput(VOCT_INPUT, "V/Oct");
		configInput(TRIG_INPUT, "Grain trigger");
		configInput(FREEZE_INPUT, "Freeze gate");
		configInput(REC_INPUT, "Record gate");
		configOutput(OUT_L_OUTPUT, "Left");
		configOutput(OUT_R_OUTPUT, "Right");

		// Seule allocation : ici, jamais dans process()
		buf.assign(BUF_SIZE, 0.f);
		onSampleRateChange();
	}

	void onSampleRateChange() override {
		sampleRate = APP->engine->getSampleRate();
		maxRec = std::min(BUF_SIZE, int(MAX_WINDOW_S * sampleRate));
		ctrlCounter = 0;
	}

	void onReset() override {
		std::fill(buf.begin(), buf.end(), 0.f);
		for (auto& g : grains) g.active = false;
		activeCount = 0;
		head = recPos = recLen = 0;
		recActive = false;
	}

	// ---- PRNG xorshift32 ----
	inline float rnd01() {
		rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
		return float(rng >> 8) * (1.f / 16777216.f);
	}
	inline float rndBi() { return 2.f * rnd01() - 1.f; }

	// ---- Control rate : lecture des knobs/CV et calculs "chers" ----
	void updateControl() {
		sampleMode = params[MODE_PARAM].getValue() > 0.5f;

		bool freezeNow = params[FREEZE_PARAM].getValue() > 0.5f
		              || inputs[FREEZE_INPUT].getVoltage() >= 1.f;
		frozen = freezeNow && !sampleMode;

		bool recNow = (params[REC_PARAM].getValue() > 0.5f
		            || inputs[REC_INPUT].getVoltage() >= 1.f) && sampleMode;
		if (recNow && !recActive) {   // front montant : on repart de zéro
			recPos = 0;
			recLen = 0;
		}
		recActive = recNow;

		float posN = params[POSITION_PARAM].getValue()
		           + inputs[POS_CV_INPUT].getVoltage() * 0.1f * params[POS_ATT_PARAM].getValue();
		position = clamp(posN, 0.f, 1.f);

		float sizeN = clamp(params[SIZE_PARAM].getValue()
		           + inputs[SIZE_CV_INPUT].getVoltage() * 0.1f * params[SIZE_ATT_PARAM].getValue(), 0.f, 1.f);
		lenSamples = std::fmax(16.f, expMap(sizeN, 0.005f, 1.f) * sampleRate);

		float densN = clamp(params[DENSITY_PARAM].getValue()
		           + inputs[DENS_CV_INPUT].getVoltage() * 0.1f * params[DENS_ATT_PARAM].getValue(), 0.f, 1.f);
		float densHz = expMap(densN, 1.f, 100.f);
		densityRate = densHz / sampleRate;

		// Normalisation du gain selon le recouvrement moyen des grains
		float overlap = std::fmin(densityRate * lenSamples, float(NUM_GRAINS));
		outGain = 1.f / std::sqrt(std::fmax(1.f, overlap));

		float maxWin = std::fmin(MAX_WINDOW_S * sampleRate, float(BUF_SIZE - 2048));
		windowSamples = std::fmin(expMap(params[WINDOW_PARAM].getValue(), 0.05f, MAX_WINDOW_S) * sampleRate, maxWin);

		pitchVolts  = params[PITCH_PARAM].getValue() * (1.f / 12.f) + inputs[VOCT_INPUT].getVoltage();
		pitchRnd    = params[PITCH_RND_PARAM].getValue();
		scatter     = params[SCATTER_PARAM].getValue();
		reverseProb = params[REVERSE_PARAM].getValue();
		spread      = params[SPREAD_PARAM].getValue();
		mix         = params[MIX_PARAM].getValue();

		// SHAPE : fraction de fade de 0.5 (cloche) à 0.02 (quasi rectangulaire)
		float fade = 0.5f + (0.02f - 0.5f) * params[SHAPE_PARAM].getValue();
		invFade = 1.f / fade;

		lights[REC_LIGHT].setBrightness(recActive ? 1.f : 0.f);
		lights[FREEZE_LIGHT].setBrightness(frozen ? 1.f : 0.f);
		lights[GRAIN_LIGHT].setBrightness(float(activeCount) * (1.f / NUM_GRAINS));
	}

	// ---- Lancement d'un grain (appelé rarement : on peut se permettre exp2/cos/sin) ----
	void launchGrain() {
		Grain* g = nullptr;
		for (auto& c : grains) {
			if (!c.active) { g = &c; break; }
		}
		if (!g) return;  // pas de vol de voix : l'émission est simplement ignorée

		float len   = lenSamples;
		float ratio = std::exp2(pitchVolts + rndBi() * pitchRnd);
		float span  = len * ratio;
		if (span > MAX_SPAN) { span = MAX_SPAN; ratio = span / len; }
		bool rev = rnd01() < reverseProb;

		int base, wrapLen;
		if (sampleMode) {
			wrapLen = recLen;
			float p = clamp(position + rndBi() * scatter * 0.5f, 0.f, 1.f);
			base = int(p * float(recLen));
			if (base >= recLen) base = recLen - 1;
		}
		else {
			wrapLen = BUF_SIZE;
			float back = (1.f - position) * windowSamples
			           + rndBi() * scatter * 0.5f * windowSamples;
			back = clamp(back, 0.f, windowSamples);
			// Distance minimale à la tête d'écriture pour éviter le franchissement (clic)
			float minBack = (frozen || rev) ? span : std::fmax(span - len, 0.f);
			minBack += GUARD;
			if (back < minBack) back = minBack;
			if (back > float(BUF_SIZE - 2)) back = float(BUF_SIZE - 2);
			base = (head - int(back)) & BUF_MASK;
		}

		// Pan équi-puissance, largeur pilotée par SPREAD
		float pan = 0.5f + rndBi() * 0.5f * spread;
		float ang = pan * HALF_PI;

		g->active  = true;
		g->reverse = rev;
		g->base    = base;
		g->wrapLen = wrapLen;
		g->t       = 0.f;
		g->ratio   = ratio;
		g->span    = span;
		g->phase   = 0.f;
		g->envInc  = 1.f / len;
		g->invFade = invFade;
		g->gL      = std::cos(ang);
		g->gR      = std::sin(ang);
		activeCount++;
	}

	// ---- Boucle audio ----
	void process(const ProcessArgs& args) override {
		if (--ctrlCounter <= 0) {
			ctrlCounter = CONTROL_DIV;
			updateControl();
		}

		const float in = inputs[AUDIO_INPUT].getVoltage();

		// Écriture du buffer
		if (sampleMode) {
			if (recActive && recPos < maxRec) {
				buf[recPos++] = in;
				recLen = recPos;
			}
		}
		else if (!frozen) {
			buf[head] = in;
			head = (head + 1) & BUF_MASK;
		}

		// Émission des grains
		const bool canPlay = sampleMode ? (!recActive && recLen >= MIN_SAMPLE_LEN) : true;
		if (inputs[TRIG_INPUT].isConnected()) {
			if (trigSchmitt.process(inputs[TRIG_INPUT].getVoltage(), 0.1f, 2.f) && canPlay)
				launchGrain();
		}
		else {
			emitPhase += densityRate;
			if (emitPhase >= emitThreshold) {
				emitPhase -= emitThreshold;
				emitThreshold = 1.f + TIMING_JITTER * rndBi();
				if (canPlay) launchGrain();
			}
		}

		// Lecture des grains actifs
		float wl = 0.f, wr = 0.f;
		const float* b = buf.data();
		for (int i = 0; i < NUM_GRAINS; i++) {
			Grain& g = grains[i];
			if (!g.active) continue;

			float off = g.reverse ? (g.span - g.t) : g.t;
			off = std::fmax(off, 0.f);
			int   io = int(off);
			float fr = off - float(io);

			int i0 = g.base + io;
			if (i0 >= g.wrapLen) i0 %= g.wrapLen;
			int i1 = i0 + 1;
			if (i1 >= g.wrapLen) i1 = 0;

			float s = b[i0] + (b[i1] - b[i0]) * fr;

			// Enveloppe : smoothstep des deux côtés, largeur de fade réglée par SHAPE
			float p = g.phase;
			float x = std::fmin(std::fmin(p, 1.f - p) * g.invFade, 1.f);
			s *= x * x * (3.f - 2.f * x);

			wl += s * g.gL;
			wr += s * g.gR;

			g.t     += g.ratio;
			g.phase += g.envInc;
			if (g.phase >= 1.f) {
				g.active = false;
				activeCount--;
			}
		}

		wl = softClip(wl * outGain);
		wr = softClip(wr * outGain);

		const float dry = 1.f - mix;
		outputs[OUT_L_OUTPUT].setVoltage(in * dry + wl * mix);
		outputs[OUT_R_OUTPUT].setVoltage(in * dry + wr * mix);
	}
};


struct GrainLiteWidget : ModuleWidget {
	GrainLiteWidget(GrainLite* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/GrainLite.svg")));  // 22 HP

		// Bloc GENERE par gen_panel.py : positions identiques aux cercles du layer "components".
		// Ne pas modifier à la main : relancer le script.
		addChild(createLightCentered<SmallLight<GreenLight>>(mm2px(Vec(105.16f, 7.0f)), module, GrainLite::GRAIN_LIGHT));
		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(9.31f, 24.50f)), module, GrainLite::POSITION_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(27.94f, 24.50f)), module, GrainLite::SIZE_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(46.57f, 24.50f)), module, GrainLite::DENSITY_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(65.19f, 24.50f)), module, GrainLite::PITCH_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(83.82f, 24.50f)), module, GrainLite::SCATTER_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(102.45f, 24.50f)), module, GrainLite::PITCH_RND_PARAM));
		addParam(createParamCentered<RoundSmallBlackKnob>(mm2px(Vec(9.31f, 49.00f)), module, GrainLite::REVERSE_PARAM));
		addParam(createParamCentered<RoundSmallBlackKnob>(mm2px(Vec(27.94f, 49.00f)), module, GrainLite::SHAPE_PARAM));
		addParam(createParamCentered<RoundSmallBlackKnob>(mm2px(Vec(46.57f, 49.00f)), module, GrainLite::WINDOW_PARAM));
		addParam(createParamCentered<RoundSmallBlackKnob>(mm2px(Vec(65.19f, 49.00f)), module, GrainLite::SPREAD_PARAM));
		addParam(createParamCentered<RoundSmallBlackKnob>(mm2px(Vec(83.82f, 49.00f)), module, GrainLite::MIX_PARAM));
		addParam(createParamCentered<CKSS>(mm2px(Vec(102.45f, 49.00f)), module, GrainLite::MODE_PARAM));
		addParam(createParamCentered<RoundSmallBlackKnob>(mm2px(Vec(9.31f, 73.00f)), module, GrainLite::POS_ATT_PARAM));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(9.31f, 90.50f)), module, GrainLite::POS_CV_INPUT));
		addParam(createParamCentered<RoundSmallBlackKnob>(mm2px(Vec(27.94f, 73.00f)), module, GrainLite::SIZE_ATT_PARAM));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(27.94f, 90.50f)), module, GrainLite::SIZE_CV_INPUT));
		addParam(createParamCentered<RoundSmallBlackKnob>(mm2px(Vec(46.57f, 73.00f)), module, GrainLite::DENS_ATT_PARAM));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(46.57f, 90.50f)), module, GrainLite::DENS_CV_INPUT));
		addParam(createLightParamCentered<VCVLightLatch<MediumSimpleLight<BlueLight>>>(mm2px(Vec(65.19f, 73.00f)), module, GrainLite::FREEZE_PARAM, GrainLite::FREEZE_LIGHT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(65.19f, 90.50f)), module, GrainLite::FREEZE_INPUT));
		addParam(createLightParamCentered<VCVLightLatch<MediumSimpleLight<RedLight>>>(mm2px(Vec(83.82f, 73.00f)), module, GrainLite::REC_PARAM, GrainLite::REC_LIGHT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(83.82f, 90.50f)), module, GrainLite::REC_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(102.45f, 90.50f)), module, GrainLite::VOCT_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(9.31f, 113.00f)), module, GrainLite::AUDIO_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(27.94f, 113.00f)), module, GrainLite::TRIG_INPUT));
		addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(83.82f, 113.00f)), module, GrainLite::OUT_L_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(102.45f, 113.00f)), module, GrainLite::OUT_R_OUTPUT));
	}
};

Model* modelGrainLite = createModel<GrainLite, GrainLiteWidget>("GrainLite");
