/*
  ==============================================================================

    MixTabComponent.cpp
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "MixTabComponent.h"

#include "Core/Managers/ColorManager.h"
#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

MixTabComponent::MixTabComponent(const ConfigKeys::MixMatrixType matrixKey, const ConfigKeys::ChannelStripType stripKey,
                                 ParameterRegistry& registry, DomainStateRegistry& domainState, DomainStateWatcher& watcher,
                                 ModulationUiState* modulation, std::function<float(int channel)> peakOf)
    : stripConfig(ConfigFactory::getInstance().getChannelStripConfig(stripKey))
{
    matrix = std::make_unique<MixMatrixComponent>(matrixKey, registry, domainState, watcher, modulation);
    addAndMakeVisible(matrix.get());

    for (int channel = 0; channel < Constants::outputBusCount; ++channel)
    {
        auto strip = std::make_unique<ChannelStripComponent>(stripKey, channel, registry, domainState, watcher, modulation,
                                                             [peakOf, channel] { return peakOf ? peakOf(channel) : 0.0f; });
        addAndMakeVisible(strip.get());
        strips[(size_t) channel] = std::move(strip);
    }
}

void MixTabComponent::paint(juce::Graphics& g)
{
    g.fillAll(ColorManager::getInstance().get(ColorManager::Background_1));
}

void MixTabComponent::resized()
{
    // The strips are a fixed-width row centred in the tab, and the matrix spans exactly that row.
    const int gap = stripConfig.getStripGap();
    const int stripWidth = stripConfig.getStripWidth();
    const int rowWidth = Constants::outputBusCount * stripWidth + (Constants::outputBusCount - 1) * gap;
    const int left = (getWidth() - rowWidth) / 2;

    matrix->setBounds(left, 0, rowWidth, 1);
    matrix->setSize(rowWidth, matrix->getRequiredHeight());

    const int top = matrix->getHeight() + stripConfig.getTopGap();
    const int stripHeight = authoredHeight - top - stripConfig.getPadding();

    for (int channel = 0; channel < Constants::outputBusCount; ++channel)
        strips[(size_t) channel]->setBounds(left + channel * (stripWidth + gap), top, stripWidth, stripHeight);
}
