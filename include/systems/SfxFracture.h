#pragma once

#include "systems/SfxSynth.h"

// Breaking ice for the synth: short damped noise splinters, no oscillator and no ringing filter, so nothing in them
// chimes. Written for the Snowy Owl (IceAudio.cpp, owner-approved), shared with the ElemenStaff's Ice.
namespace elymon::sfx {

void Fragment(Buffer& b, Rng& rng, float at, float length, float gain, float brightness);
void Fragments(Buffer& b, Rng& rng, float at, float length, int count, float gain);
void SlabCrack(Buffer& b, Rng& rng, float at, float gain);
void FinishFracture(Buffer& b, float peak);

}  // namespace elymon::sfx
