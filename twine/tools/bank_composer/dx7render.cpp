// dx7render — rendu hors ligne d'une voix DX7 (128 octets "packed") avec le moteur FM 6 operateurs
// de Twine (twine/dsp/plaits/dsp/fm), pour l'ecoute dans bank_composer.py. Compile en DLL
// (voir build_dx7render.sh), appelee par ctypes. Reglages identiques aux valeurs par defaut de
// Twine : TIMBRE = MORPH = 0.5 (brightness, envelope_control), MACRO = 0.5 (pas de desaccord),
// sortie x0.25 puis SoftClip comme SixOpEngine.
#include <stdint.h>
#include <string.h>
#include <algorithm>
#include <cstdlib>

#include "stmlib/dsp/dsp.h"
#include "plaits/dsp/fm/algorithms.h"
#include "plaits/dsp/fm/lfo.h"
#include "plaits/dsp/fm/patch.h"
#include "plaits/dsp/fm/voice.h"

using namespace plaits;

static const size_t kBlock = 48;  // = 2 x kMaxBlockSize, comme le rendu decale de SixOpEngine

extern "C" __declspec(dllexport) int dx7_render(
    const uint8_t* packed,  // 128 octets
    float note,             // demi-tons MIDI (60 = C4)
    float velocity,         // 0..1
    float hold_seconds,     // duree de la note (gate)
    float max_seconds,      // duree maximale du rendu (relachement compris)
    int sample_rate,
    int16_t* out,
    int max_samples) {
  static fm::Algorithms<6> algorithms;
  static bool algorithms_ready = false;
  if (!algorithms_ready) {
    algorithms.Init();
    algorithms_ready = true;
  }
  fm::Patch patch;
  patch.Unpack(packed);

  fm::Voice<6> voice;
  fm::Lfo lfo;
  voice.Init(&algorithms, float(sample_rate));
  lfo.Init(float(sample_rate));
  voice.SetPatch(&patch);
  lfo.Set(patch.modulations);
  lfo.Reset();

  fm::Voice<6>::Parameters p;
  p.sustain = false;
  p.gate = true;
  p.note = note;
  p.velocity = velocity;
  p.brightness = 0.5f;
  p.envelope_control = 0.5f;
  p.pitch_mod = 0.0f;
  p.amp_mod = 0.0f;
  p.modulator_detune = 0.0f;

  const int hold = int(hold_seconds * sample_rate);
  const int total = std::min(max_samples, int(max_seconds * sample_rate));
  float temp[kBlock * 3];
  int n = 0;
  int silent_blocks = 0;
  while (n < total) {
    p.gate = n < hold;
    lfo.Step(float(kBlock));
    p.pitch_mod = lfo.pitch_mod();
    p.amp_mod = lfo.amp_mod();
    std::fill(temp, temp + kBlock * 3, 0.0f);
    voice.Render(p, temp, kBlock);
    int peak = 0;
    for (size_t i = 0; i < kBlock && n < total; ++i, ++n) {
      const float s = stmlib::SoftClip(temp[i] * 0.25f);
      out[n] = int16_t(s * 30000.0f);
      peak = std::max(peak, std::abs(int(out[n])));
    }
    // Fin anticipee : note relachee et sortie quasi muette (< -80 dB) pendant 100 ms.
    if (!p.gate && peak < 3) {
      if (++silent_blocks * int(kBlock) > sample_rate / 10) break;
    } else {
      silent_blocks = 0;
    }
  }
  return n;
}
