/*
  ==============================================================================

    BaseViewportComponent.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Graphics/Components/LayoutParticipant.h"

//==============================================================================
/**
    Sibling of BaseComponent for components that need real juce::Viewport API rather than plain
    juce::Component.

    It exists so a Viewport-rooted widget can participate in the same box model and layout
    contract every other widget in this folder does, via LayoutParticipant. Unlike the interactive
    bases, it shares no behaviour of its own -- there is no hover/press logic here to inherit.

    It stands outside the BaseComponent hierarchy because C++ forces it to. JUCE declares Component
    as a plain base in Viewport rather than a virtual one, so inheriting both a Component-rooted
    base and juce::Viewport would carry two ambiguous Component subobjects. This is the same diamond
    that makes the slider base a standalone sibling, and it applies to any Component-rooted JUCE
    branch.
*/
class BaseViewportComponent  : public juce::Viewport, public LayoutParticipant
{
public:
    BaseViewportComponent() = default;
    ~BaseViewportComponent() override;

    /** This viewport as a juce::Component, for LayoutParticipant's box maths. */
    [[nodiscard]] juce::Component&       asComponent()       override { return *this; }
    [[nodiscard]] const juce::Component& asComponent() const override { return *this; }

    /**
        Disambiguates getContentBounds(), which juce::Viewport also declares.

        Viewport's own is a private member describing its scrollable content area -- an unrelated
        quantity that happens to share the name. Both bases are searched by unqualified lookup, and
        ambiguity is decided before access is, so without this the name would be a compile error in
        every subclass rather than quietly resolving to Viewport's. This picks the box model's.
    */
    using LayoutParticipant::getContentBounds;

    /** Declines every key, so a navigation key on a stop inside reaches the editor; navigation scrolls the view itself. */
    bool keyPressed(const juce::KeyPress&) override { return false; }

    JUCE_DECLARE_NON_COPYABLE (BaseViewportComponent)
};
