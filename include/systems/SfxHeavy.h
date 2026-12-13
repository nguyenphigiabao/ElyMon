#pragma once

#include "systems/SfxSynth.h"

// Heavy natural sounds for the synth (2026-12-11): thunder that goes "đùng đùng" and volcanic blasts.
// Owner feedback on the first Thunder pass: "still sounds electric". Measured: 60-90 % of its energy sat under
// 120 Hz, which a laptop speaker hardly plays, so what was left was the bright crack - a zap. These layers put
// the weight where small speakers still play it (90-400 Hz, a low fundamental with harmonics above it so the ear
// hears the missing bass), keep the envelopes slow (no fast flutter that reads as a buzz) and the top end small.
// Built on one-pole filters (stable at any cutoff). Offline only, never in the game loop.
namespace elymon::sfx::heavy {

float Coef(float hz);  // one-pole low-pass coefficient at kRate
Buffer Seg(float seconds);
void PeakTo(Buffer& s, float peak = 1.0f);
void MixIn(Buffer& b, float start, const Buffer& s, float gain);
void Drive(Buffer& b, float gain);  // tanh soft clip at the same peak scale: thick, loud
void HighPass(Buffer& b, float hz);  // one pole
// White noise between `lo` and `hi` Hz (difference of two 2-pole low-passes), peaked to 1.
Buffer BandNoise(Rng& rng, float seconds, float lo, float hi);
// Envelope: linear attack, then exponential decay with time constant `tau`.
void Shape(Buffer& s, float attack, float tau);
// A pitched low boom with harmonics (2nd-4th) so small speakers carry it; pitch glides f0 -> f1.
void Thump(Buffer& b, float start, float volume, float f0, float f1, float decay, float harmonics = 0.55f);
// "ĐÙNG": one deep boom - a short dull edge (cutoff falling from ~1.4 kHz), a 55-330 Hz body dying slowly and
// a pitched thump under it. `size` 1 = a big close boom (~1.2 s), 0.5 = a short one.
void Boom(Buffer& b, Rng& rng, float start, float volume, float size, float pitch = 1.0f, float edge = 0.3f);
// Rolling rumble: a band of noise shaped by uneven swells every ~`spacing` s, some heavier ones carrying a
// small thump ("đùng" inside the roll), fading over the length.
void Rumble(Buffer& b, Rng& rng, float start, float length, float volume, float lo, float hi, float spacing,
            bool thumps = true);
// A sustained roar (an eruption's jet of gas and ash, a gale, a whirlwind): band noise with slow gusts.
void Roar(Buffer& b, Rng& rng, float start, float length, float volume, float lo, float hi, float attack);
// Rocks and clods raining down: short dull knocks with a small thud, thinning out over `length`.
void Rocks(Buffer& b, Rng& rng, float start, float length, float density, float volume);
// Lava glugs: low resonant bubbles bursting (pitch rising as each opens).
void Glugs(Buffer& b, Rng& rng, float start, float length, float density, float volume, float f0 = 55.0f, float f1 = 120.0f);
void LowPass1(Buffer& b, float hz);  // one pole
// The end of a heavy recipe: strip the sub-bass that eats the headroom, drive, take the drive's fizz off above
// `lowPass` (0 = keep), fade out, normalize.
Buffer Finish(Buffer b, float peak, float fade, float drive, float highPass = 42.0f, float lowPass = 0.0f);

}  // namespace elymon::sfx::heavy
