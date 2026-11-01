/*
  ==============================================================================

    ParameterDragGesture.cpp
    Created: 1 Nov 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ParameterDragGesture.h"

#include "Core/Util/Constants.h"
#include "Graphics/Navigation/NavigationStep.h"

//==============================================================================

ParameterDragGesture::ParameterDragGesture(EditableParameter& parameter)
    : parameter(parameter)
{
}

void ParameterDragGesture::drag(const juce::MouseEvent& e, const int pixelsForFullRange)
{
    // Lazily started on the first drag event rather than on mouse-down, so a plain click never opens
    // a gesture. Unbinding the mouse is what lets a long drag run past the control or the screen edge.
    if (! dragging)
    {
        dragging = true;
        dragStartValue = parameter.getValue();
        parameter.beginChangeGesture();
        dragSource = e.source;
        dragSource->enableUnboundedMouseMovement(true);
    }

    // The live read lets Ctrl take effect mid-drag; the event's own flag is what a synthesised drag carries.
    const bool fine = e.mods.isCtrlDown() || juce::ModifierKeys::getCurrentModifiersRealtime().isCtrlDown();
    const float sensitivity = fine ? (float) (pixelsForFullRange * Constants::ctrlFineDragRatio)
                                   : (float) pixelsForFullRange;

    // Screen Y grows downward, so this subtraction is what makes dragging up increase the value.
    const float dy = (float) (e.getMouseDownPosition().y - e.getPosition().y);
    parameter.setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, dragStartValue + dy / sensitivity));
}

void ParameterDragGesture::release()
{
    // Guarded because ending a gesture no drag began is what JUCE asserts on in debug builds.
    if (! dragging)
        return;

    parameter.endChangeGesture();
    dragging = false;

    if (dragSource)
    {
        dragSource->enableUnboundedMouseMovement(false);
        dragSource.reset();
    }
}

void ParameterDragGesture::resetToDefault()
{
    parameter.beginChangeGesture();
    parameter.setValueNotifyingHost(parameter.getDefaultValue());
    parameter.endChangeGesture();
}

bool ParameterDragGesture::step(const int steps, const bool fine, const int pixelsForFullRange)
{
    const auto range = parameter.getNormalisableRange();
    const float current = parameter.getValue();

    const float value = NavigationStep::isDiscrete(range)
                            ? NavigationStep::discreteStep(range, current, steps)
                            : juce::jlimit(0.0f, 1.0f, current + (float) steps * NavigationStep::pixels(fine)
                                                                 / (float) pixelsForFullRange);

    return NavigationStep::write(parameter, value);
}
