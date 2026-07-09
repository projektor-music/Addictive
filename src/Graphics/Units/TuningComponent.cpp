/*
  ==============================================================================

    TuningComponent.cpp
    Created: 25 Jun 2026 10:02:58pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "TuningComponent.h"

#include "Graphics/Configs/ConfigFactory.h"
#include "Graphics/Configs/Shared/StateColorConfig.h"

//==============================================================================

TuningComponent::TuningComponent(ConfigKeys::TuningType key, ParameterRegistry& registry) :
	config(ConfigFactory::getInstance().getTuningConfig(key)), registry(registry)
{
    // Parameters must be registered before the TuningComponent is created.
    auto& apvts = registry.getAudioProcessorValueTreeState();

    octave          = std::make_unique<TextLabelDraggableComponent>(config.getWholeFieldOctaveKey(),         *apvts.getParameter(ParameterConfigs::octaveID));
    semitone        = std::make_unique<TextLabelDraggableComponent>(config.getWholeFieldKey(),               *apvts.getParameter(ParameterConfigs::semitoneID));
    cent            = std::make_unique<TextLabelDraggableComponent>(config.getWholeFieldKey(),                *apvts.getParameter(ParameterConfigs::centID));
    coarsePitch     = std::make_unique<TextLabelDraggableComponent>(config.getDecimalFieldKey(),              *apvts.getParameter(ParameterConfigs::coarsePitchID));
    frequencyOffset = std::make_unique<TextLabelDraggableComponent>(config.getWholeFieldKey(),                *apvts.getParameter(ParameterConfigs::frequencyOffsetID));

    addAndMakeVisible(octave.get());
    addAndMakeVisible(semitone.get());
    addAndMakeVisible(cent.get());
    addAndMakeVisible(coarsePitch.get());
    addAndMakeVisible(frequencyOffset.get());

    octaveLabel          = std::make_unique<TextLabelStaticComponent>(config.getDescriptorKey(), "Octave");
    semitoneLabel        = std::make_unique<TextLabelStaticComponent>(config.getDescriptorKey(), "Semitone");
    centLabel            = std::make_unique<TextLabelStaticComponent>(config.getDescriptorKey(), "Cent");
    coarsePitchLabel     = std::make_unique<TextLabelStaticComponent>(config.getDescriptorKey(), "Coarse");
    frequencyOffsetLabel = std::make_unique<TextLabelStaticComponent>(config.getDescriptorKey(), "Freq");

    addAndMakeVisible(octaveLabel.get());
    addAndMakeVisible(semitoneLabel.get());
    addAndMakeVisible(centLabel.get());
    addAndMakeVisible(coarsePitchLabel.get());
    addAndMakeVisible(frequencyOffsetLabel.get());

    applyFixedSizeFromConfig();
}

TuningComponent::~TuningComponent()
{
}

void TuningComponent::paint (juce::Graphics& g)
{
    const auto& outline = ConfigFactory::getInstance().getStateColorConfig(config.getOutlineKey());
    g.setColour(ColorManager::getInstance().get(outline.getBase()));
    g.drawRect(getLocalBounds());
}

void TuningComponent::resized()
{
    constexpr float middleRatio = 0.6f;
    constexpr int gap           = 3;
    constexpr int middleGap     = 10;

    int width                   = getWidth();
    int height                  = getHeight();

    int firstHalfWidth          = width * middleRatio;

    int firstHalfEnd            = firstHalfWidth - (middleGap / 2);
    int secondHalfWidth         = width - firstHalfWidth - middleGap;
    int secondHalfOffset        = firstHalfEnd + middleGap;

    drawLeftComponent(firstHalfEnd, height, gap);
    drawRightComponent(secondHalfWidth, height, gap, secondHalfOffset);
}

void TuningComponent::drawLeftComponent(const int width, const int height, const int gap)
{
    constexpr float widthDivideRatio = 0.6f;
    int firstHalfDragLabelWidth      = width * widthDivideRatio;
    int firstHalfTextLabelX          = gap * 2 + firstHalfDragLabelWidth;
    int firstHalfTextLabelWidth      = width - firstHalfTextLabelX;
    int firstHalfElementHeight       = (height - (gap * 4)) / 3;

    int semitoneHeightOffset         = gap * 2 + firstHalfElementHeight;
    int centHeightOffset             = gap  + semitoneHeightOffset + firstHalfElementHeight;

    octaveLabel.get()->  setBounds(gap, gap,                  firstHalfDragLabelWidth,  firstHalfElementHeight);
    semitoneLabel.get()->setBounds(gap, semitoneHeightOffset, firstHalfDragLabelWidth,  firstHalfElementHeight);
    centLabel.get()->    setBounds(gap, centHeightOffset,     firstHalfDragLabelWidth,  firstHalfElementHeight);

    octave.get()  ->setBounds(firstHalfTextLabelX, gap,                  firstHalfTextLabelWidth, firstHalfElementHeight);
    semitone.get()->setBounds(firstHalfTextLabelX, semitoneHeightOffset, firstHalfTextLabelWidth, firstHalfElementHeight);
    cent.get()    ->setBounds(firstHalfTextLabelX, centHeightOffset,     firstHalfTextLabelWidth, firstHalfElementHeight);
}

void TuningComponent::drawRightComponent(const int width, const int height, const int gap, const int xOffset)
{
    int totalGapHeight = 5 * gap;
    int elementHeight  = (height - totalGapHeight) / 4;
    int step           = elementHeight + gap;

    coarsePitchLabel.get()->    setBounds(xOffset, gap,              width - gap, elementHeight);
    coarsePitch.get()->         setBounds(xOffset, gap + step,       width - gap, elementHeight);
    frequencyOffsetLabel.get()->setBounds(xOffset, gap + (2 * step), width - gap, elementHeight);
    frequencyOffset.get()->     setBounds(xOffset, gap + (3 * step), width - gap, elementHeight);
}
