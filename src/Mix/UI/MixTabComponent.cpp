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
#include "Core/Managers/GlobalScaleManager.h"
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
    // The grid takes the editor's scale step rather than squeezing, because its cells have no narrower form.
    const float step = GlobalScaleManager::getInstance().getScale();

    matrix->setTransform(juce::AffineTransform::scale(step));
    matrix->setBounds(0, 0, juce::roundToInt((float) getWidth() / step), 1);
    matrix->setSize(matrix->getWidth(), matrix->getRequiredHeight());

    // At the same step, under the matrix, as a fixed-width row centred in what the matrix spans.
    const int gap = stripConfig.getStripGap();
    const int stripWidth = stripConfig.getStripWidth();
    const int rowWidth = Constants::outputBusCount * stripWidth + (Constants::outputBusCount - 1) * gap;
    const int left = (matrix->getWidth() - rowWidth) / 2;
    const int top = matrix->getHeight() + stripConfig.getTopGap();
    const int stripHeight = authoredHeight - top - stripConfig.getPadding();

    for (int channel = 0; channel < Constants::outputBusCount; ++channel)
    {
        auto& strip = *strips[(size_t) channel];

        strip.setTransform(juce::AffineTransform::scale(step));
        strip.setBounds(left + channel * (stripWidth + gap), top, stripWidth, stripHeight);
    }
}
