#include "PaletteVoice.hpp"

#include <algorithm>
#include <cstring>

#include "plaits/dsp/voice.h"

#include "SwitchFader.hpp"
#include "generated_syx_banks.hpp"

// Le nombre de banques du module et celui du generateur (tools/generate_syx_banks.py) doivent
// concorder : sinon des banques compilees seraient inaccessibles, ou BANK lirait hors tableau.
static_assert(twine::kFmBankCount == fm6banks::kMaxBanks,
              "kFmBankCount != MAX_BANKS de generate_syx_banks.py : regenerer les banques");

namespace twine {

namespace {

// Tampon partage des moteurs : crete mesuree a ~15,5 Ko sur les 25 moteurs ; marge x2.
const size_t kArenaBytes = 32 * 1024;
const uint8_t kZeroBank[fm6banks::kBankBytes] = {0};

struct Selection {
  int engine;
  int fmBank;     // -1 en classique
  int fmPatch;    // -1 en classique
  bool operator==(const Selection& o) const {
    return engine == o.engine && fmBank == o.fmBank && fmPatch == o.fmPatch;
  }
};

inline int Clamp(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

Selection SelectionFrom(const Controls& c) {
  Selection s;
  if (c.mode == MODE_FM) {
    s.engine = TWINE_FM_ENGINE_INDEX;
    s.fmBank = Clamp(c.bank, 0, kFmBankCount - 1);
    s.fmPatch = Clamp(c.sound, 0, kFmPatchesPerBank - 1);
  } else {
    const int bank = Clamp(c.bank, 0, kClassicBankCount - 1);
    s.engine = bank * kClassicEnginesPerBank +
               Clamp(c.sound, 0, kClassicBankSizes[bank] - 1);
    s.fmBank = -1;
    s.fmPatch = -1;
  }
  return s;
}

inline float Clamp01(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }

}  // namespace

Controls::Controls()
    : mode(MODE_CLASSIC), bank(0), sound(0), note(60.0f), harmonics(0.5f), timbre(0.5f),
      morph(0.5f), frequencyAmount(0.0f), timbreAmount(0.0f), morphAmount(0.0f),
      decay(0.5f), lpgColour(0.5f), noteCv(0.0f), frequencyCv(0.0f), harmonicsCv(0.0f),
      timbreCv(0.0f), morphCv(0.0f), trigger(0.0f), level(0.0f), triggerPatched(false),
      levelPatched(false), frequencyPatched(false), timbrePatched(false),
      morphPatched(false), fmDetuneWide(false) {}

struct PaletteVoice::Impl {
  Impl() : applied(), pending(), started(false) {
    std::memset(arena, 0, sizeof(arena));
    allocator.Init(arena, sizeof(arena));
    voice.Init(&allocator);
    // Le moteur FM ne doit jamais etre charge sans donnees (son tampon de patchs vient de
    // l'arene partagee) : on installe d'abord une banque vide, puis la vraie a la selection.
    voice.SetUserDataOverride(TWINE_FM_ENGINE_INDEX, kZeroBank, sizeof(kZeroBank));
    applied.engine = 0; applied.fmBank = -1; applied.fmPatch = -1;
    pending = applied;
  }

  void Apply(const Selection& s) {
    if (s.fmBank >= 0) {
      const bool loaded = fm6banks::kBankLoaded[s.fmBank];
      voice.SetUserDataOverride(TWINE_FM_ENGINE_INDEX,
                                loaded ? fm6banks::kBankData[s.fmBank] : kZeroBank,
                                fm6banks::kBankBytes);
    }
    applied = s;
  }

  alignas(8) uint8_t arena[kArenaBytes];
  stmlib::BufferAllocator allocator;
  plaits::Voice voice;
  SwitchFader fader;
  Selection applied, pending;
  bool started;
};

PaletteVoice::PaletteVoice() : impl_(new Impl()) {}
PaletteVoice::~PaletteVoice() {}

void PaletteVoice::jump() {
  impl_->started = false;
  impl_->fader = SwitchFader();
}

int PaletteVoice::activeEngine() const { return impl_->started ? impl_->applied.engine : -1; }
bool PaletteVoice::switching() const { return !impl_->fader.idle(); }
int PaletteVoice::appliedFmBank() const { return impl_->applied.fmBank; }
int PaletteVoice::appliedFmPatch() const { return impl_->applied.fmPatch; }

void PaletteVoice::render(const Controls& c, float* out, float* aux, size_t n) {
  Impl& m = *impl_;
  if (n > kMaxRenderFrames) n = kMaxRenderFrames;

  const Selection want = SelectionFrom(c);
  if (!m.started) {
    m.Apply(want);
    m.pending = want;
    m.started = true;
  } else if (!(want == m.pending)) {
    m.pending = want;
    m.fader.trigger();
  }

  const bool fm = m.applied.engine == TWINE_FM_ENGINE_INDEX;

  plaits::Patch patch;
  std::memset(&patch, 0, sizeof(patch));
  patch.note = c.note;
  patch.engine = m.applied.engine;
  patch.timbre = c.timbre;
  patch.morph = c.morph;
  patch.frequency_modulation_amount = c.frequencyAmount;
  patch.timbre_modulation_amount = c.timbreAmount;
  patch.morph_modulation_amount = c.morphAmount;
  patch.decay = c.decay;
  patch.lpg_colour = c.lpgColour;
  if (fm) {
    // Harmonics selectionne le patch dans le moteur 6-op : on lui donne le centre du cran
    // voulu (quantificateur du moteur : 32 crans, facteur 1,02). Le bouton Harmonics de la
    // facade pilote le macro natif (detune des modulateurs) via freqlock_param.
    patch.harmonics = ((float)m.applied.fmPatch + 0.5f) /
                      ((float)kFmPatchesPerBank * 1.02f);
    const float depth = Clamp01(c.harmonics + c.harmonicsCv);
    const float span = c.fmDetuneWide ? 0.5f : 0.5f / 24.0f;
    patch.locked_frequency_pot_option = 1;
    patch.freqlock_param = 0.5f + depth * span;
  } else {
    patch.harmonics = c.harmonics;
    patch.locked_frequency_pot_option = 0;
    patch.freqlock_param = 0.5f;
  }

  plaits::Modulations mod;
  std::memset(&mod, 0, sizeof(mod));
  mod.engine = 0.0f;                       // la selection du modele est faite par le module
  mod.note = c.noteCv;
  mod.frequency = c.frequencyCv;
  mod.harmonics = fm ? 0.0f : c.harmonicsCv;
  mod.timbre = c.timbreCv;
  mod.morph = c.morphCv;
  mod.trigger = c.trigger;
  mod.level = c.level;
  mod.trigger_patched = c.triggerPatched;
  mod.level_patched = c.levelPatched;
  mod.frequency_patched = c.frequencyPatched;
  mod.timbre_patched = c.timbrePatched;
  mod.morph_patched = c.morphPatched;

  plaits::Voice::Frame frames[plaits::kMaxBlockSize];
  m.voice.Render(patch, mod, frames, n);

  // Fondu : le changement de son est applique a la frontiere de bloc, une fois le gain a 0.
  bool switchNow = false;
  for (size_t i = 0; i < n; ++i) {
    float g = 0.0f;
    if (!switchNow) g = m.fader.process(&switchNow);
    out[i] = (float)frames[i].out * (1.0f / 32768.0f) * g;
    aux[i] = (float)frames[i].aux * (1.0f / 32768.0f) * g;
  }
  if (switchNow) m.Apply(m.pending);
}

}  // namespace twine
