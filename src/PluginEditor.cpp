/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
// Constructor
AddictiveAudioProcessorEditor::AddictiveAudioProcessorEditor(AddictiveAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    //Initialize all managers
    FontManager::getInstance();
    ColourManager::getInstance();

    //load the default skin
    // I need to find a solid way to handle the files once it will be installed by the user, idealy in the documents folder like other plugins do... 
    juce::File projectRoot = juce::File::getSpecialLocation(juce::File::currentExecutableFile).getParentDirectory().getParentDirectory().getParentDirectory().getParentDirectory().getParentDirectory().getParentDirectory();
    juce::File skinFile = projectRoot.getChildFile("Resources").getChildFile("Skins").getChildFile("Default.json");

    if (skinFile.existsAsFile())
    {
        juce::Logger::writeToLog("PluginEditor: Default skin loaded successfully");
        GraphicsImporter::load(skinFile);
    }
    else {
        juce::Logger::writeToLog("PluginEditor: Could not load skin: " + skinFile.getFullPathName());
    }

    //setup the parameter registry


    //PanelComponent(std::string headerText, bool isFloating, bool hasHeader, bool hasClose, bool hasMinimize, bool hasOutline, bool italic, int textHeight,
    // int textOffset, ColourManager::Type background, ColourManager::Type outlineMain, ColourManager::Type outlineAccent, ColourManager::Type header, 
    // ColourManager::Type Selected, ColourManager::Type hoverBackground)
    mainPanel = std::make_unique<PanelComponent>(
        "", false, false,
        false, false, true,
        true, 0, 0,
        ColourManager::Background_1, ColourManager::Foreground_1, ColourManager::Colour_1,
        ColourManager::Text_header, ColourManager::Selected, ColourManager::Background_2
    );

    generatePanel = std::make_unique<PanelComponent>(
        "GENERATE", false, true,
        false, false, true,
        false, 11, 5,
        ColourManager::Background_2, ColourManager::Foreground_2, ColourManager::Colour_1,
        ColourManager::Text_header, ColourManager::Selected, ColourManager::Background_3
    );

    mixPanel = std::make_unique<PanelComponent>(
        "MIX", false, true,
        false, false, true,
        false, 11, 5,
        ColourManager::Background_2, ColourManager::Foreground_2, ColourManager::Colour_1,
        ColourManager::Text_header, ColourManager::Selected, ColourManager::Background_3
    );

    effectPanel = std::make_unique<PanelComponent>(
        "EFFECT", false, true,
        false, false, true,
        false, 11, 5,
        ColourManager::Background_2, ColourManager::Foreground_2, ColourManager::Colour_1,
        ColourManager::Text_header, ColourManager::Selected, ColourManager::Background_3
    );

    modulatorPanel = std::make_unique<PanelComponent>(
        "MODULATORS", true, true,
        false, false, true,
        false, 11, 5,
        ColourManager::Background_3, ColourManager::Foreground_3, ColourManager::Colour_1,
        ColourManager::Text_header, ColourManager::Selected, ColourManager::Background_2
    );

    matrixPanel = std::make_unique<PanelComponent>(
        "ASSIGN", false, true,
        false, false, true,
        false, 11, 5,
        ColourManager::Background_2, ColourManager::Foreground_2, ColourManager::Colour_1,
        ColourManager::Text_header, ColourManager::Selected, ColourManager::Background_3
    );

    settingsPanel = std::make_unique<PanelComponent>(
        "settings", false, true,
        false, false, true,
        false, 11, 5,
        ColourManager::Background_2, ColourManager::Foreground_2, ColourManager::Colour_1,
        ColourManager::Text_header, ColourManager::Selected, ColourManager::Background_3
    );

    testGenerator = std::make_unique<OvertoneComponent>(
        false, true,
        false, false, true,
        false, 11, 5,
        ColourManager::Background_2, ColourManager::Foreground_2, ColourManager::Colour_1,
        ColourManager::Text_header, ColourManager::Selected, ColourManager::Background_3,
        p.getParameterRegistry()
    );

    generateTabButton = std::make_unique<ButtonComponent>(
        ColourManager::Background_2, ColourManager::Background_3, ColourManager::Selected,
        ColourManager::Foreground_2, ColourManager::Foreground_3,
        ColourManager::Foreground_2, ColourManager::Text_alt, "GENERATE", 2.0f, 4.0f
    );

    mixTabButton = std::make_unique<ButtonComponent>(
        ColourManager::Background_2, ColourManager::Background_3, ColourManager::Selected,
        ColourManager::Foreground_2, ColourManager::Foreground_3,
        ColourManager::Foreground_2, ColourManager::Text_alt, "MIX", 2.0f, 4.0f
    );

    effectTabButton = std::make_unique<ButtonComponent>(
        ColourManager::Background_2, ColourManager::Background_3, ColourManager::Selected,
        ColourManager::Foreground_2, ColourManager::Foreground_3,
        ColourManager::Foreground_2, ColourManager::Text_alt, "EFFECT", 2.0f, 4.0f
    );

    matrixTabButton = std::make_unique<ButtonComponent>(
        ColourManager::Background_2, ColourManager::Background_3, ColourManager::Selected,
        ColourManager::Foreground_2, ColourManager::Foreground_3,
        ColourManager::Foreground_2, ColourManager::Text_alt, "ASSIGN", 2.0f, 4.0f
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

    // Setup our editor
    setSize(1300, 700);
    setResizable(true, true);
    setResizeLimits(700, 350, 2600, 1400);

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

    // add our own main content panel to the editor.
    addAndMakeVisible(mainPanel.get());
}

// Destructor
AddictiveAudioProcessorEditor::~AddictiveAudioProcessorEditor()
{
    // Smart pointers auto-clean
    FontManager::getInstance().cleanup();
}

//==============================================================================
// Paint
void AddictiveAudioProcessorEditor::paint(juce::Graphics& g)
{
    //juce::Logger::writeToLog("paint");
}

//==============================================================================
// Resized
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