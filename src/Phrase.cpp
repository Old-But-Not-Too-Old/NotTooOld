// Phrase Lab - "Phrase": musical melody + rhythm phrase generator.
// C++11, only standard Rack widgets / lights (no custom drawing) for 4ms MetaModule compatibility.
#include "plugin.hpp"
#include "PhraseEngine.hpp"
#include "PanelLayout.hpp"
#include <cmath>

namespace {

// Rack tooltip helper: shows a MIDI note number as a note name (C1..C8)
struct NoteQuantity : ParamQuantity {
	std::string getDisplayValueString() override {
		int m = (int) std::round(getValue());
		return string::f("%s%d", pe::ROOT_NAMES[((m % 12) + 12) % 12], m / 12 - 1);
	}
};

// 7-segment masks, bit0 = a ... bit6 = g
const uint8_t SEG_MASK[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};

}   // namespace


struct PhraseModule : Module {
	enum ParamId {
		BPM_PARAM, BARS_PARAM,
		GEN_NOTES_PARAM, GEN_RHYTHM_PARAM, GEN_BOTH_PARAM, MODE_PARAM,
		ROOT_PARAM, SCALE_PARAM,
		MIN_PARAM, MIN_ATT_PARAM, MAX_PARAM, MAX_ATT_PARAM, EVOLVE_PARAM, EVOLVE_ATT_PARAM,
		TERNARY_PARAM, CROSS_PARAM, VARY_PARAM, LEGATO_PARAM, SKIP_PARAM, SKIP_ATT_PARAM,
		HUMAN_PARAM, FREEZE_PARAM, BAR_PREV_PARAM, BAR_NEXT_PARAM,
		PARAMS_LEN
	};
	enum InputId {
		TEMPO_INPUT, RESET_INPUT,
		GEN_NOTES_INPUT, GEN_RHYTHM_INPUT, GEN_BOTH_INPUT,
		MIN_CV_INPUT, MAX_CV_INPUT, EVOLVE_CV_INPUT, SKIP_CV_INPUT,
		TRANSPOSE_INPUT,
		INPUTS_LEN
	};
	enum OutputId {
		PITCH_OUTPUT, GATE_OUTPUT, DOWN_OUTPUT, EOL_OUTPUT, TEMPO_OUTPUT,
		OUTPUTS_LEN
	};
	enum LightId {
		BEAT_LIGHT,
		ROOT_LIGHT,                         // 12
		SCALE_LIGHT = ROOT_LIGHT + 12,      // 24
		BARS_LIGHT = SCALE_LIGHT + 24,      // 8
		BPM_LIGHT = BARS_LIGHT + 8,         // 3 digits x 7 segments x 2 lights
		BAR_PLAY_LIGHT = BPM_LIGHT + 42,    // 8: bar currently playing
		FREEZE_LIGHT = BAR_PLAY_LIGHT + 8,
		LIGHTS_LEN = FREEZE_LIGHT + 1
	};

	// ---- phrase + the parameters it was generated with (saved in the patch)
	pe::Phrase phrase;
	pe::MelodyParams melSnap;
	pe::RhythmParams rhySnap;
	pe::MelodyParams applied;   // root/scale/range currently used for playback
	float stepDelay = 0.f;      // humanize: delay of the next step (seconds)
	uint32_t melSeed = 1, rhySeed = 1;
	pe::Rng rng;
	uint8_t pendNotes = 0, pendRhythm = 0;   // pending regeneration: bit i = bar i, 0xFF = whole phrase
	int nextBar = 0;                         // Freeze: bar that will loop from the next bar boundary on

	// ---- triggers
	dsp::SchmittTrigger tempoTrig, resetTrig, freezeTrig, prevTrig, nextTrig, btnTrig[3], inTrig[3];
	dsp::PulseGenerator tempoPulse, eolPulse, ledPulse;
	dsp::ClockDivider lightDiv;

	// ---- transport state
	float period = 0.5f;        // seconds per quarter note
	float beatTime = 0.f;       // seconds since the last beat
	bool periodValid = false;   // slave: a tempo interval has been measured
	bool waiting = true;        // slave: no (recent) clock
	int beat = 3, bar = 7;      // positions; start on "last beat of last bar" so the first beat wraps to 0
	int sub = 4;                // next sub-step of the current beat to fire (>= steps per beat = none pending)
	bool firstInBar = true;
	bool started = false;       // at least one beat has been played since load / reset
	bool frozen = false;        // Freeze: keep looping on the current bar

