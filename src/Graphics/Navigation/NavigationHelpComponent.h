/*
  ==============================================================================

    NavigationHelpComponent.h
    Created: 4 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <array>

#include "Graphics/Components/BaseComponent.h"

//==============================================================================
/** The key scheme as a two-column table, sized to its rows, for the help window. */
class NavigationHelpComponent  : public BaseComponent
{
public:
    /** Sizes itself to the table. */
    NavigationHelpComponent();

    void paint(juce::Graphics& g) override;

    /** One table row: the keys, and what they do. */
    struct Row
    {
        const char* keys;
        const char* action;
    };

    /** Every row, top to bottom. */
    static constexpr std::array<Row, 10> rows { {
        { "Arrows",         "Move within a level, or adjust a value" },
        { "Page Down",      "Step into a level, or start adjusting" },
        { "Page Up",        "Step out of a level, or stop adjusting" },
        { "Tab / Shift+Tab","Next or previous in the level" },
        { "Enter / Space",  "Press, open, or type a value" },
        { "Alt+Enter",      "What a right click does" },
        { "Ctrl",           "Finer steps while adjusting" },
        { "Shift+Arrows",   "Modulation depth while adjusting" },
        { "Escape",         "Stop adjusting, or close" },
        { "F6",             "Into a floating window and back" }
    } };

private:
    static constexpr int rowHeight = 20;
    static constexpr int keysColumnWidth = 120;
    static constexpr int actionColumnWidth = 260;
    static constexpr int padding = 8;
    static constexpr float textHeight = 14.0f;
};
