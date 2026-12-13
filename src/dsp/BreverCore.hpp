// BREVER - couche de contrôle : lecture des potards/CV, mappings, horloge externe, lissage, E/S niveau.
// Indépendante de Rack : Brever.cpp ne fait que "coller" les ports et paramètres.
#pragma once
#include "FdnReverb.hpp"

namespace brever {

class Core {
public:
	static const int kBlock = 16; // période de mise à jour des contrôles (échantillons)

	// Valeurs brutes lues une fois par bloc (potards en unités de paramètre, CV en volts)
	struct Controls {
		float inLevel, mix, size, sizeAtt, speed, depth, depthAtt, preDelay, tilt, tiltAtt, absorb, decay, decayAtt;
		float speedCv, depthCv, preDelayCv, tiltCv, absorbCv, decayCv;
		bool reverseButton;
		float reverseGateV;
		bool mixCvConnected;
	};

	void init(float sr) {
		sampleRate = sr;
		engine.init(sr);
		smoothA = 1.f - std::exp(-(float) kBlock / (0.010f * sr));
		delaySmoothA = 1.f - std::exp(-(float) kBlock / (0.030f * sr));
		hpR = 1.f - 6.28318531f * 5.f / sr;
		reset();
	}

	void reset() {
		engine.reset();
		primed = false;
		blockCnt = 0;
		hpX = hpY = hpLX = hpLY = hpRX = hpRY = 0.f;
		clockHigh = false;
		clockCount = 0;
		seenEdge = false;
		periodValid = false;
		edgeCount = 0;
		revFlash = 0;
		antiDenormal = 1e-20f;
		lastL = lastR = 0.f;
	}

	inline bool blockDue() const {
		return blockCnt <= 0;
	}

