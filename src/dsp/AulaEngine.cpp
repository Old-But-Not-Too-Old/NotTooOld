// AULA - moteur de reverb stereo, independant de VCV Rack.
#include "AulaEngine.hpp"

namespace aula {

// ---------------------------------------------------------------------------
// Tables
// ---------------------------------------------------------------------------

// Longueurs FDN de base (ms) pour le mode Hall, Size = 75 %.
static const float kFdnBaseMs[8] = {37.1f, 43.7f, 51.3f, 59.9f, 67.1f, 75.3f, 83.9f, 97.1f};
// Lignes retenues en qualite Eco (4 lignes, bien reparties).
static const int kEcoLines[4] = {1, 3, 5, 7};
// Facteur d'echelle du tank par mode.
static const float kModeScale[NUM_MODES] = {0.3f, 0.5f, 1.0f, 1.0f, 1.0f, 1.5f};
// Signes d'injection et lignes de sortie (rangs de Hadamard orthogonaux).
static const float kInSign[8] = {1.f, 1.f, -1.f, 1.f, -1.f, -1.f, 1.f, -1.f};
static const float kOutL[8] = {1.f, -1.f, 1.f, -1.f, 1.f, -1.f, 1.f, -1.f};
static const float kOutR[8] = {1.f, 1.f, -1.f, -1.f, 1.f, 1.f, -1.f, -1.f};

static const float kFdnMaxMs = 200.f;
static const float kModMaxMs = 2.f;

// Reflexions precoces par mode : etalement (ms) et niveau.
static const float kErSpreadMs[NUM_MODES] = {30.f, 45.f, 90.f, 12.f, 12.f, 70.f};
static const float kErLevel[NUM_MODES] = {1.0f, 0.6f, 0.8f, 0.3f, 0.3f, 0.5f};

// Diffuseur d'entree (ms) et passe-tout des precoces (ms).
static const float kDiffMs[2][4] = {{4.771f, 3.595f, 12.73f, 9.307f}, {4.993f, 3.811f, 13.37f, 9.881f}};
static const float kErApMs[2][2] = {{1.31f, 2.13f}, {1.47f, 1.97f}};

// Plaque de Dattorro (echantillons a 29761 Hz).
static const float kPlateRefRate = 29761.f;
static const float kPlateLen[8] = {672.f, 4453.f, 1800.f, 3720.f, 908.f, 4217.f, 2656.f, 3163.f};
static const float kPlateTap[14] = {266.f, 2974.f, 1913.f, 1996.f, 1990.f, 187.f, 1066.f,
                                    353.f, 3627.f, 1228.f, 2673.f, 2111.f, 335.f, 121.f};
static const float kPlateMaxScale = 1.4f;
static const float kPlateExcursion = 16.f;

// Calibrage des niveaux de sortie (voir tests/engine_test.cpp).
static const float kFdnInGain = 0.5f;
static const float kFdnOutGain = 0.5f;
static const float kPlateOutGain = 0.6f;
// Correction de niveau par qualite et par mode : wet/dry ~ -5 dB sur bruit
// blanc a Decay 1,8 s (mesure par le test 2).
static const float kLevelTrim[NUM_QUALITIES][NUM_MODES] = {
    {0.64f, 0.90f, 1.08f, 1.60f, 1.60f, 1.47f},
    {0.66f, 0.89f, 1.04f, 1.17f, 1.17f, 1.47f},
    {0.62f, 0.85f, 1.04f, 1.10f, 1.12f, 1.44f},
};

// Limiteur de securite dans les boucles (n'agit qu'au-dela de +/-4).
static inline float loopLimit(float v) {
	if (std::fabs(v) > 4.f)
		return 4.f * tanhApprox(v * 0.25f);
	return v;
}

// ---------------------------------------------------------------------------
// Reflexions precoces
// ---------------------------------------------------------------------------

void EarlyReflections::allocate(float fs) {
	lineL.allocate((size_t)(kMaxMs * 1e-3f * fs) + 4);
	lineR.allocate((size_t)(kMaxMs * 1e-3f * fs) + 4);
	for (int i = 0; i < 2; i++) {
		apL[i].d.allocate((size_t)(3e-3f * fs) + 4);
		apR[i].d.allocate((size_t)(3e-3f * fs) + 4);
		apLen[0][i] = (uint32_t)std::max(1.f, std::round(kErApMs[0][i] * 1e-3f * fs));
		apLen[1][i] = (uint32_t)std::max(1.f, std::round(kErApMs[1][i] * 1e-3f * fs));
	}
}

void EarlyReflections::clearState() {
	lineL.clear();
	lineR.clear();
	for (int i = 0; i < 2; i++) {
		apL[i].d.clear();
		apR[i].d.clear();
	}
}

void EarlyReflections::configure(int mode, int quality) {
	numTaps = (quality == QUALITY_ECO) ? 8 : 16;
	level = kErLevel[mode];
	float spread = kErSpreadMs[mode];
	Rng r;
	r.s = 0x9E3779B9u ^ (uint32_t)(mode * 7919 + 1);
	float sumL = 0.f, sumR = 0.f;
	for (int k = 0; k < numTaps; k++) {
		float base = spread * std::pow((k + 0.5f) / numTaps, 0.9f);
		tapMsL[k] = base * (1.f + 0.15f * r.bipolar());
		tapMsR[k] = base * (1.f + 0.15f * r.bipolar());
		float w = std::exp(-2.5f * k / numTaps);
		tapGainL[k] = (r.next() & 0x100) ? w : -w;
		tapGainR[k] = (r.next() & 0x100) ? w : -w;
		sumL += w * w;
		sumR += w * w;
	}
	float nL = 1.f / std::sqrt(sumL), nR = 1.f / std::sqrt(sumR);
	for (int k = 0; k < numTaps; k++) {
		tapGainL[k] *= nL;
		tapGainR[k] *= nR;
	}
}

void EarlyReflections::updateBlock(float earlySize, float fs) {
	float scale = (0.3f + 1.2f * earlySize) * 1e-3f * fs;
	float maxPos = lineL.maxDelay();
	for (int k = 0; k < numTaps; k++) {
		tapPosL[k] = clampf(tapMsL[k] * scale, 1.f, maxPos);
		tapPosR[k] = clampf(tapMsR[k] * scale, 1.f, maxPos);
	}
}

inline void EarlyReflections::process(float xL, float xR, float& yL, float& yR) {
	float eL = 0.f, eR = 0.f;
	for (int k = 0; k < numTaps; k++) {
		eL += tapGainL[k] * lineL.readLin(tapPosL[k]);
		eR += tapGainR[k] * lineR.readLin(tapPosR[k]);
	}
	lineL.write(xL);
	lineR.write(xR);
	eL = apL[0].processInt(eL, apLen[0][0], 0.6f);
	eL = apL[1].processInt(eL, apLen[0][1], 0.6f);
	eR = apR[0].processInt(eR, apLen[1][0], 0.6f);
	eR = apR[1].processInt(eR, apLen[1][1], 0.6f);
	yL = eL * level;
	yR = eR * level;
}

void EarlyReflections::collectBuffers(std::vector<DelayLine*>& out) {
	out.push_back(&lineL);
	out.push_back(&lineR);
	for (int i = 0; i < 2; i++) {
		out.push_back(&apL[i].d);
		out.push_back(&apR[i].d);
	}
}

// ---------------------------------------------------------------------------
// Queue tardive
// ---------------------------------------------------------------------------

void LateReverb::allocate(float fsMax) {
	for (int i = 0; i < 4; i++) {
		diffL[i].d.allocate((size_t)(15e-3f * fsMax) + 4);
		diffR[i].d.allocate((size_t)(15e-3f * fsMax) + 4);
	}
	for (int i = 0; i < kMaxLines; i++)
		line[i].allocate((size_t)(kFdnMaxMs * 1e-3f * fsMax) + 8);

	float s = fsMax / kPlateRefRate * kPlateMaxScale;
	size_t exc = (size_t)(kPlateExcursion * fsMax / kPlateRefRate) + 8;
	plApA1.d.allocate((size_t)(kPlateLen[0] * s) + exc);
	plDA1.allocate((size_t)(kPlateLen[1] * s) + 8);
	plApA2.d.allocate((size_t)(kPlateLen[2] * s) + 8);
	plDA2.allocate((size_t)(kPlateLen[3] * s) + 8);
	plApB1.d.allocate((size_t)(kPlateLen[4] * s) + exc);
	plDB1.allocate((size_t)(kPlateLen[5] * s) + 8);
	plApB2.d.allocate((size_t)(kPlateLen[6] * s) + 8);
	plDB2.allocate((size_t)(kPlateLen[7] * s) + 8);
}

void LateReverb::collectBuffers(std::vector<DelayLine*>& out) {
	for (int i = 0; i < 4; i++) {
		out.push_back(&diffL[i].d);
		out.push_back(&diffR[i].d);
	}
	for (int i = 0; i < kMaxLines; i++)
		out.push_back(&line[i]);
	out.push_back(&plApA1.d);
	out.push_back(&plDA1);
	out.push_back(&plApA2.d);
	out.push_back(&plDA2);
	out.push_back(&plApB1.d);
	out.push_back(&plDB1);
	out.push_back(&plApB2.d);
	out.push_back(&plDB2);
}

void LateReverb::clearState() {
	for (int i = 0; i < kMaxLines; i++) {
		shelfLp[i] = 0.f;
		noise[i] = 0.f;
	}
	plLpA = plLpB = 0.f;
}

void LateReverb::configure(int newMode, int newQuality, float tankRate) {
	mode = newMode;
	quality = newQuality;
	rate = tankRate;
	blockLen = (quality == QUALITY_ECO) ? 8 : 16;

	numLines = (quality == QUALITY_ECO) ? 4 : 8;
	numModulated = (quality == QUALITY_ECO) ? 2 : (quality == QUALITY_STANDARD ? 4 : 8);
	for (int i = 0; i < numLines; i++)
		lineBaseMs[i] = (numLines == 4) ? kFdnBaseMs[kEcoLines[i]] : kFdnBaseMs[i];
	inGain = kFdnInGain * std::sqrt(8.f / numLines);
	trim = kLevelTrim[quality][mode];
	outGain = kFdnOutGain * std::sqrt(8.f / numLines) * trim;

	for (int c = 0; c < 2; c++)
		for (int i = 0; i < 4; i++)
			diffLen[c][i] = (uint32_t)std::max(1.f, std::round(kDiffMs[c][i] * 1e-3f * rate));

	// Phases des LFO reparties.
	int nLfo = std::max(numModulated, 2);
	for (int i = 0; i < kMaxLines; i++) {
		float ph = 2.f * kPi * (float)i / (float)nLfo;
		lfoS[i] = std::sin(ph);
		lfoC[i] = std::cos(ph);
	}
	rng.s = 0xA5A5F00Du ^ (uint32_t)(mode * 131 + quality);
}

inline float LateReverb::readTank(const DelayLine& d, float pos) const {
	if (quality == QUALITY_HIGH)
		return d.readHermite(std::max(pos, 2.f));
	return d.readLin(pos);
}

void LateReverb::updateBlock(const Controls& c, float freezeAmt, bool snap) {
	float live = 1.f - freezeAmt;

	// Diffusion d'entree
	float d = clampf(c.diffusion, 0.f, 1.f);
	diffG[0] = diffG[1] = 0.75f * d;
	diffG[2] = diffG[3] = 0.625f * d;

	// Modulation : LFO en quadrature (rotation), renormalises a chaque bloc.
	float w = 2.f * kPi * c.modRate / rate;
	lfoCos = std::cos(w);
	lfoSin = std::sin(w);
	for (int i = 0; i < kMaxLines; i++) {
		float m = lfoS[i] * lfoS[i] + lfoC[i] * lfoC[i];
		float r = 1.5f - 0.5f * m;
		lfoS[i] *= r;
		lfoC[i] *= r;
	}
	float depth = c.modDepth * (mode == MODE_AMBIENT ? 1.5f : 1.f);

	// Temps de decroissance par bande
	float tLow = c.decay * c.bassMult;
	float tHigh = c.decay * (1.f - 0.9f * c.highDamp) * (mode == MODE_PLATE_DARK ? 0.5f : 1.f);
	float xo = (mode == MODE_PLATE_DARK) ? std::max(c.crossover, 2500.f) : c.crossover;
	shelfA = 1.f - std::exp(-2.f * kPi * clampf(xo, 20.f, 0.45f * rate) / rate);

	if (!isPlate(mode)) {
		modAmp = depth * kModMaxMs * 1e-3f * rate * live;
		float sizeScale = kModeScale[mode] * (0.25f + c.size);
		float msToSamp = 1e-3f * rate;
		for (int i = 0; i < numLines; i++) {
			float target = std::round(lineBaseMs[i] * sizeScale * msToSamp);
			if (i < numModulated) {
				// Derive aleatoire lente (bruit lisse), en plus du sinus.
				if ((rng.next() & 63) == 0)
					noiseTarget[i] = rng.bipolar();
				noise[i] += 0.05f * (noiseTarget[i] - noise[i]);
				target += noise[i] * modAmp * 0.3f;
			}
			target = clampf(target, 4.f, line[i].maxDelay() - modAmp - 4.f);
			if (snap)
				lineLen[i].snap(target);
			else
				lineLen[i].setTarget(target, blockLen);

			float len = lineLen[i].value;
			gLow[i] = lerpf(rt60Gain(len, tLow, rate), 1.f, freezeAmt);
			gHigh[i] = lerpf(rt60Gain(len, tHigh, rate), 1.f, freezeAmt);
		}
	}
	else {
		plScale = rate / kPlateRefRate * (0.6f + 0.8f * c.size);
		for (int i = 0; i < 8; i++) {
			float target = std::max(2.f, std::round(kPlateLen[i] * plScale));
			if (snap)
				plLen[i].snap(target);
			else
				plLen[i].setTarget(target, blockLen);
		}
		for (int i = 0; i < 14; i++)
			plTap[i] = std::max(1.f, kPlateTap[i] * plScale);
		plExcursion = std::min(depth * kPlateExcursion * rate / kPlateRefRate * live,
		                       plLen[0].value - 3.f);
		float lenA = plLen[0].value + plLen[1].value + plLen[2].value + plLen[3].value;
		float lenB = plLen[4].value + plLen[5].value + plLen[6].value + plLen[7].value;
		plGLowA = lerpf(rt60Gain(lenA, tLow, rate), 1.f, freezeAmt);
		plGHighA = lerpf(rt60Gain(lenA, tHigh, rate), 1.f, freezeAmt);
		plGLowB = lerpf(rt60Gain(lenB, tLow, rate), 1.f, freezeAmt);
		plGHighB = lerpf(rt60Gain(lenB, tHigh, rate), 1.f, freezeAmt);
	}
}

inline void LateReverb::processFdn(float xL, float xR, float& yL, float& yR) {
	float y[kMaxLines];
	const int n = numLines;
	const float sinAmp = modAmp * 0.7f;
	for (int i = 0; i < n; i++) {
		float pos = lineLen[i].tick();
		if (i < numModulated) {
			float s = lfoS[i] * lfoCos + lfoC[i] * lfoSin;
			float c = lfoC[i] * lfoCos - lfoS[i] * lfoSin;
			lfoS[i] = s;
			lfoC[i] = c;
			pos += s * sinAmp;
		}
		y[i] = readTank(line[i], pos);
	}

	// Amortissement 2 bandes + gain de decroissance.
	for (int i = 0; i < n; i++) {
		shelfLp[i] += shelfA * (y[i] - shelfLp[i]);
		y[i] = gLow[i] * shelfLp[i] + gHigh[i] * (y[i] - shelfLp[i]);
	}

	float oL = 0.f, oR = 0.f;
	for (int i = 0; i < n; i++) {
		oL += kOutL[i] * y[i];
		oR += kOutR[i] * y[i];
	}

	// Matrice de Hadamard normalisee (transformee rapide).
	for (int h = 1; h < n; h <<= 1) {
		for (int i = 0; i < n; i += h * 2) {
			for (int j = i; j < i + h; j++) {
				float a = y[j], b = y[j + h];
				y[j] = a + b;
				y[j + h] = a - b;
			}
		}
	}
	const float norm = (n == 8) ? 0.35355339f : 0.5f;

	for (int i = 0; i < n; i++) {
		float v = y[i] * norm + inGain * kInSign[i] * ((i & 1) ? xR : xL);
		line[i].write(loopLimit(v));
	}
	yL = oL * outGain;
	yR = oR * outGain;
}

inline void LateReverb::processPlate(float xL, float xR, float& yL, float& yR) {
	float lA1 = plLen[0].tick(), lA1d = plLen[1].tick(), lA2 = plLen[2].tick(), lA2d = plLen[3].tick();
	float lB1 = plLen[4].tick(), lB1d = plLen[5].tick(), lB2 = plLen[6].tick(), lB2d = plLen[7].tick();

	// Deux LFO en quadrature pour les passe-tout modules.
	for (int i = 0; i < 2; i++) {
		float s = lfoS[i] * lfoCos + lfoC[i] * lfoSin;
		float c = lfoC[i] * lfoCos - lfoS[i] * lfoSin;
		lfoS[i] = s;
		lfoC[i] = c;
	}
	float modA = lA1 + plExcursion * lfoS[0];
	float modB = lB1 + plExcursion * lfoS[1];

	float crossA = plDA2.readLin(lA2d);
	float crossB = plDB2.readLin(lB2d);

	// Moitie A
	float a = xL + crossB;
	a = (quality == QUALITY_HIGH) ? plApA1.processHermite(a, std::max(modA, 2.f), -0.7f)
	                              : plApA1.processLin(a, modA, -0.7f);
	float dA = plDA1.readLin(lA1d);
	plDA1.write(loopLimit(a));
	plLpA += shelfA * (dA - plLpA);
	dA = plGLowA * plLpA + plGHighA * (dA - plLpA);
	dA = plApA2.processLin(dA, lA2, 0.5f);
	plDA2.write(dA);

	// Moitie B
	float b = xR + crossA;
	b = (quality == QUALITY_HIGH) ? plApB1.processHermite(b, std::max(modB, 2.f), -0.7f)
	                              : plApB1.processLin(b, modB, -0.7f);
	float dB = plDB1.readLin(lB1d);
	plDB1.write(loopLimit(b));
	plLpB += shelfA * (dB - plLpB);
	dB = plGLowB * plLpB + plGHighB * (dB - plLpB);
	dB = plApB2.processLin(dB, lB2, 0.5f);
	plDB2.write(dB);

	// Prises de sortie (Dattorro).
	const float* t = plTap;
	yL = plDB1.readLin(t[0]) + plDB1.readLin(t[1]) - plApB2.d.readLin(t[2]) + plDB2.readLin(t[3])
	     - plDA1.readLin(t[4]) - plApA2.d.readLin(t[5]) - plDA2.readLin(t[6]);
	yR = plDA1.readLin(t[7]) + plDA1.readLin(t[8]) - plApA2.d.readLin(t[9]) + plDA2.readLin(t[10])
	     - plDB1.readLin(t[11]) - plApB2.d.readLin(t[12]) - plDB2.readLin(t[13]);
	yL *= kPlateOutGain * trim;
	yR *= kPlateOutGain * trim;
}

inline void LateReverb::process(float xL, float xR, float& yL, float& yR) {
	for (int i = 0; i < 4; i++) {
		xL = diffL[i].processInt(xL, diffLen[0][i], diffG[i]);
		xR = diffR[i].processInt(xR, diffLen[1][i], diffG[i]);
	}
	if (isPlate(mode))
		processPlate(xL, xR, yL, yR);
	else
		processFdn(xL, xR, yL, yR);
}

// ---------------------------------------------------------------------------
// Moteur
// ---------------------------------------------------------------------------

void Engine::setSampleRate(float newFs) {
	fs = std::max(newFs, 8000.f);
	pdL.allocate((size_t)(0.6f * fs) + 8);
	pdR.allocate((size_t)(0.6f * fs) + 8);
	er.allocate(fs);
	late.allocate(fs);

	allBuffers.clear();
	allBuffers.push_back(&pdL);
	allBuffers.push_back(&pdR);
	er.collectBuffers(allBuffers);
	late.collectBuffers(allBuffers);

	dcL.setCutoff(5.f, fs);
	dcR.setCutoff(5.f, fs);
	dcL.reset();
	dcR.reset();
	lcL.reset();
	lcR.reset();
	hcL.reset();
	hcR.reset();

	float blockSec = (float)kBlock / fs;
	smoothA10 = 1.f - std::exp(-blockSec / 0.010f);
	smoothA20 = 1.f - std::exp(-blockSec / 0.020f);
	smoothA100 = 1.f - std::exp(-blockSec / 0.100f);

	sm = ctl;
	freezeAmt = ctl.freeze ? 1.f : 0.f;
	state = STATE_RUN;
	switchGain = 1.f;
	clearRequested = false;
	pendingClear = false;
	halfPhase = 0;
	accL = accR = lateCurL = lateCurR = latePrevL = latePrevR = 0.f;
	late.clearState();
	applyConfiguration(true);

	pdPos.snap(clampf(sm.predelayMs * 1e-3f * fs, 1.f, pdL.maxDelay()));
	gSwitch.snap(1.f);
	gInput.snap(1.f - freezeAmt);
	gDry.snap(std::cos(sm.mix * 0.5f * kPi));
	gWet.snap(std::sin(sm.mix * 0.5f * kPi) * sm.wetTrim);
	gEarly.snap(std::cos(sm.earlyLate * 0.5f * kPi));
	gLate.snap(std::sin(sm.earlyLate * 0.5f * kPi));
	gWidth.snap(sm.width);
	blockPos = 0;
	allocated = true;
}

void Engine::applyConfiguration(bool snap) {
	curMode = std::min(std::max(ctl.mode, 0), NUM_MODES - 1);
	curQuality = std::min(std::max(ctl.quality, 0), NUM_QUALITIES - 1);
	halfRate = (curQuality == QUALITY_ECO);
	float tankRate = halfRate ? 0.5f * fs : fs;
	er.configure(curMode, curQuality);
	er.updateBlock(sm.earlySize, fs);
	late.configure(curMode, curQuality, tankRate);
	late.updateBlock(sm, freezeAmt, snap);
}

bool Engine::clearChunk(size_t maxFloats) {
	size_t left = maxFloats;
	while (clearBuf < allBuffers.size() && left > 0) {
		DelayLine* d = allBuffers[clearBuf];
		size_t n = std::min(left, d->size() - clearOff);
		std::memset(&d->buf[clearOff], 0, n * sizeof(float));
		clearOff += n;
		left -= n;
		if (clearOff >= d->size()) {
			clearBuf++;
			clearOff = 0;
		}
	}
	return clearBuf >= allBuffers.size();
}

static inline void smoothTo(float& v, float target, float a) {
	v += a * (target - v);
	if (std::fabs(target - v) <= 1e-5f * std::max(1.f, std::fabs(target)))
		v = target;
}

void Engine::updateBlock() {
	// 1. Lissage des controles
	smoothTo(sm.mix, ctl.mix, smoothA10);
	smoothTo(sm.predelayMs, ctl.predelayMs, smoothA20);
	smoothTo(sm.decay, ctl.decay, smoothA10);
	smoothTo(sm.size, ctl.size, smoothA100);
	smoothTo(sm.earlySize, ctl.earlySize, smoothA10);
	smoothTo(sm.earlyLate, ctl.earlyLate, smoothA10);
	smoothTo(sm.diffusion, ctl.diffusion, smoothA10);
	smoothTo(sm.modRate, ctl.modRate, smoothA10);
	smoothTo(sm.modDepth, ctl.modDepth, smoothA10);
	smoothTo(sm.lowCut, ctl.lowCut, smoothA10);
	smoothTo(sm.highCut, ctl.highCut, smoothA10);
	smoothTo(sm.bassMult, ctl.bassMult, smoothA10);
	smoothTo(sm.highDamp, ctl.highDamp, smoothA10);
	smoothTo(sm.crossover, ctl.crossover, smoothA10);
	smoothTo(sm.width, ctl.width, smoothA10);
	smoothTo(sm.wetTrim, ctl.wetTrim, smoothA10);

	float freezeStep = (float)kBlock / (0.020f * fs);
	freezeAmt = clampf(freezeAmt + (ctl.freeze ? freezeStep : -freezeStep), 0.f, 1.f);

	// 2. Commutations (mode, qualite, clear) sans clic
	bool configChange = (ctl.mode != curMode) || (ctl.quality != curQuality);
	switch (state) {
		case STATE_RUN:
			if (clearRequested || configChange) {
				// Un changement de mode ou de qualite vide aussi le tank : un saut de
				// longueur de ligne laisserait sinon une discontinuite tourner en boucle.
				pendingClear = true;
				float dur = configChange ? 0.025f : 0.005f;
				switchStep = (float)kBlock / (dur * fs);
				clearRequested = false;
				state = STATE_FADE_OUT;
			}
			break;
		case STATE_FADE_OUT:
			switchGain -= switchStep;
			if (switchGain <= 0.f) {
				switchGain = 0.f;
				if (configChange)
					applyConfiguration(true);
				if (pendingClear) {
					state = STATE_CLEARING;
					clearBuf = clearOff = 0;
				}
				else {
					state = STATE_FADE_IN;
				}
			}
			break;
		case STATE_CLEARING:
			if (clearChunk(4096)) {
				late.clearState();
				lcL.reset();
				lcR.reset();
				hcL.reset();
				hcR.reset();
				halfPhase = 0;
				accL = accR = lateCurL = lateCurR = latePrevL = latePrevR = 0.f;
				pendingClear = false;
				applyConfiguration(true);
				state = STATE_FADE_IN;
			}
			break;
		case STATE_FADE_IN:
			switchGain += switchStep;
			if (switchGain >= 1.f) {
				switchGain = 1.f;
				state = STATE_RUN;
			}
			break;
	}

	// 3. Cibles de l'echantillon courant
	pdPos.setTarget(clampf(sm.predelayMs * 1e-3f * fs, 1.f, pdL.maxDelay()), kBlock);
	float hc = halfRate ? std::min(sm.highCut, 0.2f * fs) : sm.highCut;
	lcL.setCutoff(sm.lowCut, fs);
	hcL.setCutoff(hc, fs);
	lcR.a1 = lcL.a1;
	lcR.a2 = lcL.a2;
	lcR.a3 = lcL.a3;
	hcR.a1 = hcL.a1;
	hcR.a2 = hcL.a2;
	hcR.a3 = hcL.a3;

	if (state != STATE_CLEARING) {
		er.updateBlock(sm.earlySize, fs);
		late.updateBlock(sm, freezeAmt, false);
	}

	gDry.setTarget(std::cos(sm.mix * 0.5f * kPi), kBlock);
	gWet.setTarget(std::sin(sm.mix * 0.5f * kPi) * sm.wetTrim, kBlock);
	gEarly.setTarget(std::cos(sm.earlyLate * 0.5f * kPi), kBlock);
	gLate.setTarget(std::sin(sm.earlyLate * 0.5f * kPi), kBlock);
	gWidth.setTarget(sm.width, kBlock);
	gSwitch.setTarget(switchGain, kBlock);
	gInput.setTarget(1.f - freezeAmt, kBlock);
}

void Engine::process(float inL, float inR, float& outL, float& outR) {
	if (!allocated) {
		outL = inL;
		outR = inR;
		return;
	}
	if (blockPos == 0)
		updateBlock();
	blockPos = (blockPos + 1) & (kBlock - 1);

	const float dryG = gDry.tick(), wetG = gWet.tick();
	const float eG = gEarly.tick(), lG = gLate.tick();
	const float wd = gWidth.tick(), sw = gSwitch.tick(), ig = gInput.tick();
	const float pd = pdPos.tick();

	// +/-5 V -> +/-1
	const float dryL = inL * 0.2f, dryR = inR * 0.2f;
	float wetL = 0.f, wetR = 0.f;

	if (state != STATE_CLEARING) {
		float xL = pdL.readLin(pd), xR = pdR.readLin(pd);
		pdL.write(dcL.process(dryL));
		pdR.write(dcR.process(dryR));
		xL = hcL.lowpass(lcL.highpass(xL)) * ig;
		xR = hcR.lowpass(lcR.highpass(xR)) * ig;

		float eL, eR;
		er.process(xL, xR, eL, eR);

		float lL, lR;
		if (halfRate) {
			// Tank a demi-frequence : decimation par moyenne, sur-echantillonnage lineaire.
			if (halfPhase == 0) {
				accL = xL;
				accR = xR;
				lL = 0.5f * (latePrevL + lateCurL);
				lR = 0.5f * (latePrevR + lateCurR);
				halfPhase = 1;
			}
			else {
				float nL, nR;
				late.process(0.5f * (accL + xL), 0.5f * (accR + xR), nL, nR);
				latePrevL = lateCurL;
				latePrevR = lateCurR;
				lateCurL = nL;
				lateCurR = nR;
				lL = latePrevL;
				lR = latePrevR;
				halfPhase = 0;
			}
		}
		else {
			late.process(xL, xR, lL, lR);
		}

		wetL = eG * eL + lG * lL;
		wetR = eG * eR + lG * lR;
		float m = 0.5f * (wetL + wetR);
		float s = 0.5f * (wetL - wetR) * wd;
		wetL = (m + s) * sw;
		wetR = (m - s) * sw;
	}

	outL = softClip(dryG * dryL + wetG * wetL) * 5.f;
	outR = softClip(dryG * dryR + wetG * wetR) * 5.f;
}

} // namespace aula
