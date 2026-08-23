/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

#include "Graphics/Configs/ConfigFactory.h"
#include "Core/Managers/UserSettingsManager.h"
#include "Core/Managers/GlobalScaleManager.h"

//==============================================================================

juce::File AddictiveAudioProcessorEditor::getSettingsFile()
{
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("Addictive")
        .getChildFile("settings.json");
}

AddictiveAudioProcessorEditor::AddictiveAudioProcessorEditor(AddictiveAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    FontManager::getInstance();
    ColorManager::getInstance();

    ColorManager::getInstance().loadFromString(
        juce::String(BinaryData::Default_json, BinaryData::Default_jsonSize));

    UserSettingsManager::getInstance().load(getSettingsFile());

    mainPanel = std::make_unique<PanelComponent>(ConfigKeys::MainPanel);

    // All four tab panels share the headerless TabPanel config.
    generatePanel = std::make_unique<PanelComponent>(ConfigKeys::TabPanel);
    mixPanel      = std::make_unique<PanelComponent>(ConfigKeys::TabPanel);
    effectPanel   = std::make_unique<PanelComponent>(ConfigKeys::TabPanel);
    matrixPanel   = std::make_unique<PanelComponent>(ConfigKeys::TabPanel);

    modulatorPanel = std::make_unique<PanelComponent>(ConfigKeys::ModulationPanel);

    testGenerator = std::make_unique<OvertoneComponent>(ConfigKeys::OvertoneComponent, p.getParameterRegistry());

    ahdsrCard = std::make_unique<AhdsrComponent>(ConfigKeys::Ahdsr, p.getParameterRegistry());

    generateTabButton = std::make_unique<ButtonTextComponent>(ConfigKeys::TabButton, "GENERATE");
    mixTabButton      = std::make_unique<ButtonTextComponent>(ConfigKeys::TabButton, "MIX");
    effectTabButton   = std::make_unique<ButtonTextComponent>(ConfigKeys::TabButton, "EFFECT");
    matrixTabButton   = std::make_unique<ButtonTextComponent>(ConfigKeys::TabButton, "ASSIGN");

    presetBrowser = std::make_unique<PresetBrowserComponent>(ConfigKeys::PresetBrowserComponentMain);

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

    // A programmatic setSize() bypasses the resize constrainer set up below (only user drags are
    // constrained), so a hand-edited/corrupted settings.json, or a size saved on a larger
    // monitor, could otherwise open the editor outside these limits -- clamp explicitly.
    auto& userSettings = UserSettingsManager::getInstance();
    const int restoredWidth = juce::jlimit(Constants::minWidth, Constants::maxWidth, userSettings.getEditorWidth());
    const int restoredHeight = juce::jlimit(Constants::minHeight, Constants::maxHeight, userSettings.getEditorHeight());

    setSize(restoredWidth, restoredHeight);
    setResizable(true, true);
    setResizeLimits(Constants::minWidth, Constants::minHeight, Constants::maxWidth, Constants::maxHeight);

    generatePanel.get()->setVisible(true);
    modulatorPanel.get()->setVisible(true);

    testGenerator.get()->setVisible(true);
    generatePanel->addChildComponent(testGenerator.get());

    ahdsrCard.get()->setVisible(true);
    modulatorPanel->addChildComponent(ahdsrCard.get());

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
    // Must run before any child layout below. Every setBounds() call in this function triggers a
    // cascade of child resized() calls, and the layout pass inside those reads the global scale step
    // to decide what each fixed-axis component renders at -- so the step has to already reflect
    // *this* pass's size. Moving this line down by even one statement gives that first cascade the
    // previous size's step.
    GlobalScaleManager::getInstance().updateFromEditorSize(getWidth(), getHeight());

    juce::Rectangle bounds = getLocalBounds();
    mainPanel->setBounds(bounds);

    auto tabrow = bounds.removeFromTop(Constants::headerHeight);
    tabrow.reduce(0, 1);

    generateTabButton->setBounds(tabrow.removeFromLeft(Constants::tabButtonWidth));
    tabrow.removeFromLeft(Constants::tabButtonGap);
    mixTabButton->setBounds(tabrow.removeFromLeft(Constants::tabButtonWidth));
    tabrow.removeFromLeft(Constants::tabButtonGap);
    effectTabButton->setBounds(tabrow.removeFromLeft(Constants::tabButtonWidth));
    tabrow.removeFromLeft(Constants::tabButtonGap);
    matrixTabButton->setBounds(tabrow.removeFromLeft(Constants::tabButtonWidth));

    // Handed the tab row's full height deliberately. The browser carries its own margin and insets
    // itself inside this slot, so reducing the slot here would apply that inset twice.
    const auto& presetBrowserConfig = ConfigFactory::getInstance().getPresetBrowserConfig(ConfigKeys::PresetBrowserComponent);
    presetBrowser->setBounds(tabrow.removeFromRight(*presetBrowserConfig.getFixedWidth()));

    bounds.removeFromBottom(1);

    int modulatorBoundryY = bounds.getHeight() * Constants::modulatorDividerPercentage;

    // All four tab panels occupy the same rectangle and are shown one at a time, so they share the
    // header offset rather than each computing it.
    generatePanel->setBounds(0, Constants::headerHeight, bounds.getWidth(), modulatorBoundryY);
    mixPanel->setBounds(0, Constants::headerHeight, bounds.getWidth(), modulatorBoundryY);
    effectPanel->setBounds(0, Constants::headerHeight, bounds.getWidth(), modulatorBoundryY);
    matrixPanel->setBounds(0, Constants::headerHeight, bounds.getWidth(), modulatorBoundryY);

    testGenerator->setBounds(Constants::generatorOffsetX, Constants::generatorOffsetY,
                             generatePanel->getBounds().getWidth() - Constants::generatorWidthReduction,
                             generatePanel->getBounds().getHeight() - Constants::generatorHeightReduction);

    modulatorPanel->setBounds(0, modulatorBoundryY + 2, bounds.getWidth(), (bounds.getHeight() * (1 - Constants::modulatorDividerPercentage)) - 2);

    // Placed below the panel's header strip rather than at its y=0: PanelComponent hides any child
    // sitting above that line as "inside the header", silently and with no error. The strip's height
    // is resolved from the factory the same way the panel resolves it internally -- a parent needing
    // a child's style as layout input is the established route, since the panel holds only the
    // header's KEY and getContentTop() is protected. hasHeader() has to be checked first, because
    // getHeaderKey() dereferences an optional.
    const auto& modulationPanelConfig = ConfigFactory::getInstance().getPanelConfig(ConfigKeys::ModulationPanel);
    const int modulationHeaderHeight = modulationPanelConfig.hasHeader()
        ? ConfigFactory::getInstance().getHeaderConfig(modulationPanelConfig.getHeaderKey()).getHeight()
        : 0;

    // Its size comes from its own config's fixed pair, so this only positions it.
    ahdsrCard->setTopLeftPosition(Constants::ahdsrCardOffsetX,
                                  modulationHeaderHeight + Constants::ahdsrCardOffsetY);

    // JUCE has no clean "resize gesture ended" callback, so this saves on every resized() call --
    // including continuously during a live drag. Deliberate: settings.json is tiny, and correctness
    // (never losing the latest size on a crash/host-kill mid-drag) was judged worth the repeated
    // small writes. Revisit with a debounce if this turns out to be a real cost.
    auto& userSettings = UserSettingsManager::getInstance();
    userSettings.setEditorWidth(getWidth());
    userSettings.setEditorHeight(getHeight());
    userSettings.save(getSettingsFile());
}