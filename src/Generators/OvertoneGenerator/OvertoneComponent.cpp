/*
  ==============================================================================

    OvertoneComponent.cpp
    Created: 1 Nov 2025 4:22:39pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "OvertoneComponent.h"

//==============================================================================

OvertoneComponent::OvertoneComponent(bool isFloating,
    bool hasHeader,
    bool hasClose,
    bool hasMinimize,
    bool hasOutline,
    bool italic,
    int textHeight,
    int textOffset,
    ColorManager::Type background,
    ColorManager::Type outlineMain,
    ColorManager::Type outlineAccent,
    ColorManager::Type header,
    ColorManager::Type selected,
    ColorManager::Type backgroundHover,
    ParameterRegistry& registry)
    : PanelComponent("",
        isFloating,
        hasHeader,
        hasClose,
        hasMinimize,
        hasOutline,
        italic,
        textHeight,
        textOffset,
        background,
        outlineMain,
        outlineAccent,
        header,
        selected,
        backgroundHover), registry(registry)
{
    harmonicEditor = std::make_unique<HarmonicEditor>(registry);
    tuningComponent = std::make_unique<TuningComponent>(registry);
    addAndMakeVisible(harmonicEditor.get());
    addAndMakeVisible(tuningComponent.get());
}

OvertoneComponent::~OvertoneComponent()
{
   
}



void OvertoneComponent::paint (juce::Graphics& g)
{
    g.fillAll(ColorManager::getInstance().get(background));   // clear the background

    g.setColour(ColorManager::getInstance().get(outlineMain));
    g.drawRect(getLocalBounds(), 1);   // draw an outline around the component
}

void OvertoneComponent::parameterChanged(const juce::String& /*parameterID*/, float /*newValue*/)
{
}

void OvertoneComponent::resized()
{
    auto bounds = getLocalBounds();
	auto top = bounds.removeFromTop((bounds.getHeight() / 5) * 2);
    const int total = bounds.getWidth();  // snapshot before any slicing

    auto tuningArea = top.removeFromLeft(total * layout.tuningWidthFraction);
    auto waveformArea = top.removeFromRight(total * layout.waveformWidthFraction);
    auto editorArea = top; // whatever is left in the middle

    tuningComponent->setBounds(tuningArea);
    harmonicEditor->setBounds(editorArea);
    // waveformViewer->setBounds(waveformArea);  // TODO
}

