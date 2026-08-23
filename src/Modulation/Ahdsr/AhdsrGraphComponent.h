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
#include <optional>

#include "Core/Parameters/ParameterRegistry.h"

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/Interactive/ButtonIconComponent.h"

#include "Modulation/Ahdsr/AhdsrGraphConfig.h"

//==============================================================================
/**
    The anchor amplitude envelope's directly-editable curve: five stages, four boundary handles,
    three curve-bend handles, and two view modes.

    Every handle writes a real parameter through host change gestures, and the component listens on
    all eight so a knob move, a preset load or host automation redraws it.

    **The horizontal axis is piecewise, and a reader measuring the graph needs to know that.** The
    sustain segment is drawn at a fixed pixel width and is excluded from the time scale entirely,
    because sustain has no duration -- giving it one on a time axis would be a fiction. So the axis
    is a real millisecond axis on each side of a fixed-width gap, at one shared scale.

    **Vertical is linear amplitude, not decibels.** The sustain *parameter* is stored in dB, because
    that is the useful thing for a knob to control; the graph converts it to a linear gain for
    display, because the graph is a picture of what the signal does. The two are different jobs, so
    a sustain of -6 dB sits at half height rather than at nine tenths.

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
        Resolves `key`'s config, binds every one of the envelope's eight parameters from `registry`,
        and builds the view-mode toggle.

        `registry` is held only for the duration of the constructor; the parameter pointers it
        vends are kept and must outlive this component. The config is held by reference, so a later
        style edit is tracked rather than snapshotted. Throws if `key` was never registered.
    */
    AhdsrGraphComponent(ConfigKeys::AhdsrGraphType key, ParameterRegistry& registry);

    /** Deregisters from all eight parameters; required, since they outlive this component. */
    ~AhdsrGraphComponent() override;

    /** Which of the two view modes the graph is currently drawn in. */
    enum class ViewMode
    {
        Absolute,   // one shared ms-per-pixel scale, so relative durations are honest
        Fit         // every stage floored at a grabbable width, so nothing is unreachable
    };

    /**
        The five values the graph draws, in the units it draws them in.

        `sustainLevel` is a **linear gain**, already converted from the parameter's decibels -- the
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
        Segment widths for absolute mode: one shared scale, so a 2 ms stage really is drawn 250
        times narrower than a 500 ms one.

        Pure and static so it can be tested without a component or a mouse. `msPerPixel` must be
        positive; the plateau is passed through unchanged, since it is not a duration.
    */
    [[nodiscard]] static SegmentWidths absoluteWidths(const StageTimes& times, float msPerPixel, float plateauPx);

    /**
        Segment widths for fit mode: each of the four time stages is floored at `minStagePx`, and
        whatever width is left over is shared out in proportion to duration.

        Flooring first and sharing the remainder is what makes both guarantees hold at once -- every
        stage stays grabbable, and the four still sum exactly to the space available. If there is
        not even room for four floors, the space is split evenly and the floor is not honoured;
        that is a graph too small to edit in either mode.

        Pure and static, for the same reason as absoluteWidths().
    */
    [[nodiscard]] static SegmentWidths fitWidths(const StageTimes& times, float availablePx,
                                                 float plateauPx, float minStagePx);

    void paint (juce::Graphics&) override;
    void resized() override;

    /** Grabs the nearest handle within the config's grab radius, and opens its change gesture. */
    void mouseDown(const juce::MouseEvent& e) override;

    /**
        Applies the drag to whichever handle was grabbed, or does nothing if none was.

        Horizontal behaviour differs by mode, deliberately. In absolute mode the handle is
        **positional**: it goes to the time under the pointer. In fit mode the axis rescales the
        moment a duration changes, so a positional handle would chase the pointer outward; there
        the drag is a **rate**, converting distance to a duration delta at the stage's current
        pixels-per-millisecond.
    */
    void mouseDrag(const juce::MouseEvent& e) override;

    /** Closes whatever change gesture mouseDown() opened. */
    void mouseUp(const juce::MouseEvent& e) override;

    /**
        Zooms the absolute-mode time scale about the pointer, leaving the time under it fixed.

        A no-op in fit mode, which has no scale of its own to change. The first zoom also pins the
        scale: until then it auto-fits the envelope's total length on every repaint.

        Ctrl is read live and moves the step toward 1, per the plugin-wide finer-control modifier --
        which explicitly covers a non-parameter gesture such as a zoom.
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

    /** Reads all five drawn values out of the parameters, converting sustain from dB to gain. */
    [[nodiscard]] StageTimes currentTimes() const;

    /**
        Absolute mode's scale: the pinned one once the user has zoomed, and an auto-fit one before
        that.

        Derived rather than stored while auto-fitting, so the whole envelope stays in view as its
        durations change. Storing it is precisely what the first zoom does.
    */
    [[nodiscard]] float effectiveMsPerPixel(juce::Rectangle<float> plot, const StageTimes& times) const;

    /**
        The x at which the time ruler begins, which is the plotting area's left edge except after a
        zoom that anchored somewhere other than the envelope's start.
    */
    [[nodiscard]] float timeOriginX(juce::Rectangle<float> plot) const;

    /** The segment widths for the current mode, scale and parameter values. */
    [[nodiscard]] SegmentWidths currentWidths(juce::Rectangle<float> plot) const;

    /** The x of a segment boundary, given the ruler's origin and how many segments precede it. */
    [[nodiscard]] static float boundaryX(float originX, const SegmentWidths& widths, int segmentsBefore);

    /** Converts a level in 0..1 linear gain to a y inside the plotting area. */
    [[nodiscard]] static float levelToY(juce::Rectangle<float> plot, float level);

    /** The inverse of levelToY(), clamped to 0..1. */
    [[nodiscard]] static float yToLevel(juce::Rectangle<float> plot, float y);

    /** Where each of the seven handles currently sits, in component coordinates. */
    [[nodiscard]] std::array<juce::Point<float>, 7> handlePositions(juce::Rectangle<float> plot,
                                                                    const SegmentWidths& widths,
                                                                    const StageTimes& times) const;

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
                                  const SegmentWidths& widths, const StageTimes& times);

    /** Applies a vertical drag to a tension handle, or to the sustain level. */
    void dragVertically(const juce::MouseEvent& e, juce::Rectangle<float> plot, const StageTimes& times);

    void parameterValueChanged(int parameterIndex, float newValue) override;
    void parameterGestureChanged(int parameterIndex, bool gestureIsStarting) override;

    const AhdsrGraphConfig& config;

    std::array<juce::RangedAudioParameter*, ParamCount> parameters {};

    std::unique_ptr<ButtonIconComponent> viewModeButton;

    ViewMode viewMode = ViewMode::Absolute;

    // Absolute mode's scale. Empty until the user zooms, which is what "auto-fit until touched,
    // then pinned" means -- an empty optional is the auto-fit state, not an uninitialised one.
    std::optional<float> msPerPixel;

    // Absolute mode's left edge, in milliseconds along the (plateau-free) time ruler. Non-zero only
    // after a zoom that anchored somewhere other than the start.
    float viewStartMs = 0.0f;

    Handle grabbed = Handle::None;

    // The stage durations when the current drag began. Fit mode's rate-based horizontal drag is
    // measured against these rather than against the live values, so the rescale a drag causes
    // cannot feed back into the drag itself.
    StageTimes dragStartTimes;

    // The grabbed stage's width in pixels when the drag began, for the same reason.
    float dragStartStageWidth = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AhdsrGraphComponent)
};
