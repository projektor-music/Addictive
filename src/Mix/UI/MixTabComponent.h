/*
  ==============================================================================

    MixTabComponent.h
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <array>
#include <functional>
#include <memory>

#include "Mix/UI/ChannelStripComponent.h"
#include "Mix/UI/MixMatrixComponent.h"

//==============================================================================
/** The Mix tab: the matrix over the channel strips, at one authored height. */
class MixTabComponent final : public BaseComponent
{
public:
    /** `peakOf` reads a channel's level, and every reference must outlive this. */
    MixTabComponent(ConfigKeys::MixMatrixType matrixKey, ConfigKeys::ChannelStripType stripKey, ParameterRegistry& registry,
                    DomainStateRegistry& domainState, DomainStateWatcher& watcher, ModulationUiState* modulation,
                    std::function<float(int channel)> peakOf);

    /** The tab's authored height, below which its viewport scrolls. */
    static constexpr int authoredHeight = 580;

    /** The grid. */
    [[nodiscard]] MixMatrixComponent& getMatrix() noexcept { return *matrix; }

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    const ChannelStripConfig& stripConfig;
    const MixMatrixConfig& matrixConfig;
    std::unique_ptr<MixMatrixComponent> matrix;
    std::array<std::unique_ptr<ChannelStripComponent>, Constants::outputBusCount> strips;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MixTabComponent)
};
