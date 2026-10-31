/*
  ==============================================================================

    HarmonicGlobalsComponent.cpp
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "HarmonicGlobalsComponent.h"

#include "Core/Parameters/ParameterConfigs.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"

//==============================================================================

namespace
{
    /** How many columns the face is divided into. Three controls, three columns, one number. */
    constexpr int columnCount = 3;
}

// The base class is constructed before any member of this one, so the panel key has to come from
// its own factory lookup rather than from `config` -- that reference does not exist yet at the
// point PanelComponent's constructor runs. Both lookups resolve the same entry.
HarmonicGlobalsComponent::HarmonicGlobalsComponent(const ConfigKeys::HarmonicGlobalsType key,
                                                   ParameterRegistry& registryReference,
                                                   ModulationUiState* modulation,
                                                   const int generator)
    : PanelComponent(ConfigFactory::getInstance().getHarmonicGlobalsConfig(key).getPanelKey()),
      config(ConfigFactory::getInstance().getHarmonicGlobalsConfig(key)),
      registry(registryReference)
{
    ManualAnchor::set(*this, ManualAnchors::harmonicGlobals);

    // A navigation level: a bordered section the keyboard steps into.
    setNavigationLevel(true);
    setTitle("Basics");

    auto& apvts = registry.getAudioProcessorValueTreeState();

    auto* phase     = apvts.getParameter(ParameterConfigs::generatorID(generator, ParameterConfigs::basicsPhaseID));
    auto* randomize = apvts.getParameter(ParameterConfigs::generatorID(generator, ParameterConfigs::basicsRandomizeID));
    auto* count     = apvts.getParameter(ParameterConfigs::generatorID(generator, ParameterConfigs::basicsCountID));

    // Dereferenced immediately below, so a missing parameter is a build-time mistake rather than a
    // runtime condition -- it fails here instead of drawing a slot wired to nothing.
    jassert(phase != nullptr && randomize != nullptr && count != nullptr);

    // No tempo passed to any of the three: none of them measures a duration, so a typed note value
    // is refused by the parser whatever the tempo says.
    phaseEditable     = std::make_unique<ApvtsEditableParameter>(*phase);
    randomizeEditable = std::make_unique<ApvtsEditableParameter>(*randomize);
    countEditable     = std::make_unique<ApvtsEditableParameter>(*count);

    phaseField     = std::make_unique<TextLabelDraggableComponent>(config.getValueKey(), *phaseEditable);
    randomizeField = std::make_unique<TextLabelDraggableComponent>(config.getValueKey(), *randomizeEditable);
    countField     = std::make_unique<TextLabelDraggableComponent>(config.getCountValueKey(), *countEditable);

    // "Random" rather than "Randomize", and "Count" rather than "Harmonics": the column is ~55px
    // wide and drawText clips with an ellipsis rather than shrinking, so a label that does not fit
    // is a label that silently loses its end.
    // Named here rather than looked up by string at runtime: this class is the only thing that
    // knows which value each of its controls edits.
    if (modulation != nullptr)
    {
        phaseField->wireModulation(*modulation, ModulationTargets::generatorTarget(generator, ModTarget::Osc1_HarmonicPhase));
        randomizeField->wireModulation(*modulation, ModulationTargets::generatorTarget(generator, ModTarget::Osc1_HarmonicRandomize));
        countField->wireModulation(*modulation, ModulationTargets::generatorTarget(generator, ModTarget::Osc1_HarmonicCount));
    }

    phaseLabel     = std::make_unique<TextLabelStaticComponent>(config.getDescriptorKey(), "Phase");
    randomizeLabel = std::make_unique<TextLabelStaticComponent>(config.getDescriptorKey(), "Random");
    countLabel     = std::make_unique<TextLabelStaticComponent>(config.getDescriptorKey(), "Count");

    addAndMakeVisible(phaseLabel.get());
    addAndMakeVisible(randomizeLabel.get());
    addAndMakeVisible(countLabel.get());

    addAndMakeVisible(phaseField.get());
    addAndMakeVisible(randomizeField.get());
    addAndMakeVisible(countField.get());
}

void HarmonicGlobalsComponent::resized()
{
    // getContentBounds() rather than getLocalBounds(), and starting below getContentTop(): anything
    // placed above that Y is treated by the base as sitting inside the header and is hidden,
    // silently and with no error.
    //
    // Kept although this panel lost its header on 2026-09-06, at which point the clamp became
    // defensive rather than load-bearing -- getContentTop() answers 0 for a headerless panel
    // whatever its padding says, so the jmax simply keeps the padded top. It stays because a header
    // coming back would otherwise swallow the top row silently.
    auto content = getContentBounds();
    content.setTop(juce::jmax(content.getY(), getContentTop()));

    layoutColumn(columnAt(content, 0), *phaseLabel, *phaseField);
    layoutColumn(columnAt(content, 1), *randomizeLabel, *randomizeField);
    layoutColumn(columnAt(content, 2), *countLabel, *countField);

    // Chained last, as PanelComponent requires: its child-visibility pass reads the positions this
    // method has just set, and running it first would hide everything still sitting at y = 0.
    PanelComponent::resized();
}

juce::Rectangle<int> HarmonicGlobalsComponent::columnAt(const juce::Rectangle<int> content,
                                                        const int index) const
{
    const int left  = (content.getWidth() * index)       / columnCount;
    const int right = (content.getWidth() * (index + 1)) / columnCount;

    auto column = juce::Rectangle<int>(content.getX() + left, content.getY(),
                                       right - left, content.getHeight());

    // Half the gap off each shared edge, so a neighbouring pair ends up separated by the whole of
    // it and the two outermost edges keep the slot's padding as their only inset.
    const int halfGap = config.getColumnGap() / 2;

    if (index > 0)
        column.removeFromLeft(halfGap);

    if (index + 1 < columnCount)
        column.removeFromRight(halfGap);

    return column;
}

void HarmonicGlobalsComponent::layoutColumn(juce::Rectangle<int> column,
                                            TextLabelStaticComponent& label,
                                            TextLabelDraggableComponent& field)
{
    // The pair is one group, centred in whatever height the column has. Both rows are authored in
    // pixels, so the slack is a known gap above and below rather than something the value row
    // silently absorbs when the slot is taller than its minimum.
    const int groupHeight = config.getLabelHeight() + config.getValueHeight();
    column.reduce(0, juce::jmax(0, (column.getHeight() - groupHeight) / 2));

    const auto labelArea = column.removeFromTop(config.getLabelHeight());
    const auto valueArea = column.removeFromTop(config.getValueHeight());

    std::vector<LayoutParticipant*> labelRow { &label };
    std::vector<LayoutParticipant*> valueRow { &field };

    layoutRow(labelRow, labelArea);
    layoutRow(valueRow, valueArea);
}
