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

#include "Core/Util/Constants.h"

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Components/TextLabelDraggableConfig.h"

#include "Graphics/Components/BaseInteractiveComponent.h"

//==============================================================================
/*
    Does not override mouseDown/mouseUp/mouseEnter/mouseExit -- BaseInteractiveComponent's `final`
    versions run as inherited. The drag gesture lives entirely in mouseDrag (using
    MouseEvent::getMouseDownPosition() instead of a mouseDown-captured start position) and
    mouseDoubleClick (untouched by the base either way); the constructor wires the inherited
    onClick -- fired unconditionally by the base's final mouseUp -- as the "gesture ended" hook.
    As a side effect, the base's own pressed tracking is already true for the whole
    mouseDown-to-mouseUp span (i.e. exactly the drag duration), so resolveColor() reflects
    "actively dragged" as Select with no extra bookkeeping here. See docs/plans/
    2026-07-05_component-manager-pattern-consolidation.md Chapter 4 for the full reasoning.
*/

class TextLabelDraggableComponent  : public BaseInteractiveComponent
{
public:
    TextLabelDraggableComponent(ConfigKeys::TextLabelDraggableType key, juce::RangedAudioParameter& parameter);
    ~TextLabelDraggableComponent() override;

    [[nodiscard]] bool isResizable() const override { return config.isResizable(); }

    void paint (juce::Graphics&) override;
    void resized() override;

    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseDoubleClick(const juce::MouseEvent&) override;

private:
    const TextLabelDraggableConfig& config;

    juce::RangedAudioParameter& parameter;
    float dragStartValue;
    bool dragging = false;
    std::optional<juce::MouseInputSource> dragSource;   // set for enableUnboundedMouseMovement's sake; onClick has no MouseEvent of its own to read e.source from

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TextLabelDraggableComponent)
};
