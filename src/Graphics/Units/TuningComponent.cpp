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
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"
#include "Core/Parameters/ParameterConfigs.h"

//==============================================================================

TuningComponent::TuningComponent(ConfigKeys::TuningType key, ParameterRegistry& registry,
                                 ModulationUiState* modulation, const int generator) :
	config(ConfigFactory::getInstance().getTuningConfig(key)), registry(registry)
{
    ManualAnchor::set(*this, ManualAnchors::tuning);

    // Every getParameter() result below is dereferenced immediately, so all five tuning parameters
    // have to be registered before this runs. The registry populates its layout at construction, so
    // in practice that means: construct the registry first.
    auto& apvts = registry.getAudioProcessorValueTreeState();

    // Coarse pitch shares the general key with the integer fields even though it reads with two
    // decimals and in semitones: how a field reads comes from its parameter now, so the config it
    // takes only has to match in look and in feel.
    octaveEditable          = std::make_unique<ApvtsEditableParameter>(*apvts.getParameter(ParameterConfigs::generatorID(generator, ParameterConfigs::octaveID)));
    semitoneEditable        = std::make_unique<ApvtsEditableParameter>(*apvts.getParameter(ParameterConfigs::generatorID(generator, ParameterConfigs::semitoneID)));
    centEditable            = std::make_unique<ApvtsEditableParameter>(*apvts.getParameter(ParameterConfigs::generatorID(generator, ParameterConfigs::centID)));
    coarsePitchEditable     = std::make_unique<ApvtsEditableParameter>(*apvts.getParameter(ParameterConfigs::generatorID(generator, ParameterConfigs::coarsePitchID)));
    frequencyOffsetEditable = std::make_unique<ApvtsEditableParameter>(*apvts.getParameter(ParameterConfigs::generatorID(generator, ParameterConfigs::frequencyOffsetID)));

    octave          = std::make_unique<TextLabelDraggableComponent>(config.getOctaveFieldKey(),   *octaveEditable);
    semitone        = std::make_unique<TextLabelDraggableComponent>(config.getFieldKey(),         *semitoneEditable);
    cent            = std::make_unique<TextLabelDraggableComponent>(config.getFieldKey(),         *centEditable);
    coarsePitch     = std::make_unique<TextLabelDraggableComponent>(config.getFieldKey(),         *coarsePitchEditable);
    frequencyOffset = std::make_unique<TextLabelDraggableComponent>(config.getFieldKey(),         *frequencyOffsetEditable);

    addAndMakeVisible(octave.get());
    addAndMakeVisible(semitone.get());
    addAndMakeVisible(cent.get());
    addAndMakeVisible(coarsePitch.get());
    addAndMakeVisible(frequencyOffset.get());

    // Named here rather than looked up by string at runtime: this class is the only thing that
    // knows which of the five pitch values each of its fields edits.
    if (modulation != nullptr)
    {
        octave->wireModulation(*modulation, ModulationTargets::generatorTarget(generator, ModTarget::Osc1_Octave));
        semitone->wireModulation(*modulation, ModulationTargets::generatorTarget(generator, ModTarget::Osc1_Semitone));
        cent->wireModulation(*modulation, ModulationTargets::generatorTarget(generator, ModTarget::Osc1_Cent));
        coarsePitch->wireModulation(*modulation, ModulationTargets::generatorTarget(generator, ModTarget::Osc1_CoarsePitch));
        frequencyOffset->wireModulation(*modulation, ModulationTargets::generatorTarget(generator, ModTarget::Osc1_FrequencyOffset));
    }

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

void TuningComponent::paint (juce::Graphics& g)
{
    // Filled before the outline so the stroke sits on top of its own edge rather than being half
    // covered by it. Both use getBorderBounds(), so the fill lands exactly inside the box the
    // outline draws -- and never in the margin, which fillAll() would have flooded.
    const auto& background = ConfigFactory::getInstance().getStateColorConfig(config.getBackgroundKey());
    g.setColour(ColorManager::getInstance().get(background.getBase()));
    g.fillRect(getBorderBounds());

    const auto& outline = ConfigFactory::getInstance().getStateColorConfig(config.getOutlineKey());
    g.setColour(ColorManager::getInstance().get(outline.getBase()));
    g.drawRect(getBorderBounds());
}

int TuningComponent::leftColumnWidth(const int contentWidth) noexcept
{
    return (int) ((float) contentWidth * middleRatio) - (middleGap / 2);
}

int TuningComponent::labelBandWidth(const int contentWidth) noexcept
{
    // Written in exactly the order resized() applies it, both int truncations included, because the
    // scale unit above has to land on the same pixel and not merely on the same real number.
    return (int) ((float) juce::jmax(0, leftColumnWidth(contentWidth)) * descriptorRatio);
}

void TuningComponent::resized()
{
    // Everything below tiles its area exactly and sets no spacing of its own. Every gap is two
    // adjacent margins meeting, and every outer inset is this unit's padding plus one child margin.
    auto content = getContentBounds();

    const int descriptorWidth = labelBandWidth(content.getWidth());

    auto leftColumn = content.removeFromLeft(leftColumnWidth(content.getWidth()));
    content.removeFromLeft(middleGap);

    layoutLeftColumn(leftColumn, descriptorWidth);
    layoutRightColumn(content);
}

void TuningComponent::layoutLeftColumn(juce::Rectangle<int> bounds, const int descriptorWidth)
{
    // Row edges are derived from the column's full height rather than by removing a fixed row
    // height three times. Integer division would otherwise strand a pixel at the bottom, making
    // the last row's outer inset differ from the first's by one.
    const auto rowAt = [&bounds](const int index)
    {
        const int top    = (bounds.getHeight() * index)       / 3;
        const int bottom = (bounds.getHeight() * (index + 1)) / 3;

        return juce::Rectangle<int>(bounds.getX(), bounds.getY() + top, bounds.getWidth(), bottom - top);
    };

    const auto placeRow = [&](const int index, TextLabelStaticComponent& label,
                              TextLabelDraggableComponent& field)
    {
        auto row = rowAt(index);

        // Never wider than the row itself, for the same reason the scale unit clamps: a band past
        // the column's own width would leave the field a negative one, which reads as a missing
        // control rather than as a cramped one.
        label.setBounds(row.removeFromLeft(juce::jmin(row.getWidth(), descriptorWidth)));
        field.setBounds(row);
    };

    placeRow(0, *octaveLabel,   *octave);
    placeRow(1, *semitoneLabel, *semitone);
    placeRow(2, *centLabel,     *cent);
}

void TuningComponent::layoutRightColumn(juce::Rectangle<int> bounds)
{
    // The field takes the larger share of each descriptor/field pair, rather than the even split
    // this column used to have. Four elements stacked in a 60px unit leave every box short, and an
    // even split caps the value's font well below its authored size -- the value being the part
    // actually read. The height comes out of the descriptor above it, deliberately, rather than out
    // of the unit: its fixed height stays 60.
    //
    // Retuned from 0.6 to 0.52 on 2026-08-07, giving 2px back to the descriptor. At the reference
    // size this splits a 29px pair into a 14px descriptor over a 15px field. It is deliberately
    // only just over half: paired with the vertical margin drop to 1, it leaves the field's visible
    // box exactly the size it already was -- the bounds lose 2px and the margin returns 2px -- while
    // the descriptor gains 2px from here and 2px from its own margin, for the 4px it needed.
    constexpr float fieldRatio = 0.52f;

    // Same derive-the-edges reasoning as the left column, halves rather than thirds.
    const auto pairAt = [&bounds](const int index)
    {
        const int top    = (bounds.getHeight() * index)       / 2;
        const int bottom = (bounds.getHeight() * (index + 1)) / 2;

        return juce::Rectangle<int>(bounds.getX(), bounds.getY() + top, bounds.getWidth(), bottom - top);
    };

    const auto placePair = [&](const int index, TextLabelStaticComponent& label,
                               TextLabelDraggableComponent& field)
    {
        auto pair = pairAt(index);
        const int fieldHeight = (int) ((float) pair.getHeight() * fieldRatio);

        label.setBounds(pair.removeFromTop(pair.getHeight() - fieldHeight));
        field.setBounds(pair);
    };

    placePair(0, *coarsePitchLabel,     *coarsePitch);
    placePair(1, *frequencyOffsetLabel, *frequencyOffset);
}
