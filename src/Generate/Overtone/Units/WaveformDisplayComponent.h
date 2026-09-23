/*
  ==============================================================================

    WaveformDisplayComponent.h
    Created: 28 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Graphics/Configs/ConfigKeys.h"

#include "Graphics/Components/General/PanelComponent.h"
#include "Graphics/Components/Interactive/ButtonIconComponent.h"
#include "Graphics/Components/Interactive/MenuListComponent.h"

#include "Core/Analysis/AudioTap.h"
#include "Core/Parameters/ParameterRegistry.h"
#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/DomainStateWatcher.h"

#include "Views/WaveformViewComponent.h"
#include "Views/WaveformComputedViewComponent.h"
#include "Views/WaveformMeasuredViewComponent.h"
#include "Views/SpectrumMeasuredViewComponent.h"

#include "WaveformDisplayConfig.h"

//==============================================================================
/**
    The generator row's third block: a framed panel that hosts one waveform view at a time.

    **It is a host, not a picture.** It owns the panel, the padding band, the options button and
    the menu that button opens, and it owns exactly one child view which fills the content box the
    padding leaves over. Everything about what is actually drawn -- the reconstruction, the scale
    modes, the trace colour and the domain-state watches that keep it current -- belongs to that
    view, and this class reads none of it.

    That split is the whole reason this class exists in this shape. The block is due to gain a
    measured waveform view and a measured spectrum view, each arriving with a trigger search, a
    time base, an FFT, a window function, per-bin smoothing and its own axes. Folded in here they
    would be three unrelated jobs in one class, and each would need a parented, painted,
    timer-driven instance to exercise. Held as separate views they are separately testable, and
    this class stays the short, boring thing that frames them -- the same argument
    OvertoneComponent's own header makes one level up about extracting the row's blocks.

    **It holds the domain-state handles it is given and passes them straight down**, using neither
    itself. There is no path from this component to the registry at all, in either direction.

    **It switches between views from its menu, and it asks each view what to offer rather than
    knowing.** The menu's Scale and Time folders appear only when the current view answers
    supportsScaleModes() and supportsTimeBase(), so adding a view -- the spectrum, next -- does not
    touch this class: it arrives answering for itself. That is also why there is no "what should the
    menu show for a view with no scale?" fallback here any more. A folder that does not apply is not
    offered.

    **It draws the current view's name, and the label is load-bearing rather than decorative.** A
    computed and a measured waveform look alike by design -- that resemblance is the whole point of
    showing both -- so without the label nothing on screen answers "am I looking at what I drew, or
    at what I am hearing?". That ambiguity is a bug nothing would ever report.

    Threading: message thread only.

    `registry`, `domainState` and `watcher` are all held by reference and must outlive this
    component.
*/
class WaveformDisplayComponent  : public PanelComponent
{
public:
    /**
        Resolves `key`'s config, passes its panel key up to the base class, builds the view it
        hosts, and builds the options button and the menu it opens.

        Takes one key, not two: the PanelConfig the base class needs is reached through
        WaveformDisplayConfig::getPanelKey() rather than being a second constructor argument, the
        same way OutputSectionComponent does it. The view's own key is reached the same way, through
        getComputedViewKey().

        The registry and the two domain-state references are forwarded to the view unchanged and are
        not read here, and the tap is held for the measured view that will be built when one is
        selected.

        The view is added before the button, so the button paints over it. That order is
        load-bearing rather than incidental: the button sits in the padding band, which overlaps the
        content box the view fills, and JUCE paints children in the order they were added.

        Throws if `key`, or the view key it names, was never registered.

        @param key                   Key for this block's own style config.
        @param registryReference     The tier the locked slot's three globals live in, held only to
                                     hand on to the computed view. Must outlive this component.
        @param domainStateReference  The registry the hosted view reads its arrays from. Must
                                     outlive this component.
        @param watcherReference      The watcher the hosted view registers its polls on. Must
                                     outlive this component.
        @param tapReference          The generator's output tap, for the measured view. Must outlive
                                     this component.
    */
    WaveformDisplayComponent(ConfigKeys::WaveformDisplayType key,
                             ParameterRegistry& registryReference,
                             DomainStateRegistry& domainStateReference,
                             DomainStateWatcher& watcherReference,
                             const AudioTap& tapReference);

    /**
        How the hosted view's trace is scaled vertically.

        An alias rather than an enum of its own, so there is one definition of the two modes and a
        caller may name it through this class or through any view. The block does not decide what
        the modes MEAN -- the two waveform views agree on Normalised and deliberately differ on
        Absolute -- it only relays the choice.
    */
    using ScaleMode = WaveformViewComponent::ScaleMode;

