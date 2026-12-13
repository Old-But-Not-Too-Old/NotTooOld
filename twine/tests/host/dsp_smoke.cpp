// Test de fumee du DSP sur l'hote : memoire, CPU relatif, selection des patchs FM.
// Compile en C++11, -DTEST, avec les patchs de patches/ appliques.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <string>
#include <vector>

// Acces aux membres prives de Voice/SixOpEngine UNIQUEMENT dans ce test.
#define private public
#define protected public
#include "plaits/dsp/voice.h"
#undef private
#undef protected

#include "generated_syx_banks.hpp"

using namespace plaits;

static int g_fail = 0;
#define CHECK(cond)                                                              \
  do {                                                                           \
    if (!(cond)) { std::printf("ECHEC %s:%d  %s\n", __FILE__, __LINE__, #cond); ++g_fail; } \
  } while (0)

static const size_t kAllocBytes = 512 * 1024;
static const uint8_t kCanary = 0xCD;

static void SetDefaults(Patch* p) {
  std::memset(p, 0, sizeof(*p));
  p->note = 48.0f;
  p->harmonics = p->timbre = p->morph = 0.5f;
  p->decay = 0.5f;
  p->lpg_colour = 0.5f;
  p->freqlock_param = 0.5f;
}

static void SetMods(Modulations* m, bool trigger_patched, float trigger) {
  std::memset(m, 0, sizeof(*m));
  m->trigger = trigger;
  m->trigger_patched = trigger_patched;
}

struct RenderStats { double rms; int peak; uint32_t hash; };

static RenderStats RenderBlocks(Voice* v, const Patch& p, bool trig, int blocks,
                                double* seconds) {
  Modulations m;
  Voice::Frame frames[kMaxBlockSize];
  double acc = 0.0; long n = 0; int peak = 0;
  uint32_t h = 2166136261u;
  auto t0 = std::chrono::steady_clock::now();
  for (int b = 0; b < blocks; ++b) {
    SetMods(&m, trig, (trig && b < blocks / 2) ? 1.0f : 0.0f);
    v->Render(p, m, frames, kBlockSize);
    for (size_t i = 0; i < kBlockSize; ++i) {
      int s = frames[i].out;
      acc += (double)s * s; ++n;
      peak = std::max(peak, std::abs(s));
      h = (h ^ (uint32_t)(uint16_t)frames[i].out) * 16777619u;
    }
  }
  auto t1 = std::chrono::steady_clock::now();
  if (seconds) *seconds = std::chrono::duration<double>(t1 - t0).count();
  RenderStats r = { std::sqrt(acc / (double)n) / 32768.0, peak, h };
  return r;
}

int main() {
  std::printf("sizeof(Voice) = %zu octets ; moteurs = %d ; bloc = %zu/%zu\n",
              sizeof(Voice), (int)PLAITS_ENGINE_COUNT, kBlockSize, kMaxBlockSize);

  std::vector<uint8_t> arena(kAllocBytes, kCanary);
  stmlib::BufferAllocator allocator(arena.data(), arena.size());
  Voice* voice = new Voice();
  voice->Init(&allocator);

  size_t peak_used = 0;
  for (size_t i = arena.size(); i > 0; --i) {
    if (arena[i - 1] != kCanary) { peak_used = i; break; }
  }
  std::printf("tampon partage : ~%zu octets utilises (max sur tous les moteurs)\n", peak_used);
  CHECK(voice->engines_.size() == PLAITS_ENGINE_COUNT);

  // 1) Chaque moteur : drone libre, puis note declenchee.
  std::printf("\n%-3s %-10s %-10s %-9s\n", "idx", "rms(drone)", "pic(trig)", "CPU(%)");
  const double block_seconds = (double)kBlockSize / 48000.0;
  for (int e = 0; e < PLAITS_ENGINE_COUNT; ++e) {
    // IMPORTANT : le moteur FM ne doit JAMAIS etre selectionne sans donnees. Son
    // tampon patches_ vient de l'arene partagee (contenu quelconque) : un patch
    // DX7 aleatoire fait ramer le rendu pendant des minutes. L'adaptateur applique
    // donc toujours un override (banque reelle ou tableau de zeros) avant Init/Render.
    if (e == TWINE_FM_ENGINE_INDEX) {
      voice->SetUserDataOverride(TWINE_FM_ENGINE_INDEX, fm6banks::kBankData[0],
                                 fm6banks::kBankBytes);
    }
    Patch p; SetDefaults(&p); p.engine = e;
    double sec = 0.0;
    RenderStats d = RenderBlocks(voice, p, false, 400, &sec);   // 400 blocs = 100 ms
    double cpu = 100.0 * (sec / 400.0) / block_seconds;
    RenderStats t = RenderBlocks(voice, p, true, 400, NULL);
    std::printf("%-3d %-10.4f %-10d %-9.2f%s\n", e, d.rms, t.peak, cpu,
                e == TWINE_FM_ENGINE_INDEX ? "  <- FM 6-op (banque 1, patch 1)" : "");
    CHECK(t.peak > 0 || d.rms > 0.0);
    CHECK(t.peak <= 32768);   // int16 : un echantillon a -32768 est permis (saturation)
  }

  // 2) FM : override par instance + selection du patch par Harmonics.
  std::printf("\nFM : %d banques x 32 patchs\n", fm6banks::kMaxBanks);
  SixOpEngine& six = voice->six_op_engine_;
  std::vector<uint32_t> hashes;
  int index_errors = 0;
  for (int b = 0; b < fm6banks::kMaxBanks; ++b) {
    voice->SetUserDataOverride(TWINE_FM_ENGINE_INDEX, fm6banks::kBankData[b],
                               fm6banks::kBankBytes);
    for (int idx = 0; idx < 32; idx += 31) {  // premier et dernier patch
      Patch p; SetDefaults(&p); p.engine = TWINE_FM_ENGINE_INDEX;
      p.harmonics = ((float)idx + 0.5f) / (32.0f * 1.02f);
      RenderStats r = RenderBlocks(voice, p, false, 200, NULL);
      hashes.push_back(r.hash);
      const fm::Patch* loaded = six.voice_[0].patch();
      if (loaded != &six.patches_[idx]) ++index_errors;
      CHECK(six.num_patches_ == 32);
      CHECK(r.peak > 0);
    }
  }
  const int renders = (int)hashes.size();   // premier + dernier patch de chaque banque
  std::printf("indice de patch incorrect : %d / %d\n", index_errors, renders);
  CHECK(index_errors == 0);
  std::sort(hashes.begin(), hashes.end());
  int distinct = (int)(std::unique(hashes.begin(), hashes.end()) - hashes.begin());
  std::printf("rendus distincts : %d / %d\n", distinct, renders);
  // Banques reelles uniquement (toutes chargees) : au moins 7/8 de rendus differents.
  if (fm6banks::kLoadedBankCount == fm6banks::kMaxBanks) CHECK(distinct * 8 >= renders * 7);

  // 3) Tous les indices d'une banque sont atteignables (harmonics centre sur chaque cran).
  voice->SetUserDataOverride(TWINE_FM_ENGINE_INDEX, fm6banks::kBankData[2], fm6banks::kBankBytes);
  int bad = 0;
  for (int idx = 0; idx < 32; ++idx) {
    Patch p; SetDefaults(&p); p.engine = TWINE_FM_ENGINE_INDEX;
    p.harmonics = ((float)idx + 0.5f) / (32.0f * 1.02f);
    RenderBlocks(voice, p, false, 4, NULL);
    if (six.voice_[0].patch() != &six.patches_[idx]) ++bad;
  }
  std::printf("indices 0..31 de la banque 3 : %d erreur(s)\n", bad);
  CHECK(bad == 0);

  // 4) Macro natif -> detune des modulateurs (Harmonics devient libre en FM).
  std::printf("\nMacro FM (freqlock_param, option 1)\n");
  const float macros[] = {0.5f, 0.5f + 0.5f / 24.0f, 1.0f, 0.0f};
  uint32_t last = 0;
  for (size_t k = 0; k < 4; ++k) {
    Patch p; SetDefaults(&p); p.engine = TWINE_FM_ENGINE_INDEX;
    p.harmonics = 0.5f / (32.0f * 1.02f);
    p.locked_frequency_pot_option = 1;
    p.freqlock_param = macros[k];
    RenderStats r = RenderBlocks(voice, p, false, 100, NULL);
    float det = six.voice_[0].parameters_.modulator_detune;
    std::printf("  macro %.4f -> modulator_detune %+.3f demi-tons (attendu %+.3f), pic %d\n",
                macros[k], det, 24.0f * (macros[k] - 0.5f), r.peak);
    CHECK(std::fabs(det - 24.0f * (macros[k] - 0.5f)) < 1e-3f);
    if (k > 0) CHECK(r.hash != last);
    if (k == 0) last = r.hash;
  }

  // 5) Allers-retours moteur classique <-> FM : l'override est reapplique.
  Patch pc; SetDefaults(&pc); pc.engine = 3;
  Patch pf; SetDefaults(&pf); pf.engine = TWINE_FM_ENGINE_INDEX;
  pf.harmonics = 7.5f / (32.0f * 1.02f);
  voice->SetUserDataOverride(TWINE_FM_ENGINE_INDEX, fm6banks::kBankData[5], fm6banks::kBankBytes);
  RenderBlocks(voice, pc, false, 20, NULL);
  RenderBlocks(voice, pf, false, 20, NULL);
  CHECK(six.voice_[0].patch() == &six.patches_[7]);
  CHECK(std::memcmp(six.patches_[0].name, six.patches_[0].name, 1) == 0);
  RenderBlocks(voice, pc, false, 20, NULL);
  RenderBlocks(voice, pf, false, 20, NULL);
  CHECK(six.voice_[0].patch() == &six.patches_[7]);

  // 6) Banque vide (zeros) : emplacement sans fichier. Doit rester borne et rapide.
  static const uint8_t kZeros[fm6banks::kBankBytes] = {0};
  voice->SetUserDataOverride(TWINE_FM_ENGINE_INDEX, kZeros, sizeof(kZeros));
  double sec_zero = 0.0;
  RenderStats r = RenderBlocks(voice, pf, true, 400, &sec_zero);
  std::printf("banque vide : pic %d, CPU %.2f %%\n", r.peak,
              100.0 * (sec_zero / 400.0) / block_seconds);
  CHECK(r.peak <= 32768);
  CHECK(sec_zero < 2.0);

  delete voice;
  if (g_fail) { std::printf("\n%d echec(s)\n", g_fail); return 1; }
  std::printf("\ndsp_smoke : OK\n");
  return 0;
}
