/*
  ==============================================================================

    TextTerminalComponent.h
    Created: 2 Oct 2026 9:09:45pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <optional>
#include <vector>

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Components/TextTerminalConfig.h"

#include "Graphics/Components/BaseComponent.h"

//==============================================================================

/**
    A read-only, scrolling block of text lines, newest last.

    Shows the newest lines while pinned; the wheel scrolls back through older ones, and a view that is not
    pinned keeps showing the same lines as new ones arrive. Lines never wrap: one too wide is cut with an ellipsis.
*/
class TextTerminalComponent  : public BaseComponent
{
public:
    /** One line to show. */
    struct Line
    {
        juce::String text;
        bool highlight = false;
    };

    /** Resolves `key`'s config; throws if it was never registered. */
    explicit TextTerminalComponent(ConfigKeys::TextTerminalType key);

    /** Replaces every line. A pinned view stays pinned; an unpinned one shifts by the lines added. */
    void setLines(std::vector<Line> newLines);

    /** Whether the newest line is in view. */
    [[nodiscard]] bool isPinned() const noexcept { return scrollOffsetLines == 0; }

    void paint(juce::Graphics& g) override;

    /** Scrolls wheelLinesPerNotch lines per notch, never past the oldest line or below pinned. */
    void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;

    [[nodiscard]] std::optional<int> getFixedWidth()  const override { return config.getFixedWidth(); }
    [[nodiscard]] std::optional<int> getFixedHeight() const override { return config.getFixedHeight(); }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey()  const override { return config.getMarginKey(); }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override { return config.getPaddingKey(); }

    /** How many lines one wheel notch scrolls. */
    static constexpr int wheelLinesPerNotch = 3;

private:
    /** How many whole lines fit the content box. */
    [[nodiscard]] int visibleLineCount() const;

    /** The largest scroll offset that still keeps the oldest line in view. */
    [[nodiscard]] int maxScrollOffset() const;

    const TextTerminalConfig& config;
    std::vector<Line> lines;

    // Lines between the newest line and the newest one shown; 0 is pinned.
    int scrollOffsetLines = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TextTerminalComponent)
};
