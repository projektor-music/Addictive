/*
  ==============================================================================

    EffectVisualizerComponent.cpp
    Created: 17 Oct 2026 2:00:00am
    Author:  Projektor

  ==============================================================================
*/

#include "EffectVisualizerComponent.h"

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"
#include "Core/Parameters/EffectParameterSpecs.h"
#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

namespace
{
    /** 15 Hz from the watcher's ~60 Hz tick. */
    constexpr int repaintDivisor = 4;

    /** `key`'s base colour. */
    juce::Colour colourOf(const ConfigKeys::StateColorType key)
    {
        return ColorManager::getInstance().get(ConfigFactory::getInstance().getStateColorConfig(key).getBase());
    }
}

EffectVisualizerComponent::EffectVisualizerComponent(const EffectFaceConfig& configToUse, const int slotToUse,
                                                     EffectUiContext& contextToUse)
    : config(configToUse),
      slot(slotToUse),
      context(contextToUse)
{
    context.watcher.watchTick(this, repaintDivisor, [this] { repaint(); });
}

EffectVisualizerComponent::~EffectVisualizerComponent()
{
    context.watcher.unwatchAll(this);
}

void EffectVisualizerComponent::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    g.setColour(colourOf(config.getVisualizerBackgroundKey()));
    g.fillRect(bounds);

    g.setColour(gridColour());
    g.drawRect(bounds, 1.0f);

    paintVisualization(g, bounds.reduced(1.0f));
}

float EffectVisualizerComponent::baseValue(const int index) const
{
    const auto id = EffectParameterSpecs::parameterId(slot, index);

    if (auto* value = context.parameters.getRawParameterPointer(id))
        return value->load();

    return 0.0f;
}

juce::Colour EffectVisualizerComponent::traceColour() const
{
    return colourOf(config.getVisualizerTraceKey());
}

juce::Colour EffectVisualizerComponent::gridColour() const
{
    return colourOf(config.getVisualizerGridKey());
}

juce::Colour EffectVisualizerComponent::textColour() const
{
    return colourOf(config.getVisualizerTextKey());
}

juce::Colour EffectVisualizerComponent::tailColour() const
{
    return colourOf(config.getVisualizerTailKey());
}

//==============================================================================
void PlaceholderVisualizerComponent::paintVisualization(juce::Graphics& g, const juce::Rectangle<float> area)
{
    g.setColour(textColour());
    g.setFont(FontManager::getInstance().get(FontManager::Small).withHeight(12.0f));
    g.drawText(EffectConfigs::info(EffectConfigs::typeOfSlot(slot)).displayName, area, juce::Justification::centred, false);
}
