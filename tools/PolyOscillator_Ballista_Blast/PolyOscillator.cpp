// PolyOscillator.cpp - voix de synthé hybride inspirée du Shakmat Ballista Blast
// Compatible VCV Rack 2.6 et MetaModule plugin SDK : pas d'allocation dans process(),
// traitement "control-rate" toutes les CTL_DIV samples, aucun SIMD/threads/réseau.
#include "plugin.hpp"
#include "PolyOscDSP.hpp"

struct PolyOscillator : Module {
	enum ParamId {
		ENGINE_PARAM,     // CLSSC / WVTBL / FM
		MODE_PARAM,       // mode classic (7) ou algo FM (7)
		TABLE_PARAM,      // wavetable (16), engine WVTBL
		ALT_PARAM,        // classic: saw/carré | wt: ensemble | fm: free/ratio
		PITCH_PARAM,      // -1.5 .. +1.5 oct
		OCTAVE_PARAM,     // -3 .. +3
		HARM_PARAM,
		EMPH_PARAM,
		PARAMETER_PARAM,
		FILTER_PARAM,     // LP2 / BP2 / HP2 / LP4
		TRACK_PARAM,      // VCF tracking 0..100 %
		FMAM_PARAM,       // FM / AM
		VCAMODE_PARAM,    // ENV / GATE / DRONE
		DIST_PARAM,       // 0 (off) .. 5
		DISTTYPE_PARAM,   // I / II
		LEVEL_PARAM,
		ATTACK_PARAM,
		DECAY_PARAM,
		ENVMODE_PARAM,    // AR / AD / ASR / LOOP
		ENVSHAPE_PARAM,   // lin / exp
		DEPTH_PARAM,      // depth de l'enveloppe pour la destination sélectionnée
		DEST_PARAM,       // knob 4 positions : destination de l'enveloppe (HRMN / EMPHS / PARAM / PITCH)
		TRIG_PARAM,       // trigger manuel
		RND_H_PARAM, RND_E_PARAM, RND_P_PARAM, RND_PITCH_PARAM, // amount random par destination
		PARAMS_LEN
	};
	enum InputId {
		VOCT_INPUT, GATE_INPUT, FMAM_INPUT,
		HARM_INPUT, EMPH_INPUT, PARAMETER_INPUT,
		DEPTH_INPUT, ATTACK_INPUT, DECAY_INPUT,
		INPUTS_LEN
	};
	enum OutputId { OUT_OUTPUT, OUTPUTS_LEN };
	enum LightId {
		TRIG_LIGHT,
		DEST_H_LIGHT, DEST_E_LIGHT, DEST_P_LIGHT, DEST_PITCH_LIGHT,
		ALT_LIGHT, FMAM_LIGHT, DISTTYPE_LIGHT, // voyants des interrupteurs 'latch'
		LIGHTS_LEN
	};

	static const int CTL_DIV = 8; // control-rate = sampleRate / 8 (6 kHz @ 48 kHz)

	poly::Voice voice;
	poly::Envelope env;
	poly::VoiceCtl ctl;

	int ctlCounter = 0;
	bool gateState = false, gateHigh = false;
	// destinations de l'enveloppe (HRMN, EMPHS, PARAM, PITCH) : un depth mémorisé par destination
	float depth[4] = {0.f, 0.f, 0.f, 0.f};
	int sel = 0;
	bool caught = true;
	float lastDk = 0.f;
	float blink = 0.f;
	// random (tiré sur chaque front montant du gate)
	float rnd[4] = {0.f, 0.f, 0.f, 0.f};
	uint32_t rngState = 0x2545F491u;
	// VCA / sortie
	int vcaMode = 0;
	float vcaSlew = 0.05f, vcaGate = 0.f;
	float outGain = 2.5f;
	float envOut = 0.f;
	bool fmConn = false;

