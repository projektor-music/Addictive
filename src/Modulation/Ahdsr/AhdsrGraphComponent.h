/*
  ==============================================================================

    AhdsrGraphComponent.h
    Created: 23 Aug 2026 2:31:05pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <array>
#include <functional>
#include <optional>

#include "Core/Parameters/ParameterRegistry.h"

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/Interactive/ButtonIconComponent.h"

#include "Modulation/Ahdsr/AhdsrBinding.h"
#include "Modulation/Ahdsr/AhdsrGraphConfig.h"

//==============================================================================
/**
    One envelope's directly-editable curve, the binding naming which: five stages, four boundary
    handles and three curve-bend handles, drawn on one authored-zoom time axis.

    Every handle writes a real parameter through host change gestures, and the component listens on
    all eight so a knob move, a preset load or host automation redraws it.

    **The horizontal axis is piecewise, and a reader measuring the graph needs to know that.** The
    sustain segment is drawn at a fixed pixel width and is excluded from the time scale entirely,
    because sustain has no duration -- giving it one on a time axis would be a fiction. So the axis
    is a real millisecond axis on each side of a fixed-width gap, at one shared scale.

    **That scale is authored, never auto-fitted.** The axis spans `visibleMs` of time, starting at
    the config's default and changed only by the wheel or by the fit action. Durations are therefore
    always drawn to true relative size: a 0.1 ms stage occupies a fraction of a pixel, which is what
    the axis is for. Fit is a one-shot action rather than a mode, so nothing rescales on its own.

    **The wheel does two things, and Shift picks which.** Plain wheel zooms; Shift+wheel scrolls the
    axis sideways. Zoom anchors at time zero while the view is still at the envelope's start, so the
    attack stage cannot be zoomed off the left edge -- and anchors at the pointer once the user has
    scrolled away from the start, where there is no start to hold on to. Ctrl refines either.

    **Vertical is linear amplitude, not decibels.** The anchor's sustain *parameter* is stored in dB,
    because that is the useful thing for a knob to control; the graph converts it to a linear gain
    through the binding for display, because the graph is a picture of what the signal does. The two
    are different jobs, so a sustain of -6 dB sits at half height rather than at nine tenths.

    **The curve is drawn by sampling EnvelopeCurve::apply() and nothing else.** Not a Bezier
    approximation, not a polyline through some other function that resembles it. That namespace
    exists precisely so the drawn line and the heard envelope cannot disagree, and any second
    implementation here would defeat it even if it looked right.

    Threading: everything here is message-thread only, except parameterValueChanged(), which is
    called on whichever thread changed the parameter and does nothing but post to the message
    thread.
*/
class AhdsrGraphComponent  : public BaseComponent,
                             private juce::AudioProcessorParameter::Listener
{
public:
    /**
        Resolves `key`'s config, binds the eight parameters `binding` names from `registry`, and
        builds the fit-action button. The time axis starts at the config's `defaultVisibleMs`.

        `registry` is held only for the duration of the constructor; the parameter pointers it
        vends are kept and must outlive this component. `binding` is copied. The config is held by
        reference, so a later style edit is tracked rather than snapshotted. Throws if `key` was
        never registered.
    */
    AhdsrGraphComponent(ConfigKeys::AhdsrGraphType key, ParameterRegistry& registry, const AhdsrBinding& binding);

    /** Deregisters from all eight parameters; required, since they outlive this component. */
    ~AhdsrGraphComponent() override;

    /**
        The five values the graph draws, in the units it draws them in.

        `sustainLevel` is a **linear gain**, already converted from the parameter's own unit -- the
        graph's vertical axis is linear amplitude.
    */
    struct StageTimes
    {
        float attackMs = 0.0f;
        float holdMs = 0.0f;
        float decayMs = 0.0f;
        float releaseMs = 0.0f;
        float sustainLevel = 1.0f;
    };

    /**
        The drawn width, in pixels, of each of the five segments.

        `plateau` is the sustain segment and is never derived from a time. The other four always
        sum to the plotting area's width minus `plateau`.
    */
    struct SegmentWidths
    {
        float attack = 0.0f;
        float hold = 0.0f;
        float decay = 0.0f;
        float plateau = 0.0f;
        float release = 0.0f;

        /** Total width of the four time segments -- everything the time axis actually covers. */
        [[nodiscard]] float timeWidth() const { return attack + hold + decay + release; }
    };

    /**
        The segment widths at a given scale: one shared ms-per-pixel, so a 2 ms stage really is drawn
        250 times narrower than a 500 ms one.

        Pure and static so it can be tested without a component or a mouse. `msPerPixel` must be
        positive; the plateau is passed through unchanged, since it is not a duration.
    */
    [[nodiscard]] static SegmentWidths absoluteWidths(const StageTimes& times, float msPerPixel, float plateauPx);

    /**
        Bends a tension drag's linear 0..1 progression so the middle of the range is finer than its
        ends.

        Symmetric about 0.5 and monotonic, mapping onto the full 0..1 range: the extremes stay
        reachable, they just compress into less of the stage's height. Input is clamped, since a drag
        is free to leave the stage it started in.

        Pure and static, for the same reason as absoluteWidths().
    */
    [[nodiscard]] static float shapeDragResponse(float progression);

    /**
        The inverse of shapeDragResponse(), clamped the same way.

        Exists so a drag can start from the handle's current value rather than snapping it to the
        cursor: the stored shape gives a response, and this recovers the progression that would
        produce it.
    */
    [[nodiscard]] static float shapeDragProgression(float response);

    /**
        Maps a stage's cursor height onto the drag's progression, measured from an anchored pair.

        The two sides of the anchor are scaled independently, so a drag to the stage's top always
        reaches progression 1 and one to its bottom always reaches 0 -- from wherever the handle was
        grabbed. A single shared gain cannot do that: the cursor sits at the handle's rendered height
        while the progression sits at that height's pre-bend value, and the two agree only at 0, 0.5
        and 1.

        Continuous at the anchor, monotonic across it, and clamped to [0, 1]. An anchor already on an
        edge has no room on that side, and nothing there is reachable however the gain is chosen.

        Pure and static, for the same reason as absoluteWidths().

        @param cursor       The pointer's height within the stage, 0..1.
        @param anchorCursor The cursor's height when the anchor was taken.
        @param anchorValue  The drag progression when the anchor was taken.
    */
    [[nodiscard]] static float tensionDragProgression(float cursor, float anchorCursor, float anchorValue);

    /**
        The scale a visible span implies across a given time-axis width, in milliseconds per pixel.

        `timeWidthPx` is the plotting area's width **minus the plateau**, since the plateau carries
        no time. Both arguments are floored at a tiny positive value, so this never returns zero and
        never divides by it.

        Pure and static, for the same reason as absoluteWidths().
    */
    [[nodiscard]] static float msPerPixelFor(float visibleMs, float timeWidthPx);

    /**
        The largest visible span that still leaves the envelope filling `minWidthFraction` of the axis.

        Pure and static so the bound is checkable as arithmetic rather than only through a gesture.

        @param envelopeMs       the envelope's own total duration, in milliseconds.
        @param minWidthFraction how much of the axis the envelope must still occupy, 0..1.
    */
    [[nodiscard]] static float maxVisibleMsFor(float envelopeMs, float minWidthFraction);

    /**
        The visible span that makes the envelope exactly fill the time axis -- what the fit action
        sets.

        The sum of the four durations, floored at a tiny positive value so a zero-length envelope
        cannot produce a scale of zero. Pure and static, for the same reason as absoluteWidths().
    */
    [[nodiscard]] static float fitVisibleMs(const StageTimes& times);

    /**
        Everything an external scrollbar needs to draw itself, in milliseconds.

        `extentMs` is the envelope's own total, **stretched to `startMs + visibleMs` whenever the
        view has been scrolled or zoomed past the end**. That is what keeps the view still when a
        stage is shortened: a fixed extent would have to drag the view back inside it, yanking the
        picture out from under someone zoomed in on the release tail.
    */
    struct ViewRange
    {
        float startMs = 0.0f;
        float visibleMs = 0.0f;
        float extentMs = 0.0f;
    };

    /** The current view, for a scrollbar or anything else that has to mirror it. */
    [[nodiscard]] ViewRange getViewRange() const;

    /**
        Scrolls the axis so it begins at `startMs`, clamped at zero. Repaints.

        Does **not** fire onViewChanged: this is an external control telling the graph where to go,
        and notifying back would loop into whoever just called it. The graph's own gestures do fire
        it.
    */
    void setViewStart(float startMs);

    /**
        Fired after the graph itself moves the view -- the wheel, the fit action, or a parameter
        change that resizes the envelope and so the extent.

        Optional; an empty std::function is checked before invoking. Owned by whoever assigns it,
        and the lambda must not outlive what it captures.
    */
    std::function<void()> onViewChanged;

    void paint (juce::Graphics&) override;
    void resized() override;

    /** Grabs the nearest handle within the config's grab radius, and opens its change gesture. */
    void mouseDown(const juce::MouseEvent& e) override;

    /** The seven handles, as navigation sub-items in handlePositions()'s order. */
    [[nodiscard]] int getNavigationSubItemCount() const override { return 7; }

    /** Handle `index`'s grab square, in this component's coordinates. */
    [[nodiscard]] juce::Rectangle<int> getNavigationSubItemBounds(int index) const override;

    /** Moves handle `index` one key step on each axis it drives, each write one host gesture; false when nothing moved. */
    bool adjustNavigationSubItem(int index, int dx, int dy, bool fine) override;

    /** The handle the last press grabbed, as a sub-item index, or -1. */
    [[nodiscard]] int getLastInteractedSubItem() const override { return lastGrabbedHandle; }

    /**
        Applies the drag to whichever handle was grabbed, or does nothing if none was.

        Horizontal dragging is **positional** everywhere: the boundary goes to the time under the
        pointer. That is safe because the scale is authored rather than derived from the durations,
        so moving a boundary cannot move the axis out from under the pointer.
    */
    void mouseDrag(const juce::MouseEvent& e) override;

    /** Closes whatever change gesture mouseDown() opened. */
    void mouseUp(const juce::MouseEvent& e) override;

    /**
        Zooms or, with Shift held, scrolls the time axis.

        Zoom is bounded OUTWARD by the config's minimum envelope width fraction and unbounded inward:
        past that bound the envelope is a sliver in the corner and every further notch changes nothing
        visible.

        Zoom scales `visibleMs` by the config's step ratio per notch. It anchors at **time zero**
        while `viewStartMs` is zero, so the attack stage stays pinned to the left edge and cannot be
        zoomed out of sight; once the user has scrolled away from the start it anchors at the
        pointer instead, leaving the time under the cursor fixed.

        Shift scrolls by the config's pan fraction of the visible span per notch, wheel-up moving
        toward earlier times. Never scrolls before time zero.

        Both modifiers are read live rather than from the event, so either engages and disengages
        mid-gesture. Ctrl refines whichever gesture is active, per the plugin-wide finer-control
        modifier -- which explicitly covers a non-parameter gesture such as a zoom or a pan.
    */
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;

    /** Forwards the config's margin and padding keys. */
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey()  const override { return config.getMarginKey();  }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override { return config.getPaddingKey(); }

private:
    /**
        The seven draggable points, plus the "nothing grabbed" case.

        Ordered boundary handles first, then bend handles, matching the order they are hit-tested
        and drawn in.
    */
    enum class Handle
    {
        None,
        AttackEnd,
        HoldEnd,
        DecayEnd,
        ReleaseEnd,
        AttackTension,
        DecayTension,
        ReleaseTension
    };

    /**
        Index into the eight bound parameters.

        Deliberately an enum over a fixed array rather than eight named members: every operation
        here -- binding, listening, unbinding, reading -- is the same thing done eight times, and a
        loop cannot be written over members.
    */
    enum ParamIndex
    {
        Attack = 0,
        Hold,
        Decay,
        Sustain,
        Release,
        AttackTensionParam,
        DecayTensionParam,
        ReleaseTensionParam,
        ParamCount
    };

    /** The base colour of a role, for a component with no hover or press state of its own. */
    [[nodiscard]] static juce::Colour colour(ConfigKeys::StateColorType key);

    /** A bound parameter's value in its own units, denormalised through its own range. */
    [[nodiscard]] float parameterValue(int index) const;

    /** Reads all five drawn values out of the parameters, converting sustain to a linear gain. */
    [[nodiscard]] StageTimes currentTimes() const;

    /** Invokes onViewChanged if anything is listening. */
    void notifyViewChanged();

    /** The width of the time axis inside `plot` -- the plotting area minus the fixed plateau. */
    [[nodiscard]] float timeWidthPx(juce::Rectangle<float> plot) const;

    /** The current scale in milliseconds per pixel, derived from `visibleMs` and the axis width. */
    [[nodiscard]] float effectiveMsPerPixel(juce::Rectangle<float> plot) const;

    /**
        The fit action: spans the axis over exactly the current envelope and scrolls back to zero.

        One shot -- nothing is toggled and nothing is remembered, so the next parameter change does
        not re-fit. It is also what keeps a very short envelope editable: at an ordinary zoom, four
        sub-millisecond stages sit within a fraction of a pixel of each other and only the first is
        grabbable, and this is what rescales them apart.
    */
    void fitToEnvelope();

    /**
        The x at which the time ruler begins, which is the plotting area's left edge except after a
        zoom that anchored somewhere other than the envelope's start.
    */
    [[nodiscard]] float timeOriginX(juce::Rectangle<float> plot) const;

    /** The segment widths for the current scale and parameter values. */
    [[nodiscard]] SegmentWidths currentWidths(juce::Rectangle<float> plot) const;

    /** The x of a segment boundary, given the ruler's origin and how many segments precede it. */
    [[nodiscard]] static float boundaryX(float originX, const SegmentWidths& widths, int segmentsBefore);

    /** Converts a level in 0..1 linear gain to a y inside the plotting area. */
    [[nodiscard]] static float levelToY(juce::Rectangle<float> plot, float level);

    /** The inverse of levelToY(), clamped to 0..1. */
    [[nodiscard]] static float yToLevel(juce::Rectangle<float> plot, float y);

    /** Where each of the seven handles sits, in component coordinates, on the drawn curve. */
    [[nodiscard]] std::array<juce::Point<float>, 7> handlePositions(juce::Rectangle<float> plot,
                                                                    const SegmentWidths& widths,
                                                                    const StageTimes& times) const;

    /** Whether `handle` is drawn and grabbable: a boundary handle when its centre lies within the border box's width, a tension handle also only while its stage is at least getMinTensionStageWidth() wide. */
    [[nodiscard]] bool isHandleShown(Handle handle, juce::Point<float> position, const SegmentWidths& widths) const;

    /** The handle nearest `point` within the config's grab radius, or None. */
    [[nodiscard]] Handle handleAt(juce::Point<float> point) const;

    /**
        Appends one stage's curve to `path`, sampled from EnvelopeCurve::apply() at pixel
        resolution.

        One expression covers all three curved stages: `startLevel + (endLevel - startLevel) *
        apply(phase, shape)`. Substituting a rising stage's 0 and 1, a decay's 1 and sustain, or a
        release's sustain and 0 reproduces each of the three forms the design states separately.
    */
    static void appendStageCurve(juce::Path& path, juce::Rectangle<float> plot, float startX, float width,
                                 float startLevel, float endLevel, float shape);

    /** Writes a value in a parameter's own units, clamped to its range, as one host-visible move. */
    void setRangedParameter(int index, float value);

    /** Applies a horizontal drag to the stage boundary `handle` controls. */
    void dragBoundaryHorizontally(const juce::MouseEvent& e, juce::Rectangle<float> plot,
                                  const SegmentWidths& widths);

    /** Applies a vertical drag to a tension handle, or to the sustain level. */
    void dragVertically(const juce::MouseEvent& e, juce::Rectangle<float> plot, const StageTimes& times);

    void parameterValueChanged(int parameterIndex, float newValue) override;
    void parameterGestureChanged(int parameterIndex, bool gestureIsStarting) override;

    const AhdsrGraphConfig& config;

    AhdsrBinding binding;

    std::array<juce::RangedAudioParameter*, ParamCount> parameters {};

    std::unique_ptr<ButtonIconComponent> fitButton;

    // How much time the axis spans. A span rather than a millisecond-per-pixel because the latter
    // depends on the widget's width, so a stored one would silently change meaning when the card is
    // resized. Initialised from the config; changed only by the wheel and by the fit action.
    float visibleMs;

    // The axis's left edge, in milliseconds along the (plateau-free) time ruler. Non-zero only
    // after a zoom that anchored somewhere other than the start.
    float viewStartMs = 0.0f;

    Handle grabbed = Handle::None;

    // The handle the last press grabbed, as a sub-item index, so a key continues from it.
    int lastGrabbedHandle = -1;

    // Where the current tension drag is measured from: the cursor's progression at the anchor, and
    // the handle's own progression there. A pair rather than a single offset because the two live in
    // different spaces once the response is bent -- the cursor's is linear, the handle's is not.
    //
    // Re-captured whenever the Ctrl state changes, not only at mouseDown, so engaging or releasing
    // the fine drag mid-gesture moves nothing. `tensionDragAnchored` false means the next drag frame
    // captures both; it is cleared on every mouseDown rather than set, since the anchor needs stage
    // levels that only the drag itself resolves.
    bool tensionDragAnchored = false;
    bool tensionDragFine = false;
    float tensionAnchorCursor = 0.0f;
    float tensionAnchorValue = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AhdsrGraphComponent)
};
