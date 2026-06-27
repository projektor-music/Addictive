/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"



#include "Graphics/Components/ButtonComponent.h"
#include "Graphics/Components/PanelComponent.h"
#include "Core/Util/Constants.h"
#include "Core/Importers/GraphicsImporter.h"

#include "Generators/OvertoneGenerator/OvertoneComponent.h"

//==============================================================================
/*
*/

class AddictiveAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    AddictiveAudioProcessorEditor(AddictiveAudioProcessor&);
    ~AddictiveAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    AddictiveAudioProcessor& audioProcessor;

    int headerHeight = 28;
    float modulatorDividerPercentage = 0.6f;

    // Configs must be declared before their panels — members are destroyed in reverse
    // declaration order, so configs outlive the components that hold references to them.
    std::unique_ptr<PanelConfig> mainPanelConfig;
    std::unique_ptr<PanelConfig> generatePanelConfig;
    std::unique_ptr<PanelConfig> mixPanelConfig;
    std::unique_ptr<PanelConfig> effectPanelConfig;
    std::unique_ptr<PanelConfig> modulatorPanelConfig;
    std::unique_ptr<PanelConfig> matrixPanelConfig;
    std::unique_ptr<PanelConfig> settingsPanelConfig;
    std::unique_ptr<PanelConfig> testGeneratorConfig;

    std::unique_ptr<PanelComponent>  mainPanel;

    std::unique_ptr<PanelComponent>  generatePanel;
    std::unique_ptr<PanelComponent>  mixPanel;
    std::unique_ptr<PanelComponent>  effectPanel;
    std::unique_ptr<PanelComponent>  modulatorPanel;
    std::unique_ptr<PanelComponent>  matrixPanel;
    std::unique_ptr<PanelComponent>  settingsPanel;

    std::unique_ptr<ButtonComponent> generateTabButton;
    std::unique_ptr<ButtonComponent> mixTabButton;
    std::unique_ptr<ButtonComponent> effectTabButton;
    std::unique_ptr<ButtonComponent> matrixTabButton;

    std::unique_ptr<OvertoneComponent>  testGenerator;

    void initialize();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AddictiveAudioProcessorEditor)
};