	void control(const Controls &c) {
		blockCnt = kBlock;
		if (!std::isfinite(lastL) || !std::isfinite(lastR)) // garde-fou anti-NaN
			engine.reset();

		const float a = primed ? smoothA : 1.f;
		const float inv = 1.f / (float) kBlock;

		// IN LEVEL : 0..0.75 -> 0..1 (gain unitaire à 3 h), 0.75..1 -> 1..1.5
		float il = smooth(sIn, c.inLevel, a);
		float inTarget = il <= 0.75f ? il * (1.f / 0.75f) : 1.f + 2.f * (il - 0.75f);
		if (!primed)
			inGain = inTarget;
		inStep = (inTarget - inGain) * inv;

		float mx = smooth(sMix, c.mix, a);
		if (!primed)
			mixCur = mx;
		mixStep = (mx - mixCur) * inv;
		mixCvConn = c.mixCvConnected;

		float sz = smooth(sSize, c.size, a);
		if (!primed)
			sizeCur = sz;
		sizeStep = (sz - sizeCur) * inv;
		sizeAtt = c.sizeAtt;

		// Horloge externe valide ?
		const bool ext = periodValid;
		const float periodSec = (float) periodSamples / sampleRate;

		// SPEED
		float spN = smooth(sSpeed, clampf(c.speed + c.speedCv * 0.2f, 0.f, 1.f), a);
		float lfoHz;
		if (ext) {
			int idx = (int) (clampf(c.speed + c.speedCv * 0.2f, 0.f, 1.f) * 14.f + 0.5f);
			lfoRatio = kSpeedRatios[idx];
			lfoDiv = lfoRatio >= 1.f ? 1 : (int) (1.f / lfoRatio + 0.5f);
			lfoHz = clampf(lfoRatio / periodSec, 0.01f, 256.f);
		}
		else {
			lfoRatio = 0.f;
			lfoHz = 0.5f * std::exp2(9.f * spN); // 0.5 Hz .. 256 Hz
		}
		syncLfo = ext;

		// PRE-DELAY / fenêtre reverse
		float pdN = clampf(c.preDelay + c.preDelayCv * 0.2f, 0.f, 1.f);
		float pdT, wnT;
		if (ext) {
			float t = clampf(kClockRatios[(int) (pdN * 14.f + 0.5f)] * periodSec, 0.0001f, engine.maxWindowSeconds());
			pdT = wnT = t * sampleRate;
		}
		else {
			pdT = 0.007f * std::exp2(pdN * 6.15842f) * sampleRate;  // 7 ms .. 500 ms
			wnT = 0.042f * std::exp2(pdN * 3.57316f) * sampleRate;  // 42 ms .. 500 ms
		}
		if (!primed) {
			pdSm = pdT;
			wnSm = wnT;
		}
		pdSm += delaySmoothA * (pdT - pdSm);
		wnSm += delaySmoothA * (wnT - wnSm);

		// REVERSE : bouton XOR gate (hystérésis 0.5 V / 1.5 V)
		if (!gateHigh && c.reverseGateV >= 1.5f)
			gateHigh = true;
		else if (gateHigh && c.reverseGateV <= 0.5f)
			gateHigh = false;
		reverseOn = c.reverseButton != gateHigh;
		if (engine.popReverseWrap())
			revFlash = (int) (0.05f * sampleRate / (float) kBlock) + 1;
		else if (revFlash > 0)
			revFlash--;

		// DECAY : 0..0.85 -> gain 0..1 (courbe), 0.85..1 -> 1..1.2 (zone d'auto-oscillation)
		float dn = smooth(sDecay, clampf(c.decay + c.decayAtt * c.decayCv * 0.2f, 0.f, 1.f), a);
		float g;
		if (dn <= 0.85f) {
			float x = dn * (1.f / 0.85f);
			g = 1.f - (1.f - x) * (1.f - x);
		}
		else {
			g = 1.f + 0.2f * (dn - 0.85f) * (1.f / 0.15f);
		}

		FdnReverb::Controls fc;
		fc.preDelay = pdSm;
		fc.revWindow = wnSm;
		fc.reverse = reverseOn;
		fc.decayGain = g;
		fc.absorb = smooth(sAbsorb, clampf(c.absorb + c.absorbCv * 0.2f, 0.f, 1.f), a);
		fc.depth = smooth(sDepth, clampf(c.depth + c.depthAtt * c.depthCv * 0.2f, -1.f, 1.f), a);
		fc.lfoHz = lfoHz;
		fc.tilt = smooth(sTilt, clampf(c.tilt + c.tiltAtt * c.tiltCv * 0.2f, -1.f, 1.f), a);
		engine.setControls(fc, kBlock);
		primed = true;
	}

	// Une trame audio. Entrées/sorties en volts.
	inline void process(float inV, float sizeCvV, float mixCvV, float tempoV, bool tempoConnected,
	                    float &outLV, float &outRV, float &cvOutV) {
		--blockCnt;
		if (tempoConnected)
			clockTick(tempoV);
		else
			periodValid = seenEdge = false;

		inGain += inStep;
		mixCur += mixStep;
		sizeCur += sizeStep;

		// Entrée : couplage AC (5 Hz) -> IN LEVEL -> limiteur doux
		float x = inV * 0.2f + antiDenormal;
		antiDenormal = -antiDenormal;
		float hp = hpR * (hpY + x - hpX);
		hpX = x;
		hpY = hp;
		x = softLimit(hp * inGain);

		// SIZE : le CV n'est pas lissé (modulation de fréquence audio-rate possible)
		float sizeN = clampf(sizeCur + sizeAtt * sizeCvV * 0.2f, 0.f, 1.f);
		float mixN = mixCvConn ? clampf(mixCvV * 0.2f * mixCur, 0.f, 1.f) : clampf(mixCur, 0.f, 1.f);

		float wl, wr;
		engine.process(x, sizeN, wl, wr);

		float gw, gd;
		equalPowerGains(mixN, gw, gd);
		float l = x * gd + wl * gw;
		float r = x * gd + wr * gw;

		// Sorties : couplage AC (5 Hz), 1.0 = 5 V
		float ol = hpR * (hpLY + l - hpLX);
		hpLX = l;
		hpLY = ol;
		float orr = hpR * (hpRY + r - hpRX);
		hpRX = r;
		hpRY = orr;
		lastL = ol;
		lastR = orr;
		outLV = clampf(ol, -2.4f, 2.4f) * 5.f;
		outRV = clampf(orr, -2.4f, 2.4f) * 5.f;
		cvOutV = clampf(engine.envelope() * kEnvToVolts, 0.f, 10.f);
	}

