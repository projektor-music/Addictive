/*
  ==============================================================================

    WaveformViewComponent.h
    Created: 29 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Graphics/Components/BaseComponent.h"

//==============================================================================
/**
    The one type WaveformDisplayComponent holds its current view as, and the base every view of
    that block derives.

    It exists so the host can own whichever view is selected behind a single
    `std::unique_ptr`, without knowing what any of them draws. A view is handed the host's content
    box as its bounds and fills it; the host keeps the panel, the padding, the options button and
    the menu, and reads nothing a view holds.

    A view is deliberately NOT a PanelComponent. The host already paints the panel, and a second
    panel inside it would resolve and paint a second background and outline over the first -- the
    same reason the block's own config carries no background, outline or fixed size.

    **It declares no update(), refresh() or tick(), and that omission is the design rather than an
    oversight.** The views do not share a refresh mechanism: the computed view is driven by
    domain-state watches it registers itself, and the measured ones by their own timers. A
    base-class tick would be a contract two of the three could not honour, and a host calling it
    would be driving something that drives itself. The host switches views; it does not run them.

    Anything a view needs to be told is therefore declared on the concrete view, not here, and
    reached through the concrete type the host built.

    Threading: message thread only, as for any component.
*/
class WaveformViewComponent  : public BaseComponent
{
public:
    /**
        How a view decides the vertical extent of what it draws.

        Declared here so the two waveform views name one definition rather than two identical
        enums, and so the host can relay a choice without knowing which view is current.

        **A view that has no scale mode is not required to pretend otherwise**: the accessors
        below are virtual with defaults, gated by supportsScaleModes(), so a spectrum view with a
        dB axis simply answers "no" and inherits them. That is why this is not the mistake the
        missing tick avoids -- a tick would be a promise every view had to keep, where a capability
        query is a question every view can answer.

        **What each mode MEANS is the view's own, and the two waveform views genuinely differ.**
        Normalised is the same in both: divide by the frame's own peak. Absolute is not -- the
        computed view measures against the default sawtooth's peak, because it draws settings that
        have not passed through anything; the measured view measures against full scale, because it
        draws audio that has, and full scale is where clipping becomes visible. Two names, two
        references, and the difference is stated in both views' headers.
    */
    enum class ScaleMode
    {
        Normalised,     // Divided by this frame's own peak: shape at any level, no level comparison
        Absolute        // Divided by a fixed reference the view chooses: level comparable, and able to overflow
    };

    /** Virtual, so the host may destroy any view through a pointer to this base. */
    ~WaveformViewComponent() override = default;

    /**
        Whether this view draws at a chosen vertical scale, and so whether the host should offer a
        Scale menu for it.

        **The host builds its menu from the answers to these queries rather than from the view's
        type**, which is what keeps adding a view from touching the host at all. It also removes the
        need for a "what does the menu show for a view that has no scale?" fallback: a folder that
        does not apply is not offered, rather than being offered and quietly meaning nothing.

        Defaults to false, so a view opts in by overriding rather than opting out by remembering to.
        A view answering false may leave the two accessors below alone.
    */
    [[nodiscard]] virtual bool supportsScaleModes() const { return false; }

    /** The current scale mode. Meaningless, and Normalised, unless supportsScaleModes() is true. */
    [[nodiscard]] virtual ScaleMode getScaleMode() const { return ScaleMode::Normalised; }

    /**
        Switches scale mode. A no-op unless supportsScaleModes() is true.

        @param mode The scale mode to draw in from now on.
    */
    virtual void setScaleMode(ScaleMode mode) { juce::ignoreUnused(mode); }

    /**
        Whether this view draws a window of a chosen duration, and so whether the host should offer
        a Time menu for it.

        Separate from supportsScaleModes() rather than folded into one "capabilities" answer,
        because the two are genuinely independent: the computed view has a scale but no time base,
        since its axis is one period of the waveform however fast it is played.
    */
    [[nodiscard]] virtual bool supportsTimeBase() const { return false; }

    /** The window currently drawn, in milliseconds. Meaningless unless supportsTimeBase() is true. */
    [[nodiscard]] virtual double getWindowMilliseconds() const { return 0.0; }

    /**
        Sets the window drawn, in milliseconds. A no-op unless supportsTimeBase() is true.

        @param milliseconds The window length to draw from now on. An implementation is expected to
                            clamp it to what its data source can actually supply.
    */
    virtual void setWindowMilliseconds(double milliseconds) { juce::ignoreUnused(milliseconds); }

    /**
        Captures one frame now, outside whatever normally drives this view.

        **It exists for the headless screenshot harness**, which runs no timer and pumps no message
        loop, so a view that refreshes on a tick would otherwise have nothing to photograph. Both
        measured views override it; the computed view does not need to, since it seeds itself at
        construction and is driven by domain-state watches rather than by time.

        **This is not the tick this class declines to declare.** Nothing calls it on a schedule --
        it is an explicit "do it now" from a test, and a view that has nothing to do inherits the
        no-op. A tick would be a promise every view must keep on someone else's clock; this is a
        request any view may ignore.

        Declared here rather than reached by casting to each concrete view, so the host does not
        grow an accessor per view for the harness to find them through.
    */
    virtual void refreshNow() {}

    /**
        The name this view is known by in the menu and in the block's label.

        Here rather than on the host, so a view added later cannot be added without a name -- the
        label exists precisely because a computed and a measured waveform look alike, and a view
        the host had to name on its behalf could be added with that name forgotten.
    */
    [[nodiscard]] virtual juce::String getDisplayName() const = 0;

protected:
    /**
        Protected rather than public: this class draws nothing and is never useful on its own, so
        only a derived view may construct it.
    */
    WaveformViewComponent() = default;
};
