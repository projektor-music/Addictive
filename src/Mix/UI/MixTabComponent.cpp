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

//==============================================================================

MixTabComponent::MixTabComponent(const ConfigKeys::MixMatrixType matrixKey, ParameterRegistry& registry, ModulationUiState* modulation)
{
    matrix = std::make_unique<MixMatrixComponent>(matrixKey, registry, modulation);
    addAndMakeVisible(matrix.get());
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
}
