/*
  ==============================================================================

    BaseComponent.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <optional>
#include <vector>

#include "Graphics/Configs/ConfigKeys.h"

//==============================================================================
/**
    The universal root of every widget in the plugin's component and unit folders.

    A concrete component derives this either directly or through one of the family-specific bases
    beneath it. Units derive it directly: there is deliberately no intermediate BaseUnit layer
    (settled 2026-07-06), because it would add nothing this class does not already provide.

    Two families stand outside this hierarchy and cannot be moved into it: the slider and viewport
    bases derive juce::Slider and juce::Viewport instead. C++ cannot cleanly multiple-inherit both
    a Component-rooted base and a second Component-rooted JUCE branch, because JUCE declares
    Component as a plain base in Slider and Viewport rather than a virtual one -- combining them
    yields two ambiguous Component subobjects. Those families therefore re-declare the
    isResizable() contract locally and duplicate a few lines of bookkeeping, while sharing the
    part that actually matters through StateColorConfig::getColor(), which is a value-object
    method neither branch has to inherit.

    Keyboard-focus and accessibility identification are designed but deliberately absent here for
    now -- JUCE's own accessibility API, with setWantsKeyboardFocus plus a per-component
    AccessibilityHandler and an explicit focus order. Inheritance makes adding it here cheap
    later, so it waits until the components it would describe are stable.

    This class queries; it never acts on its own bounds. A component's size is decided by its
    parent's resized() and nowhere else, so nothing here calls setBounds() on itself and nothing
    here hijacks resized().
*/
class BaseComponent  : public juce::Component
{
public:
    BaseComponent() = default;
    ~BaseComponent() override;

    /**
        This component's fixed width in pixels, or std::nullopt if that axis flexes
        (settled 2026-07-10).

        A value means the component keeps exactly that many pixels on that axis regardless of what
        its container offers. The default returns std::nullopt on both axes -- fully resizable --
        and a concrete component overrides one or both to forward its own config's fixed fields.
        std::optional<int> is used end-to-end deliberately, so "fixed, but no size given" is
        unrepresentable rather than being a state to check for.

        Not useful on its own for a layout decision: consult isResizable(), or read both axes and
        branch per axis the way layoutRow() does.
    */
    [[nodiscard]] virtual std::optional<int> getFixedWidth() const;

    /** This component's fixed height in pixels, or std::nullopt if that axis flexes. */
    [[nodiscard]] virtual std::optional<int> getFixedHeight() const;

    /**
        True only when both axes flex. Derived from the two getters and deliberately not virtual,
        so no subclass can answer it inconsistently with them.
    */
    [[nodiscard]] bool isResizable() const { return !getFixedWidth().has_value() && !getFixedHeight().has_value(); }

    /**
        The EdgeType key for this component's margin -- the band OUTSIDE its border -- or
        std::nullopt for no margin at all (settled 2026-07-26).

        Same forwarding shape as getFixedWidth(): the default returns std::nullopt, and a concrete
        component overrides it to hand back its own config's margin key. BaseComponent resolves the
        key but never holds a config itself, which is what keeps the two families that cannot derive
        this class able to re-declare the same contract locally.
    */
    [[nodiscard]] virtual std::optional<ConfigKeys::EdgeType> getMarginKey() const;

    /** The EdgeType key for this component's padding -- the band INSIDE its border -- or std::nullopt. */
    [[nodiscard]] virtual std::optional<ConfigKeys::EdgeType> getPaddingKey() const;

    /**
        This component's local bounds with the margin removed: the box its border is drawn on.

        Resolved against CURRENT bounds on every call and never cached, so it tracks resizes rather
        than baking in a size at construction. Returns getLocalBounds() unchanged when no margin key
        is set, so a component with no margin pays nothing for asking.

        The result is clamped to a non-negative size: a margin wider than the component yields an
        empty rectangle, never a negative one. Insets larger than their box are a layout outcome
        rather than a programming error, so this does not assert.

        Throws if the margin key is set but was never populated in ConfigFactory -- the same
        contract every config getter carries.
    */
    [[nodiscard]] juce::Rectangle<int> getBorderBounds() const;

    /**
        getBorderBounds() with the padding removed: the box this component's own internals -- text,
        value bars, child widgets -- are laid out and painted within.

        The full band order is bounds -> minus margin -> border -> minus padding -> content,
        matching CSS. Callable from any hand-written resized() or paint(); layoutRow() is one caller
        among many rather than the owner of this logic.

        Edges are scaled by GlobalScaleManager's editor-wide step, but ONLY when this component is
        not already transformed. A component that layoutRow() gave a fixed axis carries an
        AffineTransform::scale(step) that already cascades to everything painted inside it, so
        scaling the edges here too would apply the step twice. An untransformed component renders
        1:1 and must scale its own edges, or they would stay at full size while everything around
        them shrank.

        Clamped to a non-negative size, and throws on an unpopulated key, as getBorderBounds() is.
    */
    [[nodiscard]] juce::Rectangle<int> getContentBounds() const;

