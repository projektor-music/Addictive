/*
  ==============================================================================

    TextTerminalComponent.h
    Created: 2 Oct 2026 9:09:45pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <deque>
#include <optional>
#include <vector>

#include "Graphics/Components/BaseTextEditorComponent.h"
#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Components/TextTerminalConfig.h"

//==============================================================================

/**
    A read-only, scrolling, selectable block of text lines, newest last, built on juce::TextEditor.

    Shows the newest line while pinned; a user who scrolls back, or selects text, keeps that view and
    that selection as lines are added or trimmed. Lines never wrap: a long one scrolls sideways.
*/
class TextTerminalComponent  : public BaseTextEditorComponent
{
public:
    /** One line to show. */
    struct Line
    {
        juce::String text;
        bool highlight = false;
    };

    /** Resolves `key`'s config and configures the editor as a read-only, non-wrapping log; throws if `key` was never registered. */
    explicit TextTerminalComponent(ConfigKeys::TextTerminalType key);

    /** Appends lines at the end; a pinned view follows them, while an unpinned view and any selection hold still. */
    void appendLines(const std::vector<Line>& newLines);

    /** Removes the `count` oldest lines, keeping the selection and an unpinned view on the same text. */
    void removeLeadingLines(int count);

    /** Removes every line. */
    void clearLines();

    /** How many lines are shown. */
    [[nodiscard]] int getLineCount() const noexcept { return (int) lines.size(); }

    /** Whether the view shows the newest line. */
    [[nodiscard]] bool isPinned() const;

    [[nodiscard]] std::optional<int> getFixedWidth()  const override { return config.getFixedWidth(); }
    [[nodiscard]] std::optional<int> getFixedHeight() const override { return config.getFixedHeight(); }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey()  const override { return config.getMarginKey(); }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override { return config.getPaddingKey(); }

    /** Fills the border box, having first re-applied the config's colours and font. */
    void paint(juce::Graphics& g) override;

    /** Draws the outline over the text. */
    void paintOverChildren(juce::Graphics& g) override;

    /** Re-derives JUCE's text inset from the box model, then lets juce::TextEditor lay itself out. */
    void resized() override;

private:
    /** Pushes the config's colours and font; re-inserts every line when the font or a line colour changed. */
    void applyStyle();

    /** Inserts `toInsert` at the end, each line in its own colour, leaving view and selection to the caller. */
    void insertLines(const std::vector<Line>& toInsert);

    /** Clears the editor and re-inserts every stored line, restoring the view and the selection. */
    void rebuildText();

    /** One StateColorType key resolved to a live colour. */
    [[nodiscard]] juce::Colour resolveColour(ConfigKeys::StateColorType key) const;

    /** juce::TextEditor's own viewport, which JUCE keeps private but adds as the editor's only Viewport child. */
    [[nodiscard]] juce::Viewport* findViewport() const;

    const TextTerminalConfig& config;

    // Every shown line, oldest first; the editor's text is always these joined with newlines.
    std::deque<Line> lines;

    // What applyStyle() last pushed, so a repaint only rebuilds the text when something changed.
    std::optional<juce::Font> appliedFont;
    juce::Colour appliedTextColour;
    juce::Colour appliedHighlightColour;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TextTerminalComponent)
};
