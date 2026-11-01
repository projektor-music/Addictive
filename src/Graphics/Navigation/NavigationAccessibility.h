/*
  ==============================================================================

    NavigationAccessibility.h
    Created: 4 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <functional>

#include "Core/Parameters/EditableParameter.h"

class BaseInteractiveComponent;
class MenuDropdownComponent;

//==============================================================================
/** A parameter's value as a screen reader sees it: normalised 0..1, with the parameter's own text. */
class ParameterAccessibilityValue  : public juce::AccessibilityValueInterface
{
public:
    /** `parameter` and `component`, which repaints after a write here, must outlive this. */
    ParameterAccessibilityValue(EditableParameter& parameter, juce::Component& component);

    [[nodiscard]] bool isReadOnly() const override { return false; }

    /** The parameter's normalised value. */
    [[nodiscard]] double getCurrentValue() const override;

    /** The parameter's own text for its value, followed by its unit label when it has one. */
    [[nodiscard]] juce::String getCurrentValueAsString() const override;

    /** Writes `newValue`, clamped to 0..1, as one complete gesture. */
    void setValue(double newValue) override;

    /** Reads `newValue` as a plain number in the parameter's own units, clamps it to the range, and writes it. */
    void setValueAsString(const juce::String& newValue) override;

    /** The normalised range 0..1, continuous. */
    [[nodiscard]] AccessibleValueRange getRange() const override;

private:
    EditableParameter& parameter;
    juce::Component& component;
};

/** A slider-role handler for a control that edits an EditableParameter; its title falls back to the parameter's name. */
class ParameterAccessibilityHandler  : public juce::AccessibilityHandler
{
public:
    /** Both must outlive this. */
    ParameterAccessibilityHandler(juce::Component& component, EditableParameter& parameter);

    /** The component's own title when it has one, else the parameter's name. */
    [[nodiscard]] juce::String getTitle() const override;

private:
    EditableParameter& parameter;
};

/** A button-role handler pressing through performClick(); a toggle button when `isOn` is set, reporting its state. */
class ButtonAccessibilityHandler  : public juce::AccessibilityHandler
{
public:
    /** `button` must outlive this; `isOn` empty means a plain button. */
    ButtonAccessibilityHandler(BaseInteractiveComponent& button, std::function<bool()> isOn);

    /** The default state, checkable for a toggle and checked while it is on. */
    [[nodiscard]] juce::AccessibleState getCurrentState() const override;

private:
    std::function<bool()> isOn;
};

/** A combo-box-role handler: its value is the selected entry's text, and press opens the list under keyboard navigation. */
class DropdownAccessibilityHandler  : public juce::AccessibilityHandler
{
public:
    /** `dropdown` must outlive this. */
    explicit DropdownAccessibilityHandler(MenuDropdownComponent& dropdown);
};
