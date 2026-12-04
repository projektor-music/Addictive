/*
  ==============================================================================

    CurveEditorComponent.h
    Created: 6 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <array>
#include <optional>

#include "Core/Parameters/DomainStateEditableParameter.h"
#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/DomainStateWatcher.h"

#include "Core/Curve/DrawableCurve.h"
#include "Graphics/Configs/Components/CurveEditorConfig.h"

#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Components/Interactive/ButtonTextComponent.h"
#include "Graphics/Components/Interactive/TextLabelDraggableComponent.h"
#include "Graphics/Configs/ConfigKeys.h"

#include <memory>
#include <vector>

//==============================================================================
/**
    One drawable curve, drawn and edited directly.

    **The shared half of what was the remap insert's editor.** It knows a curve, a plotting area and
    a set of gestures, and deliberately nothing about what either axis MEANS -- a section whose axis
    is more than 0..1 supplies that by overriding the two reference-line hooks, which is what lets
    this class sit in Graphics/ without depending on a generator.

    **The Y axis is the raw curve value, 0..1, and it is deliberately NOT labelled.** A curve can
    feed several targets whose neutral values differ, so there is no single unit to put on the axis.
    What an editor draws instead is a reference line wherever its own consumer says one is worth
    marking.

    **Everything is sampled from DrawableCurve::valueAt() and nothing else.** Not a Bezier, not a
    polyline through some other function that resembles it. That class exists precisely so the drawn
    line and the applied values cannot disagree, and a second implementation here would defeat it
    even if it looked right on the day it was written.

    **The bend gesture is AhdsrGraphComponent's, called rather than reproduced.** Two different feels
    for one shared piece of arithmetic would be a defect, so the response curve, its inverse and the
    anchored drag mapping are that component's own public statics.

    **The grid is optional and arrives as one struct or not at all.** An editor given a GridBinding
    draws a snap grid, snaps its drags to it, and reserves the config's strip height above the
    plotting area for the three controls that drive it. One without draws none of that and reserves
    nothing.

    Interaction, following the plugin's existing modifier ruleset rather than inventing one:

    - Drag a control point to move it. It clamps between its neighbours; an endpoint moves
      vertically only.
    - Drag between two points to bend that segment.
    - Double-click empty space to add a point; right-click a point to remove it. The two endpoints
      refuse removal, because they are what pin the axis to 0 and 1.
    - Ctrl refines a bend drag, through the plugin-wide `Constants::ctrlFineDragRatio`.
    - Alt inverts the snap toggle for as long as it is held, in either direction.

    Threading: message thread only. It polls its entries' version counters through DomainStateWatcher
    rather than being pushed to, so a preset load or a modulator writing the same entry redraws it
    without either of them knowing this exists.

    Ownership & lifetime: holds the registry and the watcher by reference and must not outlive
    either. It unwatches in its destructor, which is required -- the watcher stores a bare owner
    pointer.
*/
class CurveEditorComponent  : public BaseComponent
{
public:
    /**
        The three entries a grid needs, supplied together because an editor holding one of them and
        not the others can neither draw nor snap correctly.

        A struct rather than three parameters so the no-grid case is one std::nullopt rather than
        three invalid handles, which would be indistinguishable from a resolve that failed.
    */
    struct GridBinding
    {
        DomainStateRegistry::Handle divisionsX;
        DomainStateRegistry::Handle divisionsY;
        DomainStateRegistry::Handle snapEnabled;
    };

    /**
        One curve entry, drawn and edited directly.

        @param key         which CurveEditor style to draw with.
        @param domainState the registry holding the curve. Must outlive this component.
        @param watcher     polls the entries' versions so an edit from elsewhere redraws. Must
                           outlive this component.
        @param curveEntry  the curve entry this edits. An invalid handle draws an empty box.
        @param grid        the entries backing the grid controls, or std::nullopt for an editor with
                           no grid, no snapping and no control strip.
    */
    CurveEditorComponent(ConfigKeys::CurveEditorType key, DomainStateRegistry& domainState,
                         DomainStateWatcher& watcher, DomainStateRegistry::Handle curveEntry,
                         std::optional<GridBinding> grid = std::nullopt);

    /** Unwatches; required, because the watcher holds a bare pointer to this. */
    ~CurveEditorComponent() override;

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

    /**
        `value` snapped to the nearest of `divisions` equal steps across 0..1.

        A division count below 1 returns `value` unchanged, which is what makes "no grid" and "a grid
        of one" the same thing rather than a special case at every call site.

        @param value     a curve position or value, 0..1.
        @param divisions how many equal steps span the axis.
    */
    [[nodiscard]] static float snapToDivisions(float value, int divisions);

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

    /** One navigation sub-item per control point, in the curve's order. */
    [[nodiscard]] int getNavigationSubItemCount() const override { return curve.getPointCount(); }

    /** Point `index`'s grab square, in this component's coordinates. */
    [[nodiscard]] juce::Rectangle<int> getNavigationSubItemBounds(int index) const override;

    /** Moves point `index` one key step on each axis, one grid division when snapping; false when no axis is pressed. */
    bool adjustNavigationSubItem(int index, int dx, int dy, bool fine) override;

    /** The point the last press grabbed, or -1. */
    [[nodiscard]] int getLastInteractedSubItem() const override { return lastGrabbedPoint; }

    /** Applies the drag to whichever handle was grabbed, or does nothing if none was. */
    void mouseDrag(const juce::MouseEvent& e) override;

    /** Ends the gesture, so the next bend drag re-anchors rather than continuing this one. */
    void mouseUp(const juce::MouseEvent& e) override;

