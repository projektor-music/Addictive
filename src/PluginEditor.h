/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"



#include "Graphics/Components/Interactive/ButtonTextComponent.h"
#include "Graphics/Components/General/PanelComponent.h"
#include "Graphics/Units/PresetBrowserComponent.h"
#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Util/Constants.h"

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

    // Every panel references a config owned by the ConfigFactory singleton, which
    // outlives this editor — so the editor holds no config members of its own.
    std::unique_ptr<PanelComponent>  mainPanel;

    std::unique_ptr<PanelComponent>  generatePanel;
    std::unique_ptr<PanelComponent>  mixPanel;
    std::unique_ptr<PanelComponent>  effectPanel;
    std::unique_ptr<PanelComponent>  modulatorPanel;
    std::unique_ptr<PanelComponent>  matrixPanel;
    std::unique_ptr<PanelComponent>  settingsPanel;

    std::unique_ptr<ButtonTextComponent> generateTabButton;
    std::unique_ptr<ButtonTextComponent> mixTabButton;
    std::unique_ptr<ButtonTextComponent> effectTabButton;
    std::unique_ptr<ButtonTextComponent> matrixTabButton;

    std::unique_ptr<PresetBrowserComponent> presetBrowser;

    std::unique_ptr<OvertoneComponent>  testGenerator;

    // Shared by the constructor's initial load() and resized()'s save() so both agree on where
    // user-scoped settings (editor window size, oversampling factor) live on disk.
    static juce::File getSettingsFile();

    void initialize();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AddictiveAudioProcessorEditor)
};