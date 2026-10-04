/*
  ==============================================================================

    MenuItemComponent.cpp
    Created: 1 Jul 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "MenuItemComponent.h"

#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

MenuItemComponent::MenuItemComponent(ConfigKeys::MenuItemType key, const juce::String& label, int index,
                                     bool keepOpenOnSelect)
    : config(ConfigFactory::getInstance().getMenuItemConfig(key)), label(label), index(index),
      keepOpenOnSelect(keepOpenOnSelect)
{
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
    setInterceptsMouseClicks(true, false);
}

void MenuItemComponent::setDeepest(const bool isDeepest)
{
    if (deepest == isDeepest) return;
    deepest = isDeepest;
    repaint();
}

void MenuItemComponent::setKeyboardHighlighted(const bool isHighlighted)
{
    if (keyboardHighlighted == isHighlighted) return;
    keyboardHighlighted = isHighlighted;
    repaint();
}

std::optional<StateColorConfig::State> MenuItemComponent::currentState() const
{
    if (const auto state = BaseInteractiveComponent::currentState())
        return state;

    return keyboardHighlighted ? std::optional(StateColorConfig::State::Hover) : std::nullopt;
}

void MenuItemComponent::paint (juce::Graphics& g)
{
    // Painted onto the border box rather than with fillAll(), which floods any margin band and is
    // the one call that silently defeats the box model. This row carries padding but no margin, so
    // the border box is its full bounds today; the point is that adding a margin later cannot
    // quietly break the paint.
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

    g.setColour (resolveColor(config.getTextKey()));
    g.setFont(FontManager::getInstance().get(config.getFont()).withHeight(resolveTextHeight(config.getTextHeight())));
    g.drawText (label, getContentBounds(), juce::Justification::centredLeft, true);
}

void MenuItemComponent::resized()
{
}
