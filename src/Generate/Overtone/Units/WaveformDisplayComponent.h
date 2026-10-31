/*
  ==============================================================================

    WaveformDisplayComponent.h
    Created: 28 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <array>

#include "Graphics/Configs/ConfigKeys.h"

#include "Graphics/Components/General/PanelComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Components/Interactive/ButtonIconComponent.h"
#include "Graphics/Components/Interactive/MenuDropdownComponent.h"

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

    **It is a host, not a picture.** It owns the panel, the padding band and the bar of view buttons
    and option dropdowns along its top, and it owns exactly one child view which fills the content box below
    the bar. Everything about what is actually drawn -- the reconstruction, the scale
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

    **Three radio icon buttons at the top-right switch between the views**, and exactly one shows Select.

    **Left of them, a Scale and a Time dropdown each appear only when the current view answers
    supportsScaleModes() or supportsTimeBase()**, so a view arrives answering for itself.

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
        hosts, and builds the view buttons and the two option dropdowns.

        Takes one key, not two: the PanelConfig the base class needs is reached through
        WaveformDisplayConfig::getPanelKey() rather than being a second constructor argument, the
        same way OutputSectionComponent does it. The view's own key is reached the same way, through
        getComputedViewKey().

        The registry and the two domain-state references are forwarded to the view unchanged and are
        not read here, and the tap is held for the measured view that will be built when one is
        selected.

        The view is added before the bar, so the bar paints in front of it.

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
                             const AudioTap& tapReference,
                             int generatorIndex = 0);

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

        A view with no scale mode answers ScaleMode::Normalised from the base's default.
    */
    [[nodiscard]] ScaleMode getScaleMode() const;

    /**
        Switches the current view's scale mode, and does nothing if that view has none.

        Public so a test can pose a mode without driving the Scale dropdown, which a headless harness cannot open.

        @param mode The scale mode to draw the trace in from now on.
    */
    void setScaleMode(ScaleMode mode);

    /** Which view this block can show. The order is the view buttons' order, left to right. */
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

        Public so a test can pose a view without clicking a button. Silent when the view asked for
        is already showing, so clicking the current view's button does nothing.

        The new view is added BEHIND the bar and the label, and laid out immediately -- a view built
        without a resized() would sit at zero size until the next one arrived.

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

    /** Paints the panel, then the boxes behind the bar's three labels and the line under the bar. */
    void paint(juce::Graphics&) override;

    /**
        Draws the current view's name over the trace.

        paintOverChildren() rather than paint(), and that is required rather than stylistic: JUCE
        runs a parent's paint() BEFORE its children, so a label drawn there would be painted over by
        the view that fills the content box. This hook runs after every child.
    */
    void paintOverChildren(juce::Graphics&) override;

    void resized() override;

private:
    /** Pushes the current view onto the view buttons and both dropdowns, shows only the options it supports, and lays the bar out again. */
    void refreshControls();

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

    // Which generator's settings the computed view draws, 0-based.
    int generator = 0;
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
    // the only writer, and it and `currentView` are assigned together -- but the view buttons need
    // to show which one is current, and asking the view its own type would mean either a cast chain
    // or a virtual that exists solely to answer them.
    ViewType viewType = ViewType::Computed;

    // One per ViewType, in that enum's order, which is also left to right.
    std::array<std::unique_ptr<ButtonIconComponent>, 3> viewButtons;

    std::unique_ptr<TextLabelStaticComponent> scaleCaption;
    std::unique_ptr<MenuDropdownComponent> scaleMenu;
    std::unique_ptr<TextLabelStaticComponent> timeCaption;
    std::unique_ptr<MenuDropdownComponent> timeMenu;

    // What resized() left of the bar for the view's name.
    juce::Rectangle<int> labelArea;

    // The box behind the view name: the name's width plus the inset on each side, the bar's full height.
    juce::Rectangle<int> labelBox;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WaveformDisplayComponent)
};
