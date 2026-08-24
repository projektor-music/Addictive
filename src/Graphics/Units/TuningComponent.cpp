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
    // Every getParameter() result below is dereferenced immediately, so all five tuning parameters
    // have to be registered before this runs. The registry populates its layout at construction, so
    // in practice that means: construct the registry first.
    auto& apvts = registry.getAudioProcessorValueTreeState();

    // Coarse pitch shares the general key with the integer fields even though it reads with two
    // decimals and in semitones: how a field reads comes from its parameter now, so the config it
    // takes only has to match in look and in feel.
    octave          = std::make_unique<TextLabelDraggableComponent>(config.getOctaveFieldKey(),   *apvts.getParameter(ParameterConfigs::octaveID));
    semitone        = std::make_unique<TextLabelDraggableComponent>(config.getFieldKey(),         *apvts.getParameter(ParameterConfigs::semitoneID));
    cent            = std::make_unique<TextLabelDraggableComponent>(config.getFieldKey(),         *apvts.getParameter(ParameterConfigs::centID));
    coarsePitch     = std::make_unique<TextLabelDraggableComponent>(config.getFieldKey(),         *apvts.getParameter(ParameterConfigs::coarsePitchID));
    frequencyOffset = std::make_unique<TextLabelDraggableComponent>(config.getFieldKey(),         *apvts.getParameter(ParameterConfigs::frequencyOffsetID));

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

void TuningComponent::resized()
{
    // The two-column division stays local constants rather than config fields. A ratio says how
    // this unit DIVIDES, which is structure; the box model owns how far things sit apart, which is
    // spacing. Keeping these two here is the same deliberate choice as before -- the interior
    // proportions are not live-editable the way the colours are.
    //
    // middleGap is separation ON TOP of ordinary widget spacing: the columns' innermost children
    // each contribute a margin as well, so the visible separation is middleGap + those two margins.
    constexpr float middleRatio = 0.6f;
    constexpr int   middleGap   = 10;

    // Everything below tiles its area exactly and sets no spacing of its own. Every gap is two
    // adjacent margins meeting, and every outer inset is this unit's padding plus one child margin.
    auto content = getContentBounds();

    const int leftColumnWidth = (int) ((float) content.getWidth() * middleRatio) - (middleGap / 2);

    auto leftColumn = content.removeFromLeft(leftColumnWidth);
    content.removeFromLeft(middleGap);

    layoutLeftColumn(leftColumn);
    layoutRightColumn(content);
}

void TuningComponent::layoutLeftColumn(juce::Rectangle<int> bounds)
{
    // An even split, where the descriptor used to take the wider share. That was authored when the
    // field held only digits; it prints its parameter unit alongside them as of 2026-08-24, and
    // "-100 ct" did not fit -- drawText clips with an ellipsis rather than shrinking, so the cent
    // field simply lost its unit. "Semitone" is the longest descriptor and still clears its
    // narrower box; TuningComponent_WidestValues is the baseline that holds both halves of that.
    constexpr float descriptorRatio = 0.5f;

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

        label.setBounds(row.removeFromLeft((int) ((float) row.getWidth() * descriptorRatio)));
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
