/*
  ==============================================================================

    Modulatable.h
    Created: 13 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Modulation/ModulationTargets.h"
#include "Modulation/ModulationUiState.h"

//==============================================================================
/**
    What a control implements to be a modulation target: one gesture, one display, one wiring call.

    The same shape as ParameterEditable and for the same stated reason -- each widget wiring the arc
    and the armed drag itself is the smallest diff today and one more copy of the duplication those
    widgets already carry.

    **It lives in `Modulation/` rather than in `Graphics/`, and a widget depending on it is not a
    layering violation.** `Modulation/` sits beside the three section folders and looks like one, but
    it is shared infrastructure present in every plugin target and never carved out alone -- so a
    widget may depend on it exactly the way it already depends on `Core/`. Putting it in `Graphics/`
    would have been the alternative, and it loses: the mixin names `ModTarget` and the router, which
    would then be reachable from the widget library and would make `Graphics/` un-carvable instead.

    **A widget that is never wired behaves exactly as it does today.** wireModulation() is opt-in,
    and until it is called every handler here declines, so adding the mixin to a family changes
    nothing on its own.

    The three gestures, in the order mouseDown resolves them:

    - **Armed drag** -- a modulator is armed, so a plain drag assigns it and sets the depth.
    - **Shift drag** -- adjusts the FOCUSED modulator's own entry on this control, and does nothing
      when it has none. Shift never creates and never removes.
    - **Alt**, held during either, makes the assignment bipolar.

    A Shift drag with nothing to adjust still CONSUMES the gesture rather than falling through to a
    value drag: Shift belongs to modulation on a parameter control, and a modifier that silently
    changed the value when the focused modulator happened to be absent would be the worst of both.

    Plain drags, Ctrl-fine and the right-click popup are untouched.

    Threading: message thread only.

    Ownership & lifetime: holds the state by pointer and registers a listener and a tick on it, both
    of which are dropped in the destructor. The state must outlive every widget wired to it.
*/
class Modulatable  : private ModulationUiState::Listener
{
public:
    Modulatable();

    /** Drops this widget's listener and its tick, both of which outlive it otherwise. */
    ~Modulatable() override;

    /**
        Makes this widget a modulation target.

        Calling it twice repoints the widget at the new target rather than registering a second time,
        so a caller rebuilding a face may wire unconditionally.

        @param state  the editor's modulation state. Must outlive this widget.
        @param target which value this widget edits. ModTarget::None unwires it.
    */
    void wireModulation(ModulationUiState& state, ModTarget target);

    /** This widget as a component, so the overlay can be measured. Every implementer returns `this`. */
    [[nodiscard]] virtual juce::Component* asModulatableComponent() = 0;

    /** Which value this widget edits, or None while it is unwired. */
    [[nodiscard]] ModTarget getModulationTarget() const noexcept { return target; }

    /**
        The state this widget was wired to, or nullptr while it is unwired.

        Public because the parameter popup this widget raises needs it, and the raise lives in the
        OTHER mixin: ParameterEditable has no route to this one except through the widget both are
        on. A caller must not hold it past this widget's life.
    */
    [[nodiscard]] ModulationUiState* getModulationState() const noexcept { return state; }

    /** Whether a modulator is armed while this widget is wired, so a key step assigns it as an armed drag does. */
    [[nodiscard]] bool isArmedForModulation() const noexcept
    {
        return state != nullptr && target != ModTarget::None && state->getArmed() != ModulationSourceId::None;
    }

    /**
        Moves a modulation depth on this target by `steps` key presses of `pixelsPerStep` drag pixels each,
        exactly as a drag would: the armed modulator's entry, created on the first press, else the
        focused modulator's existing entry, else nothing.

        Returns false only when this control is not wired for modulation; a press with nothing to move is
        consumed, matching the Shift drag.
    */
    bool nudgeModulationDepth(int steps, float pixelsPerStep);

protected:
    /**
        Call from mouseDown, after handleParameterPopupClick.

        @param e the event being handled.
        @returns true when the press began a modulation gesture and the caller must not also start a
                 value drag.
    */
    bool handleModulationMouseDown(const juce::MouseEvent& e);

    /**
        Call from mouseDrag.

        @param e the event being handled.
        @returns true when the drag was a modulation gesture and the caller must not move the value.
    */
    bool handleModulationMouseDrag(const juce::MouseEvent& e);

    /**
        Ends the gesture, whether or not one was running.

        Takes no event, unlike its two siblings: nothing about ending a gesture depends on where the
        pointer was, and one of the three call sites -- the value field's, which hangs off a plain
        click callback -- has no MouseEvent to hand it.
    */
    void handleModulationMouseUp();

    /** The opacity every family draws the focused modulator's accent band at. */
    static constexpr float bandOpacity = 0.75f;

    /** Call last from paint. Draws nothing when unwired or when the focused modulator has no entry here. */
    void paintModulation(juce::Graphics& g);

    /**
        Draws this family's own excursion display.

        Called only when there is something to draw, so an implementer needs no emptiness check.

        **The pair is the two ends of a band, not a start and a reach.** A bipolar assignment's band
        is centred on the base and a unipolar one starts at it, and which of the two an implementer
        was given is deliberately not visible here -- both are drawn the same way, from the lower end
        to the higher.

        @param g         the context, already clipped to this widget.
        @param accent    the focused modulator's type accent, for the band at bandOpacity.
        @param marker    the live position's colour, the palette's white.
        @param fromNorm  one end of the band the modulation covers, 0..1.
        @param toNorm    the other end, 0..1, which may sit either side of fromNorm.
        @param liveNorm  the current modulated value, 0..1, for the marker.
    */
    virtual void paintModulationOverlay(juce::Graphics& g, juce::Colour accent, juce::Colour marker,
                                        float fromNorm, float toNorm, float liveNorm) = 0;

private:
    /** What the press began, and so what a drag and a release mean. */
    enum class Gesture
    {
        None,       // No modulation gesture; the widget's own drag owns the pointer
        Assign,     // Armed: a drag sets the armed modulator's depth on this target
        Adjust,     // Shift: a drag moves the focused modulator's existing depth
        Inert       // Shift with nothing to adjust: the gesture is consumed and does nothing
    };

    /** Repaints when the focus moves, since the overlay shows the focused modulator's entry. */
    void modulationFocusChanged() override;

    /** Repaints while this target is driven. What the tick fires. */
    void refreshLiveMarker();

    /** Writes the gesture's depth through the router. @param e the drag event being applied. */
    void applyDrag(const juce::MouseEvent& e);

    // Null until wireModulation() is called, which is what makes every handler here decline on an
    // unwired widget rather than needing a separate flag.
    ModulationUiState* state = nullptr;

    ModTarget target = ModTarget::None;

    Gesture gesture = Gesture::None;

    // Which modulator this gesture writes. Captured at mouse-down rather than read per event, so
    // disarming mid-drag cannot retarget a drag already in progress.
    ModulationSourceId gestureSource = ModulationSourceId::None;

    // The depth the gesture started from: zero for a new assignment, the existing depth for an
    // adjustment. Only meaningful while `gesture` is Assign or Adjust.
    float gestureStartDepth = 0.0f;

    // Whether the live marker had something to draw at the last tick, so a control that is not
    // driven costs one comparison per tick rather than a repaint.
    bool markerWasVisible = false;
};
