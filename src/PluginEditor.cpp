/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <algorithm>

#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/EffectConfigs.h"
#include "Core/Parameters/ParameterScope.h"
#include "Core/Presets/PresetSession.h"
#include "Core/Randomization/Randomization.h"
#include "Core/Util/PluginClipboard.h"
#include "Core/Util/StateTransfer.h"

#include "Graphics/Configs/ConfigFactory.h"
#include "Core/Managers/UserSettingsManager.h"
#include "Core/FileHandling/UserFolders.h"
#include "Graphics/Components/Relayout.h"
#include "Graphics/Configs/SkinManager.h"
#include "Manual/ManualAnchor.h"
#include "Manual/ManualAnchors.h"
#include "Generate/Overtone/OvertoneRandomizer.h"
#include "Graphics/Components/General/HeaderComponent.h"
#include "Modulation/ModulatorRandomizer.h"
#include "Modulation/Matrix/ModTargetPath.h"
#include "Modulation/ModulationTargets.h"

//==============================================================================

namespace
{
    /** Whether `processor` runs as the standalone app rather than inside a host. */
    bool isStandalone(const juce::AudioProcessor& processor)
    {
        return processor.wrapperType == juce::AudioProcessor::wrapperType_Standalone;
    }

    /** What a copied generator is stored as on the plugin clipboard. */
    const juce::Identifier generatorClipboardKind { "OvertoneGenerator" };
}

juce::File AddictiveAudioProcessorEditor::getSettingsFile()
{
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("Addictive")
        .getChildFile("settings.json");
}

