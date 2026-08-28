/*
  ==============================================================================

    TextLabelDraggableComponent.h
    Created: 11 Jun 2026 10:12:39pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <optional>

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"

#include "Core/Parameters/ApvtsEditableParameter.h"

#include "Core/Util/Constants.h"

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Components/TextLabelDraggableConfig.h"

#include "Graphics/Components/BaseInteractiveComponent.h"
#include "Graphics/Components/ParameterEditable.h"

//==============================================================================
/**
    A numeric readout that is edited by dragging it vertically, like a DAW's tuning field.

    It drives a parameter directly rather than through a JUCE attachment: dragging up raises the
    value, double-clicking resets it to the parameter's default, and holding Ctrl slows the drag.
    The mouse is unbound during a drag, so the pointer does not run off the label or hit a screen
    edge partway through.

    None of the four base mouse handlers are overridden -- they are final, and their behaviour is
    already what this class wants. The gesture lives entirely in mouseDrag(), which reads the
    mouse-down position back off the event rather than capturing one, and in mouseDoubleClick(),
    which the base does not touch. The end of the gesture hangs off the inherited onClick.

    A click that never moves is a no-op: it opens no host change gesture and leaves the parameter
    untouched. Only a drag or a double-click ever reports a gesture to the host.

    A useful consequence: the base's own press tracking is true for exactly the mouse-down to
    mouse-up span, which is exactly the drag's duration, so "actively dragging" renders as the
    Select colour with no extra bookkeeping here.
*/
class TextLabelDraggableComponent  : public BaseInteractiveComponent,
                                     public ParameterEditable,
                                     private juce::AudioProcessorParameter::Listener
{
public:
    /**
        Resolves `key`'s style config and binds to `parameter`.

        `parameter` is held by reference and must outlive this component. Both configs are held by
        reference too. Throws if `key` was never registered.

        Also claims the inherited onClick as this class's gesture-end hook, so an owner must not
        reassign it, and registers as a listener on `parameter` so the display follows external
        changes.
    */
    TextLabelDraggableComponent(ConfigKeys::TextLabelDraggableType key, juce::RangedAudioParameter& parameter,
                                const TempoSource* tempo = nullptr);

    /**
        This widget, its parameter, and its tempo -- the three answers ParameterEditable needs to
        raise the popup over it.

        The tempo is nullable and defaulted, so only an owner whose parameter can take a note value
        has to supply one; the rest pass nothing and typed note values fall back to 120 BPM, which
        they would refuse anyway on a unit that is not a duration.
    */
    [[nodiscard]] juce::Component* asEditableComponent() override { return this; }
    [[nodiscard]] EditableParameter* getEditableParameter() override { return &editable; }
    [[nodiscard]] const TempoSource* getEditableTempo() const override { return tempo; }

    /**
        Takes down any open popup, then deregisters from `parameter`.

        The popup lives in the ParameterEditable base, and a base is destroyed *after* the derived
        class's members -- so leaving it standing would leave it holding an `editable` that has
        already gone. Deregistering is required separately, since the parameter outlives this
        component.
    */
    ~TextLabelDraggableComponent() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    /** Forwards the config's margin key, so the field paints inside it rather than edge-to-edge. */
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey() const override { return config.getMarginKey(); }

    /**
        Applies a vertical drag to the parameter, in normalised 0..1 space, clamped to that range.

        The first call of a gesture is what opens the host change gesture and unbinds the mouse --
        so a press with no movement never starts one. Displacement is measured from the original
        mouse-down point rather than accumulated per event, which means a drag is idempotent in
        position: returning the pointer to where it started returns the value there too.

        Ctrl is read live on every event, so it can be pressed or released mid-drag.
    */
    void mouseDrag(const juce::MouseEvent& e) override;

    /** Resets the parameter to its default, as one complete host gesture. */
    void mouseDoubleClick(const juce::MouseEvent&) override;

private:
    /**
        Repaints so the display follows a change made anywhere other than this widget.

        Called by JUCE on **whatever thread changed the parameter**, including the audio thread, so
        it must not repaint directly -- it hops to the message thread instead. Fires for this
        component's own drags too; the extra repaint is harmless.
    */
    void parameterValueChanged(int parameterIndex, float newValue) override;

    /** Required by the interface; this component draws no gesture state, so there is nothing to do. */
    void parameterGestureChanged(int parameterIndex, bool gestureIsStarting) override;

    const TextLabelDraggableConfig& config;

    juce::RangedAudioParameter& parameter;

    // Owned rather than borrowed, because nothing else could own it: the popup this field raises
    // needs an EditableParameter, and this widget is the only thing whose lifetime matches the
    // binding. Declared after `parameter`, which it wraps.
    ApvtsEditableParameter editable;

    // Null for every field whose parameter is not a duration, which is most of them. Only read when
    // a note value is typed into the popup this field can raise.
    const TempoSource* tempo;

    // The parameter's normalised value when the current drag began. Only meaningful while
    // `dragging` -- the initialiser exists so the field is never indeterminate, not because 0 is a
    // meaningful starting value.
    float dragStartValue = 0.0f;

    bool dragging = false;

    // The input source driving the current drag, kept only so the gesture-end hook can re-bind the
    // mouse. It has to be stored rather than read from the event, because onClick is a plain
    // callback with no MouseEvent to take a source from.
    std::optional<juce::MouseInputSource> dragSource;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TextLabelDraggableComponent)
};
