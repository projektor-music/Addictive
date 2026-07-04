/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

AddictiveAudioProcessorEditor::AddictiveAudioProcessorEditor(AddictiveAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    FontManager::getInstance();
    ColorManager::getInstance();

    GraphicsImporter::loadFromString(
        juce::String(BinaryData::Default_json, BinaryData::Default_jsonSize));

    mainPanel = std::make_unique<PanelComponent>(ConfigKeys::MainPanel);

    // The four tab panels and the settings panel all share the headerless TabPanel config.
    generatePanel = std::make_unique<PanelComponent>(ConfigKeys::TabPanel);
    mixPanel      = std::make_unique<PanelComponent>(ConfigKeys::TabPanel);
    effectPanel   = std::make_unique<PanelComponent>(ConfigKeys::TabPanel);
    matrixPanel   = std::make_unique<PanelComponent>(ConfigKeys::TabPanel);
    settingsPanel = std::make_unique<PanelComponent>(ConfigKeys::TabPanel);

    modulatorPanel = std::make_unique<PanelComponent>(ConfigKeys::ModulationPanel);

    testGenerator = std::make_unique<OvertoneComponent>(ConfigKeys::OscillatorPanel, p.getParameterRegistry());

    generateTabButton = std::make_unique<ButtonTextComponent>(ConfigKeys::TabButton, "GENERATE");
    mixTabButton      = std::make_unique<ButtonTextComponent>(ConfigKeys::TabButton, "MIX");
    effectTabButton   = std::make_unique<ButtonTextComponent>(ConfigKeys::TabButton, "EFFECT");
    matrixTabButton   = std::make_unique<ButtonTextComponent>(ConfigKeys::TabButton, "ASSIGN");

    presetBrowser = std::make_unique<PresetBrowserComponent>(ConfigKeys::PresetBrowserComponentMain, &p.getParameterRegistry());

    generateTabButton->onClick = [this]()
        {
            generatePanel.get()->setVisible(true);
            mixPanel.get()->setVisible(false);
            effectPanel.get()->setVisible(false);
            matrixPanel.get()->setVisible(false);
        };

    mixTabButton->onClick = [this]()
        {
            generatePanel.get()->setVisible(false);
            mixPanel.get()->setVisible(true);
            effectPanel.get()->setVisible(false);
            matrixPanel.get()->setVisible(false);
        };

    effectTabButton->onClick = [this]()
        {
            generatePanel.get()->setVisible(false);
            mixPanel.get()->setVisible(false);
            effectPanel.get()->setVisible(true);
            matrixPanel.get()->setVisible(false);
        };

    matrixTabButton->onClick = [this]()
        {
            generatePanel.get()->setVisible(false);
            mixPanel.get()->setVisible(false);
            effectPanel.get()->setVisible(false);
            matrixPanel.get()->setVisible(true);
        };

    setSize(Constants::width, Constants::height);
    setResizable(true, true);
    setResizeLimits(Constants::minWidth, Constants::minHeight, Constants::maxWidth, Constants::maxHeight);

    generatePanel.get()->setVisible(true);
    modulatorPanel.get()->setVisible(true);

    testGenerator.get()->setVisible(true);
    generatePanel->addChildComponent(testGenerator.get());

    generateTabButton.get()->setVisible(true);
    mixTabButton.get()->setVisible(true);
    effectTabButton.get()->setVisible(true);
    matrixTabButton.get()->setVisible(true);
    presetBrowser.get()->setVisible(true);

    mainPanel->addChildComponent(generatePanel.get());
    mainPanel->addChildComponent(mixPanel.get());
    mainPanel->addChildComponent(effectPanel.get());
    mainPanel->addChildComponent(matrixPanel.get());

    mainPanel->addChildComponent(modulatorPanel.get());

    mainPanel->addChildComponent(generateTabButton.get());
    mainPanel->addChildComponent(mixTabButton.get());
    mainPanel->addChildComponent(effectTabButton.get());
    mainPanel->addChildComponent(matrixTabButton.get());
    mainPanel->addChildComponent(presetBrowser.get());

    addAndMakeVisible(mainPanel.get());
}

AddictiveAudioProcessorEditor::~AddictiveAudioProcessorEditor()
{
    FontManager::getInstance().cleanup();
}

void AddictiveAudioProcessorEditor::paint(juce::Graphics& g)
{
    juce::ignoreUnused(g);
}

void AddictiveAudioProcessorEditor::resized()
{
    juce::Rectangle bounds = getLocalBounds();
    mainPanel->setBounds(bounds);

    auto tabrow = bounds.removeFromTop(28);
    tabrow.reduce(0, 1);

    generateTabButton->setBounds(tabrow.removeFromLeft(80));
    tabrow.removeFromLeft(2);
    mixTabButton->setBounds(tabrow.removeFromLeft(80));
    tabrow.removeFromLeft(2);
    effectTabButton->setBounds(tabrow.removeFromLeft(80));
    tabrow.removeFromLeft(2);
    matrixTabButton->setBounds(tabrow.removeFromLeft(80));

    const auto& presetBrowserConfig = ConfigFactory::getInstance().getPresetBrowserConfig(ConfigKeys::PresetBrowserComponent);
    auto presetBrowserArea = tabrow.removeFromRight(presetBrowserConfig.getWidth());
    presetBrowserArea.reduce(0, presetBrowserConfig.getVerticalOffset());
    presetBrowser->setBounds(presetBrowserArea);

    bounds.removeFromBottom(1);

    int modulatorBoundryY = bounds.getHeight() * modulatorDividerPercentage;

    generatePanel->setBounds(0, 28, bounds.getWidth(), modulatorBoundryY);
    mixPanel->setBounds(0, 28, bounds.getWidth(), modulatorBoundryY);
    effectPanel->setBounds(0, 28, bounds.getWidth(), modulatorBoundryY);
    matrixPanel->setBounds(0, 28, bounds.getWidth(), modulatorBoundryY);

    testGenerator->setBounds(5, 25, generatePanel.get()->getBounds().getWidth() - 100, generatePanel.get()->getBounds().getHeight() - 150);

    modulatorPanel->setBounds(0, modulatorBoundryY + 2, bounds.getWidth(), (bounds.getHeight() * (1 - modulatorDividerPercentage)) - 2);
}