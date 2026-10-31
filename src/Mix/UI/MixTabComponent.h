/*
  ==============================================================================

    MixTabComponent.h
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <memory>

#include "Mix/UI/MixMatrixComponent.h"

//==============================================================================
/** The Mix tab: the matrix over the channel strips, at one authored height. */
class MixTabComponent final : public BaseComponent
{
public:
    /** Every reference must outlive this. */
    MixTabComponent(ConfigKeys::MixMatrixType matrixKey, ParameterRegistry& registry, ModulationUiState* modulation);

    /** The tab's authored height, below which its viewport scrolls. */
    static constexpr int authoredHeight = 321;

    /** The grid. */
    [[nodiscard]] MixMatrixComponent& getMatrix() noexcept { return *matrix; }

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    std::unique_ptr<MixMatrixComponent> matrix;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MixTabComponent)
};
