// Tests de PaletteVoice (adaptateur) : selection, fondu, isolation entre instances, fuzz.
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <memory>

#include "PaletteVoice.hpp"
#include "generated_syx_banks.hpp"

using namespace twine;

static int g_fail = 0;
#define CHECK(cond)                                                              \
  do {                                                                           \
    if (!(cond)) { std::printf("ECHEC %s:%d  %s\n", __FILE__, __LINE__, #cond); ++g_fail; } \
  } while (0)

static const size_t kBlock = 12;

struct Hasher {
  uint32_t h;
  Hasher() : h(2166136261u) {}
  void add(float v) {
    int32_t q = (int32_t)std::lrintf(v * 32768.0f);
    h = (h ^ (uint32_t)q) * 16777619u;
  }
};

static bool Sane(const float* v, size_t n) {
  for (size_t i = 0; i < n; ++i) {
    if (!std::isfinite(v[i]) || std::fabs(v[i]) > 1.0001f) return false;
  }
  return true;
}

static float Rms(PaletteVoice* v, const Controls& c, int blocks) {
  float out[kBlock], aux[kBlock];
  double acc = 0; long n = 0;
  for (int b = 0; b < blocks; ++b) {
    v->render(c, out, aux, kBlock);
    CHECK(Sane(out, kBlock) && Sane(aux, kBlock));
    for (size_t i = 0; i < kBlock; ++i) { acc += out[i] * out[i]; ++n; }
  }
  return (float)std::sqrt(acc / (double)n);
}

static void RunUntilIdle(PaletteVoice* v, const Controls& c, int maxBlocks) {
  float out[kBlock], aux[kBlock];
  for (int b = 0; b < maxBlocks; ++b) {
    v->render(c, out, aux, kBlock);
    if (!v->switching()) break;
  }
}

static void TestClassicEngines() {
  std::printf("moteurs classiques : ");
  int count = 0;
  for (int bank = 0; bank < kClassicBankCount; ++bank) {
    for (int s = 0; s < kClassicBankSizes[bank]; ++s) {
      std::unique_ptr<PaletteVoice> v(new PaletteVoice());
      Controls c; c.bank = bank; c.sound = s;
      Rms(v.get(), c, 150);
      CHECK(v->activeEngine() == bank * kClassicEnginesPerBank + s);
      CHECK(!v->switching());
      ++count;
    }
  }
  CHECK(count == kClassicEngineCount);
  std::printf("%d/%d selectionnes (%d banques)\n", count, kClassicEngineCount, kClassicBankCount);
}

static void TestSwitching() {
  std::unique_ptr<PaletteVoice> v(new PaletteVoice());
  Controls c; c.bank = 0; c.sound = 0;
  Rms(v.get(), c, 100);
  CHECK(v->activeEngine() == 0);

  c.bank = 1; c.sound = 5;                          // moteur 13
  float out[kBlock], aux[kBlock];
  bool sawSwitching = false, sawSilence = false;
  int blocksToApply = -1;
  for (int b = 0; b < 100; ++b) {
    v->render(c, out, aux, kBlock);
    if (v->switching()) sawSwitching = true;
    for (size_t i = 0; i < kBlock; ++i) if (out[i] == 0.0f && v->switching()) sawSilence = true;
    if (v->activeEngine() == 13 && blocksToApply < 0) blocksToApply = b;
    if (blocksToApply >= 0 && !v->switching()) break;
  }
  CHECK(sawSwitching);
  CHECK(sawSilence);                                // le gain passe bien par zero
  CHECK(v->activeEngine() == 13);
  CHECK(!v->switching());
  CHECK(blocksToApply >= 0 && blocksToApply <= 20); // ~2,5 ms de descente + montee
  std::printf("changement 0 -> 13 applique apres %d blocs\n", blocksToApply + 1);

  // Valeurs hors plage : ramenees dans la plage, jamais de plantage.
  c.bank = 99; c.sound = -5;
  RunUntilIdle(v.get(), c, 60);
  CHECK(v->activeEngine() == (kClassicBankCount - 1) * kClassicEnginesPerBank + 0);
  c.bank = -3; c.sound = 77;
  RunUntilIdle(v.get(), c, 60);
  CHECK(v->activeEngine() == 0 * kClassicEnginesPerBank + 7);
  // Derniere banque (plus courte) : le son est ramene dans la banque.
  c.bank = kClassicBankCount - 1; c.sound = 7;
  RunUntilIdle(v.get(), c, 60);
  CHECK(v->activeEngine() == kClassicEngineCount - 1);
}

static void TestFm() {
  std::unique_ptr<PaletteVoice> v(new PaletteVoice());
  Controls c;
  Rms(v.get(), c, 50);
  c.mode = MODE_FM; c.bank = 3; c.sound = 17;
  RunUntilIdle(v.get(), c, 60);
  CHECK(v->activeEngine() == kClassicEngineCount);          // moteur FM = dernier indice
  CHECK(v->appliedFmBank() == 3 && v->appliedFmPatch() == 17);
  float rms = Rms(v.get(), c, 200);
  CHECK(rms > 0.0001f);

  // Changement de patch dans la meme banque, puis de banque.
  c.sound = 4;
  RunUntilIdle(v.get(), c, 60);
  CHECK(v->appliedFmBank() == 3 && v->appliedFmPatch() == 4);
  c.bank = kFmBankCount - 1; c.sound = 31;   // derniere banque
  RunUntilIdle(v.get(), c, 60);
  CHECK(v->appliedFmBank() == kFmBankCount - 1 && v->appliedFmPatch() == 31);
  CHECK(Rms(v.get(), c, 100) > 0.0001f);
  c.bank = kFmBankCount + 3; c.sound = 5;    // au-dela : ramenee a la derniere banque
  RunUntilIdle(v.get(), c, 60);
  CHECK(v->appliedFmBank() == kFmBankCount - 1 && v->appliedFmPatch() == 5);

  // Retour au classique.
  c.mode = MODE_CLASSIC; c.bank = 2; c.sound = 2;
  RunUntilIdle(v.get(), c, 60);
  CHECK(v->activeEngine() == 18);
  CHECK(v->appliedFmBank() == -1);
}

static uint32_t Scenario(PaletteVoice* v, int variant, int blocks, int fromBlock, uint32_t h0) {
  (void)h0;
  Hasher hs;
  float out[kBlock], aux[kBlock];
  for (int b = fromBlock; b < fromBlock + blocks; ++b) {
    Controls c;
    c.mode = (variant == 0) ? MODE_CLASSIC : MODE_FM;
    c.bank = (variant == 0) ? 1 : 7;
    c.sound = (variant == 0) ? 3 : 12;
    c.note = 48.0f + (b / 50) % 12;
    c.timbre = 0.3f + 0.4f * (float)((b / 20) % 3) / 2.0f;
    c.triggerPatched = true;
    c.trigger = ((b % 40) < 20) ? 1.0f : 0.0f;
    v->render(c, out, aux, kBlock);
    for (size_t i = 0; i < kBlock; ++i) { hs.add(out[i]); hs.add(aux[i]); }
  }
  return hs.h;
}

static void TestInstanceIsolation() {
  // Deux instances simultanees ne doivent partager AUCUN etat (plusieurs modules dans Rack).
  std::unique_ptr<PaletteVoice> a1(new PaletteVoice()), b1(new PaletteVoice());
  uint32_t hA = Scenario(a1.get(), 0, 600, 0, 0);
  uint32_t hB = Scenario(b1.get(), 1, 600, 0, 0);

  std::unique_ptr<PaletteVoice> a2(new PaletteVoice()), b2(new PaletteVoice());
  Hasher ha, hb;
  float oa[kBlock], xa[kBlock], ob[kBlock], xb[kBlock];
  for (int b = 0; b < 600; ++b) {                    // entrelaces bloc par bloc
    Controls ca, cb;
    ca.mode = MODE_CLASSIC; ca.bank = 1; ca.sound = 3;
    cb.mode = MODE_FM; cb.bank = 7; cb.sound = 12;
    for (int k = 0; k < 2; ++k) {
      Controls& c = k == 0 ? ca : cb;
      c.note = 48.0f + (b / 50) % 12;
      c.timbre = 0.3f + 0.4f * (float)((b / 20) % 3) / 2.0f;
      c.triggerPatched = true;
      c.trigger = ((b % 40) < 20) ? 1.0f : 0.0f;
    }
    a2->render(ca, oa, xa, kBlock);
    b2->render(cb, ob, xb, kBlock);
    for (size_t i = 0; i < kBlock; ++i) { ha.add(oa[i]); ha.add(xa[i]); hb.add(ob[i]); hb.add(xb[i]); }
  }
  std::printf("isolation : A %08x/%08x  B %08x/%08x\n", hA, ha.h, hB, hb.h);
  CHECK(hA == ha.h);
  CHECK(hB == hb.h);
  CHECK(hA != hB);

  // Determinisme : meme scenario, nouvelle instance.
  std::unique_ptr<PaletteVoice> a3(new PaletteVoice());
  CHECK(Scenario(a3.get(), 0, 600, 0, 0) == hA);
}

static void TestFmDetune() {
  uint32_t h[4];
  for (int k = 0; k < 4; ++k) {
    std::unique_ptr<PaletteVoice> v(new PaletteVoice());
    Controls c; c.mode = MODE_FM; c.bank = 2; c.sound = 9;
    c.harmonics = (k % 2) ? 1.0f : 0.0f;
    c.fmDetuneWide = (k >= 2);
    Hasher hs; float out[kBlock], aux[kBlock];
    for (int b = 0; b < 300; ++b) { v->render(c, out, aux, kBlock); for (size_t i = 0; i < kBlock; ++i) hs.add(out[i]); }
    h[k] = hs.h;
  }
  // 0 : fin/0   1 : fin/max   2 : large/0   3 : large/max
  CHECK(h[0] != h[1]);
  CHECK(h[2] != h[3]);
  CHECK(h[1] != h[3]);       // la plage large differe de la plage fine
  CHECK(h[0] == h[2]);       // a profondeur 0 les deux plages sont identiques
}

static void TestFuzz() {
  std::unique_ptr<PaletteVoice> v(new PaletteVoice());
  uint32_t seed = 12345;
  auto rnd = [&seed]() { seed = seed * 1664525u + 1013904223u; return (seed >> 8) & 0xFFFF; };
  float out[kBlock], aux[kBlock];
  Controls c;
  int bad = 0;
  auto t0 = std::chrono::steady_clock::now();
  const int kBlocks = 20000;
  for (int b = 0; b < kBlocks; ++b) {
    if (rnd() % 40 == 0) {
      c.mode = (rnd() & 1) ? MODE_FM : MODE_CLASSIC;
      c.bank = (int)(rnd() % 20) - 2;
      c.sound = (int)(rnd() % 40) - 4;
    }
    c.note = 24.0f + (float)(rnd() % 7200) / 100.0f;
    c.harmonics = (float)(rnd() % 1000) / 1000.0f;
    c.timbre = (float)(rnd() % 1000) / 1000.0f;
    c.morph = (float)(rnd() % 1000) / 1000.0f;
    c.timbreAmount = (float)(rnd() % 2000) / 1000.0f - 1.0f;
    c.morphAmount = (float)(rnd() % 2000) / 1000.0f - 1.0f;
    c.frequencyAmount = (float)(rnd() % 2000) / 1000.0f - 1.0f;
    c.decay = (float)(rnd() % 1000) / 1000.0f;
    c.lpgColour = (float)(rnd() % 1000) / 1000.0f;
    c.timbreCv = (float)(rnd() % 2000) / 1000.0f - 1.0f;
    c.morphCv = (float)(rnd() % 2000) / 1000.0f - 1.0f;
    c.harmonicsCv = (float)(rnd() % 2000) / 1000.0f - 1.0f;
    c.noteCv = (float)(rnd() % 2400) / 100.0f - 12.0f;
    c.triggerPatched = (rnd() % 3) != 0;
    c.levelPatched = (rnd() % 4) == 0;
    c.level = (float)(rnd() % 1000) / 1000.0f;
    c.trigger = (rnd() % 30) < 8 ? 1.0f : 0.0f;
    c.fmDetuneWide = (rnd() & 1) != 0;
    v->render(c, out, aux, kBlock);
    if (!Sane(out, kBlock) || !Sane(aux, kBlock)) ++bad;
  }
  double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
  double cpu = 100.0 * (sec / kBlocks) / (12.0 / 48000.0);
  std::printf("fuzz : %d blocs (%.1f s de signal) en %.2f s -> CPU moyen hote %.2f %%\n",
              kBlocks, kBlocks * 12.0 / 48000.0, sec, cpu);
  CHECK(bad == 0);
  CHECK(sec < 60.0);
}

int main() {
  TestClassicEngines();
  TestSwitching();
  TestFm();
  TestInstanceIsolation();
  TestFmDetune();
  TestFuzz();
  if (g_fail) { std::printf("%d echec(s)\n", g_fail); return 1; }
  std::printf("voice_test : OK\n");
  return 0;
}
