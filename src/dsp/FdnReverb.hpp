// BREVER - moteur de réverbération : pré-délai/reverse -> 4 passe-tout -> FDN 4 lignes (Hadamard)
//          + modulation cyclique/ergodique + shimmer +1 octave + Tilt EQ + suiveur d'enveloppe.
// C++11, aucune allocation après init(), aucune dépendance à Rack.
#pragma once
#include "FastMath.hpp"
#include "DelayLine.hpp"
#include "Biquad.hpp"
#include "ReverseBuffer.hpp"
#include "Shimmer.hpp"

#ifndef BREVER_MAX_WINDOW_S
#define BREVER_MAX_WINDOW_S 5.46f // fenêtre max pré-delay/reverse (2.73 divise la RAM par 2)
#endif

namespace brever {

class FdnReverb {
public:
	struct Controls {
		float preDelay;   // échantillons
		float revWindow;  // échantillons
		bool reverse;
		float decayGain;  // 0..1.2 (gain de boucle)
		float absorb;     // 0..1
		float depth;      // -1..1 (<0 cyclique, >0 ergodique, >0.75 shimmer)
		float lfoHz;
		float tilt;       // -1..1
	};

	void init(float sr) {
		sampleRate = sr;
		pre.init(sr, BREVER_MAX_WINDOW_S);
		shim.init(sr);
		static const float kLineMs[4] = {61.f, 73.f, 85.f, 97.f};
		static const uint32_t kApSamples48k[4] = {149, 211, 283, 349};
		float maxLen = 0.f;
		for (int i = 0; i < 4; i++) {
			baseLen[i] = (float) nextPrime((uint32_t) (kLineMs[i] * 0.001f * sr + 0.5f));
			if (baseLen[i] > maxLen)
				maxLen = baseLen[i];
			ap[i].init(nextPrime((uint32_t) ((float) kApSamples48k[i] * sr / 48000.f + 0.5f)));
		}
		uint32_t sz = nextPow2((uint32_t) (maxLen * (1.f + kMod * 1.05f)) + 8);
		for (int i = 0; i < 4; i++)
			line[i].init(sz);
		maxLenAllowed = (float) sz - 4.f;
		dcR = 1.f - 6.28318531f * 5.f / sr;
		envA = 1.f - std::exp(-4.f / (0.005f * sr));
		envR = 1.f - std::exp(-4.f / (0.050f * sr));
		configured = false;
		lastAbsorb = -1.f;
		lastLfoHz = -1.f;
		lastTilt = 2.f;
		resetStates();
	}

	void reset() {
		pre.reset();
		shim.reset();
		for (int i = 0; i < 4; i++) {
			ap[i].clear();
			line[i].clear();
		}
		resetStates();
	}

	void resetLfo() {
		lfoC = 1.f;
		lfoS = 0.f;
	}

	// Appelé tous les `blockSamples` échantillons : calculs coûteux (exp, pow, trig) ici uniquement.
	void setControls(const Controls &c, int blockSamples) {
		float inv = 1.f / (float) blockSamples;
		float maxWin = pre.maxWindowSamples();
		float pd = clampf(c.preDelay, 1.f, maxWin);
		float wn = clampf(c.revWindow, 16.f, maxWin);
		if (!configured) {
			preCur = pd;
			winCur = wn;
			configured = true;
		}
		preStep = (pd - preCur) * inv;
		winStep = (wn - winCur) * inv;
		reverse = c.reverse;

		// Boucle de rétroaction
		float g = clampf(c.decayGain, 0.f, 1.2f);
		decayG = g;
		satOn = g > 0.98f;
		inG = 0.5f * (1.f - 0.6f * (g > 1.f ? 1.f : g));

		// ABSORB : 0..0.33 = diffusion (gain passe-tout 0..0.75), 0.33..1 = amortissement (20 kHz -> 800 Hz)
		if (c.absorb != lastAbsorb) {
			lastAbsorb = c.absorb;
			float a = clampf(c.absorb, 0.f, 1.f);
			apG = a < 0.33f ? 0.75f * a / 0.33f : 0.75f;
			float t = clampf((a - 0.33f) / 0.67f, 0.f, 1.f);
			if (t <= 0.f) {
				dampA = 1.f;
			}
			else {
				float fc = 20000.f * std::pow(0.04f, t);
				dampA = 1.f - std::exp(-6.28318531f * fc / sampleRate);
			}
		}

		// DEPTH : 0 = rien ; <0 modulation cyclique ; >0 modulation ergodique ; >0.75 shimmer
		float d = clampf(c.depth, -1.f, 1.f);
		float ad = d < 0.f ? -d : d;
		float amt = ad < 0.002f ? 0.f : ad * (0.3f + 0.7f * ad);
		cycAmt = d < 0.f ? amt : 0.f;
		ergAmt = d > 0.f ? amt : 0.f;
		modActive = amt > 0.f;
		if (d > 0.75f) {
			float x = (d - 0.75f) * 4.f;
			shimAmt = x * x * (3.f - 2.f * x) * 0.35f;
		}
		else {
			shimAmt = 0.f;
		}
		shimWrite = d > 0.5f;

		// LFO
		if (std::fabs(c.lfoHz - lastLfoHz) > 1e-4f * (lastLfoHz > 0.f ? lastLfoHz : 1.f)) {
			lastLfoHz = c.lfoHz;
			float w = 6.28318531f * c.lfoHz / sampleRate;
			rotC = std::cos(w);
			rotS = std::sin(w);
			noiseInc = clampf(c.lfoHz / sampleRate, 0.f, 0.5f);
		}

		// TILT : -1 => graves +12 dB / aigus -24 dB ; +1 => l'inverse
		if (std::fabs(c.tilt - lastTilt) > 0.003f) {
			lastTilt = c.tilt;
			tiltOn = std::fabs(c.tilt) > 0.01f;
			if (tiltOn) {
				lowCoef.setLowShelf(sampleRate, 300.f, -12.f * c.tilt);
				highCoef.setHighShelf(sampleRate, 3000.f, 24.f * c.tilt);
			}
		}
	}

