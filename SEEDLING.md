# Surge Seedling Version

A fork of [Surge XT](https://surge-synth-team.org/surge-xt/) (GPL-3.0-or-later) that carries over the
look and the randomizer of the Seedling synth. Everything else is stock Surge XT.

## What is added

**Seedling menu** (right-click the background, or the settings menu)

- Randomize (New Seed) / Re-roll Seed N / Previous Seed / Next Seed. Same seed + archetype +
  softness always gives the same patch.
- Archetype: Any (from seed), Soft Pad, Glass Bell, Pluck, Soft Keys, Air Texture, Warm Drone.
- Softness: Very soft, Soft, Medium, Bold. Softer means a lower cutoff, less resonance, slower
  attacks and quieter modulation.
- Correct Tune: snaps oscillator pitch offsets to whole semitones, zeroes the scene offset and snaps
  FM ratios to whole numbers, so every key plays in tune. Runs after every randomize by default, or on
  demand with "Correct Tune Now".
- Copy Seed / Paste Seed and Randomize.
- Animated Waves Background on/off.

Randomize rewrites the **current scene** (oscillators 1-3, filter 1, both envelopes, LFO 1 -> cutoff,
insert effect A1). It goes through the normal parameter API, so it is undoable like a knob move
in the host and automation-safe. Scene B and the rest of the patch are left alone.

The seed is written into the patch comment as `[Seedling seed N A]` and the patch is named
`Seedling <archetype> <seed>`, so saving the patch with Surge's normal patch save keeps the seed.

**Skins**: nine colourways (Indigo, Ember, Moss, Orchid, Mono, Daylight, Dusk, Gilt, Bark) generated
from Surge Dark by `scripts/seedling/make_skins.py`. Seedling Indigo is the default. Edit the
`PALETTES` table and re-run the script to change or add colours.

## Build

    git submodule update --init --recursive
    python3 scripts/seedling/make_skins.py
    cmake -S . -B build -GNinja -DCMAKE_BUILD_TYPE=Release
    cmake --build build --target surge-xt_VST3
    cmake --build build --target surge-testrunner && build/src/surge-testrunner/surge-testrunner "[seedling]"

Or push the `seedling` branch to GitHub: `.github/workflows/seedling-build.yml` builds Windows, macOS and
Linux and uploads the VST3 plus the data folder.

Surge reads skins and patches from its data folder, so copy `resources/data` there (Windows
`C:\ProgramData\Surge XT`, macOS `/Library/Application Support/Surge XT`, Linux `/usr/share/Surge XT`)
or the Seedling skins will not appear.

## Licence and naming

Surge XT is GPL-3.0-or-later; this fork stays GPL-3.0-or-later and the source must be offered to anyone
you give the binary to. It is a personal fork, not an official Surge release, so keep the "Seedling
Version" name rather than shipping it as "Surge XT".
