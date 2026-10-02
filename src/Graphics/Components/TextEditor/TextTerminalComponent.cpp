/*
  ==============================================================================

    TextTerminalComponent.cpp
    Created: 2 Oct 2026 9:09:45pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "TextTerminalComponent.h"

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"
#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

TextTerminalComponent::TextTerminalComponent(const ConfigKeys::TextTerminalType key)
    : config(ConfigFactory::getInstance().getTextTerminalConfig(key))
{
    // Multi-line without word wrap, so a long line scrolls sideways rather than reflowing the log.
    setMultiLine(true, false);
    setReadOnly(true);
    setCaretVisible(false);
    setScrollbarsShown(true);

    // The view is placed explicitly after every change; JUCE's caret-following would fight that.
    setScrollToShowCursor(false);
}

//==============================================================================

void TextTerminalComponent::appendLines(const std::vector<Line>& newLines)
{
    if (newLines.empty())
        return;

    const bool pinned = isPinned();
    auto* viewport = findViewport();
    const auto viewPosition = viewport != nullptr ? viewport->getViewPosition() : juce::Point<int>();
    const auto selection = getHighlightedRegion();

    lines.insert(lines.end(), newLines.begin(), newLines.end());
    insertLines(newLines);

    setHighlightedRegion(selection);

    if (viewport == nullptr)
        return;

    if (pinned)
        viewport->setViewPosition(viewPosition.x, viewport->getViewedComponent()->getHeight());
    else
        viewport->setViewPosition(viewPosition);
}

void TextTerminalComponent::removeLeadingLines(int count)
{
    count = juce::jlimit(0, (int) lines.size(), count);

    if (count == 0)
        return;

    int chars = 0;

    for (int index = 0; index < count; ++index)
    {
        chars += lines.front().text.length() + 1;
        lines.pop_front();
    }

    const bool pinned = isPinned();
    auto* viewport = findViewport();
    const auto viewPosition = viewport != nullptr ? viewport->getViewPosition() : juce::Point<int>();
    const auto selection = getHighlightedRegion();
    const int heightBefore = (viewport != nullptr && viewport->getViewedComponent() != nullptr)
                                 ? viewport->getViewedComponent()->getHeight() : 0;

    // Selecting the text and inserting nothing over it is how juce::TextEditor removes a range.
    setHighlightedRegion({ 0, chars });
    insertTextAtCaret({});

    setHighlightedRegion({ juce::jmax(0, selection.getStart() - chars), juce::jmax(0, selection.getEnd() - chars) });

    if (viewport == nullptr || viewport->getViewedComponent() == nullptr)
        return;

    const int heightLost = heightBefore - viewport->getViewedComponent()->getHeight();

    if (pinned)
        viewport->setViewPosition(viewPosition.x, viewport->getViewedComponent()->getHeight());
    else
        viewport->setViewPosition(viewPosition.x, viewPosition.y - heightLost);
}

void TextTerminalComponent::clearLines()
{
    lines.clear();
    clear();
}

bool TextTerminalComponent::isPinned() const
{
    const auto* viewport = findViewport();

    if (viewport == nullptr || viewport->getViewedComponent() == nullptr)
        return true;

    return viewport->getViewPositionY() + viewport->getViewHeight()
           >= viewport->getViewedComponent()->getHeight() - 1;
}

//==============================================================================

void TextTerminalComponent::paint(juce::Graphics& g)
{
    applyStyle();

    // Not juce::TextEditor::paint(), which fills the whole bounds, margin band included.
    g.setColour(resolveColour(config.getBackgroundKey()));
    g.fillRect(getBorderBounds());
}

void TextTerminalComponent::paintOverChildren(juce::Graphics& g)
{
    juce::TextEditor::paintOverChildren(g);

    // drawRect keeps its stroke inside the rectangle, so the outline never bleeds into the margin.
    g.setColour(resolveColour(config.getOutlineKey()));
    g.drawRect(getBorderBounds(), (int) config.getOutlineWidth());
}

void TextTerminalComponent::resized()
{
    // juce::TextEditor insets its text by borderSize from the full bounds, so that one number has to
    // carry the margin and the padding together.
    const auto bounds = getLocalBounds();
    const auto content = getContentBounds();

    const juce::BorderSize<int> desired(content.getY() - bounds.getY(),
                                        content.getX() - bounds.getX(),
                                        bounds.getBottom() - content.getBottom(),
                                        bounds.getRight() - content.getRight());

    if (getBorder() != desired)
    {
        // setBorder() re-enters resized(), which then finds the border matching and falls through.
        setBorder(desired);
        return;
    }

    juce::TextEditor::resized();
}

//==============================================================================

void TextTerminalComponent::applyStyle()
{
    const auto textColour = resolveColour(config.getTextKey());
    const auto highlightColour = resolveColour(config.getHighlightKey());

    setColour(juce::TextEditor::highlightColourId, resolveColour(config.getSelectionKey()));

    // Selected text keeps its own colour: the selection band is what marks it.
    setColour(juce::TextEditor::highlightedTextColourId, textColour);

    // JUCE's own outline is suppressed; paintOverChildren() draws ours on the border box.
    setColour(juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
    setColour(juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack);

    // A scrollbar does not inherit colours set on the editor, so its thumb is set on it directly.
    if (auto* viewport = findViewport())
    {
        const auto thumb = resolveColour(config.getScrollBarKey());
        viewport->getVerticalScrollBar().setColour(juce::ScrollBar::thumbColourId, thumb);
        viewport->getHorizontalScrollBar().setColour(juce::ScrollBar::thumbColourId, thumb);
    }

    const bool spacingChanged = ! juce::approximatelyEqual(getLineSpacing(), config.getLineSpacing());

    if (spacingChanged)
        setLineSpacing(config.getLineSpacing());

    const auto font = FontManager::getInstance().get(config.getFont())
                          .withHeight(resolveTextHeight(config.getTextHeight()));

    // Guarded, because rebuilding repaints and this runs from paint().
    if (spacingChanged || appliedFont != font || appliedTextColour != textColour
        || appliedHighlightColour != highlightColour)
    {
        setFont(font);
        appliedFont = font;
        appliedTextColour = textColour;
        appliedHighlightColour = highlightColour;

        // applyFontToAllText() would recolour every character, so a multi-colour log re-inserts instead.
        rebuildText();
    }
}

void TextTerminalComponent::insertLines(const std::vector<Line>& toInsert)
{
    const auto textColour = resolveColour(config.getTextKey());
    const auto highlightColour = resolveColour(config.getHighlightKey());

    for (const auto& line : toInsert)
    {
        moveCaretToEnd();
        setColour(juce::TextEditor::textColourId, line.highlight ? highlightColour : textColour);
        insertTextAtCaret(line.text + "\n");
    }

    setColour(juce::TextEditor::textColourId, textColour);
}

void TextTerminalComponent::rebuildText()
{
    const bool pinned = isPinned();
    auto* viewport = findViewport();
    const auto viewPosition = viewport != nullptr ? viewport->getViewPosition() : juce::Point<int>();
    const auto selection = getHighlightedRegion();

    clear();
    insertLines(std::vector<Line>(lines.begin(), lines.end()));

    setHighlightedRegion(selection);

    if (viewport == nullptr || viewport->getViewedComponent() == nullptr)
        return;

    if (pinned)
        viewport->setViewPosition(viewPosition.x, viewport->getViewedComponent()->getHeight());
    else
        viewport->setViewPosition(viewPosition);
}

juce::Colour TextTerminalComponent::resolveColour(const ConfigKeys::StateColorType key) const
{
    // Single-state role: the terminal never reads hover or select.
    return ColorManager::getInstance().get(ConfigFactory::getInstance().getStateColorConfig(key).getBase());
}

juce::Viewport* TextTerminalComponent::findViewport() const
{
    for (auto* child : getChildren())
        if (auto* viewport = dynamic_cast<juce::Viewport*>(child))
            return viewport;

    return nullptr;
}
