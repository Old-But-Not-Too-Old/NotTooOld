// Selection du son (knob + CV Model) avec hysteresis et repli modulo.
// Aucune dependance a Rack ni au DSP : testable en ligne de commande. C++11.
#ifndef FM6_MODEL_SELECTOR_HPP_
#define FM6_MODEL_SELECTOR_HPP_

#include <cmath>

namespace twine {

enum CvScale {
  kCvFullRange10V = 0,   // 10 V parcourent N sons (defaut)
  kCvOneVoltPerStep = 1  // 1 V = 1 son, repli modulo
};

class ModelSelector {
 public:
  ModelSelector() : cur_(0), lastN_(0), hysteresis_(0.18f) {}

  // Largeur de la marge morte en crans (plage visee 0.15 .. 0.20).
  void setHysteresis(float h) { hysteresis_ = h < 0.0f ? 0.0f : (h > 0.45f ? 0.45f : h); }
  void reset() { lastN_ = 0; }

  // knob : cran du potentiometre (0..n-1) ; cvVolts : tension de l'entree Model ;
  // n : nombre de sons de la banque active (8 ou 32). A appeler une fois par bloc.
  // Retourne l'indice final dans [0, n-1].
  int process(int knob, float cvVolts, bool cvPatched, int n, CvScale scale) {
    if (n < 1) return 0;
    if (n != lastN_) {            // changement de mode : on repart du knob
      lastN_ = n;
      cur_ = knob;
    }
    if (!cvPatched) {             // pas de CV : pas d'hysteresis, suit exactement le knob
      cur_ = knob;
      return mod(knob, n);
    }
    if (!std::isfinite(cvVolts)) cvVolts = 0.0f;
    float steps = (scale == kCvFullRange10V) ? cvVolts * (float)n / 10.0f : cvVolts;
    if (steps > kClamp) steps = kClamp;
    if (steps < -kClamp) steps = -kClamp;

    // Hysteresis sur la valeur NON repliee (evite les oscillations a la jonction n-1 -> 0).
    const float x = (float)knob + steps;
    const float c = (float)cur_;
    if (x > c + 0.5f + hysteresis_) {
      cur_ = (int)std::floor(x + 0.5f - hysteresis_);
    } else if (x < c - 0.5f - hysteresis_) {
      cur_ = (int)std::ceil(x - 0.5f + hysteresis_);
    }
    return mod(cur_, n);
  }

  static int mod(int v, int n) { return ((v % n) + n) % n; }

 private:
  static constexpr float kClamp = 4096.0f;
  int cur_;
  int lastN_;
  float hysteresis_;
};

}  // namespace twine

#endif  // FM6_MODEL_SELECTOR_HPP_
