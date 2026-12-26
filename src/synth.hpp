#pragma once
#include "game.hpp"

namespace tide {
// A small bank of damped oscillators and filtered noise. All samples are
// produced locally. One instance is owned by the audio thread.
class Synth {
  public:
    static constexpr int Rate = 32000;
    explicit Synth(unsigned seed = 52751);
    void trigger(Sound s);
    void render(int16_t* samples, int frames, int zone, float danger, int volume, bool paused);

  private:
    struct Voice {
        float phase = 0, hz = 0, bend = 1, amplitude = 0, decay = 0, attack = 0;
        float noise = 0, memory = 0, filter = 0, panL = 0, panR = 0;
        int age = 0, delay = 0;
    };
    Voice voices[44]{};
    float wave[2048]{};
    float delayL[10913]{}, delayR[12517]{};
    int l = 0, r = 0;
    float master = 0, room = 0, pressure = 0, lo = 0, hi = 0, fine = 0, left = 0, right = 0;
    uint32_t time = 0, random;
    float noise();
    float osc(float cycles) const;
    void voice(float hz, float amount, float seconds, float pan, float hiss = 0, float bend = 0,
               float attack = .003f, float delay = 0);
};
} // namespace tide
