/*
  ==============================================================================

    ModMatrixAnalyzerComponent.h
    Created: 24 Oct 2026 6:30:05pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <functional>
#include <optional>

#include "Graphics/Components/BaseComponent.h"
#include "Modulation/Matrix/ModMatrixConfig.h"
#include "Modulation/ModulationTargets.h"
#include "Modulation/ModulationUiState.h"

//==============================================================================
/**
    A strip's live meter: the target's range with its maximum at the top, a line where the user left it and a line
    where its modulation has it now.

    Reads the router's published value, the same number the on-control arc reads, so the two never disagree; on a
    chord that is the last-triggered voice's value.

    Threading: message thread only.

    Ownership & lifetime: owned by its strip; holds the config and the state by reference, both of which outlive it,
    and drops its tick in its destructor.
*/
class ModMatrixAnalyzerComponent final : public BaseComponent
{
public:
    /** Starts following `target` on every watcher tick. */
    ModMatrixAnalyzerComponent(const ModMatrixConfig& config, ModulationUiState& state, ModTarget target);

    /** Drops this analyzer's tick. */
    ~ModMatrixAnalyzerComponent() override;

    /** Draws the range `source` returns, normalised, as a bar in `colour`, re-reading it on every refreshFromRouter(); an empty function clears it. */
    void setHighlightSource(std::function<std::optional<juce::Range<float>>()> source, juce::Colour colour);

    /** Fills the background, then the highlight bar, then draws the base line and the live line across the full width. */
    void paint(juce::Graphics& g) override;

private:
    /** Repaints only when the base, the live value or the highlight range moved since the last tick. What the tick fires. */
    void refreshFromRouter();

    /** The y of `normalised` in this component, 1 at the top and 0 at the bottom. */
    [[nodiscard]] float yFor(float normalised) const noexcept;

    const ModMatrixConfig& config;
    ModulationUiState& state;
    ModTarget target;

    // The values the last paint showed; negative until the first tick, so it always paints once.
    float lastBase = -1.0f;
    float lastLive = -1.0f;

    // The hovered block's range and colour, drawn under the two lines, and where the range is re-read from.
    std::function<std::optional<juce::Range<float>>()> highlightSource;
    std::optional<juce::Range<float>> highlight;
    juce::Colour highlightColour;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModMatrixAnalyzerComponent)
};