	// ---- outputs state
	float pitchV = 0.f, downV = 0.f;
	bool gate = false;
	float gateTime = 0.f;

	PhraseModule() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);

		configParam(BPM_PARAM, 30.f, 300.f, 120.f, "Tempo (internal master)", " BPM");
		paramQuantities[BPM_PARAM]->snapEnabled = true;
		configParam(BARS_PARAM, 1.f, 8.f, 4.f, "Loop length", " bars");
		paramQuantities[BARS_PARAM]->snapEnabled = true;

		configButton(GEN_NOTES_PARAM, "Regenerate notes");
		configButton(GEN_RHYTHM_PARAM, "Regenerate rhythm");
		configButton(GEN_BOTH_PARAM, "Regenerate notes + rhythm");
		configButton(FREEZE_PARAM, "Freeze: loop the current bar");
		configButton(BAR_PREV_PARAM, "Freeze: previous bar");
		configButton(BAR_NEXT_PARAM, "Freeze: next bar");
		configSwitch(MODE_PARAM, 0.f, 1.f, 0.f, "Regeneration", {"At next loop", "Immediately"});

		std::vector<std::string> roots, scales;
		for (int i = 0; i < 12; i++) roots.push_back(pe::ROOT_NAMES[i]);
		for (int i = 0; i < pe::NUM_SCALES; i++) scales.push_back(pe::SCALES[i].name);
		configSwitch(ROOT_PARAM, 0.f, 11.f, 0.f, "Root note", roots);
		configSwitch(SCALE_PARAM, 0.f, (float)(pe::NUM_SCALES - 1), 0.f, "Scale", scales);

		configParam<NoteQuantity>(MIN_PARAM, 24.f, 108.f, 48.f, "Lowest note");
		configParam<NoteQuantity>(MAX_PARAM, 24.f, 108.f, 72.f, "Highest note");
		paramQuantities[MIN_PARAM]->snapEnabled = true;
		paramQuantities[MAX_PARAM]->snapEnabled = true;
		configParam(MIN_ATT_PARAM, -1.f, 1.f, 0.f, "Lowest note CV amount", "%", 0.f, 100.f);
		configParam(MAX_ATT_PARAM, -1.f, 1.f, 0.f, "Highest note CV amount", "%", 0.f, 100.f);
		configParam(EVOLVE_PARAM, 0.f, 1.f, 0.f, "Melody evolution", "%", 0.f, 100.f);
		configParam(EVOLVE_ATT_PARAM, -1.f, 1.f, 0.f, "Evolution CV amount", "%", 0.f, 100.f);

		configSwitch(TERNARY_PARAM, 0.f, 1.f, 0.f, "Base time feel", {"Binary", "Ternary"});
		configParam(CROSS_PARAM, 0.f, 1.f, 0.f, "Other-feel bars", "%", 0.f, 100.f);
		configParam(VARY_PARAM, 0.f, 1.f, 0.f, "Rhythm change between bars", "%", 0.f, 100.f);
		configParam(LEGATO_PARAM, 0.f, 1.f, 0.5f, "Legato (gate length)", "%", 0.f, 100.f);
		configParam(SKIP_PARAM, 0.f, 1.f, 0.f, "Skip notes", "%", 0.f, 100.f);
		configParam(SKIP_ATT_PARAM, -1.f, 1.f, 0.f, "Skip CV amount", "%", 0.f, 100.f);
		configParam(HUMAN_PARAM, 0.f, 1.f, 0.f, "Humanize (timing + gate length)", "%", 0.f, 100.f);

		configInput(TEMPO_INPUT, "Tempo (one trig per quarter note)");
		configInput(RESET_INPUT, "Reset");
		configInput(GEN_NOTES_INPUT, "Regenerate notes");
		configInput(GEN_RHYTHM_INPUT, "Regenerate rhythm");
		configInput(GEN_BOTH_INPUT, "Regenerate notes + rhythm");
		configInput(MIN_CV_INPUT, "Lowest note CV (1 V = 1 octave)");
		configInput(MAX_CV_INPUT, "Highest note CV (1 V = 1 octave)");
		configInput(EVOLVE_CV_INPUT, "Evolution CV (0-10 V)");
		configInput(SKIP_CV_INPUT, "Skip CV (0-10 V)");
		configInput(TRANSPOSE_INPUT, "Transpose (1 V/oct, stays in scale)");

		configOutput(PITCH_OUTPUT, "Pitch (1 V/oct, C4 = 0 V)");
		configOutput(GATE_OUTPUT, "Gate");
		configOutput(DOWN_OUTPUT, "Pitch of the first note of each bar");
		configOutput(EOL_OUTPUT, "End of loop trig");
		configOutput(TEMPO_OUTPUT, "Tempo (trig per quarter note)");

		lightDiv.setDivision(512);
		rng.seed(random::u32());
		generate(true, true);
	}

	void onReset() override {
		pendNotes = pendRhythm = 0;
		nextBar = 0;
		beat = 3; bar = 7; sub = 4;
		beatTime = 0.f;
		gate = false;
		started = false;
		frozen = false;
		generate(true, true);
	}

	// ------------------------------------------------------------------ parameter helpers
	int getBars() {
		return pe::clampi((int) std::round(params[BARS_PARAM].getValue()), 1, 8);
	}
	float getEvolve() {
		float v = params[EVOLVE_PARAM].getValue() + inputs[EVOLVE_CV_INPUT].getVoltage() * params[EVOLVE_ATT_PARAM].getValue() * 0.1f;
		return clamp(v, 0.f, 1.f);
	}
	float getSkip() {
		float v = params[SKIP_PARAM].getValue() + inputs[SKIP_CV_INPUT].getVoltage() * params[SKIP_ATT_PARAM].getValue() * 0.1f;
		return clamp(v, 0.f, 1.f);
	}

	pe::MelodyParams readMelodyParams() {
		pe::MelodyParams mp;
		mp.root = (int) std::round(params[ROOT_PARAM].getValue());
		mp.scale = (int) std::round(params[SCALE_PARAM].getValue());
		float lo = params[MIN_PARAM].getValue() + inputs[MIN_CV_INPUT].getVoltage() * params[MIN_ATT_PARAM].getValue() * 12.f;
		float hi = params[MAX_PARAM].getValue() + inputs[MAX_CV_INPUT].getVoltage() * params[MAX_ATT_PARAM].getValue() * 12.f;
		int l = pe::clampi((int) std::round(lo), 0, 127);
		int h = pe::clampi((int) std::round(hi), 0, 127);
		if (l > h) { int t = l; l = h; h = t; }        // swapped limits are repaired
		if (h - l < 12) {                               // at least one octave of material
			h = l + 12;
			if (h > 127) { h = 127; l = 115; }
		}
		mp.lo = l;
		mp.hi = h;
		mp.bars = getBars();
		return mp;
	}

	pe::RhythmParams readRhythmParams() {
		pe::RhythmParams rp;
		rp.ternary = params[TERNARY_PARAM].getValue() > 0.5f;
		rp.cross = params[CROSS_PARAM].getValue();
		rp.vary = params[VARY_PARAM].getValue();
		return rp;
	}

	// ------------------------------------------------------------------ generation
	void generate(bool notes, bool rhythm) {
		if (notes) {
			melSnap = readMelodyParams();
			melSeed = rng.next();
			pe::generateMelody(phrase, melSnap, melSeed);
			applied = melSnap;
		}
		if (rhythm) {
			rhySnap = readRhythmParams();
			rhySeed = rng.next();
			pe::generateRhythm(phrase, rhySnap, rhySeed);
		}
	}

	// Freeze: regenerate only the frozen bar (notes and / or rhythm)
	void generateBar(int m, bool notes, bool rhythm) {
		if (notes) pe::regenMelodyBar(phrase, melSnap, rng.next(), m);
		if (rhythm) pe::regenRhythmBar(phrase, readRhythmParams(), rng.next(), m);
	}

	void requestGenerate(bool notes, bool rhythm) {
		const int m = pe::clampi(nextBar, 0, 7);
		const uint8_t bit = frozen ? (uint8_t)(1u << m) : (uint8_t) 0xFF;
		if (params[MODE_PARAM].getValue() > 0.5f) {
			if (frozen) generateBar(m, notes, rhythm);
			else generate(notes, rhythm);
		}
		else {
			if (notes) pendNotes |= bit;
			if (rhythm) pendRhythm |= bit;
		}
	}

	// ------------------------------------------------------------------ transport
	// pending regeneration and (LOOP mode) root / scale / range changes take effect here
	void applyPending() {
		const bool allN = (pendNotes == 0xFF), allR = (pendRhythm == 0xFF);
		if (allN || allR) generate(allN, allR);
		for (int m = 0; m < 8; m++) {
			const bool n = !allN && ((pendNotes >> m) & 1);
			const bool r = !allR && ((pendRhythm >> m) & 1);
			if (n || r) generateBar(m, n, r);
		}
		pendNotes = pendRhythm = 0;
		applied = readMelodyParams();
	}

	void loopStart() {
		applyPending();
		eolPulse.trigger(0.01f);
	}

	// Humanize: each step may start a little late (strong beats stay tighter). The delay is always
	// < 0.35 of a step, so the order and the grid of the steps are preserved.
	float humanDelay(int s, int spb) {
		const float h = params[HUMAN_PARAM].getValue();
		if (h <= 0.f) return 0.f;
		const int idx = beat * spb + s;
		const float strength = (pe::stepPriority(phrase.ternary[bar & 7], idx) == 0) ? 0.25f : 1.f;
		return rng.uni() * 0.35f * h * strength * (period / (float) spb);
	}

	void doBeat() {
		const bool wasStarted = started;
		started = true;
		beat++;
		if (beat >= 4) {
			beat = 0;
			if (frozen && wasStarted) {
				bar = pe::clampi(nextBar, 0, 7);   // repeat the bar, or the one chosen with - / +
				applyPending();                   // no end-of-loop trig while frozen
			}
			else {
				bar++;
				if (bar >= getBars()) {
					bar = 0;
					loopStart();
				}
			}
			firstInBar = true;
		}
		sub = 0;
		stepDelay = humanDelay(0, stepsPerBeat(phrase.ternary[bar & 7]));
		tempoPulse.trigger(0.01f);
		ledPulse.trigger(0.05f);
	}

	static int stepsPerBeat(bool ternary) { return ternary ? 3 : 4; }

	void fireStep(int s, int spb) {
		const int m = bar & 7;
		const int idx = beat * spb + s;
		if (!((phrase.hit[m] >> idx) & 1)) return;

		// "skip": most expendable steps (weak positions, then random tie-break) disappear first
		const bool ter = phrase.ternary[m];
		float u = (pe::stepPriority(ter, idx) + phrase.skipR[m][idx] * 0.999f) / 5.f;
		if (u >= 1.f - getSkip()) return;

		const int slot = beat * 4 + s;
		int note = (phrase.evoR[m][slot] < getEvolve()) ? phrase.alt[m][slot] : phrase.note[m][slot];
		// live root / scale / range: immediately in NOW mode, at the next loop in LOOP mode
		if (params[MODE_PARAM].getValue() > 0.5f)
			applied = readMelodyParams();
		const int semis = pe::clampi((int) std::round(inputs[TRANSPOSE_INPUT].getVoltage() * 12.f), -60, 60);
		note = pe::adaptNote(note, melSnap, applied, semis);
		pitchV = ((float) note - 60.f) / 12.f;
		if (firstInBar) {
			downV = pitchV;
			firstInBar = false;
		}
		const float stepDur = period / (float) spb;
		const float leg = params[LEGATO_PARAM].getValue();
		if (leg >= 0.98f) {
			gateTime = stepDur * 1.05f;   // ~full: tied notes
		}
		else {
			const float h = params[HUMAN_PARAM].getValue();
			gateTime = stepDur * (0.1f + 0.9f * leg) * (1.f - 0.25f * h * rng.uni());
		}
		gate = true;
	}

	void process(const ProcessArgs& args) override {
		const float dt = args.sampleTime;

		// ---- regeneration requests (buttons + CV/gate inputs)
		bool t0 = btnTrig[0].process(params[GEN_NOTES_PARAM].getValue(), 0.1f, 0.9f);
		bool t1 = btnTrig[1].process(params[GEN_RHYTHM_PARAM].getValue(), 0.1f, 0.9f);
		bool t2 = btnTrig[2].process(params[GEN_BOTH_PARAM].getValue(), 0.1f, 0.9f);
		t0 = inTrig[0].process(inputs[GEN_NOTES_INPUT].getVoltage(), 0.1f, 2.f) || t0;
		t1 = inTrig[1].process(inputs[GEN_RHYTHM_INPUT].getVoltage(), 0.1f, 2.f) || t1;
		t2 = inTrig[2].process(inputs[GEN_BOTH_INPUT].getVoltage(), 0.1f, 2.f) || t2;
		if (t0 || t1 || t2)
			requestGenerate(t0 || t2, t1 || t2);

		// ---- freeze (toggle); only meaningful once the sequence is running
		if (freezeTrig.process(params[FREEZE_PARAM].getValue(), 0.1f, 0.9f) && started) {
			frozen = !frozen;
			nextBar = bar & 7;
		}
		const bool tPrev = prevTrig.process(params[BAR_PREV_PARAM].getValue(), 0.1f, 0.9f);
		const bool tNext = nextTrig.process(params[BAR_NEXT_PARAM].getValue(), 0.1f, 0.9f);
		if (frozen && (tPrev || tNext)) {   // - / + only work in Freeze; the new bar starts at the next bar boundary
			const int nm = getBars();
			const int b = pe::clampi(nextBar, 0, nm - 1);
			nextBar = (b + (tNext ? 1 : 0) - (tPrev ? 1 : 0) + nm) % nm;
		}

		// ---- clock: slave on TEMPO input if patched, otherwise internal master
		const bool slave = inputs[TEMPO_INPUT].isConnected();
		const bool reset = resetTrig.process(inputs[RESET_INPUT].getVoltage(), 0.1f, 2.f);
		if (reset) {
			beat = 3; bar = 7;   // the next beat wraps to bar 0, beat 0
			frozen = false;      // a reset always restarts from bar 1
			started = false;
			if (!slave) {
				doBeat();
				beatTime = 0.f;
			}
		}

		beatTime += dt;
		if (slave) {
			if (tempoTrig.process(inputs[TEMPO_INPUT].getVoltage(), 0.1f, 2.f)) {
				// Tempo = interval between two rising edges. The first measured interval is adopted at
				// once; a tempo change (> 8 %) is followed immediately; a steady clock is lightly smoothed.
				if (!waiting && beatTime > 0.02f && beatTime < 3.f) {
					if (!periodValid) {
						period = beatTime;
						periodValid = true;
					}
					else {
						const float err = std::fabs(beatTime - period) / period;
						period = (err > 0.08f) ? beatTime : period + (beatTime - period) * 0.4f;
					}
				}
				waiting = false;
				doBeat();
				beatTime = 0.f;
			}
			else if (!waiting && beatTime > 2.5f) {      // clock lost: stop and wait
				waiting = true;
				periodValid = false;
				gate = false;
			}
			if (!periodValid)
				period = 60.f / params[BPM_PARAM].getValue();
		}
		else {
			waiting = false;
			periodValid = false;
			period = 60.f / params[BPM_PARAM].getValue();
			if (beatTime >= period) {
				beatTime -= period;
				doBeat();
			}
		}

		// ---- sub-beat steps: 4 per beat (binary bars) or 3 per beat (ternary bars)
		if (!waiting) {
			const int spb = stepsPerBeat(phrase.ternary[bar & 7]);
			while (sub < spb && beatTime >= period * (float) sub / (float) spb + stepDelay) {
				fireStep(sub, spb);
				sub++;
				if (sub < spb) stepDelay = humanDelay(sub, spb);
			}
		}

		// ---- gate timing
		if (gate) {
			gateTime -= dt;
			if (gateTime <= 0.f) gate = false;
		}

		// ---- outputs
		outputs[PITCH_OUTPUT].setVoltage(pitchV);
		outputs[GATE_OUTPUT].setVoltage(gate ? 10.f : 0.f);
		outputs[DOWN_OUTPUT].setVoltage(downV);
		outputs[EOL_OUTPUT].setVoltage(eolPulse.process(dt) ? 10.f : 0.f);
		outputs[TEMPO_OUTPUT].setVoltage(tempoPulse.process(dt) ? 10.f : 0.f);
		lights[BEAT_LIGHT].setBrightness(ledPulse.process(dt) ? 1.f : 0.f);

		if (lightDiv.process())
			updateLights();
	}

	void updateLights() {
		const int root = (int) std::round(params[ROOT_PARAM].getValue());
		const int scale = (int) std::round(params[SCALE_PARAM].getValue());
		const int bars = getBars();
		for (int i = 0; i < 12; i++) lights[ROOT_LIGHT + i].setBrightness(i == root ? 1.f : 0.f);
		for (int i = 0; i < 24; i++) lights[SCALE_LIGHT + i].setBrightness(i == scale ? 1.f : 0.f);
		for (int i = 0; i < 8; i++) lights[BARS_LIGHT + i].setBrightness(i == bars - 1 ? 1.f : 0.f);

		const bool playing = started && !waiting;
		for (int i = 0; i < 8; i++) {
			float v = 0.f;
			if (playing && i == (bar & 7)) v = 1.f;
			else if (playing && frozen && i == nextBar) v = 0.25f;   // bar queued with - / +
			lights[BAR_PLAY_LIGHT + i].setBrightness(v);
		}
		lights[FREEZE_LIGHT].setBrightness(frozen ? 1.f : 0.f);

		// BPM display: measured tempo when synced, knob value when master
		int bpm = (int) std::round(60.f / period);
		bpm = pe::clampi(bpm, 0, 999);
		const int digit[3] = {bpm / 100, (bpm / 10) % 10, bpm % 10};
		for (int d = 0; d < 3; d++) {
			const bool blank = (d == 0 && bpm < 100);
			const uint8_t mask = blank ? 0 : SEG_MASK[digit[d]];
			for (int seg = 0; seg < 7; seg++) {
				const float v = ((mask >> seg) & 1) ? 1.f : 0.f;
				lights[BPM_LIGHT + d * 14 + seg * 2].setBrightness(v);
				lights[BPM_LIGHT + d * 14 + seg * 2 + 1].setBrightness(v);
			}
		}
	}

	// ------------------------------------------------------------------ patch save / load
	template <typename T>
	static json_t* toArr(const T* a, int n) {
		json_t* arr = json_array();
		for (int i = 0; i < n; i++) json_array_append_new(arr, json_integer((json_int_t) a[i]));
		return arr;
	}
	static json_t* floatsToArr(const float* a, int n) {
		json_t* arr = json_array();
		for (int i = 0; i < n; i++) json_array_append_new(arr, json_integer((json_int_t)(a[i] * 65535.f + 0.5f)));
		return arr;
	}
	static bool getInts(json_t* root, const char* key, int n, int* out) {
		json_t* a = json_object_get(root, key);
		if (!a || !json_is_array(a) || (int) json_array_size(a) != n) return false;
		for (int i = 0; i < n; i++) out[i] = (int) json_integer_value(json_array_get(a, i));
		return true;
	}

	json_t* dataToJson() override {
		json_t* root = json_object();
		json_object_set_new(root, "mRoot", json_integer(melSnap.root));
		json_object_set_new(root, "mScale", json_integer(melSnap.scale));
		json_object_set_new(root, "mLo", json_integer(melSnap.lo));
		json_object_set_new(root, "mHi", json_integer(melSnap.hi));
		json_object_set_new(root, "mBars", json_integer(melSnap.bars));
		json_object_set_new(root, "aRoot", json_integer(applied.root));
		json_object_set_new(root, "aScale", json_integer(applied.scale));
		json_object_set_new(root, "aLo", json_integer(applied.lo));
		json_object_set_new(root, "aHi", json_integer(applied.hi));
		// the whole phrase is stored (single bars can be regenerated, so seeds are not enough)
		json_object_set_new(root, "notes", toArr(&phrase.note[0][0], 128));
		json_object_set_new(root, "alts", toArr(&phrase.alt[0][0], 128));
		json_object_set_new(root, "evo", floatsToArr(&phrase.evoR[0][0], 128));
		json_object_set_new(root, "skip", floatsToArr(&phrase.skipR[0][0], 128));
		json_object_set_new(root, "hit", toArr(phrase.hit, 8));
		json_object_set_new(root, "pat", toArr(phrase.pat, 8));
		int ter[8];
		for (int i = 0; i < 8; i++) ter[i] = phrase.ternary[i] ? 1 : 0;
		json_object_set_new(root, "ter", toArr(ter, 8));
		return root;
	}

	static int jInt(json_t* root, const char* key, int def) {
		json_t* j = json_object_get(root, key);
		return j ? (int) json_integer_value(j) : def;
	}
	static float jReal(json_t* root, const char* key, float def) {
		json_t* j = json_object_get(root, key);
		return j ? (float) json_number_value(j) : def;
	}

	void dataFromJson(json_t* root) override {
		melSnap.root = pe::clampi(jInt(root, "mRoot", melSnap.root), 0, 11);
		melSnap.scale = pe::clampi(jInt(root, "mScale", melSnap.scale), 0, pe::NUM_SCALES - 1);
		melSnap.lo = pe::clampi(jInt(root, "mLo", melSnap.lo), 0, 127);
		melSnap.hi = pe::clampi(jInt(root, "mHi", melSnap.hi), 0, 127);
		if (melSnap.hi - melSnap.lo < 12) melSnap.hi = pe::clampi(melSnap.lo + 12, 0, 127);
		melSnap.bars = pe::clampi(jInt(root, "mBars", melSnap.bars), 1, 8);
		applied = melSnap;
		applied.root = pe::clampi(jInt(root, "aRoot", melSnap.root), 0, 11);
		applied.scale = pe::clampi(jInt(root, "aScale", melSnap.scale), 0, pe::NUM_SCALES - 1);
		applied.lo = pe::clampi(jInt(root, "aLo", melSnap.lo), 0, 127);
		applied.hi = pe::clampi(jInt(root, "aHi", melSnap.hi), 0, 127);
		if (applied.hi - applied.lo < 12) applied = melSnap;
		int n[128], al[128], ev[128], sk[128], hit[8], pat[8], ter[8];
		const bool ok = getInts(root, "notes", 128, n) && getInts(root, "alts", 128, al)
			&& getInts(root, "evo", 128, ev) && getInts(root, "skip", 128, sk)
			&& getInts(root, "hit", 8, hit) && getInts(root, "pat", 8, pat) && getInts(root, "ter", 8, ter);
		if (!ok) {   // unknown / older patch: start with a fresh phrase
			generate(true, true);
			return;
		}
		for (int i = 0; i < 128; i++) {
			(&phrase.note[0][0])[i] = (uint8_t) pe::clampi(n[i], 0, 127);
			(&phrase.alt[0][0])[i] = (uint8_t) pe::clampi(al[i], 0, 127);
			(&phrase.evoR[0][0])[i] = (float) pe::clampi(ev[i], 0, 65535) / 65535.f;
			(&phrase.skipR[0][0])[i] = (float) pe::clampi(sk[i], 0, 65535) / 65535.f;
		}
		for (int m = 0; m < 8; m++) {
			phrase.ternary[m] = ter[m] != 0;
			phrase.pat[m] = (uint8_t) pe::clampi(pat[m], 0, (phrase.ternary[m] ? pe::TER_N : pe::BIN_N) - 1);
			phrase.hit[m] = (uint16_t)(hit[m] & 0xFFFF);
		}
	}
};


