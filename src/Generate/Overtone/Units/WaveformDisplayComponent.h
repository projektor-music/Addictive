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
#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/DomainStateWatcher.h"

#include "Views/WaveformViewComponent.h"
#include "Views/WaveformComputedViewComponent.h"
#include "Views/WaveformMeasuredViewComponent.h"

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

    **Only the computed view exists today, and no selector is built.** The view is constructed once
    and never replaced; the options menu offers scale modes and nothing else. Building a switch
    against a single option is the mistake the design record already declined to make about the
    view selector, so the switching mechanism arrives with the second view, not before it.

    Threading: message thread only.

    `domainState` and `watcher` are both held by reference and must outlive this component.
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

        The two domain-state references are forwarded to the view unchanged and are not read here,
        and the tap is held for the measured view that will be built when one is selected.

        The view is added before the button, so the button paints over it. That order is
        load-bearing rather than incidental: the button sits in the padding band, which overlaps the
        content box the view fills, and JUCE paints children in the order they were added.

        Throws if `key`, or the view key it names, was never registered.

        @param key                   Key for this block's own style config.
        @param domainStateReference  The registry the hosted view reads its arrays from. Must
                                     outlive this component.
        @param watcherReference      The watcher the hosted view registers its polls on. Must
                                     outlive this component.
        @param tapReference          The generator's output tap, for the measured view. Must outlive
                                     this component.
    */
    WaveformDisplayComponent(ConfigKeys::WaveformDisplayType key,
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
        Switches the hosted computed view's scale mode, and does nothing if that view is not the
        current one.

        Public so a test can pose a mode without driving the menu, which a headless harness cannot
        open -- a menu needs a parented anchor, and a component under construction has none.

        @param mode The scale mode to draw the trace in from now on.
    */
    void setScaleMode(ScaleMode mode);

    void resized() override;

private:
    /** Opens the options menu over this block, or closes it if it is already open. */
    void toggleOptionsMenu();

    /**
        The menu's content: a Scale folder holding one leaf per mode.

        A folder rather than two loose leaves even though Scale is the only group today, because the
        measured views this block is built to absorb arrive as their own group -- and a menu whose
        first entries are ungrouped gains a level the day a second group appears, which moves every
        existing row.
    */
    [[nodiscard]] std::vector<MenuNode> buildMenuNodes() const;

    const WaveformDisplayConfig& config;

    /**
        The block's three connections to the rest of the plugin, all held only to hand on.

        They are passed to whichever view needs them and never read here. Kept as members rather than
        dropped after the constructor because a view a selector builds later has to be given the same
        references, and it will be built after that constructor has returned.
    */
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

    std::unique_ptr<ButtonIconComponent> optionsButton;

    // Owned for this component's whole life, but parented onto the top-level component while open --
    // a list drawn as a child would be clipped by this block's own bounds, which is the entire thing
    // a floating menu exists to escape.
    std::unique_ptr<MenuListComponent> optionsMenu;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WaveformDisplayComponent)
};
