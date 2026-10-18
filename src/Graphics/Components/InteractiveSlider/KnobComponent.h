/*
  ==============================================================================

    KnobComponent.h
    Created: 23 Aug 2026 12:52:19pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <optional>

#include "Core/Parameters/ApvtsEditableParameter.h"

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Components/KnobConfig.h"

#include "Graphics/Components/BaseInteractiveSliderComponent.h"
#include "Graphics/Components/ParameterEditable.h"

#include "Modulation/Modulatable.h"

//==============================================================================
/**
    A rotary control: a dial with a value arc around it, no text box and no thumb.

    General-purpose infrastructure rather than an envelope part -- every modulator, effect and
    mixer strip that needs a rotary control should use this one. Style comes entirely from the
    config key; only the parameter differs between two knobs sharing a key.

    It drives its parameter directly rather than through a JUCE attachment, the way
    TextLabelDraggableComponent does: dragging up raises the value, double-clicking resets it to
    the parameter's default, and holding Ctrl slows the drag. The mouse is unbound during a drag,
    so the pointer cannot run off the knob or hit a screen edge partway through.

    **It inherits juce::Slider for the family's hover/press tracking and layout contract, not for
    its value model.** juce::Slider's own value is never read or written here, and painting reads
    the parameter every time -- so there is one source of truth rather than two copies that could
    disagree. mouseDrag() deliberately does not chain to juce::Slider, which is what keeps the
    inherited value inert.

    A click that never moves is a no-op: it opens no host change gesture and leaves the parameter
    untouched. Only a drag or a double-click ever reports a gesture to the host.

    Deliberately not handled: the mouse wheel. juce::Slider's inherited wheel handling moves its
    own value, which nothing here reads, so scrolling a knob does nothing. The box sliders do
    respond to the wheel, so this is an inconsistency rather than a settled decision.
*/
class KnobComponent  : public BaseInteractiveSliderComponent,
                       public ParameterEditable,
                       public Modulatable,
                       private juce::AudioProcessorParameter::Listener
{
public:
    /**
        Resolves `key`'s config and binds to `parameter`.

        `parameter` is held by reference and must outlive this component; the config is held by
        reference too, so the knob tracks a later style edit rather than snapshotting one. Throws
        if `key` was never registered.

        Registers as a listener on `parameter`, so the dial follows changes made by the host, by a
        preset load, or by any other control bound to the same parameter.
    */
    KnobComponent(ConfigKeys::KnobType key, juce::RangedAudioParameter& parameter,
                  const TempoSource* tempo = nullptr);

    /**
        This widget, its parameter, and its tempo -- the three answers ParameterEditable needs to
        raise the popup over it.

        The tempo is nullable and defaulted, so only an owner whose parameter can take a note value
        has to supply one; the rest pass nothing and typed note values fall back to 120 BPM, which
        they would refuse anyway on a unit that is not a duration.
    */
    [[nodiscard]] juce::Component* asEditableComponent() override { return this; }

    /** This widget, so the modulation overlay can be measured over it. @see Modulatable */
    [[nodiscard]] juce::Component* asModulatableComponent() override { return this; }
    [[nodiscard]] EditableParameter* getEditableParameter() override { return &editable; }
    [[nodiscard]] const TempoSource* getEditableTempo() const override { return tempo; }

    /**
        Takes down any open popup, then deregisters from `parameter`.

        The popup lives in the ParameterEditable base, and a base is destroyed *after* the derived
        class's members -- so leaving it standing would leave it holding an `editable` that has
        already gone. Deregistering is required separately, since the parameter outlives this
        component.
    */
    ~KnobComponent() override;

    /**
        This widget's fixed size per axis, forwarded straight from its config.

        The config's two per-axis optionals are the single source of truth; there is deliberately
        no isResizable() field of its own for them to disagree with.
    */
    [[nodiscard]] std::optional<int> getFixedWidth()  const override { return config.getFixedWidth();  }
    [[nodiscard]] std::optional<int> getFixedHeight() const override { return config.getFixedHeight(); }

    /** This knob's margin and padding keys, forwarded straight from its config. */
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey()  const override { return config.getMarginKey();  }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override { return config.getPaddingKey(); }

    /**
        Raises the parameter popup on a right-click, or tracks the press state for the Select
        colour.

        The popup check runs first and returns early, so a right-click never reaches the drag
        bookkeeping. Otherwise it chains to the base, which is what keeps the press state correct.
        Deliberately does not open a host change gesture -- see mouseDrag(), which opens one only
        once the pointer actually moves.
    */
    void mouseDown(const juce::MouseEvent& e) override;

    /**
        Closes the change gesture a drag opened, and re-binds the mouse.

        Chains to the base first. Safe after a plain click, which never opened a gesture: the
        `dragging` guard is what keeps the begin/end calls matched, and an unmatched end is
        something JUCE asserts on in debug builds.
    */
    void mouseUp(const juce::MouseEvent& e) override;

    /**
        Applies a vertical drag to the parameter, in normalised 0..1 space, clamped to that range.

        The first call of a gesture is what opens the host change gesture and unbinds the mouse, so
        a press with no movement never starts one. Displacement is measured from the original
        mouse-down point rather than accumulated per event, which makes a drag idempotent in
        position: returning the pointer to where it started returns the value there too.

        Ctrl is read live on every event, so it can be pressed or released mid-drag.
    */
    void mouseDrag(const juce::MouseEvent& e) override;

    /** Resets the parameter to its default, as one complete host gesture. */
    void mouseDoubleClick(const juce::MouseEvent&) override;

    /** A slider reading and writing this knob's parameter. */
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;

    /** Moves the value one key step, as far as two drag pixels would or one whole interval, as one host gesture. */
    bool adjust(int dx, int dy, bool fine) override;

    /** Moves a modulation depth on this knob by one key step. @see Modulatable::nudgeModulationDepth */
    bool adjustModulation(int steps, bool fine) override;

    /** Whether a modulator is armed on this control. @see Modulatable::isArmedForModulation */
    [[nodiscard]] bool isModulationArmed() const override { return isArmedForModulation(); }

    /** Raises the parameter popup, since a parameter has no click action of its own. */
    bool activate() override { return raiseParameterPopup(); }

    /** Raises the parameter popup, as a right click does. */
    bool activateAlternative() override { return raiseParameterPopup(); }

    void paint (juce::Graphics&) override;

protected:
    /**
        An accent arc segment on the value track from the base to the reach, with a white dot at the live value.

        Drawn over the value arc rather than beside it, on the same radius: the excursion is a
        portion of the same sweep the value already occupies, and a second concentric ring would read
        as a second control.
    */
    void paintModulationOverlay(juce::Graphics& g, juce::Colour accent, juce::Colour marker,
                                float fromNorm, float toNorm, float liveNorm) override;

private:
    /**
        Where the track is drawn: its centre, its radius and its stroke.

        A struct from one helper rather than the same three lines in paint() and in the overlay,
        because a marker computed from a radius half a stroke off the arc it marks is exactly the
        kind of drift two copies produce.
    */
    struct TrackGeometry
    {
        juce::Point<float> centre;
        float radius = 0.0f;
        float thickness = 0.0f;
        float dialRadius = 0.0f;
    };

    /** The track's geometry for this knob's current bounds. */
    [[nodiscard]] TrackGeometry trackGeometry() const;

    /**
        Repaints so the dial follows a change made anywhere other than this widget.

        Called by JUCE on **whatever thread changed the parameter**, including the audio thread, so
        it must not repaint directly -- it hops to the message thread instead. Fires for this
        component's own drags too; the extra repaint is harmless.
    */
    void parameterValueChanged(int parameterIndex, float newValue) override;

    /** Required by the interface; this component draws no gesture state, so there is nothing to do. */
    void parameterGestureChanged(int parameterIndex, bool gestureIsStarting) override;

    /** The angle, clockwise from twelve o'clock, at which a normalised 0..1 value sits on the track. */
    [[nodiscard]] float angleForProportion(float proportion) const;

    const KnobConfig& config;

    juce::RangedAudioParameter& parameter;

    // Owned rather than borrowed, because nothing else could own it: the popup this knob raises
    // needs an EditableParameter, and this widget is the only thing whose lifetime matches the
    // binding. Declared after `parameter`, which it wraps.
    ApvtsEditableParameter editable;

    // Null for every knob whose parameter is not a duration. Only read when a note value is typed
    // into the popup this knob can raise.
    const TempoSource* tempo;

    // The parameter's normalised value when the current drag began. Only meaningful while
    // `dragging` -- the initialiser exists so the field is never indeterminate, not because 0 is a
    // meaningful starting value.
    float dragStartValue = 0.0f;

    bool dragging = false;

    // The input source driving the current drag, kept so the mouse can be re-bound when it ends.
    std::optional<juce::MouseInputSource> dragSource;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KnobComponent)
};
