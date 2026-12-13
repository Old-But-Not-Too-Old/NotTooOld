// Tests de ModelSelector et SwitchFader. Sans framework.
#include <cmath>
#include <cstdio>
#include <cstring>

#include "ModelSelector.hpp"
#include "SwitchFader.hpp"

static int g_fail = 0;
#define CHECK(cond)                                                          \
  do {                                                                       \
    if (!(cond)) { std::printf("ECHEC %s:%d  %s\n", __FILE__, __LINE__, #cond); ++g_fail; } \
  } while (0)

using twine::ModelSelector;

static void testSelectorBasics() {
  ModelSelector s;
  CHECK(s.process(3, 9.0f, false, 8, twine::kCvFullRange10V) == 3);      // CV ignoree si non patchee
  CHECK(s.process(0, 0.0f, true, 8, twine::kCvFullRange10V) == 0);
  CHECK(s.process(0, 5.0f, true, 8, twine::kCvFullRange10V) == 4);       // 5 V = 4 crans sur 8
  CHECK(s.process(7, 1.25f, true, 8, twine::kCvFullRange10V) == 0);      // repli haut (7+1 -> 0)
  CHECK(s.process(0, -1.25f, true, 8, twine::kCvFullRange10V) == 7);     // repli bas
  CHECK(s.process(0, 10.0f, true, 32, twine::kCvFullRange10V) == 0);     // 10 V = tour complet
  CHECK(s.process(5, 3.0f, true, 32, twine::kCvOneVoltPerStep) == 8);
  CHECK(s.process(0, -1.0f, true, 32, twine::kCvOneVoltPerStep) == 31);
  CHECK(s.process(0, 0.0f, true, 0, twine::kCvFullRange10V) == 0);       // n invalide
  CHECK(s.process(2, NAN, true, 8, twine::kCvOneVoltPerStep) == 2);      // NaN -> 0 V
  CHECK(s.process(2, INFINITY, true, 8, twine::kCvOneVoltPerStep) == 2);
  float huge = 1e30f;
  int r = s.process(0, huge, true, 8, twine::kCvOneVoltPerStep);
  CHECK(r >= 0 && r < 8);
}

static void testHysteresis() {
  ModelSelector s;                         // h = 0.18 -> seuil haut 0.68, seuil bas 0.32
  twine::CvScale u = twine::kCvOneVoltPerStep;
  CHECK(s.process(0, 0.0f, true, 8, u) == 0);
  CHECK(s.process(0, 0.60f, true, 8, u) == 0);   // < 0.68 : reste
  CHECK(s.process(0, 0.70f, true, 8, u) == 1);   // > 0.68 : monte
  CHECK(s.process(0, 0.40f, true, 8, u) == 1);   // > 0.32 : reste
  CHECK(s.process(0, 0.30f, true, 8, u) == 0);   // < 0.32 : redescend

  // Bruit +-0.1 autour de la frontiere 0.5 : au plus un changement.
  ModelSelector t;
  t.process(0, 0.0f, true, 8, u);
  int changes = 0, prev = 0;
  for (int i = 0; i < 1000; ++i) {
    float noise = ((i * 37) % 21 - 10) / 100.0f;      // -0.10 .. +0.10
    int v = t.process(0, 0.5f + noise, true, 8, u);
    if (v != prev) { ++changes; prev = v; }
  }
  CHECK(changes == 0);                                // 0.4..0.6 reste dans la marge morte

  // Bruit autour de la jonction de repli 7 -> 0 (valeur non repliee 7.5).
  ModelSelector w;
  w.process(0, 0.0f, true, 8, u);
  int flips = 0; int last = -1;
  for (int i = 0; i < 1000; ++i) {
    float noise = ((i * 53) % 21 - 10) / 100.0f;
    int v = w.process(0, 7.5f + noise, true, 8, u);
    if (last >= 0 && v != last) ++flips;
    last = v;
  }
  CHECK(flips <= 1);
}

static void testSelectorTransitions() {
  ModelSelector s;
  // Pas de saut quand la CV est branchee : on part du knob.
  CHECK(s.process(5, 0.0f, false, 8, twine::kCvFullRange10V) == 5);
  CHECK(s.process(5, 0.0f, true, 8, twine::kCvFullRange10V) == 5);
  // Changement de N (mode FM <-> Classique) : on repart du knob.
  CHECK(s.process(20, 0.0f, true, 32, twine::kCvFullRange10V) == 20);
  CHECK(s.process(3, 0.0f, true, 8, twine::kCvFullRange10V) == 3);
  // Balayage monotone : indices croissants, jamais hors bornes.
  ModelSelector m;
  int prev = 0;
  for (int i = 0; i <= 1000; ++i) {
    int v = m.process(0, i * 0.01f, true, 32, twine::kCvFullRange10V);
    CHECK(v >= 0 && v < 32);
    if (i > 0 && i < 1000) CHECK(v == prev || v == prev + 1 || (prev == 31 && v == 0));
    prev = v;
  }
  CHECK(ModelSelector::mod(-1, 8) == 7);
  CHECK(ModelSelector::mod(-33, 32) == 31);
}

static void testFader() {
  twine::SwitchFader f;
  f.setFadeSamples(4);
  bool sw;
  CHECK(f.idle());
  CHECK(f.process(&sw) == 1.0f && !sw);
  f.trigger();
  float g[12]; bool s[12];
  for (int i = 0; i < 12; ++i) g[i] = f.process(&s[i]);
  // 0.75 0.5 0.25 0(switch) 0.25 0.5 0.75 1 puis idle
  CHECK(std::fabs(g[0] - 0.75f) < 1e-6f);
  CHECK(g[3] == 0.0f && s[3]);
  int nsw = 0; for (int i = 0; i < 12; ++i) nsw += s[i];
  CHECK(nsw == 1);
  CHECK(g[7] == 1.0f && f.idle());
  CHECK(g[8] == 1.0f && g[11] == 1.0f);
  // Retrigger pendant la remontee : redescend puis commute a nouveau.
  f.trigger(); f.process(&sw); f.process(&sw); f.process(&sw); f.process(&sw);
  f.process(&sw); f.process(&sw);
  f.trigger(); bool seen = false;
  for (int i = 0; i < 10; ++i) { f.process(&sw); seen = seen || sw; }
  CHECK(seen);
}

int main() {
  testSelectorBasics();
  testHysteresis();
  testSelectorTransitions();
  testFader();
  if (g_fail) { std::printf("%d echec(s)\n", g_fail); return 1; }
  std::printf("test_dsp_logic : OK\n");
  return 0;
}
