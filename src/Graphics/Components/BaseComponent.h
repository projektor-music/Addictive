/*
  ==============================================================================

    BaseComponent.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <optional>
#include <vector>

//==============================================================================
/*
    Universal root of every Graphics/Components/ widget in the plugin, and of Graphics/Units/
    widgets too, which derive it directly (there is deliberately no intermediate BaseUnit class --
    it would add nothing beyond what this class already provides; see
    docs/plans/2026-07-06_resizes-implementation.md, "What changed during grilling"). Every
    concrete component derives from this --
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
    // rule.
    [[nodiscard]] virtual bool isResizable() const = 0;

    // The pixel size a non-resizable component keeps regardless of any subsequent resize --
    // consulted by layoutRow() below for children where isResizable() is false. Defaults to
    // memoizing whatever size this component is first observed at (its creation-time size) and
    // returning that forever after; a component constructed via its own config's explicit fixed
    // width/height (setSize(config.getFixedWidth(), config.getFixedHeight()) in its own
    // constructor) therefore needs no override at all, since its first-observed size already IS
    // that constant. Meaningless for a resizable component (layoutRow() never calls it for one).
    [[nodiscard]] virtual int getFixedWidth() const;
    [[nodiscard]] virtual int getFixedHeight() const;

    // Lays `children` out along `direction`'s main axis within `bounds`, via juce::FlexBox: a
    // resizable child gets flexGrow = flexShrink = 1 (splits whatever space is left evenly among
    // every resizable sibling, stretches to fill the cross axis); a non-resizable child keeps its
    // own getFixedWidth()/getFixedHeight() on BOTH axes -- frozen regardless of bounds, centered
    // on the cross axis rather than stretched. Override for a different distribution strategy
    // (e.g. weighted growth instead of the even split every resizable child gets here by default).
    // See docs/conventions.md's "layoutRow" entry and
    // docs/plans/2026-07-05_component-manager-pattern-consolidation.md Chapter 6 for the full
    // design reasoning (including why this lives here rather than as a free function).
    virtual void layoutRow(const std::vector<BaseComponent*>& children, juce::Rectangle<int> bounds,
                           juce::FlexBox::Direction direction = juce::FlexBox::Direction::row);

protected:
    // Applies the config-declared fixed size (setSize(getFixedWidth(), getFixedHeight())) if
    // !isResizable(); no-op for a resizable component. MUST be called from the end of each
    // concrete class's own constructor body, never from a base constructor: a virtual call during
    // a base's construction dispatches to the base's implementation, not the derived override, so
    // isResizable()/getFixedWidth()/getFixedHeight() only resolve correctly once the derived
    // class's own constructor is executing. Guarantees the fixed size is established before any
    // parent's layoutRow() first reads it -- without this, the default memoizing
    // getFixedWidth()/getFixedHeight() would freeze whatever size the component happened to have
    // at first read (0x0 unless something set it explicitly).
    void applyFixedSizeFromConfig();

private:
    mutable std::optional<int> frozenWidth;
    mutable std::optional<int> frozenHeight;

    JUCE_DECLARE_NON_COPYABLE (BaseComponent)
};
