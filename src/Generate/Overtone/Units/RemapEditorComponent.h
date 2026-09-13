/*
  ==============================================================================

    RemapEditorComponent.h
    Created: 6 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <optional>

#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/DomainStateWatcher.h"

#include "Core/Curve/DrawableCurve.h"
#include "Graphics/Configs/Components/CurveEditorConfig.h"

#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Configs/ConfigKeys.h"

//==============================================================================
/**
    One insert block's remap curve, drawn and edited directly.

    **It exists because the compact slot face cannot hold it.** At 182 px a 512-harmonic axis gets
    0.36 px per harmonic; in a floating window the same curve gets a usable width. That is the whole
    reason the floating-window layer was built before this.

    **The X axis is the harmonic axis, logarithmically.** Harmonics 1..22 occupy the left half, so
    the low partials that carry the timbre have room to draw in. The mapping itself belongs to
    RemapInsert, not here -- the editor asks for it rather than defining a second copy, because a
    picture drawn on a different axis from the one the sound uses is worse than no picture.

    **The Y axis is the raw curve value, 0..1, and it is deliberately NOT labelled per target.** One
    curve feeds three targets whose neutral values differ -- volume at 1, phase at 0, ratio at 0.5 --
    so there is no single unit to put on the axis. What the editor draws instead is a line at each of
    those three levels, so a user aiming for neutral on the target they are driving can see where it
    is.

    **Everything is sampled from DrawableCurve::valueAt() and nothing else.** Not a Bezier, not a
    polyline through some other function that resembles it. That class exists precisely so the drawn
    line and the applied values cannot disagree, and a second implementation here would defeat it
    even if it looked right on the day it was written.

    **The bend gesture is AhdsrGraphComponent's, called rather than reproduced.** Two different feels
    for one shared piece of arithmetic would be a defect, so the response curve, its inverse and the
    anchored drag mapping are that component's own public statics.

    Interaction, following the plugin's existing modifier ruleset rather than inventing one:

    - Drag a control point to move it. It clamps between its neighbours; an endpoint moves
      vertically only.
    - Drag between two points to bend that segment.
    - Double-click empty space to add a point; right-click a point to remove it. The two endpoints
      refuse removal, because they are what pin the axis to 0 and 1.
    - Ctrl refines a bend drag, through the plugin-wide `Constants::ctrlFineDragRatio`.

    Threading: message thread only. It polls its entry's version counter through DomainStateWatcher
    rather than being pushed to, so a preset load or a modulator writing the same entry redraws it
    without either of them knowing this exists.

    Ownership & lifetime: holds the registry and the watcher by reference and must not outlive
    either. It unwatches in its destructor, which is required -- the watcher stores a bare owner
    pointer.
*/
class RemapEditorComponent  : public BaseComponent
{
public:
    /**
        Resolves `key`'s config and `block`'s curve entry, and starts watching that entry.

        @param key         which CurveEditor style to draw with.
        @param domainState the registry holding the curve. Must outlive this component.
        @param watcher     polls the entry's version so an edit from elsewhere redraws. Must outlive
                           this component.
        @param block       the 0-based insert block whose curve this edits.
    */
    RemapEditorComponent(ConfigKeys::CurveEditorType key, DomainStateRegistry& domainState,
                         DomainStateWatcher& watcher, int block);

    /** Unwatches; required, because the watcher holds a bare pointer to this. */
    ~RemapEditorComponent() override;

    /**
        The shape a bend drag produces, given where the pointer is relative to where it was anchored.

        Calls AhdsrGraphComponent's own three statics in its own order, so the two gestures cannot
        feel different. Pure and static so a test can assert exactly that without a mouse.

        @param cursor       the pointer's height within the segment, 0..1, already normalised so 0
                            is the segment's start level and 1 is its end level.
        @param anchorCursor that same height when the anchor was taken.
        @param anchorValue  the drag progression when the anchor was taken.
        @param fine         whether Ctrl is held, which moves the handle less than the pointer.
    */
    [[nodiscard]] static float shapeForBendDrag(float cursor, float anchorCursor, float anchorValue,
                                                bool fine);