	inline void process(float x, float sizeNorm, float &outL, float &outR) {
		preCur += preStep;
		winCur += winStep;
		bool wrapped = false;
		float pd = pre.process(x, preCur, winCur, reverse, wrapped);
		if (wrapped)
			wrapFlag = true;

		// Diffusion : chaque étage alimente une ligne du FDN
		float a0 = ap[0].process(pd, apG);
		float a1 = ap[1].process(a0, apG);
		float a2 = ap[2].process(a1, apG);
		float a3 = ap[3].process(a2, apG);

		// LFO en quadrature (rotation complexe, 8 flops) : sert à la modulation cyclique et à la LED
		float nc = lfoC * rotC - lfoS * rotS;
		float ns = lfoS * rotC + lfoC * rotS;
		float k = 1.5f - 0.5f * (nc * nc + ns * ns);
		lfoC = nc * k;
		lfoS = ns * k;

		float m0 = 0.f, m1 = 0.f, m2 = 0.f, m3 = 0.f;
		if (modActive) {
			float e0 = 0.f, e1 = 0.f, e2 = 0.f, e3 = 0.f;
			if (ergAmt > 0.f) {
				noisePh += noiseInc;
				if (noisePh >= 1.f) {
					noisePh -= 1.f;
					for (int i = 0; i < 4; i++) {
						nPrev[i] = nNext[i];
						nNext[i] = rng.next();
					}
				}
				float sm = noisePh * noisePh * (3.f - 2.f * noisePh);
				e0 = nPrev[0] + (nNext[0] - nPrev[0]) * sm;
				e1 = nPrev[1] + (nNext[1] - nPrev[1]) * sm;
				e2 = nPrev[2] + (nNext[2] - nPrev[2]) * sm;
				e3 = nPrev[3] + (nNext[3] - nPrev[3]) * sm;
			}
			m0 = cycAmt * lfoS + ergAmt * e0;
			m1 = cycAmt * lfoC + ergAmt * e1;
			m2 = -cycAmt * lfoS + ergAmt * e2;
			m3 = -cycAmt * lfoC + ergAmt * e3;
		}

		// Longueurs des lignes : base * 2^(6*(size-1)) => rapport 64:1 (= racine cubique du rapport de volumes)
		float scale = fastExp2(6.f * (sizeNorm - 1.f));
		float z0 = readLine(0, baseLen[0] * scale * (1.f + kMod * m0));
		float z1 = readLine(1, baseLen[1] * scale * (1.f + kMod * m1));
		float z2 = readLine(2, baseLen[2] * scale * (1.f + kMod * m2));
		float z3 = readLine(3, baseLen[3] * scale * (1.f + kMod * m3));

		// Amortissement (passe-bas 1 pôle)
		lp[0] += dampA * (z0 - lp[0]);
		lp[1] += dampA * (z1 - lp[1]);
		lp[2] += dampA * (z2 - lp[2]);
		lp[3] += dampA * (z3 - lp[3]);
		float d0 = lp[0], d1 = lp[1], d2 = lp[2], d3 = lp[3];

		// Shimmer (+1 octave) injecté dans la boucle
		float inj = 0.f;
		if (shimAmt > 0.f)
			inj = shimAmt * shim.tap();

		// Matrice de Hadamard 4x4 normalisée (8 additions)
		float s01 = d0 + d1, s23 = d2 + d3, t01 = d0 - d1, t23 = d2 - d3;
		float f0 = decayG * 0.5f * (s01 + s23) + inG * a0 + inj;
		float f1 = decayG * 0.5f * (t01 + t23) + inG * a1 + inj;
		float f2 = decayG * 0.5f * (s01 - s23) + inG * a2 + inj;
		float f3 = decayG * 0.5f * (t01 - t23) + inG * a3 + inj;

		// Saturation uniquement si le gain de boucle peut dépasser 1
		if (satOn) {
			f0 = satCubic(f0);
			f1 = satCubic(f1);
			f2 = satCubic(f2);
			f3 = satCubic(f3);
		}
		// Bloqueur de continu dans la boucle
		float y0 = f0 - dcX[0] + dcR * dcY[0];
		dcX[0] = f0;
		dcY[0] = y0;
		float y1 = f1 - dcX[1] + dcR * dcY[1];
		dcX[1] = f1;
		dcY[1] = y1;
		float y2 = f2 - dcX[2] + dcR * dcY[2];
		dcX[2] = f2;
		dcY[2] = y2;
		float y3 = f3 - dcX[3] + dcR * dcY[3];
		dcX[3] = f3;
		dcY[3] = y3;
		line[0].write(y0);
		line[1].write(y1);
		line[2].write(y2);
		line[3].write(y3);
		if (shimWrite)
			shim.write(0.25f * (d0 + d1 + d2 + d3));

		// Sorties stéréo : deux lignes de Hadamard orthogonales => canaux décorrélés
		float yL = 0.5f * (d0 + d1 - d2 - d3);
		float yR = 0.5f * (d0 - d1 + d2 - d3);
		if (tiltOn) {
			yL = tiltHighL.process(highCoef, tiltLowL.process(lowCoef, yL));
			yR = tiltHighR.process(highCoef, tiltLowR.process(lowCoef, yR));
		}
		outL = yL;
		outR = yR;

		// Suiveur d'enveloppe décimé par 4
		envAcc += std::fabs(d0) + std::fabs(d1) + std::fabs(d2) + std::fabs(d3);
		if (++envCnt >= 4) {
			float v = envAcc * 0.0625f;
			envAcc = 0.f;
			envCnt = 0;
			env += (v > env ? envA : envR) * (v - env);
		}
	}

