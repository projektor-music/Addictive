/*
  ==============================================================================

    OvertoneComponent.h
    Created: 1 Nov 2025 4:22:39pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Graphics/Units/TuningComponent.h"

#include "Graphics/LookAndFeels/BoxSliderLookAndFeel.h"

#include "Graphics/Components/HorizontalViewport.h"
#include "Graphics/Components/BoxSliderComponent.h"
#include "Graphics/Components/PanelComponent.h"
#include "Graphics/Components/DraggableTextLabel.h"

#include "Core/Parameters/ParameterConfigs.h"
#include "Core/Parameters/ParameterRegistry.h"

#include "Core/Managers/ColorManager.h"
#include "Core/Util/Constants.h"

#include "Units/HarmonicEditor.h"

//==============================================================================
/*
*/

class OvertoneComponent  : public PanelComponent,
    public juce::AudioProcessorValueTreeState::Listener
{
public:
    OvertoneComponent(bool isFloating,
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
        ParameterRegistry& registry);
    ~OvertoneComponent() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void parameterChanged(const juce::String& parameterID, float newValue) override;

    ParameterRegistry& registry;

private:
    struct OvertoneLayout
    {
        float tuningWidthFraction = 1.0f / 7.0f;  // 1 of 7 tab-units
        float waveformWidthFraction = 2.0f / 7.0f;  // 2 of 7 tab-units
        // harmonic editor implicitly gets the remaining 4/7
    };
    static constexpr OvertoneLayout layout{};

    std::unique_ptr<HarmonicEditor> harmonicEditor;
    std::unique_ptr<TuningComponent> tuningComponent;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OvertoneComponent)
};