AddictiveAudioProcessorEditor::AddictiveAudioProcessorEditor(AddictiveAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p), domainStateWatcher(p.getDomainStateRegistry())
{
    FontManager::getInstance();
    ColorManager::getInstance();

    UserSettingsManager::getInstance().load(getSettingsFile());

    // A skin that could not be read is dropped, so the next settings save stops naming it.
    auto& skins = SkinManager::getInstance();
    skins.initialiseOnce(UserFolders::skins(), UserSettingsManager::getInstance().getActiveSkin());
    UserSettingsManager::getInstance().setActiveSkin(skins.getActiveSkinName());

    mainPanel = std::make_unique<PanelComponent>(ConfigKeys::MainPanel);
    ManualAnchor::set(*mainPanel, ManualAnchors::interfaceChapter);

    // All four tab panels share the headerless TabPanel config.
    generatePanel = std::make_unique<PanelComponent>(ConfigKeys::TabPanel);
    mixPanel      = std::make_unique<PanelComponent>(ConfigKeys::TabPanel);
    effectPanel   = std::make_unique<PanelComponent>(ConfigKeys::TabPanel);
    matrixPanel   = std::make_unique<PanelComponent>(ConfigKeys::TabPanel);

    // The Mix tab has no manual section of its own yet, so it reads as its tab button's entry.
    ManualAnchor::set(*generatePanel, ManualAnchors::generate);
    ManualAnchor::set(*mixPanel, ManualAnchors::headerTabMix);
    ManualAnchor::set(*effectPanel, ManualAnchors::effects);
    ManualAnchor::set(*matrixPanel, ManualAnchors::modMatrix);

    generateViewport = std::make_unique<ViewportVerticalComponent>(ConfigKeys::TabAreaViewportVertical);

    // Wired here rather than beside the visibility calls below, and the placement is load-bearing:
    // setSize() further down fires the ONLY resized() this editor may ever get -- the host then
    // assigns the same restored size, which changes no bounds and fires nothing. A viewport with no
    // viewed component at that moment lays out nothing, and the generator is handed the bounds of a
    // 0x0 panel, so the whole generate tab renders empty for the editor's entire life.
    //
    // Not owning: the editor keeps generatePanel, so the viewport must not delete it.
    generateViewport->setViewedComponent(generatePanel.get(), false);

    // Before every component that takes it, which is all but the tab buttons and the preset browser.
    modulationUiState = std::make_unique<ModulationUiState>(p.getModulationRouter(), domainStateWatcher);
    modulationUiState->setRoster(&p.getModulatorRoster());

    modulationBar = std::make_unique<ModulationBarComponent>(ConfigKeys::ModulationBar, *modulationUiState);

    modulatorPanel = std::make_unique<PanelComponent>(ConfigKeys::ModulationPanel);
    ManualAnchor::set(*modulatorPanel, ManualAnchors::modulation);
    modulatorRack  = std::make_unique<PanelComponent>(ConfigKeys::ModulatorRackPanel);
    modulatorRackViewport = std::make_unique<ViewportHorizontalComponent>(ConfigKeys::ModulatorRackViewportHorizontal);

    // JUCE's own bars stay off: the rack's bar sits in a strip of its own, outside the viewport.
    modulatorRackViewport->setScrollBarsShown(false, false, false, true);
    modulatorRack->addAndMakeVisible(modulatorRackViewport.get());

    modulatorRackScrollBar = std::make_unique<ScrollBarHorizontalComponent>(ConfigKeys::ModulatorRackScrollBarHorizontal);
    ManualAnchor::set(*modulatorRackScrollBar, ManualAnchors::modulation);
    ManualAnchor::markChrome(*modulatorRackScrollBar);
    modulatorRackScrollBar->onViewStartChanged = [this](const float start)
    {
        modulatorRackViewport->setViewPosition(juce::roundToInt(start), 0);
    };
    modulatorRackScrollBar->onWheelMoved = [this](const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel)
    {
        modulatorRackViewport->mouseWheelMove(event, wheel);
    };
    modulatorRack->addChildComponent(modulatorRackScrollBar.get());
    modulatorRackViewport->onVisibleAreaChanged = [this] { syncModulatorRackScrollBar(); };

    // Before setSize() below, whose resized() lays it out.
    keyboardStrip = std::make_unique<KeyboardStripComponent>(ConfigKeys::KeyboardStrip, p.getKeyboardInput(),
                                                             p.getParameterRegistry(), p.getDomainStateRegistry(),
                                                             domainStateWatcher);
    keyboardStrip->setQwertyEnabled(UserSettingsManager::getInstance().isQwertyNotesEnabled(isStandalone(p)));

    // A listener on the editor rather than on the keys, so a note plays whichever child has focus,
    // while a child that consumes a key, like a text field, still takes it.
    qwertyInput = std::make_unique<QwertyNoteInput>(p.getKeyboardInput());
    qwertyInput->setEnabled(UserSettingsManager::getInstance().isQwertyNotesEnabled(isStandalone(p)));
    addKeyListener(qwertyInput.get());

    // Built before the generator, which hands it down to every insert slot, and before the tab
    // buttons, whose lambdas capture it. Added to the editor last (further down) so it sits in front
    // of every panel.
    floatingLayer = std::make_unique<FloatingLayerComponent>();

    modulatorRackContent = std::make_unique<ModulatorRackComponent>(p.getModulatorRoster(), p.getParameterRegistry(),
                                                                    p.getDomainStateRegistry(), domainStateWatcher,
                                                                    *floatingLayer, *modulationUiState);
    modulatorRackViewport->setViewedComponent(modulatorRackContent.get(), false);

    modulatorRackContent->onRosterChanged = [this]
    {
        modulationBar->rebuild();
        layoutModulatorDock();
    };

    modulatorRackContent->onCardAdded = [this](const ModulationSourceId source)
    {
        if (const auto* card = modulatorRackContent->findCard(source))
            modulatorRackViewport->setViewPosition(juce::jmax(0, card->getBoundsInParent().getRight()
                                                                     + Constants::modulatorRackInset
                                                                     - modulatorRackViewport->getWidth()), 0);
    };

    effectUiContext = std::make_unique<EffectUiContext>(EffectUiContext { p.getParameterRegistry(), p.getDomainStateRegistry(),
                                                                          domainStateWatcher, p.getEffectsPatch(),
                                                                          p.getTempoSource(), modulationUiState.get(),
                                                                          floatingLayer.get() });
    effectUiContext->presetSession = &p.getPresetSession();
    effectUiContext->openManual = [this](const juce::String& scope) { manualViewer->open({}, scope); };
    effectsCanvas = std::make_unique<EffectsCanvasComponent>(ConfigKeys::EffectsCanvas, *effectUiContext);
    effectPanel->addAndMakeVisible(effectsCanvas.get());

    modMatrix = std::make_unique<ModMatrixComponent>(ConfigKeys::ModMatrix, *modulationUiState, [this]
    {
        auto& patch = audioProcessor.getEffectsPatch();
        std::vector<LiveCable> cables;

        for (int index = 0; index < patch.getCableCount(); ++index)
        {
            const auto cable = patch.getCable(index);

            LiveCable live;
            live.name = EffectConfigs::instanceName(cable.source.slot) + " > " + EffectConfigs::instanceName(cable.destination.slot);
            live.sourceGain = ModulationTargets::effectCableGainTarget(cable.source.slot, true, cable.source.node, cable.sourceCable);
            live.destinationGain = ModulationTargets::effectCableGainTarget(cable.destination.slot, false,
                                                                            cable.destination.node, cable.destinationCable);
            live.mute = ModulationTargets::effectCableMuteTarget(cable.source.slot, cable.sourceCable);
            live.solo = ModulationTargets::effectCableSoloTarget(cable.source.slot, cable.sourceCable);
            cables.push_back(live);
        }

        return cables;
    });
    modMatrix->isEffectSlotOccupied = [this](const int slot) { return audioProcessor.getEffectsPatch().isOccupied(slot); };
    matrixPanel->addAndMakeVisible(modMatrix.get());

    modMatrix->isGeneratorHeld = [this](const int generator) { return audioProcessor.getGeneratorRoster().contains(generator); };

    generatorList = std::make_unique<GeneratorListComponent>(ConfigKeys::GeneratorList, p, domainStateWatcher,
                                                             floatingLayer.get(), modulationUiState.get());
    generatorList->onContentChanged = [this] { resized(); };

    routingStrip = std::make_unique<RoutingStripComponent>(ConfigKeys::RoutingStrip, p.getGeneratorRoster().getCables(), domainStateWatcher);

    routingStrip->nodePosition = [this](const int generator) -> std::optional<juce::Point<float>>
    {
        auto* component = generatorList->generatorFor(generator);

        if (component == nullptr)
            return std::nullopt;

        const auto size = ConfigFactory::getInstance().getRoutingStripConfig(ConfigKeys::RoutingStrip).getNodeSize();

        return routingStrip->getLocalPoint(component, component->getOutputNodeCentre(size));
    };

    routingStrip->onSlotClicked = [this](const int slot)
    {
        selectTab(Tab::Mix);
        mixTab->getMatrix().glowRow(slot);
    };

    mixTab = std::make_unique<MixTabComponent>(ConfigKeys::MixMatrix, ConfigKeys::ChannelStrip, p.getParameterRegistry(),
                                               p.getDomainStateRegistry(), domainStateWatcher, modulationUiState.get(),
                                               [&p](const int channel) { return p.getGeneratorBank().getMixer().takePeak(channel); });
    mixViewport = std::make_unique<ViewportVerticalComponent>(ConfigKeys::TabAreaViewportVertical);

    // Not owning, for the reason generateViewport isn't.
    mixViewport->setViewedComponent(mixTab.get(), false);

    mixTab->getMatrix().setSlotFedQuery([this](const int slot)
    {
        auto& roster = audioProcessor.getGeneratorRoster();
        const auto fed = roster.getCables().generatorsOn(slot);

        return std::any_of(fed.begin(), fed.end(), [&roster](const int generator) { return roster.contains(generator); });
    });
    mixPanel->addAndMakeVisible(mixViewport.get());

    routingStrip->onWheel = [this](const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
    {
        generateViewport->mouseWheelMove(e.getEventRelativeTo(generateViewport.get()), wheel);
    };

    generateViewport->onVisibleAreaChanged = [this] { routingStrip->refreshCables(); };

    for (int generator = 0; generator < Constants::generatorSlotCount; ++generator)
        generatorList->generatorAt(generator).onArmCable = [this, generator] { routingStrip->armFromKeyboard(generator); };
    generatorList->onRemoveRequested = [this](const int generator) { requestGeneratorRemoval(generator); };

    ahdsrCard = std::make_unique<AhdsrComponent>(ConfigKeys::Ahdsr, AhdsrBinding::ampEnvelope(), p.getParameterRegistry(),
                                                 modulationUiState.get());

    ampEnvMenu.showsClipboard = false;
    ampEnvMenu.extraNodes = [] { return std::vector<MenuNode> { Randomization::folder(Randomization::Presets::None) }; };
    ampEnvMenu.onExtraChosen = [this](const juce::String& id)
    {
        ModulatorRandomizer::perform(id, ModulationSourceId::AmpEnv, audioProcessor.getParameterRegistry(),
                                     audioProcessor.getDomainStateRegistry(), random);
    };

    if (auto* header = ahdsrCard->getHeader())
        header->onContextClick = [this, header](juce::Point<int>) { ampEnvMenu.toggleFor(*header, header->getLocalBounds()); };

    generateTabButton =std::make_unique<ButtonTextComponent>(ConfigKeys::TabButton, "Generate");
    mixTabButton      = std::make_unique<ButtonTextComponent>(ConfigKeys::TabButton, "Mix");
    effectTabButton   = std::make_unique<ButtonTextComponent>(ConfigKeys::TabButton, "Effect");
    matrixTabButton   = std::make_unique<ButtonTextComponent>(ConfigKeys::TabButton, "Assign");
    ManualAnchor::set(*generateTabButton, ManualAnchors::headerTabGenerate);
    ManualAnchor::set(*mixTabButton, ManualAnchors::headerTabMix);
    ManualAnchor::set(*effectTabButton, ManualAnchors::headerTabEffect);
    ManualAnchor::set(*matrixTabButton, ManualAnchors::headerTabAssign);

    // Switching tabs changes the view, not the sound, so manual mode leaves them working.
    for (auto* tab : { generateTabButton.get(), mixTabButton.get(), effectTabButton.get(), matrixTabButton.get() })
        ManualAnchor::markChrome(*tab);

    presetBrowser = std::make_unique<PresetBrowserComponent>(ConfigKeys::PresetBrowserComponentMain);

    // The global browser's manual button is the latching manual-mode toggle.
    auto& manualModeButton = *presetBrowser->getManualButton();
    manualModeButton.setTitle("Manual Mode");
    ManualAnchor::set(manualModeButton, ManualAnchors::headerManualMode);
    manualModeButton.onToggle = [this](bool on) { manualMode->setArmed(on); };

    // The interface's own size, so it belongs to the interface's own menu and to no component's.
    presetBrowser->onResetInterfaceSize = [this]()
    {
        // setSize() rather than setBounds(): the host owns where the editor sits, and only its size
        // is ours. A programmatic setSize() bypasses the resize constrainer, which is exactly why
        // the restored size is clamped further down -- these two literals are inside the limits by
        // construction, being the reference the limits are written around.
        setSize(Constants::width, Constants::height);
    };

    // Built at the end of this constructor, after the floating layer it may open into.
    presetBrowser->onOpenConsole = [this]() { console->open(); };

    // Built at the end of this constructor too, beside the console.
    presetBrowser->onOpenManual = [this]() { manualViewer->open({}); };

    presetBrowser->setManualLevel(manualLevelFromIndex(UserSettingsManager::getInstance().getManualLevel()));

    presetBrowser->onManualLevelChosen = [this](ManualLevel level)
    {
        auto& userSettings = UserSettingsManager::getInstance();

        userSettings.setManualLevel(static_cast<int>(level));
        userSettings.save(getSettingsFile());
        manualViewer->setLevel(level);
        manualMode->setLevel(level);
    };

    presetBrowser->setKeyboardNavigationChecked(UserSettingsManager::getInstance().isKeyboardNavigationEnabled(isStandalone(p)));

    // Stored per host type, like the QWERTY toggle.
    presetBrowser->onKeyboardNavigationToggled = [this](bool on)
    {
        auto& userSettings = UserSettingsManager::getInstance();

        userSettings.setKeyboardNavigationEnabled(isStandalone(audioProcessor), on);
        userSettings.save(getSettingsFile());
        navigation->setEnabled(on);
    };

    // Stored per host type, so the standalone and a plugin instance remember their own choice.
    keyboardStrip->onQwertyToggled = [this](bool on)
    {
        auto& userSettings = UserSettingsManager::getInstance();

        userSettings.setQwertyNotesEnabled(isStandalone(audioProcessor), on);
        userSettings.save(getSettingsFile());
        qwertyInput->setEnabled(on);
    };

    // Each component header's manual opens the viewer scoped to that component.
    for (int generator = 0; generator < Constants::generatorSlotCount; ++generator)
        generatorList->generatorAt(generator).setOpenManualHandler([this] { manualViewer->open({}, ManualAnchors::overtone); });

    modulatorPanel->setOpenManualHandler([this] { manualViewer->open({}, ManualAnchors::modulation); });

    generateTabButton->onClick = [this] { selectTab(Tab::Generate); };
    mixTabButton->onClick      = [this] { selectTab(Tab::Mix); };
    effectTabButton->onClick   = [this] { selectTab(Tab::Effect); };
    matrixTabButton->onClick   = [this] { selectTab(Tab::Assign); };

    // A programmatic setSize() bypasses the resize constrainer set up below (only user drags are
    // constrained), so a hand-edited/corrupted settings.json, or a size saved on a larger
    // monitor, could otherwise open the editor outside these limits -- clamp explicitly.
    auto& userSettings = UserSettingsManager::getInstance();
    const int restoredWidth = juce::jlimit(Constants::minWidth, Constants::maxWidth, userSettings.getEditorWidth());
    const int restoredHeight = juce::jlimit(Constants::minHeight, Constants::maxHeight, userSettings.getEditorHeight());

    setSize(restoredWidth, restoredHeight);
    // No corner grip: the standalone window's frame and a host's own frame resize the editor.
    setResizable(true, false);
    setResizeLimits(Constants::minWidth, Constants::minHeight, Constants::maxWidth, Constants::maxHeight);

    // The panel is the viewport's viewed component, so it stays visible for the editor's whole
    // life and the VIEWPORT is what the tab buttons show and hide. Hiding the panel instead would
    // leave an empty viewport sitting over the tab area.
    generatePanel.get()->setVisible(true);
    modulatorPanel.get()->setVisible(true);

    // Re-runs the whole layout rather than moving the dock itself. The dock's Y belongs to resized(),
    // so a panel that wrote its own would be overwritten on the next window resize and jump back.
    modulatorPanel->onMinimizeChanged = [this] { resized(); };

    generatorList.get()->setVisible(true);
    generatePanel->addChildComponent(generatorList.get());

    modulationBar.get()->setVisible(true);
    modulatorPanel->addChildComponent(modulationBar.get());
    // The bar is the only way to arm a modulator, so it survives minimizing.
    modulatorPanel->setKeptWhenMinimized(modulationBar.get(), Constants::modulatorAssignBarHeight);

    modulatorRack.get()->setVisible(true);
    modulatorPanel->addChildComponent(modulatorRack.get());

    ahdsrCard.get()->setVisible(true);
    modulatorPanel->addChildComponent(ahdsrCard.get());

    generateTabButton.get()->setVisible(true);
    mixTabButton.get()->setVisible(true);
    effectTabButton.get()->setVisible(true);
    matrixTabButton.get()->setVisible(true);
    presetBrowser.get()->setVisible(true);

    // The viewport rather than the panel: generatePanel is inside it now.
    mainPanel->addChildComponent(generateViewport.get());
    mainPanel->addChildComponent(mixPanel.get());
    mainPanel->addChildComponent(effectPanel.get());
    mainPanel->addChildComponent(matrixPanel.get());
    mainPanel->addChildComponent(routingStrip.get());

    // Stated once, here, rather than left to addChildComponent()'s default visibility -- which
    // would leave the tab area right but no button lit.
    selectTab(Tab::Generate);

    mainPanel->addChildComponent(modulatorPanel.get());
    mainPanel->addAndMakeVisible(keyboardStrip.get());

    mainPanel->addChildComponent(generateTabButton.get());
    mainPanel->addChildComponent(mixTabButton.get());
    mainPanel->addChildComponent(effectTabButton.get());
    mainPanel->addChildComponent(matrixTabButton.get());
    mainPanel->addChildComponent(presetBrowser.get());

    // Mouse-transparent levels over siblings that have no parent of their own to be a level.
    headerRegion = std::make_unique<NavigationRegionComponent>([this]() -> std::vector<juce::Component*>
    {
        return { generateTabButton.get(), mixTabButton.get(), effectTabButton.get(), matrixTabButton.get(),
                 presetBrowser.get() };
    });

    tabContentRegion = std::make_unique<NavigationRegionComponent>([this]() -> std::vector<juce::Component*>
    {
        return { generateViewport.get(), mixPanel.get(), effectPanel.get(), matrixPanel.get() };
    });

    headerRegion->setTitle("Header");
    tabContentRegion->setTitle("Tab Content");

    mainPanel->addAndMakeVisible(headerRegion.get());
    mainPanel->addAndMakeVisible(tabContentRegion.get());

    modulatorPanel->setNavigationLevel(true);
    modulatorPanel->setTitle("Modulation");

    addAndMakeVisible(mainPanel.get());

    // Added last, so it is the frontmost child and a window draws over every panel. resized()
    // re-asserts that, because anything added later would otherwise sit on top of it.
    addAndMakeVisible(floatingLayer.get());

    // The editor is where the cycle key lands, because a floating window only has focus once the
    // key has already been pressed -- so the shortcut cannot live on the thing it focuses.
    setWantsKeyboardFocus(true);

    // Registered on this editor AND every descendant, which is what makes it a catch-all: a press
    // lands on whichever child is under the pointer, and the editor's own mouseDown would otherwise
    // only fire on the bare background nothing covers.
    addMouseListener(this, true);

    console = std::make_unique<ConsoleController>(audioProcessor.getLogHistory(), audioProcessor.getConsoleCommandHistory(),
                                                  *floatingLayer, [this] { relayoutWholeEditor(); },
                                                  [] { UserSettingsManager::getInstance().save(getSettingsFile()); });

    if (UserSettingsManager::getInstance().isConsoleOpen())
        console->open();

    manualViewer = std::make_unique<ManualViewerController>(ManualLibrary::getInstance(), *floatingLayer,
                                                            [] { UserSettingsManager::getInstance().save(getSettingsFile()); });

    manualMode = std::make_unique<ManualModeController>(*this, ManualLibrary::getInstance(),
                                                        [this](const juce::String& anchor) { manualViewer->open(anchor); });

    navigation = std::make_unique<NavigationController>(*this);
    navigation->setEnabled(UserSettingsManager::getInstance().isKeyboardNavigationEnabled(isStandalone(p)));
    navigationOverlay = std::make_unique<NavigationOverlayComponent>(*navigation);
    addAndMakeVisible(navigationOverlay.get());

    // Manual mode is read-only, so arming it ends any modulation assignment and any adjusting.
    manualMode->onArmedChanged = [this](bool armed)
    {
        presetBrowser->getManualButton()->setToggleState(armed, juce::dontSendNotification);
        modulationUiState->disarm();
        navigation->cancelAdjust();

        if (armed)
            navigation->manualInterceptor = [this](juce::Component& c, bool alt) { return manualMode->activateFromKeyboard(c, alt); };
        else
            navigation->manualInterceptor = nullptr;
    };

    // One target per generator under one folder, so a preset saved from any generator loads into any other.
    for (int generator = 0; generator < Constants::generatorSlotCount; ++generator)
        overtonePresetTargets[(size_t) generator] = std::make_unique<ScopePresetTarget>(
            p.getParameterRegistry(), p.getDomainStateRegistry(), oscillatorScope(generator), "overtone", "Overtone",
            juce::StringArray {}, nullptr, [](const juce::String& id) { return ParameterConfigs::firstGeneratorID(id); });

    for (int generator = 0; generator < Constants::generatorSlotCount; ++generator)
    {
        auto& menu = generatorList->generatorAt(generator).copyPasteMenu;
        menu.onCopy = [this, generator] { copyGenerator(generator); };
        menu.onPaste = [this, generator](const bool withModulation) { pasteGenerator(generator, withModulation); };
        menu.canPaste = [] { return PluginClipboard::getInstance().holds(generatorClipboardKind); };

        const auto folder = []
        {
            return Randomization::folder(Randomization::hasPresets("Overtone") ? Randomization::Presets::Available
                                                                               : Randomization::Presets::Empty);
        };
        const auto chosen = [this, generator](const juce::String& id) { randomizeGenerator(generator, id); };

        menu.extraNodes = [folder] { return std::vector<MenuNode> { folder() }; };
        menu.onExtraChosen = chosen;
        generatorList->generatorAt(generator).getPresetBrowser()->setExtraFolder(folder, chosen);
    }

    generatorList->canPasteGenerator = [] { return PluginClipboard::getInstance().holds(generatorClipboardKind); };
    generatorList->onPasteIntoNewGenerator = [this](const int generator, const bool withModulation)
    {
        pasteGenerator(generator, withModulation);
    };

    modulationPresetTarget = std::make_unique<ScopePresetTarget>(p.getParameterRegistry(), p.getDomainStateRegistry(),
                                                                 ParameterScope::Modulation, "modulation", "Modulation",
                                                                 juce::StringArray { DomainStateConfigs::modAssignmentID, DomainStateConfigs::modStripID },
                                                                 [&p](const juce::ValueTree& state)
                                                                 {
                                                                     p.getModulatorRoster().seedLegacyOrder(state);
                                                                     p.getModulatorRoster().dropOrphans();
                                                                 });

    const auto makeController = [&p](PresetTarget& target, const juce::String& key)
    {
        return std::make_unique<PresetController>(target, PresetLibrary(PresetLibrary::userRoot(), target.getFolderPath()),
                                                  p.getPresetSession(), key);
    };

    globalPresetBinding = std::make_unique<PresetBrowserBinding>(*presetBrowser,
                                                                 makeController(p.getGlobalPresetTarget(), PresetSession::globalKey),
                                                                 domainStateWatcher);
    for (int generator = 0; generator < Constants::generatorSlotCount; ++generator)
        overtonePresetBindings[(size_t) generator] = std::make_unique<PresetBrowserBinding>(
            *generatorList->generatorAt(generator).getPresetBrowser(),
            makeController(*overtonePresetTargets[(size_t) generator], PresetSession::generatorKey(generator)),
            domainStateWatcher);

    modulationPresetBinding = std::make_unique<PresetBrowserBinding>(*modulatorPanel->getPresetBrowser(),
                                                                     makeController(*modulationPresetTarget, PresetSession::modulationKey),
                                                                     domainStateWatcher);

    // setSize() above ran before the regions and the overlay existed, so they are laid out here.
    resized();
}

AddictiveAudioProcessorEditor::~AddictiveAudioProcessorEditor()
{
    removeKeyListener(qwertyInput.get());
    FontManager::getInstance().cleanup();
}

void AddictiveAudioProcessorEditor::selectTab(const Tab tab)
{
    generateViewport->setVisible(tab == Tab::Generate);
    routingStrip->setVisible(tab == Tab::Generate);
    mixPanel->setVisible(tab == Tab::Mix);
    effectPanel->setVisible(tab == Tab::Effect);
    matrixPanel->setVisible(tab == Tab::Assign);

    // dontSendNotification on all four: onToggle is not wired on a tab, and the selection has
    // already been acted on by the four lines above.
    generateTabButton->setToggleState(tab == Tab::Generate, juce::dontSendNotification);
    mixTabButton->setToggleState(tab == Tab::Mix, juce::dontSendNotification);
    effectTabButton->setToggleState(tab == Tab::Effect, juce::dontSendNotification);
    matrixTabButton->setToggleState(tab == Tab::Assign, juce::dontSendNotification);

    floatingLayer->closeWindowsWithHiddenOwner();
}

void AddictiveAudioProcessorEditor::paint(juce::Graphics& g)
{
    juce::ignoreUnused(g);
}

AddictiveAudioProcessorEditor::VerticalRegions
AddictiveAudioProcessorEditor::verticalRegionsFor(const int editorHeight,
                                                  const int dockEffectiveHeight) noexcept
{
    VerticalRegions regions {};

    regions.tabRow        = Constants::headerHeight;
    regions.keyboardStrip = Constants::keyboardStripHeight;
    regions.separator     = Constants::editorSeparatorHeight;
    regions.dock          = dockEffectiveHeight;

    // Last and by subtraction, which is what makes the four above incompressible: the tab area is
    // defined as the remainder rather than competing for space with them.
    regions.tabArea = editorHeight - regions.tabRow - regions.keyboardStrip
                    - regions.separator - regions.dock;

    return regions;
}

juce::Rectangle<int> AddictiveAudioProcessorEditor::generatorBoundsIn(juce::Rectangle<int> panelBounds,
                                                                      const int generatorHeight) noexcept
{
    panelBounds.removeFromTop(Constants::generatorMargin);
    panelBounds.removeFromLeft(Constants::generatorOffsetX);

    // The horizontal pair is an offset and a total reduction rather than two insets, so the right
    // edge gives up what the reduction has left over after the left offset.
    panelBounds.removeFromRight(Constants::generatorWidthReduction - Constants::generatorOffsetX);

    // The authored height wins over whatever the panel has. At the viewport's floor the panel is
    // exactly this plus both margins, so the bottom margin falls out rather than being taken; above
    // it the surplus is left empty, which is the accepted cost of a fixed height until the tab area
    // stacks more than one generator.
    return panelBounds.withHeight(generatorHeight);
}

void AddictiveAudioProcessorEditor::layoutTabArea(const juce::Rectangle<int> area)
{
    // All four tab regions occupy the same rectangle and are shown one at a time, so they share the
    // header offset rather than each computing it.
    const auto tabBounds = juce::Rectangle<int>(0, Constants::headerHeight,
                                                area.getWidth(), area.getHeight());

    mixPanel->setBounds(tabBounds);
    mixViewport->setBounds(mixPanel->getLocalBounds());
    mixViewport->layOutContent(MixTabComponent::authoredHeight);
    effectPanel->setBounds(tabBounds);
    effectsCanvas->setBounds(effectPanel->getLocalBounds().withTop(effectPanel->getContentTop()).reduced(effectPanel->getOutlineWidth()));
    matrixPanel->setBounds(tabBounds);
    modMatrix->setBounds(matrixPanel->getLocalBounds().withTop(matrixPanel->getContentTop()).reduced(matrixPanel->getOutlineWidth()));

    generateViewport->setBounds(tabBounds);

    // The floor is the list's own height plus its two margins, because what the viewport holds is
    // the PANEL and the list sits inside it.
    const int listHeight = generatorList->getRequiredHeight();

    generateViewport->layOutContent(listHeight + 2 * Constants::generatorMargin);

    generatorList->setBounds(generatorBoundsIn(generatePanel->getLocalBounds(), listHeight));

    // From the cards' right edge, so the output nodes hang outside the cards and the strip covers none of a card.
    const auto& strip = ConfigFactory::getInstance().getRoutingStripConfig(ConfigKeys::RoutingStrip);

    routingStrip->setBounds(generatorList->getX() + generatorList->getCardRight(), tabBounds.getY(), strip.getTotalWidth(),
                            tabBounds.getHeight());
    routingStrip->refreshCables();
}

void AddictiveAudioProcessorEditor::randomizeGenerator(const int generator, const juce::String& id)
{
    if (id == Randomization::randomPresetId)
    {
        Randomization::loadRandomPreset(*overtonePresetTargets[(size_t) generator], audioProcessor.getPresetSession(),
                                        PresetSession::generatorKey(generator), random);
        return;
    }

    OvertoneRandomizer::perform(id, generator, audioProcessor.getParameterRegistry(), audioProcessor.getDomainStateRegistry(), random);
}

void AddictiveAudioProcessorEditor::copyGenerator(const int generator)
{
    juce::ValueTree copied(generatorClipboardKind);
    copied.appendChild(overtonePresetTargets[(size_t) generator]->capture(), nullptr);
    copied.appendChild(StateTransfer::captureModulation(StateTransfer::generatorLayout(generator),
                                                        audioProcessor.getModulationRouter()), nullptr);
    PluginClipboard::getInstance().set(copied);
}

void AddictiveAudioProcessorEditor::pasteGenerator(const int generator, const bool withModulation)
{
    const auto copied = PluginClipboard::getInstance().get(generatorClipboardKind);

    if (! copied.isValid() || copied.getNumChildren() == 0)
        return;

    // The first child is the preset target's own capture, which loads into any generator.
    overtonePresetTargets[(size_t) generator]->apply(copied.getChild(0));

    if (withModulation)
        StateTransfer::applyModulation(copied.getChildWithName(StateTransfer::modulationNode),
                                       StateTransfer::generatorLayout(generator),
                                       audioProcessor.getModulationRouter(), audioProcessor.getDomainStateRegistry());
}

void AddictiveAudioProcessorEditor::requestGeneratorRemoval(const int generator)
{
    auto& roster = audioProcessor.getGeneratorRoster();

    // Refused here rather than at the close button, which stays enabled on the last generator.
    if (! roster.canRemove(generator))
        return;

    const int assignments = roster.assignmentCount(generator);

    const auto message = "Remove Overtone " + juce::String(generator + 1)
                         + (assignments > 0 ? " and its " + juce::String(assignments)
                                                  + (assignments == 1 ? " assignment?" : " assignments?")
                                            : juce::String("?"));

    generatorRemoveConfirm = std::make_unique<ConfirmPopupComponent>(ConfigKeys::ConfirmPopup, message, "Remove");

    generatorRemoveConfirm->onConfirm = [this, generator]
    {
        audioProcessor.getGeneratorRoster().remove(generator);

        // A reused slot must never show the removed generator's preset name.
        audioProcessor.getPresetSession().forget(PresetSession::generatorKey(generator));
    };

    generatorRemoveConfirm->onCancel = [] {};

    if (! generatorRemoveConfirm->showOver(*this))
        generatorRemoveConfirm.reset();
}

void AddictiveAudioProcessorEditor::layoutModulatorDock()
{
    // Everything below is in modulatorPanel's own coordinates, since both children are its.
    auto dock = juce::Rectangle<int>(0, 0, modulatorPanel->getWidth(), modulatorPanel->getHeight());

    // The panel's own threshold rather than its header strip's height: getContentTop() adds the
    // config's top padding, and a child inside that band is hidden by the panel's visibility pass --
    // which is what made the assignment bar vanish the first time the dock was restored.
    dock.removeFromTop(modulatorPanel->getContentTop());

    // The strip this was reserved for, now occupied. Its height is unchanged, which is what the
    // reservation was for: nothing below it moved when the bar arrived.
    modulationBar->setBounds(dock.removeFromTop(Constants::modulatorAssignBarHeight));

    // Both cards hang from the dock's BOTTOM rather than from the bar, so the authored bottom gap holds.
    const int cardTop = modulatorPanel->getHeight() - Constants::modulatorCardBottomGap
                      - ahdsrCard->getHeight();

    ahdsrCard->setTopLeftPosition(Constants::ahdsrCardOffsetX, cardTop);

    const int cardRight = Constants::ahdsrCardOffsetX + ahdsrCard->getWidth();
    dock.removeFromLeft(cardRight + Constants::ahdsrCardOffsetX);
    dock.removeFromRight(Constants::ahdsrCardOffsetX);

    // The rack's own gap is the smaller of the two, so it reads as the surface the cards sit on. It
    // starts one inset ABOVE the anchor card's top, which is what leaves room for the card's own
    // top gap without pushing the LFO below the envelope.
    modulatorRack->setBounds(dock.withTop(cardTop - Constants::modulatorRackInset)
                                 .withBottom(modulatorPanel->getHeight() - Constants::modulatorRackBottomGap));

    // The viewport sits inside the rack's outline, so scrolled cards never draw over it, and ends at
    // the cards' bottom, so the strip below it stays clear for the scrollbar.
    const int outline = modulatorRack->getOutlineWidth();
    const int inset = Constants::modulatorRackInset - outline;
    auto rackInside = modulatorRack->getLocalBounds().reduced(outline);
    auto scrollStrip = rackInside.removeFromBottom(Constants::modulatorRackScrollStrip - outline);

    modulatorRackViewport->setBounds(rackInside);

    // One pixel off the cards, level with their row at both ends.
    scrollStrip.removeFromTop(1);
    modulatorRackScrollBar->setBounds(scrollStrip.reduced(inset, 0));

    // The same inset on both axes, measured from the rack's edge, which lands the cards' top and
    // bottom edges exactly on the envelope's.
    modulatorRackContent->setInset(inset);
    modulatorRackContent->setSize(juce::jmax(modulatorRackContent->getRequiredWidth(), modulatorRackViewport->getWidth()),
                                  modulatorRackViewport->getHeight());

    syncModulatorRackScrollBar();
}

void AddictiveAudioProcessorEditor::syncModulatorRackScrollBar()
{
    const int contentWidth = modulatorRackContent->getWidth();
    const int viewWidth = modulatorRackViewport->getWidth();

    modulatorRackScrollBar->setVisible(contentWidth > viewWidth);
    modulatorRackScrollBar->setView((float) modulatorRackViewport->getViewPositionX(), (float) viewWidth,
                                    (float) contentWidth);
}

void AddictiveAudioProcessorEditor::relayoutWholeEditor()
{
    Relayout::wholeTree(*this);
}

std::vector<Navigable*> AddictiveAudioProcessorEditor::getNavigationChildren()
{
    std::vector<Navigable*> children;

    appendResolved(*headerRegion, children);
    appendResolved(*tabContentRegion, children);
    appendResolved(*modulatorPanel, children);
    appendResolved(*keyboardStrip, children);

    return children;
}

void AddictiveAudioProcessorEditor::addNavigablePopup(juce::Component& popup)
{
    addAndMakeVisible(popup);

    if (navigationOverlay != nullptr)
        navigationOverlay->toFront(false);
}

void AddictiveAudioProcessorEditor::mouseDown(const juce::MouseEvent& event)
{
    // In manual mode a right-click on chrome only closes the tooltip, as it does everywhere else.
    if (manualMode != nullptr && manualMode->isArmed() && event.mods.isPopupMenu()
        && ManualAnchor::isWithinChrome(event.originalComponent)
        && ! manualMode->getOverlay().isParentOf(event.originalComponent))
    {
        manualMode->closeTooltip();
        return;
    }

    navigation->mousePressed(event.originalComponent);

    if (modulationUiState->getArmed() == ModulationSourceId::None)
        return;

    // A press a control claimed for a modulation gesture must not also end the mode it is assigning
    // in, and a press on a chip belongs to the chip's own toggle. Everything else is the user
    // pointing somewhere that is not part of assigning, which is the vision's stated exit.
    for (auto* component = event.originalComponent; component != nullptr; component = component->getParentComponent())
    {
        if (dynamic_cast<Modulatable*>(component) != nullptr)
            return;

        if (dynamic_cast<ModulationChipComponent*>(component) != nullptr)
            return;
    }

    modulationUiState->disarm();
}

bool AddictiveAudioProcessorEditor::keyPressed(const juce::KeyPress& key)
{
    // One shortcut both ways: pressing it with focus outside a window goes in, pressing it again
    // comes back out. F6 is the platform-conventional "cycle panes within an application" key, and
    // it is a feel choice -- nothing here depends on which key it is.
    if (key == floatingWindowFocusKey())
        return floatingLayer->toggleWindowFocus();

    if (key == consoleKey())
    {
        console->toggle();
        return true;
    }

    if (key == manualModeKey())
    {
        manualMode->toggle();
        return true;
    }

    if (navigation->keyPressed(key))
        return true;

    // Escape steps out of manual mode one layer at a time: the tooltip first, then the mode.
    if (key == juce::KeyPress::escapeKey && manualMode->isArmed())
    {
        if (! manualMode->closeTooltip())
            manualMode->setArmed(false);

        return true;
    }

    // The vision's stated exit from armed mode, and the conventional one: Escape leaves a mode. It
    // is claimed only while something is armed, so an unarmed editor still passes Escape on to
    // whatever else might want it.
    if (key == juce::KeyPress::escapeKey && modulationUiState->getArmed() != ModulationSourceId::None)
    {
        modulationUiState->disarm();

        return true;
    }

    return false;
}

void AddictiveAudioProcessorEditor::resized()
{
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

    // Every region but the tab area comes off first, in the order verticalRegionsFor() states, and
    // the tab area is whatever is left. That order is the priority the layout encodes: the dock is
    // incompressible except by minimizing, and a shrinking window costs the tab area alone -- which
    // is safe because the tab viewport holds the generator at its floor and scrolls below it.
    //
    // It replaces a percentage split that was subtly wrong -- the old code computed one number as a
    // HEIGHT (bounds.getHeight() x 0.6) and then used it as the modulator panel's absolute Y without
    // adding headerHeight, so the two panels overlapped by 26px and left a 30px dead strip along the
    // bottom of the editor. Nothing tested it, because every screenshot entry renders one component
    // in isolation; EditorLayoutTests exists for exactly that gap.
    const auto regions = verticalRegionsFor(getHeight(),
                                            modulatorPanel->getEffectiveHeight(Constants::modulatorPanelHeight));

    keyboardStrip->setBounds(bounds.removeFromBottom(regions.keyboardStrip));
    bounds.removeFromBottom(regions.separator);

    // The dock's EFFECTIVE height, so minimizing it hands the space to the tab area rather than
    // leaving a hole. Off the BOTTOM, which is also what keeps its bottom edge pinned as it
    // minimizes -- the direction its config declares, arrived at by the layout rather than by a
    // second rule.
    const auto modulatorArea = bounds.removeFromBottom(regions.dock);

    layoutTabArea(bounds);

    // Null only during the constructor's setSize(), which runs before they are built.
    if (headerRegion != nullptr)
    {
        headerRegion->setBounds(0, 0, getWidth(), Constants::headerHeight);
        tabContentRegion->setBounds(generateViewport->getBounds());
    }

    // The whole editor, and re-raised on every pass. It is mouse-transparent where it has no window,
    // so covering the tab row and the dock costs nothing and means a window may be dragged over them.
    floatingLayer->setBounds(getLocalBounds());
    floatingLayer->toFront(false);

    if (manualMode != nullptr)
    {
        manualMode->getOverlay().setBounds(getLocalBounds());
        manualMode->getOverlay().toFront(false);
    }

    if (navigationOverlay != nullptr)
    {
        navigationOverlay->setBounds(getLocalBounds());
        navigationOverlay->toFront(false);
    }

    modulatorPanel->setBounds(modulatorArea);

    layoutModulatorDock();

    // JUCE has no clean "resize gesture ended" callback, so this saves on every resized() call --
    // including continuously during a live drag. Deliberate: settings.json is tiny, and correctness
    // (never losing the latest size on a crash/host-kill mid-drag) was judged worth the repeated
    // small writes. Revisit with a debounce if this turns out to be a real cost.
    auto& userSettings = UserSettingsManager::getInstance();
    userSettings.setEditorWidth(getWidth());
    userSettings.setEditorHeight(getHeight());
    userSettings.save(getSettingsFile());
}