    /**
        The font height this component should actually render at, given the maximum its config
        authored.

        A config's textHeight is a MAXIMUM, not a fixed size (settled 2026-08-07). The authored
        value is what the text renders at whenever the box can hold it; a box too short to hold it
        caps it instead of letting the text overflow. That makes a component self-consistent at any
        size rather than only at the one it was authored against.

        Constrained by the content box's HEIGHT only -- never by the measured width of the string
        being drawn. A width fit would make two components sharing one config render at different
        sizes whenever their text differed in length, and would resize a value mid-drag as it
        gained a digit or a minus sign. Text too wide for its box still overflows horizontally;
        that is deliberate, and is a width-allocation problem rather than a font-sizing one.

        @param maxTextHeight The config's authored textHeight, in unscaled pixels.
    */
    [[nodiscard]] float resolveTextHeight(int maxTextHeight) const;

    /**
        This component's total horizontal margin -- left + right -- scaled exactly as
        getBorderBounds() scales it. Zero when no margin key is set.

        For a parent sizing a slot: the margin lives INSIDE this component's own bounds, so handing
        it a slot of exactly the size it should render at would render that size minus the margin.
        Add this to the intended render size to get the slot size instead.
    */
    [[nodiscard]] int getTotalMarginWidth() const;

    /** This component's total vertical margin -- top + bottom -- scaled as getTotalMarginWidth() is. */
    [[nodiscard]] int getTotalMarginHeight() const;

    /**
        Lays `children` out along `direction`'s main axis within `bounds`, via juce::FlexBox.

        Per axis: a flexible axis gets flexGrow = flexShrink = 1, so every flexible sibling splits
        the remaining space evenly; a fixed axis keeps the child's own declared size regardless of
        `bounds`. A child fixed only on the cross axis is aligned by `fixedChildAlignment`
        (flexStart by default -- top in a row, left in a column) rather than stretched; a child
        flexible on the cross axis always stretches to fill it, which is FlexBox's own default, and
        `fixedChildAlignment` means nothing for it.

        Virtual with a working default rather than a free function, specifically so a subclass can
        substitute a different distribution strategy -- weighted growth instead of the even split,
        say. A parent still has to call it from its own resized(); this never runs by itself.

        Every fixed-axis child is rendered at the one editor-wide downscale step via a uniform
        AffineTransform::scale(). The child's logical bounds stay at its authored constants, with
        any flexing axis compensated so the transformed footprint still fills its slot exactly --
        only the on-screen footprint shrinks. A child with no fixed axis, or a step of 1.0, has any
        previous transform cleared. Recomputed from scratch on every call, with no hysteresis.

        There is exactly one transform application point per component, and that is load-bearing
        rather than incidental: a JUCE transform cascades to everything painted inside a component,
        so two levels each applying their own step would multiply. Do not reintroduce a per-child
        or per-row scale calculation here.
    */
    virtual void layoutRow(const std::vector<BaseComponent*>& children, juce::Rectangle<int> bounds,
                           juce::FlexBox::Direction direction = juce::FlexBox::Direction::row,
                           juce::FlexItem::AlignSelf fixedChildAlignment = juce::FlexItem::AlignSelf::flexStart);

protected:
    /**
        Adopts the config-declared fixed size, per axis. A flexing axis keeps whatever size the
        component already has.

        MUST be called from the end of a concrete class's own constructor body, and never from a
        base constructor. A virtual call during base construction dispatches to the base's
        implementation rather than the derived override, so the fixed getters only resolve
        correctly once the derived constructor is running. Calling it there is what guarantees a
        fixed axis is established before any parent's layoutRow() first reads it.
    */
    void applyFixedSizeFromConfig();

private:
    /**
        Resolves one optional key to its EdgeConfig and scales the four edges by the step, as the
        single place both the trimming and the extent accessors get their numbers from.

        @param key The EdgeType to resolve. std::nullopt yields an all-zero border.
    */
    [[nodiscard]] juce::BorderSize<int> resolveEdges(std::optional<ConfigKeys::EdgeType> key) const;

    /**
        Trims `key`'s resolved edges off `bounds`, clamping the result to a non-negative size.

        @param bounds The rectangle to trim. Returned unchanged when `key` is std::nullopt.
        @param key    The EdgeType to resolve, or std::nullopt for no inset.
    */
    [[nodiscard]] juce::Rectangle<int> removeEdges(juce::Rectangle<int> bounds,
                                                   std::optional<ConfigKeys::EdgeType> key) const;

    JUCE_DECLARE_NON_COPYABLE (BaseComponent)
};