// ====================================================================== widget
namespace {
inline Vec mp(const Pt& p) { return mm2px(Vec(p.x, p.y)); }
}

struct PhraseWidget : ModuleWidget {
	PhraseWidget(PhraseModule* module) {
		typedef PhraseModule M;
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/Phrase.svg")));

		// transport
		addInput(createInputCentered<PJ301MPort>(mp(L_TEMPO_IN), module, M::TEMPO_INPUT));
		addChild(createLightCentered<LargeLight<RedLight>>(mp(L_BEAT), module, M::BEAT_LIGHT));
		addParam(createParamCentered<RoundBlackKnob>(mp(L_BPM), module, M::BPM_PARAM));
		addInput(createInputCentered<PJ301MPort>(mp(L_RESET), module, M::RESET_INPUT));
		addOutput(createOutputCentered<PJ301MPort>(mp(L_TEMPO_OUT), module, M::TEMPO_OUTPUT));
		addParam(createParamCentered<VCVButton>(mp(L_BAR_PREV), module, M::BAR_PREV_PARAM));
		addParam(createParamCentered<VCVButton>(mp(L_FREEZE), module, M::FREEZE_PARAM));
		addParam(createParamCentered<VCVButton>(mp(L_BAR_NEXT), module, M::BAR_NEXT_PARAM));
		addChild(createLightCentered<SmallLight<RedLight>>(mp(L_FREEZE_LED), module, M::FREEZE_LIGHT));
		addParam(createParamCentered<RoundBlackSnapKnob>(mp(L_BARS), module, M::BARS_PARAM));
		for (int i = 0; i < 42; i++)
			addChild(createLightCentered<TinyLight<RedLight>>(mp(L_BPM_LED[i]), module, M::BPM_LIGHT + i));
		for (int i = 0; i < 8; i++)
			addChild(createLightCentered<SmallLight<GreenLight>>(mp(L_BARS_LED[i]), module, M::BARS_LIGHT + i));

		for (int i = 0; i < 8; i++)
			addChild(createLightCentered<SmallLight<YellowLight>>(mp(L_BAR_PLAY_LED[i]), module, M::BAR_PLAY_LIGHT + i));

		// generate
		addParam(createParamCentered<VCVButton>(mp(L_GEN_BTN_0), module, M::GEN_NOTES_PARAM));
		addParam(createParamCentered<VCVButton>(mp(L_GEN_BTN_1), module, M::GEN_RHYTHM_PARAM));
		addParam(createParamCentered<VCVButton>(mp(L_GEN_BTN_2), module, M::GEN_BOTH_PARAM));
		addInput(createInputCentered<PJ301MPort>(mp(L_GEN_IN_0), module, M::GEN_NOTES_INPUT));
		addInput(createInputCentered<PJ301MPort>(mp(L_GEN_IN_1), module, M::GEN_RHYTHM_INPUT));
		addInput(createInputCentered<PJ301MPort>(mp(L_GEN_IN_2), module, M::GEN_BOTH_INPUT));
		addParam(createParamCentered<CKSS>(mp(L_MODE), module, M::MODE_PARAM));

		// scale + root
		addParam(createParamCentered<RoundBlackSnapKnob>(mp(L_SCALE), module, M::SCALE_PARAM));
		for (int i = 0; i < 24; i++)
			addChild(createLightCentered<SmallLight<GreenLight>>(mp(L_SCALE_LED[i]), module, M::SCALE_LIGHT + i));
		addParam(createParamCentered<RoundSmallBlackKnob>(mp(L_ROOT), module, M::ROOT_PARAM));
		for (int i = 0; i < 12; i++)
			addChild(createLightCentered<SmallLight<GreenLight>>(mp(L_ROOT_LED[i]), module, M::ROOT_LIGHT + i));

		addInput(createInputCentered<PJ301MPort>(mp(L_TRANSPOSE), module, M::TRANSPOSE_INPUT));

		// melody range + evolve
		addParam(createParamCentered<RoundSmallBlackKnob>(mp(L_MIN), module, M::MIN_PARAM));
		addParam(createParamCentered<RoundSmallBlackKnob>(mp(L_MIN_ATT), module, M::MIN_ATT_PARAM));
		addInput(createInputCentered<PJ301MPort>(mp(L_MIN_CV), module, M::MIN_CV_INPUT));
		addParam(createParamCentered<RoundSmallBlackKnob>(mp(L_MAX), module, M::MAX_PARAM));
		addParam(createParamCentered<RoundSmallBlackKnob>(mp(L_MAX_ATT), module, M::MAX_ATT_PARAM));
		addInput(createInputCentered<PJ301MPort>(mp(L_MAX_CV), module, M::MAX_CV_INPUT));
		addParam(createParamCentered<RoundSmallBlackKnob>(mp(L_EVOLVE), module, M::EVOLVE_PARAM));
		addParam(createParamCentered<RoundSmallBlackKnob>(mp(L_EVOLVE_ATT), module, M::EVOLVE_ATT_PARAM));
		addInput(createInputCentered<PJ301MPort>(mp(L_EVOLVE_CV), module, M::EVOLVE_CV_INPUT));

		// rhythm
		addParam(createParamCentered<CKSS>(mp(L_TERNARY), module, M::TERNARY_PARAM));
		addParam(createParamCentered<RoundSmallBlackKnob>(mp(L_CROSS), module, M::CROSS_PARAM));
		addParam(createParamCentered<RoundSmallBlackKnob>(mp(L_VARY), module, M::VARY_PARAM));
		addParam(createParamCentered<RoundSmallBlackKnob>(mp(L_LEGATO), module, M::LEGATO_PARAM));
		addParam(createParamCentered<RoundSmallBlackKnob>(mp(L_HUMAN), module, M::HUMAN_PARAM));
		addParam(createParamCentered<RoundSmallBlackKnob>(mp(L_SKIP), module, M::SKIP_PARAM));
		addParam(createParamCentered<RoundSmallBlackKnob>(mp(L_SKIP_ATT), module, M::SKIP_ATT_PARAM));
		addInput(createInputCentered<PJ301MPort>(mp(L_SKIP_CV), module, M::SKIP_CV_INPUT));

		// outputs
		addOutput(createOutputCentered<PJ301MPort>(mp(L_PITCH_OUT), module, M::PITCH_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(mp(L_GATE_OUT), module, M::GATE_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(mp(L_DOWN_OUT), module, M::DOWN_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(mp(L_EOL_OUT), module, M::EOL_OUTPUT));
	}
};

Model* modelPhrase = createModel<PhraseModule, PhraseWidget>("Phrase");
