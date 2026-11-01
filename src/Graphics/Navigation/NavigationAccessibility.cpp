/*
  ==============================================================================

    NavigationAccessibility.cpp
    Created: 4 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#include "NavigationAccessibility.h"

#include "Graphics/Components/BaseInteractiveComponent.h"
#include "Graphics/Components/Interactive/MenuDropdownComponent.h"
#include "Graphics/Navigation/NavigationStep.h"

//==============================================================================

namespace
{
    /** The selected entry's text, read-only, as a combo box's value. */
    class DropdownTextValue  : public juce::AccessibilityTextValueInterface
    {
    public:
        /** `dropdownToRead` must outlive this. */
        explicit DropdownTextValue(MenuDropdownComponent& dropdownToRead) : dropdown(dropdownToRead) {}

        [[nodiscard]] bool isReadOnly() const override { return true; }

        /** What the trigger draws: an override when one is set, else the selected entry's label. */
        [[nodiscard]] juce::String getCurrentValueAsString() const override { return dropdown.getTriggerText(); }

        /** Ignored: the value is chosen from the list, never typed. */
        void setValueAsString(const juce::String&) override {}

    private:
        MenuDropdownComponent& dropdown;
    };

    /** `press`, plus `toggle` for a toggle button, each pressing `button` as a click does. */
    juce::AccessibilityActions buttonActions(BaseInteractiveComponent& button, const bool isToggle)
    {
        auto actions = juce::AccessibilityActions().addAction(juce::AccessibilityActionType::press,
                                                              [&button] { button.performClick(); });

        if (isToggle)
            actions.addAction(juce::AccessibilityActionType::toggle, [&button] { button.performClick(); });

        return actions;
    }
}

ParameterAccessibilityValue::ParameterAccessibilityValue(EditableParameter& parameterToRead, juce::Component& componentToRepaint)
    : parameter(parameterToRead), component(componentToRepaint)
{
}

double ParameterAccessibilityValue::getCurrentValue() const
{
    return parameter.getValue();
}

juce::String ParameterAccessibilityValue::getCurrentValueAsString() const
{
    auto text = parameter.getTextForValue(parameter.getValue(), 64);

    if (const auto label = parameter.getLabel(); label.isNotEmpty())
        text << " " << label;

    return text;
}

void ParameterAccessibilityValue::setValue(const double newValue)
{
    NavigationStep::write(parameter, (float) juce::jlimit(0.0, 1.0, newValue));
    component.repaint();
}

void ParameterAccessibilityValue::setValueAsString(const juce::String& newValue)
{
    const auto range = parameter.getNormalisableRange();
    const float plain = juce::jlimit(range.start, range.end, (float) newValue.getDoubleValue());

    NavigationStep::write(parameter, parameter.convertTo0to1(plain));
    component.repaint();
}

juce::AccessibilityValueInterface::AccessibleValueRange ParameterAccessibilityValue::getRange() const
{
    return { { 0.0, 1.0 }, 0.0 };
}

ParameterAccessibilityHandler::ParameterAccessibilityHandler(juce::Component& component, EditableParameter& parameterToRead)
    : juce::AccessibilityHandler(component, juce::AccessibilityRole::slider, {},
                                 Interfaces { std::make_unique<ParameterAccessibilityValue>(parameterToRead, component) }),
      parameter(parameterToRead)
{
}

juce::String ParameterAccessibilityHandler::getTitle() const
{
    if (const auto title = getComponent().getTitle(); title.isNotEmpty())
        return title;

    return parameter.getName(64);
}

ButtonAccessibilityHandler::ButtonAccessibilityHandler(BaseInteractiveComponent& button, std::function<bool()> isOnToRead)
    : juce::AccessibilityHandler(button,
                                 isOnToRead ? juce::AccessibilityRole::toggleButton : juce::AccessibilityRole::button,
                                 buttonActions(button, (bool) isOnToRead)),
      isOn(std::move(isOnToRead))
{
}

juce::AccessibleState ButtonAccessibilityHandler::getCurrentState() const
{
    auto state = juce::AccessibilityHandler::getCurrentState();

    if (isOn)
    {
        state = state.withCheckable();

        if (isOn())
            state = state.withChecked();
    }

    return state;
}

DropdownAccessibilityHandler::DropdownAccessibilityHandler(MenuDropdownComponent& dropdown)
    : juce::AccessibilityHandler(dropdown, juce::AccessibilityRole::comboBox,
                                 juce::AccessibilityActions()
                                     .addAction(juce::AccessibilityActionType::press, [&dropdown] { dropdown.activate(); })
                                     .addAction(juce::AccessibilityActionType::showMenu, [&dropdown] { dropdown.activate(); }),
                                 Interfaces { std::make_unique<DropdownTextValue>(dropdown) })
{
}
