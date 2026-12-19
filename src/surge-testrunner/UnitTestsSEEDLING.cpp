/*
 * Surge XT - a free and open source hybrid synthesizer,
 * Copyright 2006-2026, Surge Synth Team and contributors
 *
 * Surge Seedling Version: randomizer tests
 *
 * Released under the GNU General Public Licence v3 or later (GPL-3.0-or-later).
 */

#include "HeadlessUtils.h"
#include "SeedlingRandomizer.h"
#include "catch2/catch_amalgamated.hpp"

#include <cmath>

namespace
{
// returns peak amplitude, or -1 if any sample was not finite
float renderNote(const std::shared_ptr<SurgeSynthesizer> &surge, int key)
{
    float peak = 0.f;
    surge->playNote(0, key, 100, 0);
    for (int b = 0; b < 400; ++b)
    {
        surge->process();
        for (int i = 0; i < BLOCK_SIZE; ++i)
        {
            for (int c = 0; c < 2; ++c)
            {
                float v = surge->output[c][i];
                if (!std::isfinite(v))
                    return -1.f;
                peak = std::max(peak, std::fabs(v));
            }
        }
    }
    surge->releaseNote(0, key, 0);
    for (int b = 0; b < 50; ++b)
        surge->process();
    return peak;
}
} // namespace

TEST_CASE("Seedling randomizer is deterministic", "[seedling]")
{
    namespace SL = Surge::Seedling;
    auto a = Surge::Headless::createSurge(44100);
    auto b = Surge::Headless::createSurge(44100);
    REQUIRE(a);
    REQUIRE(b);

    SL::Options o;
    o.seed = 4242;
    o.archetype = SL::Archetype::SoftPad;

    SL::randomize(a.get(), 0, o);
    SL::randomize(b.get(), 0, o);
    a->process();
    b->process();

    auto &pa = a->storage.getPatch().scene[0];
    auto &pb = b->storage.getPatch().scene[0];
    REQUIRE(pa.osc[0].type.val.i == pb.osc[0].type.val.i);
    REQUIRE(pa.filterunit[0].cutoff.val.f == pb.filterunit[0].cutoff.val.f);
    REQUIRE(pa.adsr[0].a.val.f == pb.adsr[0].a.val.f);
    REQUIRE(a->storage.getPatch().name == b->storage.getPatch().name);

    uint32_t seed{};
    SL::Archetype arch{};
    REQUIRE(SL::readSeedTag(a->storage.getPatch().comment, seed, arch));
    REQUIRE(seed == 4242);
    REQUIRE(arch == SL::Archetype::SoftPad);
}

TEST_CASE("Seedling randomizer makes finite, audible, in-tune sound", "[seedling]")
{
    namespace SL = Surge::Seedling;
    auto surge = Surge::Headless::createSurge(44100);
    REQUIRE(surge);

    for (int a = 1; a < (int)SL::Archetype::n_archetypes; ++a)
    {
        for (uint32_t seed = 1; seed <= 12; ++seed)
        {
            SL::Options o;
            o.seed = seed;
            o.archetype = (SL::Archetype)a;
            o.correctTune = true;
            SL::randomize(surge.get(), 0, o);
            surge->process();

            INFO("archetype " << SL::archetypeName(o.archetype) << " seed " << seed);

            auto &sc = surge->storage.getPatch().scene[0];
            for (auto &osc : sc.osc)
            {
                REQUIRE(osc.pitch.val.f == Catch::Approx(std::round(osc.pitch.val.f)));
            }
            REQUIRE(sc.pitch.val.f == Catch::Approx(0.f));

            auto peak = renderNote(surge, 60);
            REQUIRE(peak >= 0.f);  // finite
            REQUIRE(peak > 1e-4f); // audible
            REQUIRE(peak < 8.f);   // not blown up
        }
    }
}

TEST_CASE("Seedling softer settings lower the cutoff on average", "[seedling]")
{
    namespace SL = Surge::Seedling;
    auto surge = Surge::Headless::createSurge(44100);
    REQUIRE(surge);

    auto avgCutoff = [&](SL::Softness s) {
        double sum = 0;
        for (uint32_t seed = 1; seed <= 30; ++seed)
        {
            SL::Options o;
            o.seed = seed;
            o.archetype = SL::Archetype::SoftKeys;
            o.softness = s;
            SL::randomize(surge.get(), 0, o);
            surge->process();
            sum += surge->storage.getPatch().scene[0].filterunit[0].cutoff.val.f;
        }
        return sum / 30.0;
    };

    REQUIRE(avgCutoff(SL::Softness::VerySoft) < avgCutoff(SL::Softness::Bold));
}
