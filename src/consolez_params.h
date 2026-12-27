// consolez_params.h - Consolez parameter indices (permanent identity once released).
// SPDX-License-Identifier: MIT
#pragma once

namespace cnsp {

enum ParamIndex {
    kLevel = 0,       // Output trim (-24 .. +12 dB, harmless param 0)
    kDry,             // DRY VOL (0 .. 100 %)
    kOrgan,           // ORGAN VOL (0 .. 100 %)
    kMod,             // MOD: Chorus / Rotary / Tremolo / Shimmer / Phaser / Vibrato / Filter / Ring-Mod
    kClick,           // CLICK: Key-click / 5th Harmony / Perc Decay / Shimmer / Drive+Bars / Flute Env / Bass / Chime
    kVoice,           // 9-way rotary voice selector
    kEngage,          // Footswitch bypass (false = bit-exact dry)
    kTone,            // OURS: console tone tilt
    kDrive,           // OURS: classic rock tube amp grit (ADAA)
    kSpace,           // OURS: ambient cathedral / shimmer wash
    kAttack,          // OURS: polyphonic key swell
    kSustain,         // OURS: release / sustain hold
    kSpread,          // OURS: mono-safe stereo width
    // BENT (GC-147): inert when kBend is false (bit-identical to stock)
    kBSag,            // Power-rail pitch & voltage sag
    kBGhost,          // Shimmer octave feedback bloom
    kBFlutter,        // Tape & rotary belt flutter
    kBClock,          // Underclocked converter grit
    kBRing,           // Stray carrier ring modulation
    kBBurn,           // Overheated output transformer fuzz
    kBCap,            // Stock / Dark / Glass
    kBend,            // BENT master toggle
    kNumParams
};

}  // namespace cnsp
