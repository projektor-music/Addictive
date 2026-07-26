/*
  ==============================================================================

    BaseViewportComponent.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================
/**
    Sibling of BaseComponent for components that need real juce::Viewport API rather than plain
    juce::Component.

    It exists for one reason only: so a Viewport-rooted widget can still answer the same
    isResizable() question every other widget in this folder answers, letting callers treat the
    whole folder uniformly. Unlike the interactive bases, it shares no behaviour -- there is no
    hover/press logic here to inherit.

    It stands outside the BaseComponent hierarchy because C++ forces it to. JUCE declares Component
    as a plain base in Viewport rather than a virtual one, so inheriting both a Component-rooted
    base and juce::Viewport would carry two ambiguous Component subobjects. This is the same diamond
    that makes the slider base a standalone sibling, and it applies to any Component-rooted JUCE
    branch.
*/
class BaseViewportComponent  : public juce::Viewport
{
public:
    BaseViewportComponent() = default;
    ~BaseViewportComponent() override;

    /**
        Whether both axes flex -- the same contract BaseComponent exposes, re-declared here because
        this class stands outside that hierarchy.

        Pure virtual rather than defaulted: a viewport in this family always has a config to forward
        to, so forgetting to answer should not compile.
    */
    [[nodiscard]] virtual bool isResizable() const = 0;

    JUCE_DECLARE_NON_COPYABLE (BaseViewportComponent)
};
