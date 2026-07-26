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
/*
*/

class OvertoneComponent  : public PanelComponent,
    public juce::AudioProcessorValueTreeState::Listener
{
public:
    OvertoneComponent(ConfigKeys::PanelType key, ParameterRegistry& registry);
    ~OvertoneComponent() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void parameterChanged(const juce::String& parameterID, float newValue) override;

    ParameterRegistry& registry;

private:
    std::unique_ptr<HarmonicEditor> harmonicEditor;
    std::unique_ptr<TuningPanelComponent> tuningPanel;

    // Dummy placeholders exercising layoutRow() with a mix of fixed/flex row members beyond the
    // tuning/harmonic-editor pair -- outline-only, no real content yet (added 2026-07-12). They
    // stand in for the waveform viewer (resizable) and output section (fixed-width) that this
    // row's own fraction-math predecessor had reserved space for, back when widths came from a
    // OvertoneLayout::waveformWidthFraction field rather than from per-axis fixed sizes. Keeping
    // them real (rather than commenting the row down to two members) is what stops the four-member
    // fixed/flex mix from silently regressing until the real widgets are built.
    std::unique_ptr<PanelComponent> waveformDisplayPanel;
    std::unique_ptr<PanelComponent> outputSectionPanel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OvertoneComponent)
};