	float speedLed() const {
		return engine.lfoSine() > 0.f ? 1.f : 0.f;
	}
	float reverseLed() const {
		return reverseOn ? (revFlash > 0 ? 0.25f : 1.f) : 0.f;
	}

private:
	static constexpr float kEnvToVolts = 10.f; // réglage de l'échelle de CV OUT

	static inline float smooth(float &y, float x, float a) {
		y += a * (x - y);
		return y;
	}

	inline void clockTick(float v) {
		++clockCount;
		bool edge = false;
		if (!clockHigh && v >= 1.5f) {
			clockHigh = true;
			edge = true;
		}
		else if (clockHigh && v <= 0.5f) {
			clockHigh = false;
		}
		if (edge) {
			if (seenEdge && clockCount > (uint32_t) (sampleRate * 0.0005f)) {
				periodSamples = clockCount;
				periodValid = true;
			}
			seenEdge = true;
			clockCount = 0;
			++edgeCount;
			// Resynchronise le LFO sur l'horloge (ratios entiers ou fractions unitaires)
			if (periodValid && syncLfo && (lfoDiv <= 1 || (edgeCount % (uint32_t) lfoDiv) == 0))
				engine.resetLfo();
		}
		else if (clockCount > (uint32_t) (3.f * sampleRate)) {
			periodValid = false;
			seenEdge = false;
			clockCount = 0;
		}
	}

	static const float kClockRatios[15];
	static const float kSpeedRatios[15];

	float sampleRate = 48000.f;
	FdnReverb engine;
	float smoothA = 0.1f, delaySmoothA = 0.05f, hpR = 0.999f;
	bool primed = false;
	int blockCnt = 0;

	float sIn = 0.75f, sMix = 0.5f, sSize = 0.5f, sSpeed = 0.5f, sDecay = 0.5f, sAbsorb = 0.f, sDepth = 0.f, sTilt = 0.f;
	float inGain = 1.f, inStep = 0.f, mixCur = 0.5f, mixStep = 0.f, sizeCur = 0.5f, sizeStep = 0.f, sizeAtt = 0.f;
	bool mixCvConn = false;
	float pdSm = 1000.f, wnSm = 1000.f;

	bool gateHigh = false, reverseOn = false;
	int revFlash = 0;

	bool clockHigh = false, seenEdge = false, periodValid = false, syncLfo = false;
	uint32_t clockCount = 0, periodSamples = 24000, edgeCount = 0;
	float lfoRatio = 0.f;
	int lfoDiv = 1;

	float hpX = 0.f, hpY = 0.f, hpLX = 0.f, hpLY = 0.f, hpRX = 0.f, hpRY = 0.f;
	float antiDenormal = 1e-20f;
	float lastL = 0.f, lastR = 0.f;
};

// 1/12 1/8 1/6 1/4 1/3 1/2 2/3 | 1/1 | 3/2 2 3 4 6 8 12
const float Core::kClockRatios[15] = {1.f / 12.f, 1.f / 8.f, 1.f / 6.f, 1.f / 4.f, 1.f / 3.f, 0.5f, 2.f / 3.f, 1.f,
                                      1.5f, 2.f, 3.f, 4.f, 6.f, 8.f, 12.f};
// 1/48 1/32 1/16 1/12 1/8 1/4 1/2 | 1 | 2 4 8 12 16 32 48
const float Core::kSpeedRatios[15] = {1.f / 48.f, 1.f / 32.f, 1.f / 16.f, 1.f / 12.f, 1.f / 8.f, 0.25f, 0.5f, 1.f,
                                      2.f, 4.f, 8.f, 12.f, 16.f, 32.f, 48.f};

} // namespace brever
