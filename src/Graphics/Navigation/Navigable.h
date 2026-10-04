/*
  ==============================================================================

    Navigable.h
    Created: 4 Oct 2026 5:15:25pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <vector>

//==============================================================================
/**
    The contract a component implements to take part in keyboard navigation.

    Not a juce::Component: the slider family derives juce::Slider and cannot share BaseComponent's
    branch, the same constraint LayoutParticipant and ParameterEditable are shaped around.

    Threading: message thread only.
*/
class Navigable
{
public:
    /** What a component is to navigation. */
    enum class Role
    {
        Transparent,    // Not a stop; its navigable descendants belong to the enclosing level
        Level,          // A container stepped into with Page Down and out of with Page Up
        Leaf            // A stop with no children: a button, a parameter, a menu opener
    };

    virtual ~Navigable();

    /** This navigable as a component; every implementer returns `*this`. */
    [[nodiscard]] virtual juce::Component& asNavigableComponent() = 0;

    /** What this component is to navigation. */
    [[nodiscard]] virtual Role getNavigationRole() const = 0;

    /** A level's children in declared order; the default collects the nearest navigable descendants in child order. */
    [[nodiscard]] virtual std::vector<Navigable*> getNavigationChildren();

    /** How many painted, non-component stops a level holds before its children; graphs answer their handles. */
    [[nodiscard]] virtual int getNavigationSubItemCount() const { return 0; }

    /** Sub-item `index`'s bounds in this component's local coordinates. */
    [[nodiscard]] virtual juce::Rectangle<int> getNavigationSubItemBounds(int index) const;

    /** Moves sub-item `index` by one step on each axis (`dy` positive is up); returns whether anything moved. */
    virtual bool adjustNavigationSubItem(int index, int dx, int dy, bool fine);

    /** The sub-item the last mouse press grabbed, or -1. */
    [[nodiscard]] virtual int getLastInteractedSubItem() const { return -1; }

    /** Whether Page Down on this leaf enters adjust mode. */
    [[nodiscard]] virtual bool canAdjust() const { return false; }

    /** Whether selecting this stop gives it keyboard focus; a text field answers false so arrows stay with navigation until Enter. */
    [[nodiscard]] virtual bool takesFocusWhenSelected() const { return true; }

    /** One adjust step on each axis (`dy` positive is up); returns whether the value moved. */
    virtual bool adjust(int dx, int dy, bool fine);

    /** One modulation-depth step, the Shift+arrow counterpart of adjust(); returns whether the key was consumed. */
    virtual bool adjustModulation(int steps, bool fine);

    /** Whether a modulator is armed on this stop, so plain arrows while adjusting move its depth as an armed drag does. */
    [[nodiscard]] virtual bool isModulationArmed() const { return false; }

    /** Called once when adjust mode on this leaf ends, however it ends. */
    virtual void navigationAdjustEnded() {}

    /** Enter or Space: what a left click does; returns whether anything happened. */
    virtual bool activate();

    /** Alt+Enter: what a right click does; returns whether anything happened. */
    virtual bool activateAlternative();

    /** Tells a listening screen reader this stop's value just changed. */
    void notifyAccessibilityValueChanged();

    /** Every navigable stop under `root` that is not Transparent, in child order, skipping hidden children. */
    [[nodiscard]] static std::vector<Navigable*> collectNavigables(juce::Component& root);

    /** `component` resolved to stops: itself when it is a Level or Leaf, else its collected descendants. */
    static void appendResolved(juce::Component& component, std::vector<Navigable*>& out);

    /** True only while the controller is inside activate() or activateAlternative(), so an opener can tell a key from a click. */
    [[nodiscard]] static bool isKeyboardActivationInProgress() noexcept;

    /** Marks a keyboard activation for its lifetime; used by NavigationController only. */
    class ScopedKeyboardActivation
    {
    public:
        ScopedKeyboardActivation() noexcept;
        ~ScopedKeyboardActivation() noexcept;

        JUCE_DECLARE_NON_COPYABLE(ScopedKeyboardActivation)
    };
};
