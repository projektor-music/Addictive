/*
  ==============================================================================

    CardShadow.cpp
    Created: 6 Dec 2026 6:45:00pm
    Author:  Projektor

  ==============================================================================
*/

#include "CardShadow.h"

#include "Core/Managers/ColorManager.h"
#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

namespace
{
    /** The component property a casting card carries, holding its corner radius. */
    const juce::Identifier castingProperty { "cardShadow" };
}

void CardShadow::paint(juce::Graphics& g, const juce::Rectangle<float> cardBounds, const float cornerRadius)
{
    const auto& colour = ConfigFactory::getInstance().getStateColorConfig(ConfigKeys::CardShadow);
    g.setColour(ColorManager::getInstance().get(colour.getBase()).withMultipliedAlpha(layerOpacity));

    // Stacked rather than blurred: the layers overlap most next to the card, so the shadow fades outward for the cost of three fills.
    for (int layer = 1; layer <= depth; ++layer)
    {
        const auto shifted = cardBounds.translated((float) layer, (float) layer);

        if (cornerRadius > 0.0f)
            g.fillRoundedRectangle(shifted, cornerRadius);
        else
            g.fillRect(shifted);
    }
}

void CardShadow::setCasting(juce::Component& card, const bool casts, const float cornerRadius)
{
    if (casts)
        card.getProperties().set(castingProperty, cornerRadius);
    else
        card.getProperties().remove(castingProperty);
}

void CardShadow::paintBehindChildren(juce::Graphics& g, const juce::Component& parent)
{
    for (auto* child : parent.getChildren())
    {
        if (! child->isVisible())
            continue;

        if (const auto* radius = child->getProperties().getVarPointer(castingProperty))
            paint(g, child->getBoundsInParent().toFloat(), (float) *radius);
    }
}