	float envelope() const {
		return env;
	}
	float lfoSine() const {
		return lfoS;
	}
	bool popReverseWrap() {
		bool w = wrapFlag;
		wrapFlag = false;
		return w;
	}
	float maxWindowSeconds() const {
		return pre.maxWindowSamples() / sampleRate;
	}

private:
	static constexpr float kMod = 0.06f; // excursion relative max de la longueur des lignes

	inline float readLine(int i, float len) {
		len = clampf(len, 2.f, maxLenAllowed);
#ifdef BREVER_HERMITE
		return line[i].readHermite(len);
#else
		return line[i].read(len);
#endif
	}

	void resetStates() {
		for (int i = 0; i < 4; i++) {
			lp[i] = 0.f;
			dcX[i] = 0.f;
			dcY[i] = 0.f;
			nPrev[i] = 0.f;
			nNext[i] = 0.f;
		}
		tiltLowL.clear();
		tiltHighL.clear();
		tiltLowR.clear();
		tiltHighR.clear();
		envAcc = 0.f;
		envCnt = 0;
		env = 0.f;
		noisePh = 0.f;
		lfoC = 1.f;
		lfoS = 0.f;
		wrapFlag = false;
	}

	float sampleRate = 48000.f;
	PreDelayReverse pre;
	OctaveShifter shim;
	Allpass ap[4];
	DelayLine line[4];
	float baseLen[4] = {1.f, 1.f, 1.f, 1.f};
	float maxLenAllowed = 1000.f;

	bool configured = false;
	float preCur = 1000.f, preStep = 0.f, winCur = 1000.f, winStep = 0.f;
	bool reverse = false;

	float decayG = 0.f, inG = 0.5f, apG = 0.f, dampA = 1.f;
	bool satOn = false;
	float lastAbsorb = -1.f;

	float cycAmt = 0.f, ergAmt = 0.f, shimAmt = 0.f;
	bool modActive = false, shimWrite = false;

	float lfoC = 1.f, lfoS = 0.f, rotC = 1.f, rotS = 0.f, lastLfoHz = -1.f;
	float noisePh = 0.f, noiseInc = 0.f;
	float nPrev[4], nNext[4];
	XorShift rng;

	float lp[4], dcX[4], dcY[4], dcR = 0.999f;

	bool tiltOn = false;
	float lastTilt = 2.f;
	BiquadCoef lowCoef, highCoef;
	BiquadState tiltLowL, tiltHighL, tiltLowR, tiltHighR;

	float envAcc = 0.f, env = 0.f, envA = 0.1f, envR = 0.01f;
	int envCnt = 0;
	bool wrapFlag = false;
};

} // namespace brever