	PolyOscillator() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);

		configSwitch(ENGINE_PARAM, 0.f, 2.f, 0.f, "Engine", {"Classic", "Wavetable", "FM"});
		configSwitch(MODE_PARAM, 0.f, 6.f, 0.f, "Mode / FM algorithm",
		             {"Sub | Fold", "Dual | Bronze", "Unison | Servo", "Sync | Ferro", "Width | Additive", "Noise | Flux", "Chords | Chords"});
		{
			std::vector<std::string> names;
			for (int i = 0; i < poly::Tables::WT_T; i++) names.push_back(poly::Tables::name(i));
			configSwitch(TABLE_PARAM, 0.f, (float)(poly::Tables::WT_T - 1), 0.f, "Wavetable", names);
		}
		configSwitch(ALT_PARAM, 0.f, 1.f, 0.f, "Alt", {"Saw | - | Free", "Square | Ensemble | Ratio"});
		configParam(PITCH_PARAM, -1.5f, 1.5f, 0.f, "Pitch", " oct");
		configSwitch(OCTAVE_PARAM, -3.f, 3.f, 0.f, "Octave", {"-3", "-2", "-1", "0", "+1", "+2", "+3"});
		configParam(HARM_PARAM, 0.f, 1.f, 0.5f, "Harmonics (cutoff / FM depth)", "%", 0.f, 100.f);
		configParam(EMPH_PARAM, 0.f, 1.f, 0.2f, "Emphasis (resonance / FM shape)", "%", 0.f, 100.f);
		configParam(PARAMETER_PARAM, 0.f, 1.f, 0.f, "Parameter (mode param / morph)", "%", 0.f, 100.f);
		configSwitch(FILTER_PARAM, 0.f, 3.f, 0.f, "Filter type", {"LP 2-pole", "BP 2-pole", "HP 2-pole", "LP 4-pole"});
		configParam(TRACK_PARAM, 0.f, 1.f, 0.f, "VCF tracking", "%", 0.f, 100.f);
		configSwitch(FMAM_PARAM, 0.f, 1.f, 0.f, "FM/AM input destination", {"FM", "AM"});
		configSwitch(VCAMODE_PARAM, 0.f, 2.f, 0.f, "VCA mode", {"Envelope", "Gate", "Drone"});
		configSwitch(DIST_PARAM, 0.f, 5.f, 0.f, "Distortion", {"Off", "1", "2", "3", "4", "5"});
		configSwitch(DISTTYPE_PARAM, 0.f, 1.f, 0.f, "Distortion type", {"I (symmetric)", "II (asymmetric)"});
		configParam(LEVEL_PARAM, 0.f, 2.f, 1.f, "Level (1 = 5 Vpp, 2 = 10 Vpp)", " x");
		configParam(ATTACK_PARAM, 0.f, 1.f, 0.1f, "Attack", "%", 0.f, 100.f);
		configParam(DECAY_PARAM, 0.f, 1.f, 0.4f, "Decay / release", "%", 0.f, 100.f);
		configSwitch(ENVMODE_PARAM, 0.f, 3.f, 0.f, "Envelope mode", {"AR", "AD", "ASR", "LOOP"});
		configSwitch(ENVSHAPE_PARAM, 0.f, 1.f, 0.f, "Envelope shape", {"Linear", "Exponential"});
		configParam(DEPTH_PARAM, -1.f, 1.f, 0.f, "Envelope depth (selected destination)", "%", 0.f, 100.f);
		configSwitch(DEST_PARAM, 0.f, 3.f, 0.f, "Envelope destination", {"Harmonics", "Emphasis", "Parameter", "Pitch"});
		configButton(TRIG_PARAM, "Manual trigger");
		static const char* const dn[4] = {"Harmonics", "Emphasis", "Parameter", "Pitch"};
		for (int d = 0; d < 4; d++) {
			configParam(RND_H_PARAM + d, 0.f, 1.f, 0.f, std::string("Random amount: ") + dn[d], "%", 0.f, 100.f);
		}

		configInput(VOCT_INPUT, "V/Oct");
		configInput(GATE_INPUT, "Gate");
		configInput(FMAM_INPUT, "FM/AM");
		configInput(HARM_INPUT, "Harmonics CV");
		configInput(EMPH_INPUT, "Emphasis CV");
		configInput(PARAMETER_INPUT, "Parameter CV");
		configInput(DEPTH_INPUT, "Envelope depth CV (scales all depths)");
		configInput(ATTACK_INPUT, "Attack CV");
		configInput(DECAY_INPUT, "Decay CV");
		configOutput(OUT_OUTPUT, "Audio");

		voice.init(&poly::Tables::get());
		onReset();
	}

	void onReset() override {
		for (int d = 0; d < 4; d++) { depth[d] = 0.f; rnd[d] = 0.f; }
		sel = 0; caught = true; lastDk = 0.f;
		env.stage = poly::Envelope::IDLE; env.v = 0.f;
	}

	inline float rand01() {
		rngState ^= rngState << 13; rngState ^= rngState >> 17; rngState ^= rngState << 5;
		return (float)(rngState >> 8) * (1.f / 16777216.f);
	}

	inline int ival(int id) { return (int)(params[id].getValue() + 0.5f); }

	void onGateRise() {
		env.trigger();
		for (int d = 0; d < 4; d++) rnd[d] = 2.f * rand01() - 1.f;
	}

	void updateControl(float sr) {
		// --- sélection de destination + rattrapage (catch) du knob DEPTH ---
		int ds = ival(DEST_PARAM);
		if (ds != sel) { sel = ds; caught = false; }
		float dk = params[DEPTH_PARAM].getValue();
		if (!caught) {
			float a = lastDk - depth[sel], b = dk - depth[sel];
			if (a * b <= 0.f && lastDk != dk) caught = true;
			if (fabsf(b) < 0.01f) caught = true;
		}
		if (caught) depth[sel] = dk;
		lastDk = dk;

		// LEDs de destination : allumée = sélectionnée (clignote tant que non rattrapée), faible = assignée
		blink += CTL_DIV / sr * 4.f;
		if (blink >= 1.f) blink -= 1.f;
		for (int d = 0; d < 4; d++) {
			float b = 0.f;
			if (d == sel) b = caught ? 1.f : (blink < 0.5f ? 1.f : 0.f);
			else if (fabsf(depth[d]) > 0.01f) b = 0.2f;
			lights[DEST_H_LIGHT + d].setBrightness(b);
		}

		// --- modulations ---
		float depthMul = inputs[DEPTH_INPUT].isConnected() ? poly::fclamp(inputs[DEPTH_INPUT].getVoltage() * 0.2f, -1.f, 1.f) : 1.f;
		float mod[4];
		for (int d = 0; d < 4; d++) {
			float ev = depth[d] * depthMul * envOut;
			float r = params[RND_H_PARAM + d].getValue() * rnd[d];
			if (d < 3) mod[d] = ev + 0.5f * r;   // unités normalisées 0..1 (random ±0.5 max)
			else mod[d] = 2.f * ev + r;          // pitch : volts (env = ±2 oct max, random ±1 oct)
		}

		ctl.engine = ival(ENGINE_PARAM);
		ctl.mode = ival(MODE_PARAM);
		ctl.table = ival(TABLE_PARAM);
		ctl.alt = params[ALT_PARAM].getValue() > 0.5f;
		ctl.h = poly::fclamp(params[HARM_PARAM].getValue() + inputs[HARM_INPUT].getVoltage() * 0.2f + mod[0], 0.f, 1.f);
		ctl.e = poly::fclamp(params[EMPH_PARAM].getValue() + inputs[EMPH_INPUT].getVoltage() * 0.2f + mod[1], 0.f, 1.f);
		ctl.p = poly::fclamp(params[PARAMETER_PARAM].getValue() + inputs[PARAMETER_INPUT].getVoltage() * 0.2f + mod[2], 0.f, 1.f);

		ctl.pitchV = params[PITCH_PARAM].getValue() + params[OCTAVE_PARAM].getValue() + inputs[VOCT_INPUT].getVoltage() + mod[3];
		ctl.freq = poly::fclamp(261.6256f * exp2f(ctl.pitchV), 13.f, 10000.f);

		ctl.filterType = ival(FILTER_PARAM);
		ctl.track = params[TRACK_PARAM].getValue();
		ctl.fmAM = params[FMAM_PARAM].getValue() > 0.5f;
		fmConn = inputs[FMAM_INPUT].isConnected();
		ctl.fmConn = fmConn;
		ctl.distAmt = ival(DIST_PARAM);
		ctl.distType = ival(DISTTYPE_PARAM);
		voice.setControl(ctl, sr);
		lights[ALT_LIGHT].setBrightness(ctl.alt ? 1.f : 0.f);
		lights[FMAM_LIGHT].setBrightness(ctl.fmAM ? 1.f : 0.f);
		lights[DISTTYPE_LIGHT].setBrightness(ctl.distType ? 1.f : 0.f);

		// --- enveloppe ---
		float aN = poly::fclamp(params[ATTACK_PARAM].getValue() + inputs[ATTACK_INPUT].getVoltage() * 0.2f, 0.f, 1.f);
		float dN = poly::fclamp(params[DECAY_PARAM].getValue() + inputs[DECAY_INPUT].getVoltage() * 0.2f, 0.f, 1.f);
		float tA = 0.0005f * exp2f(aN * 13.f);   // 0.5 ms .. ~4 s
		float tD = 0.002f * exp2f(dN * 11.5f);   // 2 ms .. ~6 s
		env.mode = ival(ENVMODE_PARAM);
		env.expo = params[ENVSHAPE_PARAM].getValue() > 0.5f;
		env.atkRate = 1.f / (tA * sr);
		env.relRate = 1.f / (tD * sr);
		env.relCoef = expf(-5.f / (tD * sr));

		vcaMode = ival(VCAMODE_PARAM);
		vcaSlew = 1.f - expf(-1.f / (0.001f * sr));
		outGain = 2.5f * params[LEVEL_PARAM].getValue(); // 0 dB = 5 Vpp (comme le hardware)
	}

	void process(const ProcessArgs& args) override {
		// gate (Schmitt) + trigger manuel
		float gv = inputs[GATE_INPUT].getVoltage();
		if (gateState) { if (gv < 0.1f) gateState = false; }
		else if (gv > 2.f) gateState = true;
		bool g = gateState || params[TRIG_PARAM].getValue() > 0.5f;
		if (g && !gateHigh) onGateRise();
		gateHigh = g;

		if (++ctlCounter >= CTL_DIV) {
			ctlCounter = 0;
			updateControl(args.sampleRate);
		}

		envOut = env.tick(g);
		float vca;
		if (vcaMode == 0) {
			vca = envOut;
		} else if (vcaMode == 1) {
			vcaGate += ((g ? 1.f : 0.f) - vcaGate) * vcaSlew;
			vca = vcaGate;
		} else {
			vca = 1.f;
		}
		if (ctlCounter == 0) lights[TRIG_LIGHT].setBrightness(vca);

		float fm = fmConn ? inputs[FMAM_INPUT].getVoltage() * 0.2f : 0.f;
		outputs[OUT_OUTPUT].setVoltage(voice.process(fm, vca) * outGain);
	}
};

