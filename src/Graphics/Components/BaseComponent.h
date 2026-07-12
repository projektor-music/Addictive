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

    // Per-axis fixed size (settled 2026-07-10, resizes plan §4.2): std::nullopt means that axis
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
    // (or the per-axis getters directly) to decide layout -- this class never uses it to touch
    // its own bounds; see conventions.md's "a base class exposes a query" rule.
    [[nodiscard]] bool isResizable() const { return !getFixedWidth().has_value() && !getFixedHeight().has_value(); }

    // Lays `children` out along `direction`'s main axis within `bounds`, via juce::FlexBox, per
    // axis: a flex axis gets flexGrow = flexShrink = 1 (splits whatever space is left evenly
    // among every flexible sibling on that axis); a fixed axis keeps the component's own
    // getFixedWidth()/getFixedHeight() regardless of bounds. A child fixed only on the cross axis
    // is aligned via `fixedChildAlignment` (defaults to flexStart -- top in a row, left in a
    // column) rather than stretched; a child flexible on the cross axis always stretches to fill
    // it (FlexBox's own default), and `fixedChildAlignment` is meaningless for it. Override for a
    // different distribution strategy (e.g. weighted growth instead of the even split every
    // flexible sibling gets here by default). See docs/conventions.md's "layoutRow" entry and
    // docs/plans/2026-07-05_component-manager-pattern-consolidation.md Chapter 6 for the full
    // design reasoning (including why this lives here rather than as a free function).
    //
    // Starved-fixed-axis downscale (resizes plan §4.3): if a child's fixed axis doesn't fit this
    // row's bounds, selectScaleStep() picks the largest ladder step that does, and the child is
    // rendered via a uniform AffineTransform::scale() at that step -- its own logical size/bounds
    // stay at the authored fixed constant(s) (with any flexing axis compensated so the
    // transformed footprint still fills its slot exactly); only the on-screen footprint shrinks.
    // A child that fits at 1.0 has any previous transform cleared. Recomputed statelessly on
    // every call -- no hysteresis.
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

    // Starved-fixed-axis scale-step selection (resizes plan §4.3): given a child's authored fixed
    // size(s) -- std::nullopt for a flexing axis, which never constrains the choice -- and the
    // rectangle allotted to it, returns the largest step from Constants::componentScaleSteps such
    // that every present fixed axis fits (step * fixed <= allotted's corresponding dimension).
    // Falls through to the ladder's smallest step if nothing fits (the caller then clips at the
    // far edge -- never auto-hides). A component with no fixed axis at all always returns 1.0f.
    // Pure/stateless -- no hysteresis, safe to call fresh on every layout pass. Shared so
    // hand-written resized() code (e.g. TuningPanelComponent's interim split) can starve-protect
    // its own children the same way layoutRow() does.
    //
    // This is a purely *local* check (this one component against its own allotted space) --
    // combine with the editor-wide GlobalScaleManager via effectiveScaleStep() below wherever a
    // step is actually being applied to a render, rather than calling this directly.
    [[nodiscard]] static float selectScaleStep(std::optional<int> fixedWidth, std::optional<int> fixedHeight,
                                                juce::Rectangle<int> allotted);

    // Combines the local allotted-space check above with the plugin-wide downscale step derived
    // from how far the editor's *overall* size has shrunk relative to its 1300x700 reference
    // (GlobalScaleManager, resizes plan follow-up, 2026-07-12) -- whichever is smaller wins,
    // since either constraint should be able to force a smaller rendering. A component with no
    // fixed axis at all is never touched, regardless of the global scale: it's meant to flex and
    // fill whatever space it's given, not shrink uniformly like an authored-constant-sized one.
    // This is what layoutRow() and hand-written starve-protection code (e.g.
    // TuningPanelComponent) should actually call when deciding what to render at -- selectScaleStep()
    // above stays a pure, local-only building block, directly unit-tested against synthetic
    // rectangles.
    [[nodiscard]] static float effectiveScaleStep(std::optional<int> fixedWidth, std::optional<int> fixedHeight,
                                                   juce::Rectangle<int> allotted);

private:
    JUCE_DECLARE_NON_COPYABLE (BaseComponent)
};
