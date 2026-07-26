/*
  ==============================================================================

    HarmonicEditor.h
    Created: 25 Jun 2026 10:11:34pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Managers/ColorManager.h"

#include "Core/Parameters/ParameterRegistry.h"
#include "Core/Parameters/ParameterConfigs.h"

#include "Core/Util/Constants.h"

#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/General/PanelComponent.h"
#include "Graphics/Components/Viewport/ViewportHorizontalComponent.h"

//==============================================================================
/**
    The editing surface for every harmonic: a scrollable bank of paired volume and phase
    sliders, with zoom and slope controls beneath them.

    The slope control is what makes this component unusual. It is a *display transform*, not a
    parameter: at slope 0 the sliders show absolute values, and at slope 1 they show values
    relative to the default sawtooth series, so a correctly-shaped saw reads as a flat row of
    half-height bars instead of a decaying curve. That is what makes deviations legible at high
    harmonic indices, where every absolute value is tiny.

    Because of that transform, parameters are wired by hand rather than through a JUCE
    SliderAttachment -- an attachment binds slider and parameter directly, with no hook to
    insert the conversion. Anything added here must therefore wire *both* directions
    deliberately: display-to-parameter through calculateInverseSlopedSliderValue() on the way
    out, and parameter-to-display through calculateSlopedSliderValue() on the way back. A
    half-wired binding will appear to work until the host or a preset moves the parameter.

    Threading: parameterChanged() can arrive on the audio thread, so every slider touch it makes
    is deferred to the message thread. Everything else here is message-thread only.

    Flexes on both axes by design. There is no config backing a fixed size, so the base class's
    std::nullopt default already makes it unconditionally resizable -- do not add
    getFixedWidth()/getFixedHeight() overrides.

    Not virtualized: every harmonic's slider and label object exists at all times, visible or
    not.
*/
class HarmonicEditor : public BaseComponent,
    public juce::AudioProcessorValueTreeState::Listener
{
public:
    /**
        Builds the viewport, the full slider bank and the control bar, and subscribes to every
        harmonic parameter.

        `registry` is held by reference and must outlive this component -- the destructor
        unsubscribes through it.
    */
    HarmonicEditor(ParameterRegistry& registry);

    ~HarmonicEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

    /**
        Pulls a parameter change back into the matching slider, re-applying the slope transform.

        May be called on the audio thread, so the slider update is posted to the message thread
        rather than done inline. Only IDs ending in _volume or _phase are handled; anything else
        is ignored.
    */
    void parameterChanged(const juce::String& paramID, float newValue) override;

private:
    /** The component's authored layout values. Pixels unless stated otherwise. */
    struct Layout
    {
        /** Height of the zoom/slope bar along the bottom. */
        int controlBarHeight = 12;

        /** Vertical gap between the slider viewport and the control bar. */
        int controlGap = 4;

        /** Inset above the volume row inside the scrolled content. */
        int contentPadding = 2;

        /** Height of the harmonic-number label strip, which separates the volume and phase rows. */
        int labelHeight = 14;

        /** Column width below which harmonic-number labels are hidden outright, not shrunk. */
        int textWidthThreshold = 12;

        /** Starting column width, and the double-click reset target for the zoom slider. */
        int defaultSliderWidth = 15;

        /** Narrowest column width the zoom slider allows. */
        int minZoom = 5;

        /** Widest column width the zoom slider allows. */
        int maxZoom = 40;

        /**
            Label font size as a fraction of column width.

            A provisional fix for label text not tracking zoom, kept only because nothing better
            exists yet. Treat it as disowned rather than tuned: the mechanism wants replacing,
            not adjusting.
        */
        float harmonicTextScale = 0.561f;
    };

    static inline constexpr Layout layout = { 12, 4, 2, 14, 12, 15, 5, 40, 0.561f };

    /**
        Distance from 0.5 within which a volume snaps to it.

        Only applies at slope exactly 1.0, where the midpoint means "on the standard series" and
        is therefore worth snapping to; at any other slope it means nothing in particular.
        Holding Ctrl suspends the snap.
    */
    static inline constexpr float  snapAmount = 0.03f;

    ParameterRegistry& registry;

    std::unique_ptr<PanelComponent>     harmonic_border_panel;
    std::unique_ptr<ViewportHorizontalComponent> harmonic_viewport;
    std::unique_ptr<PanelComponent>     harmonic_content_panel;

    std::unique_ptr<juce::Slider> harmonic_volumes[Constants::harmonicAmount];
    std::unique_ptr<juce::Slider> harmonic_phases[Constants::harmonicAmount];
    std::unique_ptr<juce::Label>  harmonic_labels[Constants::harmonicAmount];

    std::unique_ptr<juce::Label>  zoomLabel;
    std::unique_ptr<juce::Slider> zoomSlider;
    std::unique_ptr<juce::Label>  slopeLabel;
    std::unique_ptr<juce::Slider> slopeSlider;

    int harmonicSliderWidth = layout.defaultSliderWidth;

    /**
        Constructs every child control and registers this object as a parameter listener.

        Called once, from the constructor, and not safe to call twice -- it would register a
        second listener per parameter. It does not position anything; resized() does that.
    */
    void  createControls();

    /**
        Places the viewport in `viewportArea`, resizes the scrolled content to the current zoom,
        and restores the scroll position.

        The position is restored by *fraction* of the content width rather than by pixel, so
        changing zoom keeps the same harmonics on screen instead of throwing the user to an
        unrelated part of the series. A view already near the left edge is pinned to 0 instead,
        so zooming out from the start does not drift.
    */
    void  repositionViewport(juce::Rectangle<int> viewportArea);

    /**
        Parameter value -> slider display value, for one harmonic.

        `paramValue` and the result are both 0..1. `slopeAmount` is 0..1 and interpolates
        continuously between showing the value as-is (0) and showing it relative to that
        harmonic's default sawtooth amplitude (1), where the default maps to the midpoint.

        `snapToHalf` requests the midpoint snap, which applies only at slope exactly 1.0. Pass
        false to reproduce a Ctrl-held fine drag; passing true during one would re-snap the value
        on its round trip back from the parameter.

        Static and pure: it depends on nothing but its arguments, which is what lets the listener
        callback use it from a lambda.
    */
    static float calculateSlopedSliderValue(double paramValue, int harmonicIndex, double slopeAmount, bool snapToHalf = true);

    /**
        Slider display value -> parameter value: the inverse of calculateSlopedSliderValue(),
        with the same argument conventions.

        Not an exact numerical inverse where the snap fires -- the snap deliberately collapses a
        band of values onto 0.5, and no inverse can undo that.
    */
    static float calculateInverseSlopedSliderValue(double sliderValue, int harmonicIndex, double slopeAmount, bool snapToHalf = true);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HarmonicEditor)
};