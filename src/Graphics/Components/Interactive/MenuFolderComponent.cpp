/*
  ==============================================================================

    MenuFolderComponent.cpp
    Created: 8 Aug 2026 5:48:02pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "MenuFolderComponent.h"

#include "Core/Managers/ColorManager.h"
#include "Graphics/Configs/ConfigFactory.h"

namespace
{
    // Phosphor (regular) private-use-area codepoint, the same right-caret the preset browser's
    // forward button uses. Duplicated rather than shared because icon codepoints have no common
    // home yet -- every user declares its own, so a glyph change means finding all of them.
    constexpr juce::juce_wchar iconCaretRight = 0xE13A;
}

//==============================================================================

MenuFolderComponent::MenuFolderComponent(const ConfigKeys::MenuItemType key, const juce::String& label, const int index)
    : config(ConfigFactory::getInstance().getMenuItemConfig(key)), label(label), index(index)
{
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
}

void MenuFolderComponent::setDeepest(const bool isDeepest)
{
    if (deepest == isDeepest) return;
    deepest = isDeepest;
    repaint();
}

void MenuFolderComponent::setKeyboardHighlighted(const bool isHighlighted)
{
    if (keyboardHighlighted == isHighlighted) return;
    keyboardHighlighted = isHighlighted;
    repaint();
}

std::optional<StateColorConfig::State> MenuFolderComponent::currentState() const
{
    if (const auto state = BaseInteractiveComponent::currentState())
        return state;

    return keyboardHighlighted ? std::optional(StateColorConfig::State::Hover) : std::nullopt;
}

void MenuFolderComponent::paint (juce::Graphics& g)
{
    // The background, divider and label are drawn exactly as MenuItemComponent draws them, and that
    // duplication is deliberate: the two are siblings under BaseInteractiveComponent rather than one
    // deriving the other, because the folder-mirrors-inheritance convention has no place for a
    // two-level hierarchy inside Interactive/. The cost is that a change to row styling has to be
    // made in both files, and nothing detects the drift -- worth extracting a shared base the moment
    // a third row type appears.
    const auto border = getBorderBounds();

    // The depth cue picks which fill key is used; hover and press then resolve on top of it as
    // normal, so pointing at a row still reads the same at any depth.
    g.setColour (resolveColor(deepest ? config.getDeepestBackgroundKey() : config.getBackgroundKey()));
    g.fillRect (border);

    // The divider spans the border box's full width, deliberately ignoring the padding that insets
    // the label -- it separates rows, so it tracks the row's edge rather than its text.
    g.setColour (resolveColor(config.getOutlineKey()));
    g.drawLine((float) border.getX(), (float) border.getBottom() - 0.5f,
               (float) border.getRight(), (float) border.getBottom() - 0.5f, config.getOutlineWidth());

    const auto content = getContentBounds();
    const float textHeight = resolveTextHeight(config.getTextHeight());

    g.setColour (resolveColor(config.getTextKey()));
    g.setFont(FontManager::getInstance().get(config.getFont()).withHeight(textHeight));

    // The caret is reserved out of the content box before the label is drawn, so a long label is
    // ellipsized by the label's own drawText rather than running underneath the caret. Its width is
    // the text height, which keeps the glyph square and scaling with the row instead of needing a
    // number of its own.
    auto labelArea = content;
    const auto caretArea = labelArea.removeFromRight((int) textHeight);

    g.drawText (label, labelArea, juce::Justification::centredLeft, true);

    g.setFont(FontManager::getInstance().get(FontManager::Icon).withHeight(textHeight));
    g.drawText (juce::String::charToString(iconCaretRight), caretArea, juce::Justification::centred, false);
}

void MenuFolderComponent::resized()
{
}
