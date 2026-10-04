/*
  ==============================================================================

    WheelComponent.h
    Created: 3 Oct 2026 2:16:09pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/EditableParameter.h"
#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Configs/ConfigKeys.h"
#include "Keyboard/WheelConfig.h"

//==============================================================================

/**
    A vertical performance wheel bound to one parameter: dragged by the distance moved, reset by double-click.

    A spring-back wheel returns to its default when released, the way a hardware pitch wheel does; the
    other stays where it is left. Polls the parameter so host automation and a hardware wheel move it.
*/
class WheelComponent  : public BaseComponent,
                        private juce::Timer
{
public:
    /** `parameter` must outlive this; `springsBack` makes a release return the wheel to its default. */
    WheelComponent(ConfigKeys::WheelType key, EditableParameter& parameter, bool springsBack);

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;
    void mouseDoubleClick(const juce::MouseEvent& event) override;

    /** A slider reading and writing this wheel's parameter. */
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;

    /** Always true: a wheel is a value that Page Down begins adjusting. */
    [[nodiscard]] bool canAdjust() const override { return true; }

    /** Moves the wheel one key step, holding one host gesture open for the whole of adjust mode. */
    bool adjust(int dx, int dy, bool fine) override;

    /** Closes the gesture adjust() opened, springing a spring-back wheel to its default first. */
    void navigationAdjustEnded() override;

    /** How often the parameter is re-read. */
    static constexpr int pollIntervalMs = 33;

private:
    void timerCallback() override;

    const WheelConfig& config;
    EditableParameter& parameter;
    const bool springsBack;

    // The normalised value when the drag started, and the value last drawn.
    float dragStartValue = 0.0f;
    float shownValue = 0.0f;
    bool dragging = false;
};
