/*
  ==============================================================================

    BaseInteractiveSliderComponent.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <optional>

#include "Graphics/Components/LayoutParticipant.h"
#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Shared/StateColorConfig.h"
#include "Graphics/Navigation/Navigable.h"

//==============================================================================
/**
    Sibling of BaseInteractiveComponent for the same interactive family, for components that need
    real juce::Slider API -- onValueChange, onDragStart/onDragEnd, getValue/setValue,
    setDoubleClickReturnValue -- rather than plain juce::Component.

    It stands outside the BaseComponent hierarchy because C++ forces it to, not by choice. JUCE
    declares Component as a plain base in Slider rather than a virtual one (verified against the
    pinned JUCE source, 2026-07-05), so a class inheriting both a Component-rooted base and
    juce::Slider would carry two ambiguous Component subobjects. The same diamond applies to
    juce::Viewport. This class therefore duplicates a few lines of hover/press tracking rather than
    inheriting them, and shares the colour resolution that actually matters through
    StateColorConfig::getColor(), a value-object method tied to neither branch's inheritance.

    The layout contract is no longer among what has to be duplicated. LayoutParticipant carries it
    without deriving juce::Component, so this class inherits the same definition BaseComponent does
    -- one shared box model rather than a per-family copy kept in step by hand.

    mouseDown and mouseUp are deliberately not final: the concrete box sliders override both to add
    drag-start capture and value updates, chaining to this class's implementation first. An
    override that forgets to chain loses the press state and therefore the Select colour.
    mouseEnter/mouseExit need no override anywhere, so they stay final.

    Every slider is an adjustable navigation leaf, and wants keyboard focus so navigation can select it.
*/
class BaseInteractiveSliderComponent  : public juce::Slider, public LayoutParticipant, public Navigable
{
public:
    BaseInteractiveSliderComponent();
    ~BaseInteractiveSliderComponent() override;

    /** This slider as a juce::Component, for LayoutParticipant's box maths. */
    [[nodiscard]] juce::Component&       asComponent()       override { return *this; }
    [[nodiscard]] const juce::Component& asComponent() const override { return *this; }

    /** This slider as a navigable. */
    [[nodiscard]] juce::Component& asNavigableComponent() override { return *this; }
    [[nodiscard]] Role getNavigationRole() const override { return Role::Leaf; }
    [[nodiscard]] bool canAdjust() const override { return true; }

    /** Declines every key, so juce::Slider's own arrow handling never runs and navigation keys reach the editor. */
    bool keyPressed(const juce::KeyPress&) override { return false; }

    void mouseDown  (const juce::MouseEvent&) override;
    void mouseUp    (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override final;
    void mouseExit  (const juce::MouseEvent&) override final;

protected:
    /**
        The interaction state to paint with: Select while pressed, Hover while hovered, and
        std::nullopt at rest.

        Pressed is tested first, so dragging off a slider keeps its Select colour until release
        rather than reverting mid-drag.
    */
    [[nodiscard]] std::optional<StateColorConfig::State> currentState() const;

    /**
        Resolves `key` to the colour for the slider's current interaction state.

        The one call a paint() should make for a colour. Throws if `key` was never registered.
    */
    [[nodiscard]] juce::Colour resolveColor(ConfigKeys::StateColorType key) const;

private:
    bool hovering = false;
    bool pressed = false;

    JUCE_DECLARE_NON_COPYABLE (BaseInteractiveSliderComponent)
};
