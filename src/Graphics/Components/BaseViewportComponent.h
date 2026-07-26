/*
  ==============================================================================

    BaseViewportComponent.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================
/*
    Sibling of BaseComponent for components that need real juce::Viewport API rather than plain
    juce::Component. C++ cannot cleanly multiple-inherit both a Component-rooted base and
    juce::Viewport -- JUCE does not declare Component as a virtual base in Viewport (juce_Viewport.h:53),
    so the combination would carry two ambiguous Component subobjects. This is the same diamond
    that made BaseInteractiveSliderComponent a standalone sibling of BaseInteractiveComponent
    rather than a shared descendant; it applies to any Component-rooted JUCE branch, not just Slider.
    This class therefore stands outside the BaseComponent hierarchy entirely, but still exposes the
    same isResizable() contract so callers can treat every Components/ widget uniformly.
*/

class BaseViewportComponent  : public juce::Viewport
{
public:
    BaseViewportComponent() = default;
    ~BaseViewportComponent() override;

    // See BaseComponent::isResizable() -- same contract, duplicated here rather than shared because
    // of the inheritance constraint above.
    [[nodiscard]] virtual bool isResizable() const = 0;

    JUCE_DECLARE_NON_COPYABLE (BaseViewportComponent)
};
