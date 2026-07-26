/*
  ==============================================================================

    OvertoneComponent.h
    Created: 1 Nov 2025 4:22:39pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Graphics/Configs/ConfigKeys.h"

#include "Graphics/Components/Viewport/ViewportHorizontalComponent.h"
#include "Graphics/Components/General/PanelComponent.h"
#include "Graphics/Components/Interactive/TextLabelDraggableComponent.h"

#include "Core/Parameters/ParameterConfigs.h"
#include "Core/Parameters/ParameterRegistry.h"

#include "Core/Managers/ColorManager.h"
#include "Core/Util/Constants.h"

#include "Units/HarmonicEditor.h"
#include "TuningPanelComponent.h"

//==============================================================================
/**
    The additive generator's top-level panel: it owns the generator's four blocks and positions
    them as one row.

    It positions blocks and lays out no controls of its own -- every child lays out its own
    interior. That division is why this class stays short; before the blocks were extracted it
    held 512 sliders directly.

    Row proportions are not computed here. Each child declares its own per-axis fixed size or
    lack of one, and layoutRow() resolves the row from that, so changing the proportions is a
    config edit rather than a code edit.

    The APVTS::Listener base is currently inert: parameterChanged() is empty and nothing
    registers this object as a listener. It is a leftover from when the sliders lived here.
*/
class OvertoneComponent  : public PanelComponent,
    public juce::AudioProcessorValueTreeState::Listener
{
public:
    /**
        Resolves the panel config from `key` through the base class and builds all four children.

        `registry` is held by reference and handed to the children that need it, so it must
        outlive this component.
    */
    OvertoneComponent(ConfigKeys::PanelType key, ParameterRegistry& registry);

    ~OvertoneComponent() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    /** Inert -- empty body, and nothing registers this object as a parameter listener. */
    void parameterChanged(const juce::String& parameterID, float newValue) override;

    ParameterRegistry& registry;

private:
    std::unique_ptr<HarmonicEditor> harmonicEditor;
    std::unique_ptr<TuningPanelComponent> tuningPanel;

    /**
        Outline-only placeholders with no content, standing in for the wavecycle display
        (resizable) and the output section (fixed-width).

        They are throwaway, but keep them until the real widgets exist rather than shrinking the
        row to two members: a four-member row with a mix of fixed and flexible children is what
        exercises layoutRow()'s hard cases, and it has already caught two layout bugs that a
        two-member row could not have surfaced.
    */
    std::unique_ptr<PanelComponent> waveformDisplayPanel;
    std::unique_ptr<PanelComponent> outputSectionPanel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OvertoneComponent)
};