struct PolyOscillatorWidget : ModuleWidget {
	PolyOscillatorWidget(PolyOscillator* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/PolyOscillator.svg")));

		// Positions (mm) générées par tools/make_panel.py (panneau 14 HP = 71.12 x 128.5 mm).
		typedef PolyOscillator M;
		auto P = [](float x, float y) { return mm2px(Vec(x, y)); };

		// Knobs principaux
		addParam(createParamCentered<RoundBlackKnob>(P(10.77f, 34.5f), module, M::PITCH_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(P(27.3f, 34.5f), module, M::HARM_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(P(43.83f, 34.5f), module, M::EMPH_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(P(60.36f, 34.5f), module, M::PARAMETER_PARAM));
		// Knobs secondaires (les sélecteurs sont des configSwitch : valeur arrondie, nom de la valeur affiché au survol)
		addParam(createParamCentered<RoundSmallBlackKnob>(P(8.01f, 20.2f), module, M::ENGINE_PARAM));
		addParam(createParamCentered<RoundSmallBlackKnob>(P(19.03f, 20.2f), module, M::MODE_PARAM));
		addParam(createParamCentered<RoundSmallBlackKnob>(P(30.05f, 20.2f), module, M::TABLE_PARAM));
		addParam(createParamCentered<RoundSmallBlackKnob>(P(41.07f, 20.2f), module, M::OCTAVE_PARAM));
		addParam(createParamCentered<RoundSmallBlackKnob>(P(8.01f, 53.2f), module, M::FILTER_PARAM));
		addParam(createParamCentered<RoundSmallBlackKnob>(P(19.03f, 53.2f), module, M::TRACK_PARAM));
		addParam(createParamCentered<RoundSmallBlackKnob>(P(30.05f, 53.2f), module, M::VCAMODE_PARAM));
		addParam(createParamCentered<RoundSmallBlackKnob>(P(41.07f, 53.2f), module, M::DIST_PARAM));
		addParam(createParamCentered<RoundSmallBlackKnob>(P(63.11f, 53.2f), module, M::LEVEL_PARAM));
		addParam(createParamCentered<RoundSmallBlackKnob>(P(8.01f, 70.6f), module, M::ATTACK_PARAM));
		addParam(createParamCentered<RoundSmallBlackKnob>(P(19.03f, 70.6f), module, M::DECAY_PARAM));
		addParam(createParamCentered<RoundSmallBlackKnob>(P(30.05f, 70.6f), module, M::ENVMODE_PARAM));
		addParam(createParamCentered<RoundSmallBlackKnob>(P(52.09f, 70.6f), module, M::DEPTH_PARAM));
		addParam(createParamCentered<RoundSmallBlackKnob>(P(63.11f, 70.6f), module, M::DEST_PARAM));
		addParam(createParamCentered<RoundSmallBlackKnob>(P(8.01f, 88.0f), module, M::RND_H_PARAM));
		addParam(createParamCentered<RoundSmallBlackKnob>(P(19.03f, 88.0f), module, M::RND_E_PARAM));
		addParam(createParamCentered<RoundSmallBlackKnob>(P(30.05f, 88.0f), module, M::RND_P_PARAM));
		addParam(createParamCentered<RoundSmallBlackKnob>(P(41.07f, 88.0f), module, M::RND_PITCH_PARAM));
		// Petits interrupteurs à verrouillage avec voyant
		addParam(createLightParamCentered<VCVLightLatch<MediumSimpleLight<WhiteLight>>>(P(52.09f, 20.2f), module, M::ALT_PARAM, M::ALT_LIGHT));
		addParam(createLightParamCentered<VCVLightLatch<MediumSimpleLight<WhiteLight>>>(P(63.11f, 20.2f), module, M::FMAM_PARAM, M::FMAM_LIGHT));
		addParam(createLightParamCentered<VCVLightLatch<MediumSimpleLight<WhiteLight>>>(P(52.09f, 53.2f), module, M::DISTTYPE_PARAM, M::DISTTYPE_LIGHT));
		// Interrupteur de forme d'enveloppe (CKSS standard)
		addParam(createParamCentered<CKSS>(P(41.07f, 70.6f), module, M::ENVSHAPE_PARAM));
		// Trigger manuel + voyants de destination (un par position du knob DEST)
		addParam(createLightParamCentered<VCVLightButton<MediumSimpleLight<GreenLight>>>(P(30.05f, 118.8f), module, M::TRIG_PARAM, M::TRIG_LIGHT));
		addChild(createLightCentered<SmallLight<YellowLight>>(P(60.0f, 75.85f), module, M::DEST_H_LIGHT));
		addChild(createLightCentered<SmallLight<YellowLight>>(P(58.45f, 66.66f), module, M::DEST_E_LIGHT));
		addChild(createLightCentered<SmallLight<YellowLight>>(P(67.77f, 66.66f), module, M::DEST_P_LIGHT));
		addChild(createLightCentered<SmallLight<YellowLight>>(P(66.22f, 75.85f), module, M::DEST_PITCH_LIGHT));
		// Jacks (CV en bas)
		addInput(createInputCentered<PJ301MPort>(P(8.01f, 107.6f), module, M::HARM_INPUT));
		addInput(createInputCentered<PJ301MPort>(P(19.03f, 107.6f), module, M::EMPH_INPUT));
		addInput(createInputCentered<PJ301MPort>(P(30.05f, 107.6f), module, M::PARAMETER_INPUT));
		addInput(createInputCentered<PJ301MPort>(P(41.07f, 107.6f), module, M::DEPTH_INPUT));
		addInput(createInputCentered<PJ301MPort>(P(52.09f, 107.6f), module, M::ATTACK_INPUT));
		addInput(createInputCentered<PJ301MPort>(P(52.09f, 118.8f), module, M::DECAY_INPUT));
		addInput(createInputCentered<PJ301MPort>(P(8.01f, 118.8f), module, M::VOCT_INPUT));
		addInput(createInputCentered<PJ301MPort>(P(19.03f, 118.8f), module, M::GATE_INPUT));
		addInput(createInputCentered<PJ301MPort>(P(41.07f, 118.8f), module, M::FMAM_INPUT));
		addOutput(createOutputCentered<PJ301MPort>(P(63.11f, 118.8f), module, M::OUT_OUTPUT));
	}
};

Model* modelPolyOscillator = createModel<PolyOscillator, PolyOscillatorWidget>("PolyOscillator");