    /**
        The drag progression a stored shape corresponds to -- what an anchor is taken as.

        The inverse of shapeForBendDrag()'s last two steps, so grabbing a bend handle does not snap
        the curve to the cursor.

        @param shape an EnvelopeCurve shape.
    */
    [[nodiscard]] static float bendAnchorFor(float shape);

    /**
        Where on the plotting area's width the curve position `position` falls, as a 0..1 fraction.

        The identity, and stated as a function anyway because the Y axis is not: keeping both
        mappings named makes it obvious which one flips and which does not.

        @param position a curve position, 0..1.
    */
    [[nodiscard]] static float positionToFraction(float position) { return position; }

    /**
        Where on the plotting area's height the curve value `value` falls, as a 0..1 fraction
        measured from the TOP.

        Flipped, because a curve value of 1 is drawn at the top of the box and screen y grows
        downward.

        @param value a curve value, 0..1.
    */
    [[nodiscard]] static float valueToFraction(float value) { return 1.0f - value; }

    /** The curve as it currently stands, for a test or a sibling view. A copy, not a reference. */
    [[nodiscard]] DrawableCurve getCurve() const { return curve; }

    void paint(juce::Graphics&) override;

    /**
        Grabs the nearest handle within the config's grab radius, or removes a point on a
        right-click.

        Control points are hit-tested before bend handles: a bend handle sits on the line between
        two points and can overlap one on a short segment, and the point is the primary control.
    */
    void mouseDown(const juce::MouseEvent& e) override;

    /** Applies the drag to whichever handle was grabbed, or does nothing if none was. */
    void mouseDrag(const juce::MouseEvent& e) override;

    /** Ends the gesture, so the next bend drag re-anchors rather than continuing this one. */
    void mouseUp(const juce::MouseEvent& e) override;

    /** Adds a control point at the clicked position, unless the curve is already full. */
    void mouseDoubleClick(const juce::MouseEvent& e) override;

    /** Forwards the config's margin and padding keys. */
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey()  const override { return config.getMarginKey();  }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override { return config.getPaddingKey(); }

private:
    /** What a press grabbed: one of the control points, one of the segments, or nothing. */
    enum class Grab
    {
        None,
        Point,
        Bend
    };

    /** The base colour of a role, for a component with no hover or press state of its own. */
    [[nodiscard]] static juce::Colour colour(ConfigKeys::StateColorType key);

    /** Re-reads the curve out of domain state and repaints. What the watch fires. */
    void reloadFromState();

    /** Writes the working curve back to domain state. Every gesture ends in this. */
    void pushToState();

    /** Where point `index` is drawn, in this component's coordinates. */
    [[nodiscard]] juce::Point<float> pointCentre(int index) const;

    /** Where segment `index`'s bend handle is drawn: the curve's own height at the segment's middle. */
    [[nodiscard]] juce::Point<float> bendCentre(int index) const;

    /** The control point within the grab radius of `position`, or -1. */
    [[nodiscard]] int pointAt(juce::Point<float> position) const;

    /** The segment whose bend handle is within the grab radius of `position`, or -1. */
    [[nodiscard]] int bendAt(juce::Point<float> position) const;

    /** A component-space position as a (curve position, curve value) pair, both clamped to 0..1. */
    [[nodiscard]] juce::Point<float> toCurveSpace(juce::Point<float> position) const;

    /** Applies one step of a bend drag to the grabbed segment. */
    void dragBend(juce::Point<float> position);

    // Held by reference so a later style edit is tracked rather than snapshotted, the same way every
    // other configured component holds its config.
    const CurveEditorConfig& config;

    DomainStateRegistry& domainState;
    DomainStateWatcher& watcher;

    DomainStateRegistry::Handle curveHandle;

    // The working copy. Held rather than read per paint because a paint would otherwise repeat the
    // load's repair pass on every frame, and because a drag has to be able to move a point before
    // anything has been written back.
    DrawableCurve curve;

    Grab grabbed = Grab::None;
    int grabbedIndex = -1;

    // A bend drag is RELATIVE where a point drag is positional, so it needs an anchor -- see
    // shapeForBendDrag(). Re-taken on the Ctrl transition as well as at the start of the gesture,
    // or the handle would jump the instant the modifier moved.
    bool bendAnchored = false;
    bool bendFine = false;
    float bendAnchorCursor = 0.0f;
    float bendAnchorValue = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RemapEditorComponent)
};
