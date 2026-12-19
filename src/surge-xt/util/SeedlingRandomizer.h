/*
 * Surge XT - a free and open source hybrid synthesizer,
 * Copyright 2006-2026, Surge Synth Team and contributors
 *
 * Surge Seedling Version: seeded patch randomizer
 *
 * Released under the GNU General Public Licence v3 or later (GPL-3.0-or-later).
 */

#ifndef SURGE_SRC_SURGE_XT_UTIL_SEEDLINGRANDOMIZER_H
#define SURGE_SRC_SURGE_XT_UTIL_SEEDLINGRANDOMIZER_H

#include <cstdint>
#include <string>

class SurgeSynthesizer;

namespace Surge
{
namespace Seedling
{

enum class Archetype : int
{
    Any = 0, // pick one from the seed
    SoftPad,
    GlassBell,
    Pluck,
    SoftKeys,
    AirTexture,
    WarmDrone,
    n_archetypes
};

// How gentle the result is. Higher = softer / lighter (lower cutoff, slower attacks, less
// resonance, quieter modulation).
enum class Softness : int
{
    VerySoft = 0,
    Soft,
    Medium,
    Bold
};

struct Options
{
    uint32_t seed{1};
    Archetype archetype{Archetype::Any};
    Softness softness{Softness::Soft};
    bool correctTune{true};
};

const char *archetypeName(Archetype a);
const char *softnessName(Softness s);

// A new, human-friendly seed (1..99999)
uint32_t newSeed();

// Re-roll scene `scene` of the current patch from the given options. Must be called from the UI
// thread. Everything goes through SurgeSynthesizer's public parameter API so the audio thread
// sees the same queued changes it would from a knob move. Returns the archetype actually used
// (resolves Archetype::Any). Writes "Seedling <archetype> <seed>" to the patch name and a seed
// tag in the patch comment so a saved patch remembers where it came from.
Archetype randomize(SurgeSynthesizer *synth, int scene, const Options &opts);

// Snap oscillator pitch offsets to whole semitones and zero the scene/fine offsets so every key
// plays in tune with the active tuning. Wavetable oscillators follow because their pitch is
// still driven by these same parameters.
void correctTune(SurgeSynthesizer *synth, int scene);

// If the patch comment carries a Seedling seed tag, parse it. Returns false if there is none.
bool readSeedTag(const std::string &comment, uint32_t &seed, Archetype &arch);

} // namespace Seedling
} // namespace Surge

#endif // SURGE_SRC_SURGE_XT_UTIL_SEEDLINGRANDOMIZER_H
