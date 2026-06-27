/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================

AddictiveAudioProcessorEditor::AddictiveAudioProcessorEditor(AddictiveAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    FontManager::getInstance();
    ColorManager::getInstance();

    GraphicsImporter::loadFromString(
        juce::String(BinaryData::Default_json, BinaryData::Default_jsonSize));

    mainPanelConfig = std::make_unique<PanelConfig>(
        std::nullopt, false, true,
        ColorManager::Background_1, ColorManager::Foreground_1, ColorManager::Color_1,
        ColorManager::Selected, ColorManager::Background_2
    );
    mainPanel = std::make_unique<PanelComponent>(*mainPanelConfig);

    generatePanelConfig = std::make_unique<PanelConfig>(
        HeaderConfig("GENERATE", ColorManager::Text_header, ColorManager::Foreground_2, ColorManager::Color_1,
                     false, false, false, 11, 5),
        false, true,
        ColorManager::Background_2, ColorManager::Foreground_2, ColorManager::Color_1,
        ColorManager::Selected, ColorManager::Background_3
    );
    generatePanel = std::make_unique<PanelComponent>(*generatePanelConfig);

    mixPanelConfig = std::make_unique<PanelConfig>(
        HeaderConfig("MIX", ColorManager::Text_header, ColorManager::Foreground_2, ColorManager::Color_1,
                     false, false, false, 11, 5),
        false, true,
        ColorManager::Background_2, ColorManager::Foreground_2, ColorManager::Color_1,
        ColorManager::Selected, ColorManager::Background_3
    );
    mixPanel = std::make_unique<PanelComponent>(*mixPanelConfig);

    effectPanelConfig = std::make_unique<PanelConfig>(
        HeaderConfig("EFFECT", ColorManager::Text_header, ColorManager::Foreground_2, ColorManager::Color_1,
                     false, false, false, 11, 5),
        false, true,
        ColorManager::Background_2, ColorManager::Foreground_2, ColorManager::Color_1,
        ColorManager::Selected, ColorManager::Background_3
    );
    effectPanel = std::make_unique<PanelComponent>(*effectPanelConfig);

    modulatorPanelConfig = std::make_unique<PanelConfig>(
        HeaderConfig("MODULATORS", ColorManager::Text_header, ColorManager::Foreground_3, ColorManager::Color_1,
                     false, false, false, 11, 5),
        true, true,
        ColorManager::Background_3, ColorManager::Foreground_3, ColorManager::Color_1,
        ColorManager::Selected, ColorManager::Background_2
    );
    modulatorPanel = std::make_unique<PanelComponent>(*modulatorPanelConfig);

    matrixPanelConfig = std::make_unique<PanelConfig>(
        HeaderConfig("ASSIGN", ColorManager::Text_header, ColorManager::Foreground_2, ColorManager::Color_1,
                     false, false, false, 11, 5),
        false, true,
        ColorManager::Background_2, ColorManager::Foreground_2, ColorManager::Color_1,
        ColorManager::Selected, ColorManager::Background_3
    );
    matrixPanel = std::make_unique<PanelComponent>(*matrixPanelConfig);

    settingsPanelConfig = std::make_unique<PanelConfig>(
        HeaderConfig("SETTINGS", ColorManager::Text_header, ColorManager::Foreground_2, ColorManager::Color_1,
                     false, false, false, 11, 5),
        false, true,
        ColorManager::Background_2, ColorManager::Foreground_2, ColorManager::Color_1,
        ColorManager::Selected, ColorManager::Background_3
    );
    settingsPanel = std::make_unique<PanelComponent>(*settingsPanelConfig);

    testGeneratorConfig = std::make_unique<PanelConfig>(
        HeaderConfig("", ColorManager::Text_header, ColorManager::Foreground_2, ColorManager::Color_1,
                     false, false, false, 11, 5),
        false, true,
        ColorManager::Background_2, ColorManager::Foreground_2, ColorManager::Color_1,
        ColorManager::Selected, ColorManager::Background_3
    );
    testGenerator = std::make_unique<OvertoneComponent>(*testGeneratorConfig, p.getParameterRegistry());

    generateTabButton = std::make_unique<ButtonComponent>(
        ColorManager::Background_2, ColorManager::Background_3, ColorManager::Selected,
        ColorManager::Foreground_2, ColorManager::Foreground_3,
        ColorManager::Foreground_2, ColorManager::Text_alt, "GENERATE", 2.0f, 4.0f
    );

    mixTabButton = std::make_unique<ButtonComponent>(
        ColorManager::Background_2, ColorManager::Background_3, ColorManager::Selected,
        ColorManager::Foreground_2, ColorManager::Foreground_3,
        ColorManager::Foreground_2, ColorManager::Text_alt, "MIX", 2.0f, 4.0f
    );

    effectTabButton = std::make_unique<ButtonComponent>(
        ColorManager::Background_2, ColorManager::Background_3, ColorManager::Selected,
        ColorManager::Foreground_2, ColorManager::Foreground_3,
        ColorManager::Foreground_2, ColorManager::Text_alt, "EFFECT", 2.0f, 4.0f
    );

    matrixTabButton = std::make_unique<ButtonComponent>(
        ColorManager::Background_2, ColorManager::Background_3, ColorManager::Selected,
        ColorManager::Foreground_2, ColorManager::Foreground_3,
        ColorManager::Foreground_2, ColorManager::Text_alt, "ASSIGN", 2.0f, 4.0f
    );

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

    mainPanel->addChildComponent(generatePanel.get());
    mainPanel->addChildComponent(mixPanel.get());
    mainPanel->addChildComponent(effectPanel.get());
    mainPanel->addChildComponent(matrixPanel.get());

    mainPanel->addChildComponent(modulatorPanel.get());

    mainPanel->addChildComponent(generateTabButton.get());
    mainPanel->addChildComponent(mixTabButton.get());
    mainPanel->addChildComponent(effectTabButton.get());
    mainPanel->addChildComponent(matrixTabButton.get());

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

    bounds.removeFromBottom(1);

    int modulatorBoundryY = bounds.getHeight() * modulatorDividerPercentage;

    generatePanel->setBounds(0, 28, bounds.getWidth(), modulatorBoundryY);
    mixPanel->setBounds(0, 28, bounds.getWidth(), modulatorBoundryY);
    effectPanel->setBounds(0, 28, bounds.getWidth(), modulatorBoundryY);
    matrixPanel->setBounds(0, 28, bounds.getWidth(), modulatorBoundryY);

    testGenerator->setBounds(5, 25, generatePanel.get()->getBounds().getWidth() - 100, generatePanel.get()->getBounds().getHeight() - 150);

    modulatorPanel->setBounds(0, modulatorBoundryY + 2, bounds.getWidth(), (bounds.getHeight() * (1 - modulatorDividerPercentage)) - 2);
}