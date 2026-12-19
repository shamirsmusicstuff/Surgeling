/*
 * Surge XT - a free and open source hybrid synthesizer,
 * Copyright 2006-2026, Surge Synth Team and contributors
 *
 * Surge Seedling Version: animated waves behind the controls
 *
 * Released under the GNU General Public Licence v3 or later (GPL-3.0-or-later).
 */

#include "SeedlingWaves.h"

#include <cmath>

namespace Surge
{
namespace Widgets
{
void SeedlingWaves::paint(juce::Graphics &g)
{
    const float w = (float)getWidth();
    const float h = (float)getHeight();

    if (w < 8.f || h < 8.f)
        return;

    constexpr int layers = 6;

    for (int l = 0; l < layers; ++l)
    {
        const float t = (float)l / (float)(layers - 1);
        const float baseY = h * (0.12f + 0.76f * t);
        const float amp =
            h * (0.020f + 0.028f * std::sin(t * 3.1f + 0.6f) * std::sin(t * 3.1f + 0.6f));
        const float k1 = 0.0075f + 0.0016f * (float)l;
        const float k2 = 0.0031f + 0.0007f * (float)l;
        const float speed = 0.55f + 0.18f * (float)l;
        const float dir = (l % 2 == 0) ? 1.f : -1.f;

        juce::Path p;
        bool first = true;

        for (float x = 0.f; x <= w + 6.f; x += 6.f)
        {
            float y = baseY + amp * std::sin(x * k1 + dir * phase * speed + (float)l) +
                      amp * 0.55f * std::sin(x * k2 - dir * phase * speed * 0.6f + 1.7f * (float)l);

            if (first)
            {
                p.startNewSubPath(x, y);
                first = false;
            }
            else
            {
                p.lineTo(x, y);
            }
        }

        // fainter at the edges of the stack, brightest through the middle
        const float a = 0.07f + 0.10f * std::sin(t * 3.14159f);
        g.setColour(colour.withAlpha(a));
        g.strokePath(p, juce::PathStrokeType(1.4f));
    }
}
} // namespace Widgets
} // namespace Surge
