#include "synth.hpp"
#include <cmath>

namespace tide {
Synth::Synth(unsigned seed) : random(seed) {
    for (int i = 0; i < 2048; i++)
        wave[i] = std::sin(i * Tau / 2048);
}
float Synth::noise() {
    random = random * 1664525u + 1013904223u;
    return int(random >> 9) * (1.f / 4194304.f) - 1.f;
}
float Synth::osc(float cycles) const {
    return wave[uint32_t(int(cycles * 2048.f)) & 2047u];
}
void Synth::voice(float hz, float amount, float seconds, float pan, float hiss, float bend, float attack,
                  float delay) {
    auto* v = &voices[0];
    for (auto& q : voices) {
        if (q.amplitude < .00004f) {
            v = &q;
            break;
        }
        if (q.amplitude < v->amplitude)
            v = &q;
    }
    float f = hz / Rate;
    *v = {0,
          f,
          std::exp(bend / Rate),
          amount,
          std::exp(-6.4f / (seconds * Rate)),
          1.f / (attack * Rate),
          hiss,
          0,
          clampf(f * 5, .012f, .99f),
          1.f - .62f * pan,
          1.f + .62f * pan,
          0,
          int(delay * Rate)};
}
void Synth::trigger(Sound s) {
    float x = s.pan;
    float detune = 1 + noise() * .048f;
    // Bells use a decaying, deliberately inharmonic cluster of partials.
    auto bell = [&](float hz, float amp, float length) {
        voice(hz, amp, length, x, .011f, -.007f);
        voice(hz * 2.718f, amp * .44f, length * .53f, x, .006f, .003f);
        voice(hz * 4.11f, amp * .23f, length * .34f, x, .021f);
        voice(hz * .993f, amp * .56f, length * .97f, x, 0, 0, .018f);
        voice(1944, amp * .35f, .075f, x, 1);
    };
    switch (s.type) {
    case Sfx::Step:
        voice(97 * detune, .045f, .125f, x, .33f, -4);
        voice(911 * detune, .025f, .09f, x, 1);
        break;
    case Sfx::Jump:
        voice(128, .045f, .16f, x, .12f, 5);
        voice(670, .068f, .18f, x, 1, 1);
        break;
    case Sfx::Air:
        voice(165, .072f, .31f, x, .2f, 3);
        voice(1740, .09f, .33f, x, .93f, -2);
        break;
    case Sfx::Land:
        voice(86 * detune, .088f, .198f, x, .3f, -6);
        voice(1250, .038f, .12f, x, 1);
        break;
    case Sfx::Dash:
        voice(226, .136f, .3f, x, .72f, -6, .022f);
        voice(1075, .16f, .254f, x, 1, -3, .03f);
        break;
    case Sfx::Ring:
        bell(741.f, .109f, 1.96f);
        voice(149, .06f, .5f, x, .025f, -.4f);
        break;
    case Sfx::Chord:
        bell(315.f + s.pitch * 27.f, .09f, 1.54f);
        break;
    case Sfx::Wrong:
        voice(144, .095f, .35f, x, .17f, -2);
        break;
    case Sfx::Find:
        bell(935, .081f, 1.71f);
        voice(1231, .03f, 1.76f, -x, .034f, -.06f, .062f);
        break;
    case Sfx::Phone:
        for (int i = 0; i < 3; i++) {
            voice(1030, .064f, .17f, x, .07f, 0, .003f, i * .08f);
            voice(1347, .052f, .184f, x, .061f, 0, .003f, i * .08f);
        }
        break;
    case Sfx::Pickup:
        bell(391, .117f, 2.1f);
        voice(410, .078f, 1.55f, x, .014f, -.022f, .034f);
        break;
    case Sfx::Seal:
        bell(114, .17f, 3.1f);
        voice(85, .16f, 1.25f, x, .25f, -.61f);
        break;
    case Sfx::Lock:
        voice(251, .131f, .135f, x, .41f, -3);
        voice(152, .08f, .18f, x, .3f, -5, .002f, .066f);
        break;
    case Sfx::Hurt:
        voice(186, .18f, .41f, x, .32f, -6);
        voice(873, .13f, .32f, x, .74f, -3);
        break;
    case Sfx::Fall:
        voice(345, .32f, .66f, x, 1, -2, .03f);
        voice(1448, .12f, .47f, x, 1, -3, .035f);
        break;
    case Sfx::Death:
        voice(122, .27f, 2.28f, 0, .231f, -1.48f, .03f);
        voice(683, .2f, 1.5f, 0, 1, -1.7f);
        break;
    case Sfx::Maw:
        voice(188, .115f, 1.35f, x, .26f, 1.4f, .18f);
        voice(329, .1f, 1.4f, -x, .39f, 1.25f, .14f);
        break;
    case Sfx::Warn:
        voice(210, .122f, 1.33f, x, .16f, .7f, .054f);
        voice(410, .076f, 1.4f, -x, .18f, .81f, .08f);
        break;
    case Sfx::Crush:
        voice(61, .214f, .79f, x, .21f, -1.6f);
        voice(810, .195f, .6f, x, 1, -2);
        break;
    case Sfx::Train:
        voice(113, .25f, 2.12f, 0, .21f, -.44f, .18f);
        voice(642, .31f, 2.04f, 0, 1, -.83f, .24f);
        break;
    case Sfx::Win:
        voice(88, .195f, 1.63f, 0, .12f, -.96f);
        bell(226, .12f, 3.4f);
        break;
    case Sfx::Move:
        voice(672, .039f, .085f, 0, .15f, -2);
        break;
    case Sfx::Ok:
        voice(484, .064f, .29f, 0, .036f, -.3f);
        voice(974, .033f, .32f, 0);
        break;
    case Sfx::Page:
        voice(1780, .045f, .23f, 0, 1, -.2f, .014f);
        break;
    case Sfx::Breath:
        voice(317, .14f, 1.08f, 0, 1, 1, .21f);
        break;
    case Sfx::Finish:
        bell(s.pitch == 2 ? 291.f : 145.f, .18f, 4.83f);
        break;
    }
}
void Synth::render(int16_t* out, int frames, int zone, float danger, int volume, bool paused) {
    float level = volume * .10f;
    float target = level * level * (paused ? .58f : .94f);
    // Add voices in small blocks to keep the oscillator hot path contiguous.
    while (frames > 0) {
        int n = std::min(256, frames);
        frames -= n;
        float a[256]{}, b[256]{};
        for (auto& v : voices) {
            if (v.amplitude < .00004f)
                continue;
            for (int j = 0; j < n; j++) {
                if (v.delay > 0) {
                    --v.delay;
                    continue;
                }
                v.memory += (noise() - v.memory) * v.filter;
                float dry = osc(v.phase);
                float z = (dry + (v.memory - dry) * v.noise) * v.amplitude * std::min(1.f, v.age * v.attack);
                a[j] += z * v.panL;
                b[j] += z * v.panR;
                v.phase += v.hz;
                if (v.phase >= 1)
                    v.phase -= 1;
                v.hz = clampf(v.hz * v.bend, .0006f, .4f);
                v.amplitude *= v.decay;
                v.age++;
            }
        }
        for (int j = 0; j < n; j++) {
            ++time;
            float t = float(time % (Rate * 240)) / Rate;
            float w = noise();
            lo += .007f * (w - lo);
            hi += .12f * (w - hi);
            fine += .0021f * (w - fine);
            left += .046f * (noise() - left);
            right += .046f * (noise() - right);
            pressure += .00015f * (danger - pressure);
            master += .0018f * (target - master);
            room += .00009f * ((zone == 2 ? .48f : zone == 3 ? .27f : zone == 5 ? .38f : .19f) - room);
            float surf = lo * (.22f + .073f * osc(t * .17f)) + fine * (.53f + .174f * osc(t * .31f));
            float air = (hi - lo) * room * .108f;
            float rumble = (.010f + pressure * .023f) * osc(t * 42 + .133f * osc(t * .14f));
            float beat = osc(t * 1.49f);
            if (beat > .63f)
                rumble += pressure * (beat - .63f) * .13f * osc(t * 64);
            if (zone == 2)
                rumble += .012f * osc(t * 65.f + osc(t * .5f));
            float wetL = delayL[l], wetR = delayR[r];
            delayL[l] = (a[j] + air) * .17f + wetR * .37f;
            delayR[r] = (b[j] + air) * .17f + wetL * .39f;
            if (++l == 10913)
                l = 0;
            if (++r == 12517)
                r = 0;
            float center = surf + air + rumble;
            auto encode = [&](float f) {
                float g = f * master * 1.24f;
                return int16_t(clampf(g / (1.f + .58f * std::abs(g)), -.995f, .995f) * 32767);
            };
            *out++ = encode(a[j] + wetL + center + .024f * left);
            *out++ = encode(b[j] + wetR + center + .024f * right);
        }
    }
}
} // namespace tide
