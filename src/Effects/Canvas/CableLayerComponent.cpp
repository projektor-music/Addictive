/*
  ==============================================================================

    CableLayerComponent.cpp
    Created: 17 Oct 2026 2:00:00am
    Author:  Projektor

  ==============================================================================
*/

#include "CableLayerComponent.h"

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"
#include "Effects/Canvas/EffectsCanvasComponent.h"
#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

namespace
{
    constexpr float minimumTangent = 40.0f;
    constexpr float marqueeFillAlpha = 0.15f;

    /** `key`'s base colour. */
    juce::Colour colourOf(const ConfigKeys::StateColorType key)
    {
        return ColorManager::getInstance().get(ConfigFactory::getInstance().getStateColorConfig(key).getBase());
    }
}

CableLayerComponent::CableLayerComponent(const EffectsCanvasConfig& configToUse, const EffectsCanvasComponent& canvasToUse,
                                         const EffectsPatch& patchToUse)
    : config(configToUse),
      canvas(canvasToUse),
      patch(patchToUse)
{
    setInterceptsMouseClicks(false, false);
}

void CableLayerComponent::setPendingCable(std::optional<std::pair<juce::Point<float>, juce::Point<float>>> pending,
                                          const bool dashed)
{
    pendingCable = pending;
    pendingDashed = dashed;
    repaint();
}

juce::Path CableLayerComponent::cablePath(const juce::Point<float> from, const juce::Point<float> to)
{
    const float tangent = juce::jmax(minimumTangent, std::abs(to.x - from.x) / 2.0f);

    juce::Path path;
    path.startNewSubPath(from);
    path.cubicTo(from.translated(tangent, 0.0f), to.translated(-tangent, 0.0f), to);
    return path;
}

bool CableLayerComponent::isSilenced(const int index) const
{
    if (patch.isMuted(index))
        return true;

    const auto cable = patch.getCable(index);

    // The engine's rule: the first soloed cable silences every other cable sharing its source or destination node.
    for (int other = 0; other < patch.getCableCount(); ++other)
    {
        if (! patch.isSoloed(other))
            continue;

        if (other == index)
            return false;

        const auto soloed = patch.getCable(other);
        return soloed.source == cable.source || soloed.destination == cable.destination;
    }

    return false;
}

void CableLayerComponent::paint(juce::Graphics& g)
{
    const float width = juce::jmax(1.0f, config.getCableWidth() * canvas.getZoom());

    for (int index = 0; index < patch.getCableCount(); ++index)
    {
        const auto cable = patch.getCable(index);
        const auto* source = canvas.faceFor(cable.source.slot);
        const auto* destination = canvas.faceFor(cable.destination.slot);

        if (source == nullptr || destination == nullptr)
            continue;

        const auto from = source->getNodeCentre(true, cable.source.node).transformedBy(source->getTransform());
        const auto to = destination->getNodeCentre(false, cable.destination.node).transformedBy(destination->getTransform());

        const auto key = patch.isSoloed(index) ? config.getCableSoloedKey()
                       : isSilenced(index)      ? config.getCableSilencedKey()
                                                : config.getCableKey();

        g.setColour(colourOf(key));
        g.strokePath(cablePath(from, to), juce::PathStrokeType(width));
    }

    if (pendingCable.has_value())
    {
        g.setColour(colourOf(config.getCableKey()));
        const auto path = cablePath(pendingCable->first, pendingCable->second);

        if (pendingDashed)
        {
            const float dashes[] { 6.0f, 4.0f };
            juce::Path dashed;
            juce::PathStrokeType(width).createDashedStroke(dashed, path, dashes, 2);
            g.fillPath(dashed);
        }
        else
        {
            g.strokePath(path, juce::PathStrokeType(width));
        }
    }

    if (const auto marquee = canvas.getMarquee(); ! marquee.isEmpty())
    {
        const auto colour = colourOf(config.getMarqueeKey());
        g.setColour(colour.withMultipliedAlpha(marqueeFillAlpha));
        g.fillRect(marquee);
        g.setColour(colour);
        g.drawRect(marquee, 1.0f);
    }

    if (const float alpha = canvas.getToastAlpha(); alpha > 0.0f)
    {
        g.setColour(colourOf(config.getToastKey()).withMultipliedAlpha(alpha));
        g.setFont(FontManager::getInstance().get(FontManager::Small).withHeight(13.0f));
        const auto point = canvas.getToastPoint();
        g.drawText(canvas.getToastText(), juce::Rectangle<float>(point.x + 12.0f, point.y - 10.0f, 220.0f, 20.0f),
                   juce::Justification::centredLeft, false);
    }
}
