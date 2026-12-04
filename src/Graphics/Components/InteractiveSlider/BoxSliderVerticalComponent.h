/*
  ==============================================================================

    BoxSliderVerticalComponent.h
    Created: 1 Nov 2025 9:05:14pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <optional>

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Components/BoxSliderVerticalConfig.h"

#include "Graphics/Components/BaseInteractiveSliderComponent.h"
#include "Core/Parameters/EditableParameter.h"

#include "Graphics/Components/ParameterEditable.h"

//==============================================================================
/**
    A vertical box slider: a filled bar that grows upwards, with no text box and no thumb.

    Style and drag behaviour are both established in the constructor, so a caller supplies only a
    config key. Colours come from the config's roles and follow hover/press state automatically.

    The drag is driven by this class rather than by juce::Slider, so that the fine-adjust modifier
    is read live on every mouse event -- see mouseDrag().

    **It holds an editable pointer, and that pointer is for typed entry ONLY.** The distinction is
    the whole contract of setEditableParameter(): a right-click raises the parameter popup over this
    bar, and the popup reads and writes the editable directly. The **drag** path does not, and must
    not -- it belongs to whatever owns this slider, because an owner may transform between the value
    on screen and the value underneath. HarmonicEditor does exactly that: its slope control is a
    display transform, so a bar that wrote its own value would bypass the conversion and appear to
    work right up until the slope moved.

    Nothing here listens on that editable either. The owner already subscribes, and a second
    subscription would fight the transform rather than duplicate it harmlessly.
*/
class BoxSliderVerticalComponent  : public BaseInteractiveSliderComponent,
                                    public ParameterEditable
{
public:
    /**
        Resolves `key`'s config and configures the slider's style and drag mode.

        Holds the resolved config by reference for its whole lifetime, so it tracks a later style
        edit rather than snapshotting one. Throws if `key` was never registered.

        The 0..1 range is fixed here rather than left to the caller: every vertical box slider in
        the plugin is a normalised amount.
    */
    explicit BoxSliderVerticalComponent(ConfigKeys::BoxSliderVerticalType key);
    /**
        This widget's fixed size per axis, forwarded straight from its config.

        The config's two per-axis optionals are the single source of truth; there is deliberately
        no isResizable() field of its own for them to disagree with. LayoutParticipant derives
        isResizable() from these two, so nothing can answer it inconsistently.
    */
    [[nodiscard]] std::optional<int> getFixedWidth()  const override { return config.getFixedWidth();  }
    [[nodiscard]] std::optional<int> getFixedHeight() const override { return config.getFixedHeight(); }

    /**
        This slider's margin and padding keys, forwarded straight from its config.

        Same pure-forwarding shape as the fixed-size getters above. LayoutParticipant resolves them
        into the box model; this class only says which EdgeConfig entries to use.
    */
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey()  const override { return config.getMarginKey();  }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override { return config.getPaddingKey(); }

    /**
        Publishes the value this bar's typed entry edits. Null unsets it.

        **Entry only.** See the class block: this must never become a path that drives the value,
        and this class deliberately offers nothing that reads or writes one through it. Safe to
        leave unset -- a bar with no editable simply raises no popup, which is the normal state for
        a BoxSliderVerticalComponent used anywhere but the harmonic bank.

        **Borrowed, not owned.** The bank that wires a bar owns the editable, and must keep it alive
        for at least as long as the bar -- the popup this bar raises is destroyed with the bar and
        deregisters from the editable as it goes.

        @param parameterToEdit The editable, or nullptr to unset.
    */
    void setEditableParameter(EditableParameter* parameterToEdit)
    {
        editableParameter = parameterToEdit;
        invalidateAccessibilityHandler();
    }

    /** This bar and the value it edits, so ParameterEditable can raise the popup over it. */
    [[nodiscard]] juce::Component* asEditableComponent() override { return this; }
    [[nodiscard]] EditableParameter* getEditableParameter() override { return editableParameter; }

    /**
        No tempo: a harmonic volume or phase is a normalised amount, never a duration.

        A note value is refused on a unit that is not a duration regardless, so this being null
        costs nothing beyond making the reason explicit.
    */
    [[nodiscard]] const TempoSource* getEditableTempo() const override { return nullptr; }

    /**
        Calls onContextMenu or raises the parameter popup on a right-click, or begins tracking a drag.

        The popup check runs first and returns early, so a right-click never reaches
        juce::Slider::mouseDown -- which would otherwise fire onDragStart and open a host change
        gesture that no mouseUp closes.
    */
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;

    /** A slider over the bound parameter, or juce::Slider's own handler while none is bound. */
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;

    /** Moves the value one key step, as far as two drag pixels would or one whole interval, through onDragStart and onDragEnd. */
    bool adjust(int dx, int dy, bool fine) override;

    /** Raises the parameter popup, since a parameter has no click action of its own. */
    bool activate() override { return raiseParameterPopup(); }

    /** Does what a right click does: calls onContextMenu when set, else raises the parameter popup. */
    bool activateAlternative() override;

    /**
        When set, a right click and activateAlternative() call this instead of raising the parameter popup.

        For an owner whose context menu offers the popup as one of its entries, so typed entry stays reachable.
    */
    std::function<void()> onContextMenu;

    void paint (juce::Graphics&) override;

private:
    const BoxSliderVerticalConfig& config;

    // Null unless an owner published one, and owned by that owner rather than here. Read only by
    // ParameterEditable, never by the drag path -- see the class block for why that separation is
    // load-bearing rather than tidy.
    EditableParameter* editableParameter = nullptr;

    // Previous mouse position, so each drag event contributes only its own delta.
    juce::Point<float> lastDragPos;

    // The drag's accumulated position, 0..1, kept UNSNAPPED. Accumulating the snapped value
    // instead would stall a fine drag completely: every small delta would be rounded away before
    // it could add up to one step.
    double dragProportion = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BoxSliderVerticalComponent)
};
