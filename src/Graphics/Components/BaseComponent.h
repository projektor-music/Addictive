/*
  ==============================================================================

    BaseComponent.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <optional>
#include <vector>

#include "Graphics/Components/LayoutParticipant.h"
#include "Graphics/Navigation/Navigable.h"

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
    yields two ambiguous Component subobjects. What those families no longer have to duplicate is
    the layout contract: all three inherit it from LayoutParticipant, which is Component-free and
    so sits under any of the branches. They still duplicate a few lines of hover/press
    bookkeeping, and still share colour resolution through StateColorConfig::getColor(), a
    value-object method neither branch has to inherit.

    The layout contract -- the per-axis fixed-size getters, the margin and padding keys, and the
    box model built on them -- is not declared here. It lives on LayoutParticipant, which this
    class inherits alongside juce::Component. No diamond results: LayoutParticipant does not derive
    juce::Component, so there is exactly one Component subobject and no virtual inheritance
    anywhere.

    Every widget is a Navigable, Transparent by default; a subclass that is a stop calls
    setNavigationRole(), which also makes it want keyboard focus.

    This class queries; it never acts on its own bounds. A component's size is decided by its
    parent's resized() and nowhere else, so nothing here calls setBounds() on itself and nothing
    here hijacks resized().
*/
class BaseComponent  : public juce::Component, public LayoutParticipant, public Navigable
{
public:
    /**
        Which of a fixed axis's two descriptions applyScaledFootprint() treats as authoritative.

        The two are normally the same number: a caller that built the footprint as
        round(fixed * step) has said the same thing twice, and taking the authored constant is that
        number without a division's rounding. `exact` exists for the caller that deliberately made
        them differ.
    */
    enum class FootprintFit
    {
        /**
            A fixed axis resolves to its authored constant; only a flexing axis is divided out.

            The default, and what a row member wants: the child lays its own interior out at exactly
            the size it was designed against, whatever the step.
        */
        authoredFixedAxes,

        /**
            Every axis is the footprint divided by the step, fixed or not.

            For a caller whose footprint is deliberately NOT round(fixed * step) -- the chain strip
            adds one unscaled outline column to its locked slot's footprint, and under the default
            that column would silently vanish at every step below 1.0. The cost is that the child
            lays out at a slightly different logical size than it declares.
        */
        exact
    };

    BaseComponent() = default;
    ~BaseComponent() override;

    /** This component as a juce::Component, for LayoutParticipant's box maths. */
    [[nodiscard]] juce::Component&       asComponent()       override { return *this; }
    [[nodiscard]] const juce::Component& asComponent() const override { return *this; }

    /** This component as a navigable. */
    [[nodiscard]] juce::Component& asNavigableComponent() override { return *this; }

    /** Transparent until a subclass says otherwise. */
    [[nodiscard]] Role getNavigationRole() const override { return navigationRole; }

    /** A level is a group, a Transparent component is ignored so its children are promoted, and a leaf keeps JUCE's default until it overrides this. */
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;

    /**
        Lays `children` out along `direction`'s main axis within `bounds`, via juce::FlexBox.

        Takes LayoutParticipant*, not BaseComponent*, so a row may mix panels with sliders and
        viewports -- the two families that cannot derive BaseComponent. A BaseComponent* converts
        implicitly, so existing call sites are unaffected; a std::vector<BaseComponent*> does NOT,
        since vectors of different element types are unrelated, so a caller holding one must
        declare it as std::vector<LayoutParticipant*> instead.

        Stays a BaseComponent member rather than moving onto LayoutParticipant: only a parent lays
        out a row, and a parent doing so is always a BaseComponent. Moving it would widen the
        contract for no caller.

        Per axis: a flexible axis gets flexGrow = flexShrink = 1, so every flexible sibling splits
        the remaining space evenly; a fixed axis keeps the child's own declared size regardless of
        `bounds`. A child fixed only on the cross axis is aligned by `fixedChildAlignment`
        (flexStart by default -- top in a row, left in a column) rather than stretched; a child
        flexible on the cross axis always stretches to fill it, which is FlexBox's own default, and
        `fixedChildAlignment` means nothing for it.

        Virtual with a working default rather than a free function, specifically so a subclass can
        substitute a different distribution strategy -- weighted growth instead of the even split,
        say. A parent still has to call it from its own resized(); this never runs by itself.

        Every fixed-axis child is rendered at the one editor-wide downscale step, by handing its
        FlexBox-assigned footprint to applyScaledFootprint(). The child's logical bounds stay at its
        authored constants, with any flexing axis compensated so the transformed footprint still
        fills its slot exactly -- only the on-screen footprint shrinks. A child with no fixed axis,
        or a step of 1.0, has any previous transform cleared. Recomputed from scratch on every call,
        with no hysteresis. A child whose followsEditorScale() is false keeps its authored size at step 1.0.

        There is exactly one transform application point per component, and that is load-bearing
        rather than incidental: a JUCE transform cascades to everything painted inside a component,
        so two levels each applying their own step would multiply. Do not reintroduce a per-child
        or per-row scale calculation here.
    */
    virtual void layoutRow(const std::vector<LayoutParticipant*>& children, juce::Rectangle<int> bounds,
                           juce::FlexBox::Direction direction = juce::FlexBox::Direction::row,
                           juce::FlexItem::AlignSelf fixedChildAlignment = juce::FlexItem::AlignSelf::flexStart);

protected:
    /**
        Places `child` so it occupies `footprint` on screen while its own layout still runs at its
        authored, unscaled size.

        The editor-wide downscale has exactly one application point and this is it. setTransform()
        scales a component's logical bounds AND its position together, relative to its parent's
        origin, so to land back on `footprint` the logical rectangle handed to setBounds() is
        `footprint` divided by `step` on all four components. Under FootprintFit::authoredFixedAxes a
        fixed axis instead resolves to its authored constant directly, which is the same number
        without the round trip through a division; a flexing axis is compensated so its transformed
        size still fills the footprint.

        A `step` of 1.0 or above clears any previous transform and sets `footprint` directly, and the
        two `fit` modes agree there. Stateless: recomputed fresh every pass, with no hysteresis, so
        calling it repeatedly with the same arguments is free of side effects.

        Protected and static: only a parent places a child, and this needs no state of the parent's.
        A component that positions a fixed-size child itself rather than through layoutRow() MUST go
        through here -- doing it by hand opts that child out of the downscale silently, with no
        compiler error and with correct results at the reference size.

        @param child     The child to place. Its own getFixedWidth()/getFixedHeight() decide which
                         axes resolve to an authored constant.
        @param footprint The on-screen rectangle it should occupy, in its parent's coordinates.
        @param step      The editor-wide scale, from GlobalScaleManager::getScale().
        @param fit       Whether a fixed axis snaps to its authored constant or honours `footprint`.
    */
    static void applyScaledFootprint(LayoutParticipant& child, juce::Rectangle<int> footprint, float step,
                                     FootprintFit fit = FootprintFit::authoredFixedAxes);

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

    /** Sets this component's role; any role but Transparent also makes it want keyboard focus. */
    void setNavigationRole(Role role);

private:
    Role navigationRole = Role::Transparent;

    JUCE_DECLARE_NON_COPYABLE (BaseComponent)
};
