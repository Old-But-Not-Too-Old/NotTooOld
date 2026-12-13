// AULA - moteur de reverb stereo, independant de VCV Rack.
// Le module Rack (et le build MetaModule) ne fait que lire les controles,
// remplir aula::Controls tous les kBlock echantillons et appeler process().
#pragma once
#include "Aula_DspUtil.hpp"

namespace aula {

enum Mode { MODE_ROOM = 0, MODE_CHAMBER, MODE_HALL, MODE_PLATE_BRIGHT, MODE_PLATE_DARK, MODE_AMBIENT, NUM_MODES };
enum Quality { QUALITY_ECO = 0, QUALITY_STANDARD, QUALITY_HIGH, NUM_QUALITIES };

inline bool isPlate(int mode) {
	return mode == MODE_PLATE_BRIGHT || mode == MODE_PLATE_DARK;
}

// Valeurs en unites physiques (deja mises a l'echelle par le module).
struct Controls {
	int mode = MODE_ROOM;
	int quality = QUALITY_STANDARD;
	float mix = 0.35f;        // 0..1
	float predelayMs = 10.f;  // 0..500
	float decay = 1.8f;       // s, 0.1..30
	float size = 0.5f;        // 0..1
	float earlySize = 0.5f;   // 0..1
	float earlyLate = 0.5f;   // 0 = early seul, 1 = late seul
	float diffusion = 0.7f;   // 0..1
	float modRate = 0.5f;     // Hz
	float modDepth = 0.25f;   // 0..1 (deja courbe)
	float lowCut = 80.f;      // Hz
	float highCut = 12000.f;  // Hz
	float bassMult = 1.f;     // 0.5..2
	float highDamp = 0.4f;    // 0..1
	float crossover = 800.f;  // Hz
	float width = 1.f;        // 0..2
	float wetTrim = 1.f;      // gain lineaire du wet (compensation, ex. Color d'AULA Live)
	bool freeze = false;
};

// Reflexions precoces : ligne multi-taps + 2 passe-tout par canal.
class EarlyReflections {
public:
	static constexpr int kMaxTaps = 16;
	static constexpr float kMaxMs = 150.f;

	void allocate(float fs);
	void clearState();
	void configure(int mode, int quality);
	void updateBlock(float earlySize, float fs);
	inline void process(float xL, float xR, float& yL, float& yR);
	void collectBuffers(std::vector<DelayLine*>& out);

private:
	DelayLine lineL, lineR;
	Allpass apL[2], apR[2];
	uint32_t apLen[2][2] = {};
	int numTaps = 16;
	float tapMsL[kMaxTaps] = {}, tapMsR[kMaxTaps] = {};
	float tapGainL[kMaxTaps] = {}, tapGainR[kMaxTaps] = {};
	float tapPosL[kMaxTaps] = {}, tapPosR[kMaxTaps] = {};
	float level = 1.f;
};

// Queue tardive : diffuseur d'entree + FDN (4 ou 8 lignes) ou plaque Dattorro.
class LateReverb {
public:
	static constexpr int kMaxLines = 8;

	void allocate(float fsMax);
	void clearState();
	void configure(int mode, int quality, float tankRate);
	void updateBlock(const Controls& c, float freezeAmt, bool snap);
	inline void process(float xL, float xR, float& yL, float& yR);
	void collectBuffers(std::vector<DelayLine*>& out);

private:
	inline void processFdn(float xL, float xR, float& yL, float& yR);
	inline void processPlate(float xL, float xR, float& yL, float& yR);
	inline float readTank(const DelayLine& d, float pos) const;

	int mode = MODE_ROOM;
	int quality = QUALITY_STANDARD;
	float rate = 48000.f;
	int blockLen = 16; // echantillons du tank par bloc de controle

	// Diffuseur d'entree
	Allpass diffL[4], diffR[4];
	uint32_t diffLen[2][4] = {};
	float diffG[4] = {};

	// FDN
	int numLines = 8;
	int numModulated = 4;
	DelayLine line[kMaxLines];
	Ramp lineLen[kMaxLines];
	float lineBaseMs[kMaxLines] = {};
	float shelfLp[kMaxLines] = {};
	float gLow[kMaxLines] = {}, gHigh[kMaxLines] = {};
	float noise[kMaxLines] = {}, noiseTarget[kMaxLines] = {};
	float lfoS[kMaxLines] = {}, lfoC[kMaxLines] = {};
	float lfoCos = 1.f, lfoSin = 0.f;
	float modAmp = 0.f; // en echantillons
	float shelfA = 0.1f;
	float inGain = 1.f;
	float outGain = 1.f;
	float trim = 1.f;
	Rng rng;

	// Plaque (deux moities A et B, notation Dattorro)
	Allpass plApA1, plApA2, plApB1, plApB2;
	DelayLine plDA1, plDA2, plDB1, plDB2;
	Ramp plLen[8];
	float plTap[14] = {};
	float plScale = 1.f;
	float plLpA = 0.f, plLpB = 0.f;
	float plGLowA = 0.f, plGHighA = 0.f, plGLowB = 0.f, plGHighB = 0.f;
	float plExcursion = 0.f;
};

class Engine {
public:
	static constexpr int kBlock = 16;

	// Alloue les buffers : a appeler hors du thread audio
	// (constructeur, onSampleRateChange).
	void setSampleRate(float fs);
	void setControls(const Controls& c) {
		ctl = c;
	}
	// Demande un vidage des buffers (fondu, effacement reparti sur plusieurs blocs).
	void requestClear() {
		clearRequested = true;
	}
	bool isClearing() const {
		return state == STATE_CLEARING;
	}
	float freezeAmount() const {
		return freezeAmt;
	}
	int activeMode() const {
		return curMode;
	}

	void process(float inL, float inR, float& outL, float& outR);

private:
	enum State { STATE_RUN, STATE_FADE_OUT, STATE_CLEARING, STATE_FADE_IN };

	void updateBlock();
	void applyConfiguration(bool snap);
	bool clearChunk(size_t maxFloats);

	Controls ctl;
	float fs = 48000.f;
	bool allocated = false;
	int blockPos = 0;

	// Configuration active
	int curMode = MODE_ROOM;
	int curQuality = QUALITY_STANDARD;
	bool halfRate = false;
	int halfPhase = 0;
	float accL = 0.f, accR = 0.f;
	float lateCurL = 0.f, lateCurR = 0.f, latePrevL = 0.f, latePrevR = 0.f;

	// Etat de commutation (mode, qualite, clear)
	State state = STATE_RUN;
	bool clearRequested = false;
	bool pendingClear = false;
	float switchGain = 1.f;
	float switchStep = 0.f;
	size_t clearBuf = 0, clearOff = 0;
	std::vector<DelayLine*> allBuffers;

	// Lissage au rythme des blocs
	float smoothA10 = 0.1f, smoothA20 = 0.05f, smoothA100 = 0.01f;
	Controls sm;
	float freezeAmt = 0.f;

	// Entree, pre-delai, filtres
	DcBlock dcL, dcR;
	DelayLine pdL, pdR;
	Ramp pdPos;
	Svf lcL, lcR, hcL, hcR;

	EarlyReflections er;
	LateReverb late;

	// Gains rampes par echantillon
	Ramp gDry, gWet, gEarly, gLate, gWidth, gSwitch, gInput;
};

} // namespace aula
