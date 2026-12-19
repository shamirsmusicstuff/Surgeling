/*
 * Surge XT - a free and open source hybrid synthesizer,
 * Copyright 2006-2026, Surge Synth Team and contributors
 *
 * Surge Seedling Version: animated waves behind the controls
 *
 * Released under the GNU General Public Licence v3 or later (GPL-3.0-or-later).
 */

#ifndef SURGE_SRC_SURGE_XT_GUI_WIDGETS_SEEDLINGWAVES_H
#define SURGE_SRC_SURGE_XT_GUI_WIDGETS_SEEDLINGWAVES_H

#include "juce_gui_basics/juce_gui_basics.h"

namespace Surge
{
namespace Widgets
{
// Slow layered sine ribbons drawn between the skin background and the controls. It never takes
// mouse input; the colour comes from the active skin so every colourway gets its own waves.
struct SeedlingWaves : public juce::Component, private juce::Timer
{
    SeedlingWaves()
    {
        setInterceptsMouseClicks(false, false);
        setOpaque(false);
    }

    void setWaveColour(juce::Colour c) { colour = c; }

    void setRunning(bool r)
    {
        setVisible(r);

        if (r)
            startTimerHz(15); // gentle: the controls above repaint with us
        else
            stopTimer();
    }

    void paint(juce::Graphics &g) override;

  private:
    void timerCallback() override
    {
        phase += 0.045f;
        repaint();
    }

    juce::Colour colour{juce::Colour(0xFF6C63FF)};
    float phase{0.f};
};
} // namespace Widgets
} // namespace Surge

#endif // SURGE_SRC_SURGE_XT_GUI_WIDGETS_SEEDLINGWAVES_H
