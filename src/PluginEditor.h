/*
  ==============================================================================

    PluginEditor.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"



#include "Console/ConsoleController.h"
#include "Graphics/Components/General/FloatingLayerComponent.h"
#include "Graphics/Components/Interactive/ButtonTextComponent.h"
#include "Graphics/Components/General/PanelComponent.h"
#include "Graphics/Components/Interactive/ScrollBarHorizontalComponent.h"
#include "Graphics/Components/Viewport/ViewportHorizontalComponent.h"
#include "Graphics/Components/Viewport/ViewportVerticalComponent.h"
#include "Graphics/Units/PresetBrowserComponent.h"
#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Navigation/Navigable.h"
#include "Graphics/Navigation/NavigationController.h"
#include "Graphics/Navigation/NavigationHost.h"
#include "Graphics/Navigation/NavigationOverlayComponent.h"
#include "Graphics/Navigation/NavigationRegionComponent.h"
#include "Core/Parameters/DomainStateWatcher.h"
#include "Core/Presets/ScopePresetTarget.h"
#include "Graphics/Units/PresetBrowserBinding.h"
#include "Core/Util/Constants.h"

#include "Generate/GeneratorListComponent.h"
#include "Generate/Routing/RoutingStripComponent.h"
#include "Mix/UI/MixTabComponent.h"
#include "Keyboard/KeyboardStripComponent.h"
#include "Keyboard/QwertyNoteInput.h"
#include "Manual/ManualModeController.h"
#include "Manual/ManualViewerController.h"
#include "Graphics/Components/Interactive/CopyPasteMenu.h"
#include "Modulation/Ahdsr/AhdsrComponent.h"
#include "Modulation/Lfo/LfoComponent.h"
#include "Modulation/ModWheel/ModWheelComponent.h"
#include "Modulation/Modulatable.h"
#include "Modulation/ModulationBarComponent.h"
#include "Modulation/ModulatorRackComponent.h"
#include "Modulation/ModulationUiState.h"
#include "Effects/Canvas/EffectUiContext.h"
#include "Effects/Canvas/EffectsCanvasComponent.h"
#include "Modulation/Matrix/ModMatrixComponent.h"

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

    It is also the container a chip drag runs in.
*/
class AddictiveAudioProcessorEditor : public juce::AudioProcessorEditor, public Navigable, public NavigationHost,
                                      public juce::DragAndDropContainer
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
        Routes the floating-window focus shortcut, the console shortcut, the manual-mode key and the
        navigation keys, and while manual mode is armed Escape closes its tooltip or else disarms it;
        refuses every other key.

        The shortcut lives here rather than on the layer or on a window, because a window only has
        focus once the key has already been pressed -- the thing being focused cannot be the thing
        listening for the key that focuses it.
    */
    bool keyPressed(const juce::KeyPress& key) override;

    /**
        Disarms on a press that lands anywhere but a modulatable control.

        Registered on every descendant, so this is the editor's catch-all rather than a handler for
        its own bare background. A press that a Modulatable claimed is left alone -- the click that
        assigns must not also end the mode it is assigning in -- and so is a press on a chip, which
        owns the toggle.

        Also re-seeds keyboard navigation at the pressed component. While manual mode is armed, a
        right-click on chrome closes the open tooltip and goes no further.

        @param event the press, in whatever component's coordinates it originated.
    */
    void mouseDown(const juce::MouseEvent& event) override;

    /** The editor itself, as the root level. */
    [[nodiscard]] juce::Component& asNavigableComponent() override { return *this; }
    [[nodiscard]] Role getNavigationRole() const override { return Role::Level; }

    /** The four root regions: plugin header, tab content, modulation dock, keyboard strip. */
    [[nodiscard]] std::vector<Navigable*> getNavigationChildren() override;

    /** Whether keyboard navigation mode is on. */
    [[nodiscard]] bool isKeyboardNavigationEnabled() const override { return navigation != nullptr && navigation->isEnabled(); }

    /** The editor itself, which every navigable popup is placed in. */
    [[nodiscard]] juce::Component& asNavigationHostComponent() override { return *this; }

    /** Adds `popup` above the floating layer and raises the ring over it again. */
    void addNavigablePopup(juce::Component& popup) override;

    /**
        The key that cycles focus into the frontmost floating window and back out.

        Named so a test asserts the same key the editor uses. F6 is the platform-conventional "cycle
        panes within an application" key; it is a feel choice and nothing depends on which key it is.
    */
    [[nodiscard]] static juce::KeyPress floatingWindowFocusKey()
    {
        return juce::KeyPress(juce::KeyPress::F6Key);
    }

    /** The key that opens and closes the console. */
    [[nodiscard]] static juce::KeyPress consoleKey()
    {
        return juce::KeyPress('L', juce::ModifierKeys::ctrlModifier | juce::ModifierKeys::shiftModifier, 0);
    }

    /** The key that arms and disarms manual mode; F1 is the platform-conventional help key. */
    [[nodiscard]] static juce::KeyPress manualModeKey() { return juce::KeyPress(juce::KeyPress::F1Key); }

    void paint(juce::Graphics&) override;
    void resized() override;

    /**
        The editor's five stacked vertical regions, top to bottom, as heights.

        Heights rather than rectangles: every region is full-width and the stack order is fixed, so
        each one's Y follows from the heights above it -- storing both would be two copies that can
        disagree.
    */
    struct VerticalRegions
    {
        int tabRow;
        int tabArea;
        int separator;
        int dock;
        int keyboardStrip;

        bool operator==(const VerticalRegions&) const = default;
    };

    /**
        Divides an editor of `editorHeight` into those regions, in the order resized() removes them.

        The order is the design: everything else is taken first and the tab area is whatever is left,
        so a shrinking window can only ever cost the tab area -- and below the generator's floor the
        tab viewport scrolls rather than compressing what it holds. Taking the dock off the BOTTOM is
        also what keeps its bottom edge pinned when it minimizes, so the direction its config declares
        falls out of the layout rather than out of a second rule.

        Pure and static so the division can be swept across every height the window allows without an
        editor, a processor or a message thread. The editor's own arithmetic was reachable no other
        way, which is how it once shipped a 26px panel overlap and a constant 125px dead band with
        every component baseline green.

        @param editorHeight        the editor's full height.
        @param dockEffectiveHeight what the dock asks to be given, which is its header strip alone
                                   while it is minimized.
    */
    [[nodiscard]] static VerticalRegions verticalRegionsFor(int editorHeight, int dockEffectiveHeight) noexcept;

    /**
        The generator's bounds inside a tab panel of `panelBounds`, at its authored `generatorHeight`.

        Pure and static for the same reason as verticalRegionsFor(): the inset is a rule, and a rule
        sampled at whatever size a test happened to pick is a rule half tested.

        The height is the generator's own rather than the panel's: the panel is as tall as the
        viewport gives it, and whatever is left below the generator stays empty until the tab area
        holds a stack of them.

        Inset uniformly on the vertical axis and deliberately asymmetric on the horizontal one -- the
        dead band this replaced was a height problem, and the space on the generator's right may yet
        be wanted.

        @param panelBounds     the tab panel's own bounds, in the panel's coordinates.
        @param generatorHeight the generator's authored height, from its panel config.
    */
    [[nodiscard]] static juce::Rectangle<int> generatorBoundsIn(juce::Rectangle<int> panelBounds,
                                                                int generatorHeight) noexcept;

    /** Asks over the dimmed window, then removes `generator` and forgets its preset name; does nothing when the roster refuses its removal. */
    void requestGeneratorRemoval(int generator);

    /** Copies `generator`'s whole state and the modulation onto its controls to the plugin clipboard. */
    void copyGenerator(int generator);

    /** Pastes a copied generator over `generator`, replacing its modulation too when `withModulation`. */
    void pasteGenerator(int generator, bool withModulation);

    /** Runs Randomization leaf `id` on generator `generator`, Random Preset through its own preset target. */
    void randomizeGenerator(int generator, const juce::String& id);

    /**
        Where user-scoped settings live on disk.

        Exists so the constructor's load and resized()'s save cannot disagree about the path. Static
        because it depends on nothing but the OS's application-data location, and is needed before any
        editor state is set up.

        Public so a harness that builds an editor can put back what resized() persisted: every resize
        pass saves, so photographing the editor at two sizes would otherwise leave the developer's own
        window at whichever size ran last.
    */
    static juce::File getSettingsFile();

