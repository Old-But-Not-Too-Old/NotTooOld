// Adaptateur mono autour de plaits::Voice (DSP Plaits / Palette).
// Aucune dependance a Rack. Les en-tetes Plaits restent confines a PaletteVoice.cpp
// (pimpl) : les macros de Plaits (CONSTRAIN, SLOPE...) ne fuient pas vers le module.
#ifndef TWINE_PALETTE_VOICE_HPP_
#define TWINE_PALETTE_VOICE_HPP_

#include <stddef.h>
#include <stdint.h>
#include <memory>

#include "twine_engines.hpp"   // genere : kClassicBankCount, kClassicBankSizes, noms

namespace twine {

enum Mode { MODE_CLASSIC = 0, MODE_FM = 1 };

// Moteurs classiques : kClassicEngineCount moteurs, kClassicEnginesPerBank par banque, banques
// kClassicBankCount (la derniere peut etre plus courte : kClassicBankSizes[]). Voir twine_engines.hpp.
const int kFmBankCount = 12;   // = MAX_BANKS de tools/generate_syx_banks.py
const int kFmPatchesPerBank = 32;
const size_t kMaxRenderFrames = 24;   // plaits::kMaxBlockSize ; le bloc nominal est 12

// Valeurs deja en unites Plaits (la conversion volts -> unites est faite par le module Rack).
struct Controls {
  Controls();
  int mode;                 // MODE_CLASSIC / MODE_FM
  int bank;                 // classique 0..kClassicBankCount-1 ; FM 0..15 (hors plage : ramene)
  int sound;                // classique 0..taille de la banque-1 ; FM 0..31 (apres ModelSelector)

  float note;               // note MIDI du bouton Frequency + octave (60 = C4)
  float harmonics;          // 0..1 ; en FM : profondeur du detune (voir fmDetuneWide)
  float timbre, morph;      // 0..1
  float frequencyAmount, timbreAmount, morphAmount;   // attenuverteurs -1..1
  float decay, lpgColour;   // 0..1

  float noteCv, frequencyCv, harmonicsCv, timbreCv, morphCv;  // unites Plaits
  float trigger, level;
  bool triggerPatched, levelPatched, frequencyPatched, timbrePatched, morphPatched;

  bool fmDetuneWide;        // faux : 0..+0.5 demi-ton ; vrai : plage native 0..+12 demi-tons
};

class PaletteVoice {
 public:
  PaletteVoice();
  ~PaletteVoice();

  // Rend n <= kMaxRenderFrames echantillons a 48 kHz (n = 12 en fonctionnement normal),
  // sorties flottantes dans [-1, 1]. Aucune allocation, aucun verrou.
  void render(const Controls& c, float* out, float* aux, size_t n);

  // Le prochain rendu applique la selection tout de suite, sans fondu (SeqTwine : une note qui
  // part du silence, eventuellement avec un autre son).
  void jump();

  int activeEngine() const;     // indice de moteur applique, -1 avant le premier rendu
  bool switching() const;       // fondu de changement de son en cours
  int appliedFmBank() const;    // -1 si le mode classique est actif
  int appliedFmPatch() const;

 private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
  PaletteVoice(const PaletteVoice&);
  PaletteVoice& operator=(const PaletteVoice&);
};

}  // namespace twine

#endif  // TWINE_PALETTE_VOICE_HPP_
