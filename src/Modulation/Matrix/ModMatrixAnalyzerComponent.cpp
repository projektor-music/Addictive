/*
  ==============================================================================

    ModMatrixAnalyzerComponent.cpp
    Created: 24 Oct 2026 6:30:05pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ModMatrixAnalyzerComponent.h"

#include "Core/Managers/ColorManager.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"

//==============================================================================

namespace
{
    /** Every watcher tick, because the live line follows a moving value. */
    constexpr int tickRateDivisor = 1;
}

//==============================================================================

ModMatrixAnalyzerComponent::ModMatrixAnalyzerComponent(const ModMatrixConfig& configToUse, ModulationUiState& stateToUse,
                                                       const ModTarget targetToShow)
    : config(configToUse),
      state(stateToUse),
      target(targetToShow)
{
    ManualAnchor::set(*this, ManualAnchors::modMatrixStripAnalyzer);
    setInterceptsMouseClicks(false, false);

    state.getWatcher().watchTick(this, tickRateDivisor, [this] { refreshFromRouter(); });
}

ModMatrixAnalyzerComponent::~ModMatrixAnalyzerComponent()
{
    // Required rather than tidy: the watcher stores a bare owner pointer and would call into freed memory on the next tick.
    state.getWatcher().unwatchAll(this);
}

//==============================================================================

void ModMatrixAnalyzerComponent::refreshFromRouter()
{
    const float base = state.getRouter().baseNormalised(target);
    const float live = state.getRouter().publishedNormalised(target);

    // Re-read each tick, so a polarity toggle or a depth drag while hovering moves the bar at once.
    const auto range = highlightSource ? highlightSource() : std::nullopt;

    if (base == lastBase && live == lastLive && range == highlight)
        return;

    highlight = range;

    lastBase = base;
    lastLive = live;

    repaint();
}

void ModMatrixAnalyzerComponent::setHighlightSource(std::function<std::optional<juce::Range<float>>()> source,
                                                    const juce::Colour colour)
{
    highlightSource = std::move(source);
    highlight = highlightSource ? highlightSource() : std::nullopt;
    highlightColour = colour;

    repaint();
}

float ModMatrixAnalyzerComponent::yFor(const float normalised) const noexcept
{
    return (float) getHeight() * (1.0f - juce::jlimit(0.0f, 1.0f, normalised));
}

void ModMatrixAnalyzerComponent::paint(juce::Graphics& g)
{
    auto& factory = ConfigFactory::getInstance();
    auto& colours = ColorManager::getInstance();

    const auto width = (float) getWidth();
    const auto thickness = config.getAnalyzerLineWidth();

    g.setColour(colours.get(factory.getStateColorConfig(config.getAnalyzerBackgroundKey()).getBase()));
    g.fillRect(getLocalBounds());

    if (highlight.has_value())
    {
        const float top = yFor(highlight->getEnd());

        g.setColour(highlightColour);
        g.fillRect(0.0f, top, width, yFor(highlight->getStart()) - top);
    }

    g.setColour(colours.get(factory.getStateColorConfig(config.getAnalyzerBaseKey()).getBase()));
    g.drawLine(0.0f, yFor(lastBase), width, yFor(lastBase), thickness);

    // The live line last, so it sits on top where the two meet.
    g.setColour(colours.get(factory.getStateColorConfig(config.getAnalyzerLiveKey()).getBase()));
    g.drawLine(0.0f, yFor(lastLive), width, yFor(lastLive), thickness);
}