private:
    // The layout lint shows each tab in turn, which only selectTab() can do.
    friend class LayoutLintTests;

    // The generator-removal test ticks the watcher and reads the list and the strip.
    friend class EditorLayoutTests;

    // The manual-mode test clicks through the controller on the strip and the generate tab.
    friend class ManualCoverageTests;

    /** Which tab is showing, and so which of the four buttons is lit. */
    enum class Tab { Generate, Mix, Effect, Assign };

    /**
        Shows `tab`'s panel, hides the other three, and lights that tab's button alone.

        The editor owns the selection rather than the buttons latching themselves: a latch is per
        button, so four latching buttons could all be lit at once, and clicking the lit one would
        unlight it while its panel stayed up.

        @param tab which tab to show.
    */
    void selectTab(Tab tab);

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

    /** Mirrors the rack's viewport on its scrollbar, hiding the bar while the cards fit. */
    void syncModulatorRackScrollBar();

    /**
        Lays out the tab area: the viewport, the panel inside it, and the generator inside that.

        Split out of resized() because it is the one part carrying a rule rather than a sequence of
        removals -- the panel is held at generatorMinHeight and the area scrolls below that.

        @param area the rectangle left after the tab row, the keyboard strip, the separator and the
                    dock are taken.
    */
    void layoutTabArea(juce::Rectangle<int> area);

    /** Re-lays out and repaints every descendant; what the console's repaint command reaches. */
    void relayoutWholeEditor();

    AddictiveAudioProcessor& audioProcessor;

    // The one domain-state poller in the plugin, held by value so it starts with the window and stops
    // with it -- a closed or headless instance runs no timer at all. Declared after audioProcessor
    // because it is constructed from the registry that reference reaches. Nothing watches anything
    // yet: the first consumer will be handed this by constructor injection, the way the registries
    // already are, rather than reaching back through the editor for it.
    DomainStateWatcher domainStateWatcher;

    // Built after the watcher it holds and before every control wired to it, which is the whole of
    // its ordering rule. A unique_ptr rather than a value because it is constructed from the
    // processor's router, which this editor reaches through a reference rather than owning.
    std::unique_ptr<ModulationUiState> modulationUiState;

    /**
        The always-present assignment bar, in the strip the dock reserves across its top.

        A child of the modulator panel rather than of the rack: the strip sits above the rack, and a
        bar inside it would scroll away with the cards.
    */
    std::unique_ptr<ModulationBarComponent> modulationBar;

    // Every panel resolves its own config from the ConfigFactory singleton, which outlives this
    // editor -- so there are deliberately no config members here to keep in sync with the panels.
    std::unique_ptr<PanelComponent>  mainPanel;

    /**
        The tab area's viewport. Only the generate tab has one.

        The other three tabs hold nothing that can outgrow the window yet, so they keep their
        existing structure. That makes the four tab panels no longer interchangeable, which is a real
        cost and a deliberate one: whoever fills the mix tab has to add its viewport then. Recorded
        here so it is found at that moment rather than rediscovered.
    */
    std::unique_ptr<ViewportVerticalComponent> generateViewport;

    std::unique_ptr<PanelComponent>  generatePanel;
    std::unique_ptr<PanelComponent>  mixPanel;
    std::unique_ptr<PanelComponent>  effectPanel;
    std::unique_ptr<PanelComponent>  modulatorPanel;
    std::unique_ptr<QwertyNoteInput> qwertyInput;
    std::unique_ptr<KeyboardStripComponent> keyboardStrip;
    std::unique_ptr<PanelComponent>  matrixPanel;

    // Where every modulator other than the anchor envelope spawns.
    std::unique_ptr<PanelComponent>  modulatorRack;

    // Scrolls the row of cards sideways when it is wider than the rack.
    std::unique_ptr<ViewportHorizontalComponent> modulatorRackViewport;

    // In the rack, below the viewport, so it stays put while the cards scroll.
    std::unique_ptr<ScrollBarHorizontalComponent> modulatorRackScrollBar;

    // The anchor amplitude envelope, docked into modulatorPanel's left edge as its first real
    // child. Deliberately NOT through the planned two-tier modulator strip -- there is no compact
    // grab bar and no horizontal scrolling yet, and building them for a single card that cannot be
    // removed or reordered would be designing the strip against nothing.
    std::unique_ptr<AhdsrComponent>  ahdsrCard;

    // The Amp Env card's right-click menu, which holds only the Randomization folder.
    CopyPasteMenu ampEnvMenu;

    /**
        The overlay every floating window lives in.

        Declared LAST among the editor's children on purpose: it has to sit at the front of the child
        order so a window draws over everything, and resized() re-asserts that on every pass. It is
        mouse-transparent where it has no window, so covering the whole editor costs nothing.
    */
    std::unique_ptr<FloatingLayerComponent> floatingLayer;

    // The row of cards inside the rack's outline.
    //
    // Declared AFTER the layer, and that is load-bearing rather than arbitrary: an LFO card closes its
    // pop-out from its own destructor, and members are destroyed in reverse declaration order -- so
    // a rack declared above the layer would reach into one already gone. It does not contradict the
    // layer's own "declared last" note, which is about the editor's OWN children; this one belongs
    // to the rack.
    std::unique_ptr<ModulatorRackComponent> modulatorRackContent;

    std::unique_ptr<ButtonTextComponent> generateTabButton;
    std::unique_ptr<ButtonTextComponent> mixTabButton;
    std::unique_ptr<ButtonTextComponent> effectTabButton;
    std::unique_ptr<ButtonTextComponent> matrixTabButton;

    std::unique_ptr<PresetBrowserComponent> presetBrowser;

    // The plugin header's navigation level: the four tab buttons and the preset browser.
    std::unique_ptr<NavigationRegionComponent> headerRegion;

    // The tab content's navigation level: whichever of the four tab areas is showing.
    std::unique_ptr<NavigationRegionComponent> tabContentRegion;

    std::unique_ptr<ViewportVerticalComponent> mixViewport;
    std::unique_ptr<MixTabComponent> mixTab;

    std::unique_ptr<GeneratorListComponent> generatorList;

    // Above the generators' viewport, so the cables cross the bridge and follow the scroll.
    std::unique_ptr<RoutingStripComponent> routingStrip;

    std::unique_ptr<ConfirmPopupComponent> generatorRemoveConfirm;

    // What every effects surface reads; declared before the canvas, which holds it by reference.
    std::unique_ptr<EffectUiContext> effectUiContext;

    // Declared after floatingLayer, so it is destroyed first and closes its windows into a layer that still exists.
    std::unique_ptr<EffectsCanvasComponent> effectsCanvas;
    std::unique_ptr<ModMatrixComponent> modMatrix;

    // Declared after floatingLayer, so it is destroyed first and closes its window into a layer that still exists.
    std::unique_ptr<ConsoleController> console;

    // Declared after floatingLayer, so it is destroyed first and closes its window into a layer that still exists.
    std::unique_ptr<ManualViewerController> manualViewer;

    // Built after the viewer it opens entries in; its overlay sits above the floating layer and below the navigation ring.
    std::unique_ptr<ManualModeController> manualMode;

    // Keyboard navigation's state, rooted at this editor; built last, after every stop it can reach.
    std::unique_ptr<NavigationController> navigation;

    // Declared after the controller, so it is destroyed first and unhooks its onChanged.
    std::unique_ptr<NavigationOverlayComponent> navigationOverlay;

    // The two component targets the generator's and the dock's browsers load and save through.
    std::array<std::unique_ptr<ScopePresetTarget>, Constants::generatorSlotCount> overtonePresetTargets;
    std::unique_ptr<ScopePresetTarget> modulationPresetTarget;

    // Draws every generator roll.
    juce::Random random;

    // Declared last, so each is destroyed before the browser and the watcher it holds references to.
    std::unique_ptr<PresetBrowserBinding> globalPresetBinding;
    std::array<std::unique_ptr<PresetBrowserBinding>, Constants::generatorSlotCount> overtonePresetBindings;
    std::unique_ptr<PresetBrowserBinding> modulationPresetBinding;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AddictiveAudioProcessorEditor)
};