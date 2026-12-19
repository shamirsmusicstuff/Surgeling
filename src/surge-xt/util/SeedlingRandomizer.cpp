/*
 * Surge XT - a free and open source hybrid synthesizer,
 * Copyright 2006-2026, Surge Synth Team and contributors
 *
 * Surge Seedling Version: seeded patch randomizer
 *
 * Released under the GNU General Public Licence v3 or later (GPL-3.0-or-later).
 */

#include "SeedlingRandomizer.h"

#include "SurgeSynthesizer.h"
#include "SurgeStorage.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <vector>

namespace Surge
{
namespace Seedling
{

namespace
{
using FT = sst::filters::FilterType;

// One recipe per archetype. Times are in seconds, cutoff in normalized 0..1 of the parameter.
struct Recipe
{
    const char *name;
    std::vector<int> oscTypes;   // candidates for oscillator 1
    std::vector<int> layerTypes; // candidates for oscillators 2 and 3
    float attack[2], decay[2], sustain[2], release[2];
    float cutoff[2];
    float resMax;
    float levelRange[2];
    int minOsc, maxOsc;
    std::vector<int> fx; // candidates for the first insert effect
};

const std::array<Recipe, (size_t)Archetype::n_archetypes> &recipes()
{
    static const std::array<Recipe, (size_t)Archetype::n_archetypes> r = {{
        // Any (unused placeholder so indices line up with the enum)
        {"Any",
         {ot_classic},
         {ot_sine},
         {0.01f, 0.05f},
         {0.2f, 0.6f},
         {0.6f, 0.9f},
         {0.2f, 0.6f},
         {0.5f, 0.7f},
         0.2f,
         {0.5f, 0.8f},
         1,
         2,
         {fxt_reverb2}},
        // Soft Pad
        {"Soft Pad",
         {ot_modern, ot_classic, ot_sine, ot_string},
         {ot_sine, ot_modern, ot_classic},
         {0.4f, 1.8f},
         {0.6f, 2.0f},
         {0.55f, 0.9f},
         {1.2f, 3.5f},
         {0.45f, 0.65f},
         0.18f,
         {0.45f, 0.75f},
         2,
         3,
         {fxt_reverb2, fxt_chorus4, fxt_ensemble}},
        // Glass Bell
        {"Glass Bell",
         {ot_FM2, ot_FM3, ot_sine},
         {ot_sine, ot_FM2},
         {0.002f, 0.015f},
         {0.9f, 2.6f},
         {0.0f, 0.15f},
         {0.9f, 2.4f},
         {0.6f, 0.82f},
         0.1f,
         {0.4f, 0.7f},
         1,
         2,
         {fxt_reverb2, fxt_delay}},
        // Pluck
        {"Pluck",
         {ot_string, ot_classic, ot_wavetable, ot_twist},
         {ot_sine, ot_modern},
         {0.001f, 0.01f},
         {0.18f, 0.6f},
         {0.0f, 0.1f},
         {0.15f, 0.5f},
         {0.5f, 0.75f},
         0.25f,
         {0.5f, 0.8f},
         1,
         2,
         {fxt_delay, fxt_reverb2, fxt_chorus4}},
        // Soft Keys
        {"Soft Keys",
         {ot_sine, ot_FM2, ot_modern, ot_wavetable},
         {ot_sine, ot_modern},
         {0.003f, 0.03f},
         {0.5f, 1.6f},
         {0.2f, 0.5f},
         {0.3f, 0.9f},
         {0.48f, 0.7f},
         0.15f,
         {0.45f, 0.75f},
         1,
         2,
         {fxt_chorus4, fxt_reverb2, fxt_rotaryspeaker}},
        // Air Texture
        {"Air Texture",
         {ot_shnoise, ot_twist, ot_string, ot_modern},
         {ot_sine, ot_shnoise},
         {0.8f, 2.8f},
         {0.8f, 2.5f},
         {0.4f, 0.8f},
         {1.8f, 4.5f},
         {0.38f, 0.6f},
         0.3f,
         {0.3f, 0.6f},
         2,
         3,
         {fxt_reverb2, fxt_phaser, fxt_flanger}},
        // Warm Drone
        {"Warm Drone",
         {ot_modern, ot_classic, ot_wavetable},
         {ot_sine, ot_classic},
         {1.2f, 3.0f},
         {1.0f, 3.0f},
         {0.7f, 1.0f},
         {2.0f, 5.0f},
         {0.35f, 0.55f},
         0.15f,
         {0.4f, 0.7f},
         2,
         3,
         {fxt_reverb2, fxt_chorus4, fxt_spring_reverb}},
    }};
    return r;
}

float softAmount(Softness s)
{
    switch (s)
    {
    case Softness::VerySoft:
        return 1.0f;
    case Softness::Soft:
        return 0.7f;
    case Softness::Medium:
        return 0.4f;
    case Softness::Bold:
        return 0.1f;
    }
    return 0.7f;
}

struct Rng
{
    explicit Rng(uint32_t seed) : eng(seed * 2654435761u + 0x9e3779b9u) {}
    float uni() { return std::uniform_real_distribution<float>(0.f, 1.f)(eng); }
    float range(float lo, float hi) { return lo + (hi - lo) * uni(); }
    int index(size_t n) { return (int)(std::uniform_int_distribution<size_t>(0, n - 1)(eng)); }
    bool chance(float p) { return uni() < p; }
    template <typename T> T pick(const std::vector<T> &v) { return v[index(v.size())]; }
    std::mt19937 eng;
};

void setNorm(SurgeSynthesizer *s, Parameter &p, float n, bool isInt = false)
{
    s->setParameter01(s->idForParameter(&p), std::clamp(n, 0.f, 1.f), false, isInt);
}

void setFloat(SurgeSynthesizer *s, Parameter &p, float v)
{
    setNorm(s, p, p.value_to_normalized(std::clamp(v, p.val_min.f, p.val_max.f)));
}

void setInt(SurgeSynthesizer *s, Parameter &p, int v)
{
    setNorm(s, p, p.value_to_normalized((float)std::clamp(v, p.val_min.i, p.val_max.i)), true);
}

void setBool(SurgeSynthesizer *s, Parameter &p, bool v) { setNorm(s, p, v ? 1.f : 0.f, true); }

// times are stored as log2(seconds)
void setSeconds(SurgeSynthesizer *s, Parameter &p, float secs)
{
    setFloat(s, p, std::log2(std::max(secs, 0.0005f)));
}

void clearMod(SurgeSynthesizer *s, Parameter &p, modsources ms)
{
    s->clearModulation(p.id, ms, 0, 0, false);
}

void setMod(SurgeSynthesizer *s, Parameter &p, modsources ms, float depth)
{
    s->setModDepth01(p.id, ms, 0, 0, depth);
}

std::string tagFor(uint32_t seed, Archetype a)
{
    return "[Seedling seed " + std::to_string(seed) + " " + std::to_string((int)a) + "]";
}
} // namespace

const char *archetypeName(Archetype a)
{
    auto i = (size_t)a;
    if (i >= recipes().size())
        return "Any";
    return recipes()[i].name;
}

const char *softnessName(Softness s)
{
    switch (s)
    {
    case Softness::VerySoft:
        return "Very soft";
    case Softness::Soft:
        return "Soft";
    case Softness::Medium:
        return "Medium";
    case Softness::Bold:
        return "Bold";
    }
    return "Soft";
}

uint32_t newSeed()
{
    static std::mt19937 eng{std::random_device{}()};
    return std::uniform_int_distribution<uint32_t>(1, 99999)(eng);
}

bool readSeedTag(const std::string &comment, uint32_t &seed, Archetype &arch)
{
    auto pos = comment.find("[Seedling seed ");
    if (pos == std::string::npos)
        return false;
    unsigned long sd = 0;
    int ar = 0;
    if (std::sscanf(comment.c_str() + pos, "[Seedling seed %lu %d]", &sd, &ar) != 2)
        return false;
    if (ar < 0 || ar >= (int)Archetype::n_archetypes)
        ar = 0;
    seed = (uint32_t)sd;
    arch = (Archetype)ar;
    return true;
}

void correctTune(SurgeSynthesizer *synth, int scene)
{
    auto &sc = synth->storage.getPatch().scene[scene];

    setFloat(synth, sc.pitch, 0.f);
    setFloat(synth, sc.drift, std::min(sc.drift.val.f, 0.1f));

    for (auto &osc : sc.osc)
    {
        // whole-semitone offsets only; fine tuning is what makes keys sound out of tune
        setFloat(synth, osc.pitch, std::round(osc.pitch.val.f));

        for (auto &p : osc.p)
        {
            // FM ratios must be whole numbers to stay harmonic with the played key
            if (p.ctrltype == ct_fmratio)
                setFloat(synth, p, std::max(1.f, std::round(p.val.f)));
        }
    }

    synth->storage.markPatchEdited();
    synth->refresh_editor = true;
}

Archetype randomize(SurgeSynthesizer *synth, int scene, const Options &opts)
{
    Rng rng(opts.seed);
    const auto &all = recipes();

    auto arch = opts.archetype;
    if (arch == Archetype::Any || (int)arch <= 0 || (int)arch >= (int)Archetype::n_archetypes)
        arch = (Archetype)(1 + rng.index((size_t)Archetype::n_archetypes - 1));

    const auto &rc = all[(size_t)arch];
    const float soft = softAmount(opts.softness);

    auto &patch = synth->storage.getPatch();
    auto &sc = patch.scene[scene];

    // ---- oscillators ----
    int nOsc = rc.minOsc + rng.index((size_t)(rc.maxOsc - rc.minOsc + 1));
    nOsc = std::clamp(nOsc, 1, (int)n_oscs);

    setBool(synth, sc.mute_o1, false);
    setBool(synth, sc.mute_o2, nOsc < 2);
    setBool(synth, sc.mute_o3, nOsc < 3);
    setBool(synth, sc.mute_noise, true);
    setBool(synth, sc.mute_ring_12, true);
    setBool(synth, sc.mute_ring_23, true);

    Parameter *levels[3] = {&sc.level_o1, &sc.level_o2, &sc.level_o3};

    for (int o = 0; o < n_oscs; ++o)
    {
        auto &osc = sc.osc[o];

        int type = (o == 0) ? rng.pick(rc.oscTypes) : rng.pick(rc.layerTypes);
        setInt(synth, osc.type, type);

        // Layers sit on the octave or a fifth so every voice stays in tune with the key
        static const int semis[] = {0, 0, 0, 12, 7, -12};
        setInt(synth, osc.octave, 0);
        setFloat(synth, osc.pitch, o == 0 ? 0.f : (float)semis[rng.index(6)]);

        // Keep shape controls away from the extremes: that is where the harshness lives
        for (auto &p : osc.p)
        {
            if (p.ctrltype == ct_none)
                continue;
            if (p.valtype == vt_float)
            {
                float lo = 0.12f + 0.10f * soft, hi = 0.88f - 0.18f * soft;
                setNorm(synth, p, rng.range(lo, hi));
            }
        }

        setBool(synth, osc.retrigger, false);
        setBool(synth, osc.keytrack, true);

        float lvl = rng.range(rc.levelRange[0], rc.levelRange[1]);
        if (o > 0)
            lvl *= 0.7f;
        setNorm(synth, *levels[o], lvl);
    }

    setFloat(synth, sc.noise_colour, 0.f);
    setNorm(synth, sc.drift, rng.range(0.f, 0.12f));

    // ---- voice: gentle polyphony, light velocity sensitivity ----
    setNorm(synth, sc.volume, 0.75f);

    // ---- filter ----
    static const std::vector<int> softFilters = {
        (int)FT::fut_lp12,          (int)FT::fut_lp24,   (int)FT::fut_vintageladder,
        (int)FT::fut_obxd_2pole_lp, (int)FT::fut_k35_lp, (int)FT::fut_lpmoog};
    auto &f1 = sc.filterunit[0];
    setInt(synth, f1.type, rng.pick(softFilters));
    setInt(synth, f1.subtype, 0);

    float cLo = rc.cutoff[0] - 0.10f * soft;
    float cHi = rc.cutoff[1] - 0.14f * soft + 0.10f * (1.f - soft);
    setNorm(synth, f1.cutoff, rng.range(cLo, cHi));
    setNorm(synth, f1.resonance, rng.range(0.f, rc.resMax * (1.f - 0.7f * soft)));
    setNorm(synth, f1.keytrack, 0.5f + 0.5f * rng.uni()); // follow the keyboard a little
    setInt(synth, sc.filterunit[1].type, (int)FT::fut_none);

    // ---- envelopes ----
    auto stretch = 1.f + 0.8f * soft;
    auto &aeg = sc.adsr[0];
    setSeconds(synth, aeg.a, rng.range(rc.attack[0], rc.attack[1]) * stretch);
    setSeconds(synth, aeg.d, rng.range(rc.decay[0], rc.decay[1]));
    setNorm(synth, aeg.s, rng.range(rc.sustain[0], rc.sustain[1]));
    setSeconds(synth, aeg.r, rng.range(rc.release[0], rc.release[1]) * (1.f + 0.4f * soft));

    auto &feg = sc.adsr[1];
    setSeconds(synth, feg.a, rng.range(rc.attack[0], rc.attack[1]) * stretch * 1.2f);
    setSeconds(synth, feg.d, rng.range(rc.decay[0], rc.decay[1]) * 1.3f);
    setNorm(synth, feg.s, rng.range(0.2f, 0.7f));
    setSeconds(synth, feg.r, rng.range(rc.release[0], rc.release[1]));

    // filter envelope depth: small and positive for softness
    setNorm(synth, f1.envmod, 0.5f + rng.range(0.f, 0.14f) * (1.f - 0.5f * soft));

    // ---- one slow LFO nudging the cutoff ----
    auto &lfo = sc.lfo[0];
    setInt(synth, lfo.shape, 0); // sine
    setNorm(synth, lfo.rate, rng.range(0.28f, 0.5f));
    clearMod(synth, f1.cutoff, ms_lfo1);
    if (rng.chance(0.8f))
        setMod(synth, f1.cutoff, ms_lfo1, rng.range(0.03f, 0.12f) * (1.f - 0.5f * soft));

    // ---- effect: one tasteful insert, always with a modest mix ----
    {
        auto &fx = patch.fx[fxslot_ains1];
        int fxType = rng.pick(rc.fx);
        setInt(synth, fx.type, fxType);
        synth->load_fx_needed = true;
        synth->fx_reload[fxslot_ains1] = true;
        synth->processAudioThreadOpsWhenAudioEngineUnavailable();

        for (auto &p : fx.p)
        {
            if (p.ctrltype == ct_none)
                continue;
            std::string nm = p.get_name();
            if (nm.find("Mix") != std::string::npos)
                setNorm(synth, p, rng.range(0.15f, 0.4f));
            else if (nm.find("Decay") != std::string::npos)
                setNorm(synth, p, rng.range(0.35f, 0.65f));
            else if (nm.find("Damping") != std::string::npos ||
                     nm.find("High Cut") != std::string::npos)
                setNorm(synth, p, rng.range(0.5f, 0.8f));
        }
    }

    // ---- keys must play in tune ----
    if (opts.correctTune)
        correctTune(synth, scene);

    // ---- label the patch so the seed travels with it ----
    patch.name = std::string("Seedling ") + rc.name + " " + std::to_string(opts.seed);
    auto &cm = patch.comment;
    auto pos = cm.find("[Seedling seed ");
    if (pos != std::string::npos)
    {
        auto end = cm.find(']', pos);
        cm.erase(pos, end == std::string::npos ? std::string::npos : end - pos + 1);
    }
    if (!cm.empty() && cm.back() != '\n')
        cm += "\n";
    cm += tagFor(opts.seed, arch);

    synth->storage.markPatchEdited();
    synth->switch_toggled_queued = true;
    synth->refresh_editor = true;

    return arch;
}

} // namespace Seedling
} // namespace Surge
