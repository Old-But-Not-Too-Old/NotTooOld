// Fondu anti-clic autour d'un changement de moteur / patch. C++11, sans dependance.
// Usage (par echantillon) :
//   if (selectionChanged) fader.trigger();
//   bool sw; float g = fader.process(&sw);
//   if (sw) { applyPendingSwitchAtNextBlockBoundary(); }
//   out *= g;
// Prevoir une duree >= 1 bloc Plaits (12 echantillons) ; ~2.5 ms par defaut a 48 kHz.
#ifndef FM6_SWITCH_FADER_HPP_
#define FM6_SWITCH_FADER_HPP_

namespace twine {

class SwitchFader {
 public:
  SwitchFader() : state_(kIdle), gain_(1.0f), step_(1.0f / 120.0f) {}

  void setFadeSamples(int n) { step_ = 1.0f / (float)(n < 1 ? 1 : n); }
  void trigger() { if (state_ != kOut) state_ = kOut; }
  bool idle() const { return state_ == kIdle; }

  float process(bool* switchNow) {
    *switchNow = false;
    switch (state_) {
      case kIdle:
        return 1.0f;
      case kOut:
        gain_ -= step_;
        if (gain_ <= 0.0f) { gain_ = 0.0f; state_ = kIn; *switchNow = true; }
        return gain_;
      default:  // kIn
        gain_ += step_;
        if (gain_ >= 1.0f) { gain_ = 1.0f; state_ = kIdle; }
        return gain_;
    }
  }

 private:
  enum State { kIdle, kOut, kIn };
  State state_;
  float gain_;
  float step_;
};

}  // namespace twine

#endif  // FM6_SWITCH_FADER_HPP_