    /**
        The scale mode the hosted computed view is currently drawing in.

        Answers ScaleMode::Normalised while the current view is not the computed one -- which cannot
        happen today, since the computed view is the only one that exists and is never replaced. The
        day a second view arrives, what the menu should show while a measured view is up is a real
        question, and this fallback is a placeholder for the answer rather than the answer.
    */
    [[nodiscard]] ScaleMode getScaleMode() const;

    /**
        Switches the current view's scale mode, and does nothing if that view has none.

        Public so a test can pose a mode without driving the menu, which a headless harness cannot
        open -- a menu needs a parented anchor, and a component under construction has none.

        @param mode The scale mode to draw the trace in from now on.
    */
    void setScaleMode(ScaleMode mode);

    /** Which view this block can show. The order is the order the View menu lists them in. */
    enum class ViewType
    {
        Computed,       // One cycle reconstructed from the harmonic arrays, on a phase axis
        Measured,       // A triggered oscilloscope over the generator's output, on a time axis
        Spectrum        // A fixed 20 Hz - 22.5 kHz analyser over that same output, on a log axis
    };

    /** Which view is currently built and showing. */
    [[nodiscard]] ViewType getViewType() const { return viewType; }

    /**
        Destroys the current view and builds the named one in its place.

        Public for the same reason setScaleMode() is: a headless harness cannot open the menu, so
        this is the only way to pose the measured view for a screenshot. Silent when the view asked
        for is already showing, so it is safe to call from a menu that re-reports a selection.

        The new view is added BEHIND the options button and the label, and laid out immediately --
        a view built without a resized() would sit at zero size until the next one arrived.

        @param type The view to show from now on.
    */
    void switchToView(ViewType type);

    /**
        Captures one frame in the current view, outside whatever normally drives it.

        The route to a deterministic frame in the headless harness, which runs no timer. Forwarded
        through the base rather than reached by casting to each concrete view, so adding a view does
        not add an accessor here for a test to find it through -- a view that has nothing to capture
        inherits a no-op.
    */
    void refreshCurrentView();

    /**
        Draws the current view's name over the trace.

        paintOverChildren() rather than paint(), and that is required rather than stylistic: JUCE
        runs a parent's paint() BEFORE its children, so a label drawn there would be painted over by
        the view that fills the content box. This hook runs after every child, which is the same
        place in the order the options button occupies by being a child added last.
    */
    void paintOverChildren(juce::Graphics&) override;

    void resized() override;

private:
    /** Rebuilds the menu's nodes for the current view and pushes them into the list. */
    void refreshMenuNodes();
    /** Opens the options menu over this block, or closes it if it is already open. */
    void toggleOptionsMenu();

    /**
        The menu's content for whatever view is current: a View folder, then Scale and Time if the
        current view answers that it has them.

        Folders rather than loose leaves, which was already true when Scale was the only group:
        a menu whose first entries are ungrouped gains a level the day a second group appears, and
        that moves every existing row.

        **The spectrum leaf is absent rather than disabled** until the view exists. A menu entry that
        does nothing is worse than one that is missing -- it invites a click and answers with silence.
    */
    [[nodiscard]] std::vector<MenuNode> buildMenuNodes() const;

    /** The id for one Time leaf, derived from its own value so the list can be reordered freely. */
    [[nodiscard]] static juce::String timeLeafId(double milliseconds);

    const WaveformDisplayConfig& config;

    /**
        The block's four connections to the rest of the plugin, all held only to hand on.

        They are passed to whichever view needs them and never read here. Kept as members rather than
        dropped after the constructor because a view a selector builds later has to be given the same
        references, and it will be built after that constructor has returned.
    */
    ParameterRegistry& registry;
    DomainStateRegistry& domainState;
    DomainStateWatcher& watcher;
    const AudioTap& tap;

    /**
        The one view currently being shown, owned for as long as it is current.

        Held behind the abstract base even though exactly one concrete view exists, so that adding a
        second is a re-assignment rather than a type change. The scale-mode forwarders recover the
        concrete type by cast rather than by a second typed pointer kept in step with this one --
        there is then no invariant for a future selector to break.
    */
    std::unique_ptr<WaveformViewComponent> currentView;

    // Which view is built. Not a second source of truth about the view itself -- switchToView() is
    // the only writer, and it and `currentView` are assigned together -- but the menu needs to tick
    // the row for the view that is showing, and asking the view its own type would mean either a
    // cast chain or a virtual that exists solely to answer the menu.
    ViewType viewType = ViewType::Computed;

    std::unique_ptr<ButtonIconComponent> optionsButton;

    // Owned for this component's whole life, but parented onto the top-level component while open --
    // a list drawn as a child would be clipped by this block's own bounds, which is the entire thing
    // a floating menu exists to escape.
    std::unique_ptr<MenuListComponent> optionsMenu;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WaveformDisplayComponent)
};
