/*
  ==============================================================================

    PluginEditor.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"



#include "Graphics/Components/General/FloatingLayerComponent.h"
#include "Graphics/Components/Interactive/ButtonTextComponent.h"
#include "Graphics/Components/General/PanelComponent.h"
#include "Graphics/Units/PresetBrowserComponent.h"
#include "Graphics/Configs/ConfigKeys.h"
#include "Core/Parameters/DomainStateWatcher.h"
#include "Core/Util/Constants.h"

#include "Generate/Overtone/OvertoneComponent.h"
#include "Modulation/Ahdsr/AhdsrComponent.h"

//==============================================================================
/**
    The plugin's whole UI: builds every panel, positions the top-level layout, and persists the
    window size.

    It talks to parameters only through the processor's registry, never to the engine -- which is the
    boundary the registry exists to enforce. Panels it builds are handed that registry when they need
    one.

    It is also the bootstrap point for editor-lifetime state. The constructor brings up the font and
    colour managers, loads the embedded default skin, and restores the persisted window size; nothing
    else does. A component constructed outside an editor -- in a test, say -- has to do that itself
    before anything reads a colour.

    It owns the plugin's only DomainStateWatcher for the same reason, and that placement is the point
    of it: the poll timer exists only while a window does, so a headless or closed instance runs none.

    Created and destroyed freely by the host, possibly several times over one processor's life, so it
    must own nothing the processor needs and nothing that cannot be rebuilt.
*/
class AddictiveAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    /**
        Brings up the managers, restores the saved window size, and builds the entire component tree.

        The restored size is clamped to the allowed range explicitly. A programmatic setSize()
        bypasses the resize constrainer -- that only governs user drags -- so a hand-edited settings
        file, or a size saved on a larger monitor, could otherwise open the editor outside its limits.
    */
    AddictiveAudioProcessorEditor(AddictiveAudioProcessor&);

    ~AddictiveAudioProcessorEditor() override;

    /**
        Routes the floating-window focus shortcut; refuses every other key.

        The shortcut lives here rather than on the layer or on a window, because a window only has
        focus once the key has already been pressed -- the thing being focused cannot be the thing
        listening for the key that focuses it.
    */
    bool keyPressed(const juce::KeyPress& key) override;

    /**
        The key that cycles focus into the frontmost floating window and back out.

        Named so a test asserts the same key the editor uses. F6 is the platform-conventional "cycle
        panes within an application" key; it is a feel choice and nothing depends on which key it is.
    */
    [[nodiscard]] static juce::KeyPress floatingWindowFocusKey()
    {
        return juce::KeyPress(juce::KeyPress::F6Key);
    }

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    /**
        Lays out the modulator dock's three zones inside modulatorPanel: the reserved assignment
        strip along the top, the docked anchor card on the left, and the rack filling what is left
        to the right.

        Split out of resized() rather than inlined because the dock is the one part of the editor
        whose layout does not follow from the window size -- it is a fixed-height container being
        divided up, and reading it beside the resize arithmetic obscured both. Call it after
        modulatorPanel has its bounds: it reads them.
    */
    void layoutModulatorDock();

    AddictiveAudioProcessor& audioProcessor;

    // The one domain-state poller in the plugin, held by value so it starts with the window and stops
    // with it -- a closed or headless instance runs no timer at all. Declared after audioProcessor
    // because it is constructed from the registry that reference reaches. Nothing watches anything
    // yet: the first consumer will be handed this by constructor injection, the way the registries
    // already are, rather than reaching back through the editor for it.
    DomainStateWatcher domainStateWatcher;

    // Every panel resolves its own config from the ConfigFactory singleton, which outlives this
    // editor -- so there are deliberately no config members here to keep in sync with the panels.
    std::unique_ptr<PanelComponent>  mainPanel;

    std::unique_ptr<PanelComponent>  generatePanel;
    std::unique_ptr<PanelComponent>  mixPanel;
    std::unique_ptr<PanelComponent>  effectPanel;
    std::unique_ptr<PanelComponent>  modulatorPanel;
    std::unique_ptr<PanelComponent>  matrixPanel;

    // Where every modulator other than the anchor envelope will spawn. Laid out and drawn but
    // deliberately empty: it exists now so the dock's three zones are established before anything
    // has to fit into them, rather than being carved out later around whatever arrived first.
    std::unique_ptr<PanelComponent>  modulatorRack;

    // The anchor amplitude envelope, docked into modulatorPanel's left edge as its first real
    // child. Deliberately NOT through the planned two-tier modulator strip -- there is no compact
    // grab bar and no horizontal scrolling yet, and building them for a single card that cannot be
    // removed or reordered would be designing the strip against nothing.
    std::unique_ptr<AhdsrComponent>  ahdsrCard;

    /**
        The overlay every floating window lives in.

        Declared LAST among the editor's children on purpose: it has to sit at the front of the child
        order so a window draws over everything, and resized() re-asserts that on every pass. It is
        mouse-transparent where it has no window, so covering the whole editor costs nothing.
    */
    std::unique_ptr<FloatingLayerComponent> floatingLayer;

    std::unique_ptr<ButtonTextComponent> generateTabButton;
    std::unique_ptr<ButtonTextComponent> mixTabButton;
    std::unique_ptr<ButtonTextComponent> effectTabButton;
    std::unique_ptr<ButtonTextComponent> matrixTabButton;

    std::unique_ptr<PresetBrowserComponent> presetBrowser;

    std::unique_ptr<OvertoneComponent>  testGenerator;

    /**
        Where user-scoped settings live on disk.

        Exists so the constructor's load and resized()'s save cannot disagree about the path. Static
        because it depends on nothing but the OS's application-data location, and is needed before any
        editor state is set up.
    */
    static juce::File getSettingsFile();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AddictiveAudioProcessorEditor)
};