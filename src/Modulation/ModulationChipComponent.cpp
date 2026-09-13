/*
  ==============================================================================

    ModulationChipComponent.cpp
    Created: 13 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ModulationChipComponent.h"

#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

ModulationChipComponent::ModulationChipComponent(const ConfigKeys::ModulationChipType key,
                                                 ModulationUiState& stateToUse,
                                                 const ModulationSourceId sourceToShow)
    : config(ConfigFactory::getInstance().getModulationChipConfig(key)),
      state(stateToUse),
      source(sourceToShow)
{
    if (const auto* description = ModulationUiState::findSource(source))
        name = description->name;

    setMouseCursor(juce::MouseCursor::PointingHandCursor);

    state.addListener(this);

    applyFixedSizeFromConfig();
}

ModulationChipComponent::~ModulationChipComponent()
{
    state.removeListener(this);
}

//==============================================================================

void ModulationChipComponent::clicked()
{
    // arm() toggles, so this one call is both the arm and the disarm -- there is deliberately no
    // branch here on whether this chip is already the armed one.
    state.arm(source);
}

std::optional<StateColorConfig::State> ModulationChipComponent::currentState() const
{
    if (isPressed())
        return StateColorConfig::State::Select;

    if (state.getArmed() == source)
        return StateColorConfig::State::Select;

    return std::nullopt;
}

void ModulationChipComponent::modulationFocusChanged()
{
    repaint();
}

//==============================================================================

void ModulationChipComponent::paint(juce::Graphics& g)
{
    // The border box rather than getLocalBounds(), and never fillAll(): fillAll floods the margin
    // band too, which is the one call that silently defeats the box model.
    const auto border = getBorderBounds().toFloat();

    const bool armed = state.getArmed() == source;

    // The accent at two strengths rather than two colours, because armed is the same modulator
    // turned up rather than a different one. Hover adds to whichever applies, so pointing at an
    // armed chip brightens it instead of replacing what it was saying.
    const float opacity = juce::jlimit(0.0f, 1.0f,
                                       (armed ? config.getArmedOpacity() : config.getRestOpacity())
                                           + (isHovering() ? config.getHoverBoost() : 0.0f));

    const auto accent = state.getAccent(source);

    g.setColour(accent.withAlpha(opacity));
    g.fillRoundedRectangle(border, config.getOutlineRounding());

    // Full strength on the outline whatever the fill is doing, so a chip at rest still reads as a
    // thing with an edge rather than as a wash.
    g.setColour(accent);
    g.drawRoundedRectangle(border.reduced(config.getOutlineWidth() * 0.5f),
                           config.getOutlineRounding(), config.getOutlineWidth());

    g.setColour(resolveColor(config.getTextKey()));
    g.setFont(FontManager::getInstance().get(config.getFont())
                  .withHeight(resolveTextHeight(config.getTextHeight())));
    g.drawText(name, getContentBounds(), juce::Justification::centred, true);
}
