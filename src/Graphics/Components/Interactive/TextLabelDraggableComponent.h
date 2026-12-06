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

#include "Core/Parameters/EditableParameter.h"

#include "Core/Util/Constants.h"

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Components/TextLabelDraggableConfig.h"

#include "Graphics/Components/BaseInteractiveComponent.h"
#include "Graphics/Components/TextBearing.h"
#include "Graphics/Components/ParameterEditable.h"

#include "Modulation/Modulatable.h"

//==============================================================================
/**
    A numeric readout that is edited by dragging it vertically, like a DAW's tuning field.

    It drives a parameter directly rather than through a JUCE attachment: dragging up raises the
    value, double-clicking resets it to the parameter's default, and holding Ctrl slows the drag.
    The mouse is unbound during a drag, so the pointer does not run off the label or hit a screen
    edge partway through.

    **It binds an EditableParameter, not a juce::RangedAudioParameter**, so the same field edits a
    host parameter and a domain-state entry without knowing which tier it is over. The owner supplies
    the adapter, which is the only place that knows -- and which the owner had to hold anyway for the
    popup this field raises.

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
                                     public Modulatable,
                                     public TextBearing,
                                     private EditableParameter::Listener
{
public:
    /**
        Resolves `key`'s style config and binds to `parameter`.

        `parameter` is held by reference and must outlive this component, which is what makes the
        adapter the owner's to keep rather than this widget's to build. Both configs are held by
        reference too. Throws if `key` was never registered.

        Also claims the inherited onClick as this class's gesture-end hook, so an owner must not
        reassign it, and subscribes to `parameter` so the display follows external changes.
    */
    TextLabelDraggableComponent(ConfigKeys::TextLabelDraggableType key, EditableParameter& parameter,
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
    [[nodiscard]] EditableParameter* getEditableParameter() override { return &parameter; }
    [[nodiscard]] const TempoSource* getEditableTempo() const override { return tempo; }

    /**
        Takes down any open popup, then deregisters from `parameter`.

        The popup lives in the ParameterEditable base, and a base is destroyed *after* the derived
        class's members -- so leaving it standing would leave it holding a parameter this widget has
        already stopped listening to. Deregistering is required separately, since the parameter
        outlives this component.
    */
    ~TextLabelDraggableComponent() override;

    /** The text this widget draws. @see TextBearing */
    [[nodiscard]] juce::String getDrawnText() const override;
    /** The font it draws with, at its resolved height. @see TextBearing */
    [[nodiscard]] juce::Font getDrawnFont() const override;
    /** The box its text is laid into. @see TextBearing */
    [[nodiscard]] juce::Rectangle<int> getTextBox() const override;
    /** The box its outline is drawn on, or empty for none. @see TextBearing */
    [[nodiscard]] juce::Rectangle<int> getOutlineBox() const override;
    /** Its config's outline width, or 0 for none. @see TextBearing */
    [[nodiscard]] float getOutlineThickness() const override;
    /** How its text sits in the text box. @see TextBearing */
    [[nodiscard]] juce::Justification getTextJustification() const override;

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

    /** A slider reading and writing this field's parameter. */
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;

    /** Always true: a field is a value that Page Down begins adjusting. */
    [[nodiscard]] bool canAdjust() const override { return true; }

    /** Moves the value one key step through the drag's own skew, or one whole interval, as one host gesture. */
    bool adjust(int dx, int dy, bool fine) override;

    /** Moves a modulation depth on this field by one key step. @see Modulatable::nudgeModulationDepth */
    bool adjustModulation(int steps, bool fine) override;

    /** Whether a modulator is armed on this control. @see Modulatable::isArmedForModulation */
    [[nodiscard]] bool isModulationArmed() const override { return isArmedForModulation(); }

    /** Raises the parameter popup, since a parameter has no click action of its own. */
    bool activate() override { return raiseParameterPopup(); }

    /** Raises the parameter popup, as a right click does. */
    bool activateAlternative() override { return raiseParameterPopup(); }

    /** Called on a single left click that neither moved the value nor began a modulation gesture; unset does nothing. */
    std::function<void()> onPlainClick;

protected:
    /**
        Claims the press for a modulation gesture, before the owner's own onMouseDown runs.

        The base's four mouse handlers are final, so this hangs off the descendant hook the base
        documents for exactly this rather than off an override.

        @param e the event that caused the press.
    */
    void pressBegan(const juce::MouseEvent& e) override;

    /**
        A thin accent track under the text from the base to the reach, with the white marker riding it.

        Under rather than behind: a tint across the whole field would fight the value text, which is
        the thing this widget exists to show.
    */
    void paintModulationOverlay(juce::Graphics& g, juce::Colour accent, juce::Colour marker,
                                float fromNorm, float toNorm, float liveNorm) override;

private:
    /**
        Repaints so the display follows a change made anywhere other than this widget.

        Always the message thread -- the adapter is what hops, so this can repaint directly. This
        widget's own writes do not arrive here, since an editable never echoes to the caller that
        wrote through it; mouseDrag() and mouseDoubleClick() repaint themselves instead.
    */
    void editableValueChanged() override;

    const TextLabelDraggableConfig& config;

    EditableParameter& parameter;

    // Null for every field whose parameter is not a duration, which is most of them. Only read when
    // a note value is typed into the popup this field can raise.
    const TempoSource* tempo;

    // The parameter's normalised value when the current drag began. Only meaningful while
    // `dragging` -- the initialiser exists so the field is never indeterminate, not because 0 is a
    // meaningful starting value.
    float dragStartValue = 0.0f;

    bool dragging = false;

    // Whether the current press was a single unmodified left click with no modulator armed, the only press onPlainClick answers.
    bool plainPress = false;

    // The input source driving the current drag, kept only so the gesture-end hook can re-bind the
    // mouse. It has to be stored rather than read from the event, because onClick is a plain
    // callback with no MouseEvent to take a source from.
    std::optional<juce::MouseInputSource> dragSource;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TextLabelDraggableComponent)
};