    /** Adds a control point at the clicked position, unless the curve is already full. */
    void mouseDoubleClick(const juce::MouseEvent& e) override;

    /** Lays the three grid controls across the strip; does nothing on an editor with no grid. */
    void resized() override;

    /** The grid strip's three columns -- divisions X, divisions Y, snap -- label band included, in local coordinates; all empty without a grid. */
    [[nodiscard]] std::array<juce::Rectangle<int>, 3> getGridColumns() const;

    /**
        The band the curve is drawn in: the content bounds, starting one top padding below the grid
        strip's bottom.

        Every mapping between a pixel and a curve value goes through this rather than through
        getContentBounds(), so reserving the strip cannot move the picture and the hit testing apart.
    */
    [[nodiscard]] juce::Rectangle<int> getPlotBounds() const;

    /** Draws a vertical playhead at curve position `position` (0..1), or none when negative; repaints only on a change. */
    void setPlayhead(float position);

    /** Forwards the config's margin and padding keys. */
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey()  const override { return config.getMarginKey();  }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override { return config.getPaddingKey(); }

protected:
    /**
        Extra vertical reference lines this editor draws, as curve positions in 0..1.

        Empty here: a plain curve editor has only its snap grid. A subclass whose axis means
        something -- the remap insert's logarithmic harmonic axis -- appends the positions that make
        it readable. Called on every paint, into a member vector that is cleared rather than
        reallocated.

        @param positions appended to, never cleared by the implementer.
    */
    virtual void appendReferencePositions(std::vector<float>& positions) const;

    /**
        Extra horizontal reference lines this editor draws, as curve values in 0..1.

        Empty here, for the same reason. The remap insert appends its three targets' neutral levels,
        which is what lets a user aiming for neutral see where it is.

        @param values appended to, never cleared by the implementer.
    */
    virtual void appendReferenceValues(std::vector<float>& values) const;

private:
    // The playhead setPlayhead() last received, negative for none.
    float playhead = -1.0f;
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

    /**
        The band the three grid controls are laid out in, empty without a grid.

        It sits ABOVE the padding, at the border box's top, and the plot sits below it -- the two are
        not carved from one rectangle, so neither can be derived by subtracting the other.
    */
    [[nodiscard]] juce::Rectangle<int> getGridStripBounds() const;

    /** The padding's top inset alone, which is what separates the grid strip from the plot. */
    [[nodiscard]] int topPaddingOf() const;

    /** Whether a drag should snap right now, which Alt inverts for as long as it is held. */
    [[nodiscard]] bool isSnapping() const;

    /** Reseeds the toggle's state and its On/Off text from the entry. What its watch and its own click fire. */
    void refreshSnapToggle();

    /** How many equal steps `axis` is divided into, read live out of domain state. 0 without a grid. */
    [[nodiscard]] int divisionsFor(DomainStateRegistry::Handle axis) const;

    /** Where point `index` is drawn, in this component's coordinates. */
    [[nodiscard]] juce::Point<float> pointCentre(int index) const;

    /** Where segment `index`'s bend handle is drawn: the curve's own height at the segment's middle. */
    [[nodiscard]] juce::Point<float> bendCentre(int index) const;

    /** The control point within the grab radius of `position`, or -1. */
    [[nodiscard]] int pointAt(juce::Point<float> position) const;

    /** The segment whose bend handle is within the grab radius of `position`, or -1. */
    [[nodiscard]] int bendAt(juce::Point<float> position) const;

    /** `curvePoint` rounded onto the grid on each axis independently, or unchanged when not snapping. */
    [[nodiscard]] juce::Point<float> snapped(juce::Point<float> curvePoint) const;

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

    // One optional rather than three handles, so "no grid" is a single state this class can test
    // once instead of three that could disagree.
    std::optional<GridBinding> grid;

    // The strip's three controls, built only for an editor that was given a grid. Each adapter is
    // declared before the widget that borrows it, so reverse-declaration-order destruction takes the
    // widget and its popup down first.
    std::unique_ptr<DomainStateEditableParameter> divisionsXEditable;
    std::unique_ptr<DomainStateEditableParameter> divisionsYEditable;
    std::unique_ptr<TextLabelDraggableComponent> divisionsXField;
    std::unique_ptr<TextLabelDraggableComponent> divisionsYField;
    std::unique_ptr<ButtonTextComponent> snapToggle;

    // Built inside the same grid branch the three controls are, so an editor with no grid binding
    // has no labels to lay out rather than three empty ones sitting at zero size.
    std::unique_ptr<TextLabelStaticComponent> divisionsXLabel;
    std::unique_ptr<TextLabelStaticComponent> divisionsYLabel;
    std::unique_ptr<TextLabelStaticComponent> snapLabel;

    // Refilled on every paint rather than rebuilt, so a subclass appending to them costs no
    // allocation once the first paint has sized them.
    mutable std::vector<float> referencePositions;
    mutable std::vector<float> referenceValues;

    // The working copy. Held rather than read per paint because a paint would otherwise repeat the
    // load's repair pass on every frame, and because a drag has to be able to move a point before
    // anything has been written back.
    DrawableCurve curve;

    Grab grabbed = Grab::None;
    int grabbedIndex = -1;

    // The point the last press grabbed, so a key continues from it.
    int lastGrabbedPoint = -1;

    // A bend drag is RELATIVE where a point drag is positional, so it needs an anchor -- see
    // shapeForBendDrag(). Re-taken on the Ctrl transition as well as at the start of the gesture,
    // or the handle would jump the instant the modifier moved.
    bool bendAnchored = false;
    bool bendFine = false;
    float bendAnchorCursor = 0.0f;
    float bendAnchorValue = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CurveEditorComponent)
};
