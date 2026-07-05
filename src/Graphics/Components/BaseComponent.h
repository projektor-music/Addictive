/*
  ==============================================================================

    BaseComponent.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================
/*
    Universal root of every Graphics/Components/ widget in the plugin (and, transitively, every
    Graphics/Units/ widget once BaseUnit exists). Every concrete component derives from this --
    either directly, or via one of the family-specific bases beneath it
    (BaseInteractiveComponent; BaseInteractiveSliderComponent instead derives juce::Slider
    directly and stands outside this hierarchy -- see docs/conventions.md's "Component family /
    base-class structure" for why).

    Keyboard-focus/accessibility identification is deliberately not implemented here yet -- the
    working assumption is JUCE's own accessibility API (setWantsKeyboardFocus + an
    AccessibilityHandler each component names), per plugin-vision.md #14, but this is flagged open
    in docs/overviews/2026-07-04_future-architecture-snapshot.md rather than locked, since
    inheritance makes it cheap to add later without a wider refactor.
*/

class BaseComponent  : public juce::Component
{
public:
    BaseComponent() = default;
    ~BaseComponent() override;

    // Forwards to the concrete component's own config field (every config already carries the
    // resizable flag). A parent's own resized() consults this to decide layout -- this class
    // never uses it to touch its own bounds; see conventions.md's "a base class exposes a query"
    // rule. The actual space-distribution algorithm a parent applies on top of this answer is a
    // separate, larger design question -- see docs/plans/2026-07-05_component-manager-pattern-consolidation.md.
    [[nodiscard]] virtual bool isResizable() const = 0;

    JUCE_DECLARE_NON_COPYABLE (BaseComponent)
};
