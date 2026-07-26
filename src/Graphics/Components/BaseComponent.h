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
    settled 2026-07-06, since it would add nothing beyond what this class already provides). Every
    concrete component derives from this -- either directly, or via one of the family-specific
    bases beneath it (BaseInteractiveComponent).

    BaseInteractiveSliderComponent and BaseViewportComponent stand outside this hierarchy, deriving
    juce::Slider and juce::Viewport directly, because C++ cannot cleanly multiple-inherit both a
    Component-rooted base and a second Component-rooted JUCE branch: JUCE does not declare
    Component as a virtual base in either Slider or Viewport, so combining them would produce two
    ambiguous Component subobjects. They duplicate a few lines of bookkeeping (and derive their own
    isResizable()) rather than inheriting, but share the logic that actually matters via
    StateColorConfig::getColor() -- a value-object method neither branch needs to inherit from.

    Keyboard-focus/accessibility identification is deliberately not implemented here yet. The
    design is settled -- JUCE's own accessibility API, with setWantsKeyboardFocus plus a
    per-component AccessibilityHandler and an explicit focus order -- and inheritance makes it
    cheap to add here later without a wider refactor, so it is left until the components it would
    describe are themselves stable.
*/

class BaseComponent  : public juce::Component
{
public:
    BaseComponent() = default;
    ~BaseComponent() override;

    // Per-axis fixed size (settled 2026-07-10): std::nullopt means that axis
    // flexes; a value means the component keeps exactly that many pixels on that axis regardless
    // of its container's bounds. Default implementation returns std::nullopt on both axes (fully
    // resizable) -- a concrete component overrides one or both to forward its own config's fixed
    // fields (e.g. `return config.getFixedWidth();`), sharing the same std::optional<int> type
    // end-to-end so "fixed but no size" is unrepresentable. Meaningless to call directly for
    // layout decisions -- consult isResizable() below, or read both and branch per-axis as
    // layoutRow() does.
    [[nodiscard]] virtual std::optional<int> getFixedWidth() const;
    [[nodiscard]] virtual std::optional<int> getFixedHeight() const;

    // Derived, not overridable: true iff both axes flex. A parent's own resized() consults this
    // (or the per-axis getters directly) to decide layout -- this class never uses it to touch its
    // own bounds. A base class here exposes a query; it does not silently act on its own, which
    // keeps exactly one source of truth for a component's bounds (its parent's resized()).
    [[nodiscard]] bool isResizable() const { return !getFixedWidth().has_value() && !getFixedHeight().has_value(); }

    // Lays `children` out along `direction`'s main axis within `bounds`, via juce::FlexBox, per
    // axis: a flex axis gets flexGrow = flexShrink = 1 (splits whatever space is left evenly
    // among every flexible sibling on that axis); a fixed axis keeps the component's own
    // getFixedWidth()/getFixedHeight() regardless of bounds. A child fixed only on the cross axis
    // is aligned via `fixedChildAlignment` (defaults to flexStart -- top in a row, left in a
    // column) rather than stretched; a child flexible on the cross axis always stretches to fill
    // it (FlexBox's own default), and `fixedChildAlignment` is meaningless for it. Override for a
    // different distribution strategy (e.g. weighted growth instead of the even split every
    // flexible sibling gets here by default). Virtual with a default implementation rather than a
    // free function specifically so that override is possible -- and a parent still has to call it
    // explicitly from its own resized(), so "the base class does the work" doesn't contradict the
    // query-not-act rule above: this class never hijacks resized() itself.
    //
    // Global downscale (simplified to editor-wide-only 2026-07-12): every fixed-axis child is
    // rendered at GlobalScaleManager::getInstance().getScale() -- the single editor-wide step
    // derived from how far the editor's overall size has shrunk relative to its 1300x700
    // reference -- via a uniform AffineTransform::scale(). A child's own logical size/bounds stay
    // at its authored fixed constant(s) (with any flexing axis compensated so the transformed
    // footprint still fills its slot exactly); only the on-screen footprint shrinks. A child with
    // no fixed axis at all, or when the global scale is 1.0, has any previous transform cleared.
    // Recomputed statelessly on every call -- no hysteresis. (An earlier version of this also
    // scale-stepped a child *locally*, against just its own row's allotted space -- removed
    // 2026-07-12: a wrapping panel that propagated its own local step outward via getFixedWidth()
    // could then get scaled *again* by its own parent's layoutRow() treating that already-shrunk
    // value as authoritative, compounding two steps multiplicatively into a far smaller final
    // scale than either step alone. The global-only model has exactly one transform application
    // point per component, so this class of bug can't recur.)
    virtual void layoutRow(const std::vector<BaseComponent*>& children, juce::Rectangle<int> bounds,
                           juce::FlexBox::Direction direction = juce::FlexBox::Direction::row,
                           juce::FlexItem::AlignSelf fixedChildAlignment = juce::FlexItem::AlignSelf::flexStart);

protected:
    // Applies the config-declared fixed size, per axis (setSize(getFixedWidth().value_or(getWidth()),
    // getFixedHeight().value_or(getHeight()))) -- a flexing axis keeps whatever size the component
    // already has. MUST be called from the end of each concrete class's own constructor body,
    // never from a base constructor: a virtual call during a base's construction dispatches to
    // the base's implementation, not the derived override, so getFixedWidth()/getFixedHeight()
    // only resolve correctly once the derived class's own constructor is executing. Guarantees a
    // fixed axis is established before any parent's layoutRow() first reads it.
    void applyFixedSizeFromConfig();

private:
    JUCE_DECLARE_NON_COPYABLE (BaseComponent)
};
