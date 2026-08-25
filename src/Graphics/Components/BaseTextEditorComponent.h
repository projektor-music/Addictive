/*
  ==============================================================================

    BaseTextEditorComponent.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Graphics/Components/LayoutParticipant.h"

//==============================================================================
/**
    Sibling of BaseComponent for components that need real juce::TextEditor API rather than plain
    juce::Component.

    It exists so a text-editing widget can participate in the same box model and layout contract
    every other widget in this folder does, via LayoutParticipant. Like BaseViewportComponent, it
    carries no behaviour of its own -- there is no hover/press logic here to inherit.

    It stands outside the BaseComponent hierarchy because C++ forces it to. JUCE declares Component
    as a plain base in TextEditor rather than a virtual one, so inheriting both a Component-rooted
    base and juce::TextEditor would carry two ambiguous Component subobjects. This is the same
    diamond that makes the slider and viewport bases standalone siblings, and it applies to any
    Component-rooted JUCE branch. This is the fourth such sibling.

    Deriving juce::TextEditor rather than hand-writing a field is the point of the class. Caret
    placement, selection, clipboard, IME, Home/End and in-field undo are all deep, and all already
    solved here -- a hand-written field would reimplement every one of them and the next widget
    needing text would start over.

    **No name disambiguation is needed, checked rather than assumed.** juce::TextEditor declares
    getTextHeight(), setBorder() and getBorder(), none of which collide with LayoutParticipant --
    its font helper is resolveTextHeight() and its box helpers are getBorderBounds() and
    getContentBounds(). Contrast BaseViewportComponent, which needs a `using` because juce::Viewport
    does declare getContentBounds(). Re-check this if either class gains members.
*/
class BaseTextEditorComponent  : public juce::TextEditor, public LayoutParticipant
{
public:
    BaseTextEditorComponent() = default;
    ~BaseTextEditorComponent() override;

    /** This editor as a juce::Component, for LayoutParticipant's box maths. */
    [[nodiscard]] juce::Component&       asComponent()       override { return *this; }
    [[nodiscard]] const juce::Component& asComponent() const override { return *this; }

    JUCE_DECLARE_NON_COPYABLE (BaseTextEditorComponent)
};
