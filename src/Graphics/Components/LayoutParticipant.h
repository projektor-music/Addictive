/*
  ==============================================================================

    LayoutParticipant.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <optional>

#include "Graphics/Configs/ConfigKeys.h"

//==============================================================================
/**
    The layout contract shared by every widget the box model applies to.

    Exists because juce::Slider and juce::Viewport declare juce::Component as a plain base rather
    than a virtual one, so a class deriving either of them cannot also derive BaseComponent. This
    class holds the contract and its maths without deriving juce::Component at all, letting all
    three families implement one shared definition instead of duplicating it.

    An implementer must provide asComponent(). Everything else has a default: the four getters
    return std::nullopt, which is "no fixed size, no margin, no padding".

    This class queries; it never acts on its own bounds. A widget's size is decided by its parent's
    resized() and nowhere else, so nothing here calls setBounds() on its implementer.
*/
class LayoutParticipant
{
public:
    virtual ~LayoutParticipant() = default;

    /**
        This participant as a juce::Component.

        The box maths below needs getLocalBounds(), getTransform() and isTransformed(), which live
        on juce::Component -- and this class deliberately does not derive it. Every implementer
        returns *this; the two overloads exist because all the helpers below are const.
    */
    [[nodiscard]] virtual juce::Component&       asComponent()       = 0;
    [[nodiscard]] virtual const juce::Component& asComponent() const = 0;

    /**
        This widget's fixed width in pixels, or std::nullopt if that axis flexes
        (settled 2026-07-10).

        A value means the widget keeps exactly that many pixels on that axis regardless of what
        its container offers. The default returns std::nullopt on both axes -- fully resizable --
        and a concrete widget overrides one or both to forward its own config's fixed fields.
        std::optional<int> is used end-to-end deliberately, so "fixed, but no size given" is
        unrepresentable rather than being a state to check for.

        Not useful on its own for a layout decision: consult isResizable(), or read both axes and
        branch per axis the way BaseComponent::layoutRow() does.
    */
    [[nodiscard]] virtual std::optional<int> getFixedWidth() const;

    /** This widget's fixed height in pixels, or std::nullopt if that axis flexes. */
    [[nodiscard]] virtual std::optional<int> getFixedHeight() const;

    /** Whether layoutRow() renders this at the editor-wide downscale step; false keeps its authored size. */
    [[nodiscard]] virtual bool followsEditorScale() const { return true; }

    /**
        True only when both axes flex. Derived from the two getters and deliberately not virtual,
        so no subclass can answer it inconsistently with them.
    */
    [[nodiscard]] bool isResizable() const { return !getFixedWidth().has_value() && !getFixedHeight().has_value(); }

    /**
        The EdgeType key for this widget's margin -- the band OUTSIDE its border -- or
        std::nullopt for no margin at all (settled 2026-07-26).

        Same forwarding shape as getFixedWidth(): the default returns std::nullopt, and a concrete
        widget overrides it to hand back its own config's margin key. This class resolves the key
        but never holds a config itself, which is what lets one definition serve families whose
        JUCE base classes have nothing else in common.
    */
    [[nodiscard]] virtual std::optional<ConfigKeys::EdgeType> getMarginKey() const;

    /** The EdgeType key for this widget's padding -- the band INSIDE its border -- or std::nullopt. */
    [[nodiscard]] virtual std::optional<ConfigKeys::EdgeType> getPaddingKey() const;

    /**
        This widget's local bounds with the margin removed: the box its border is drawn on.

        Resolved against CURRENT bounds on every call and never cached, so it tracks resizes rather
        than baking in a size at construction. Returns the local bounds unchanged when no margin key
        is set, so a widget with no margin pays nothing for asking.

        The result is clamped to a non-negative size: a margin wider than the widget yields an
        empty rectangle, never a negative one. Insets larger than their box are a layout outcome
        rather than a programming error, so this does not assert.

        Throws if the margin key is set but was never populated in ConfigFactory -- the same
        contract every config getter carries.
    */
    [[nodiscard]] juce::Rectangle<int> getBorderBounds() const;

    /**
        getBorderBounds() with the padding removed: the box this widget's own internals -- text,
        value bars, child widgets -- are laid out and painted within.

        The full band order is bounds -> minus margin -> border -> minus padding -> content,
        matching CSS. Callable from any hand-written resized() or paint(); BaseComponent::layoutRow()
        is one caller among many rather than the owner of this logic.

        Edges are scaled by GlobalScaleManager's editor-wide step, but ONLY when this widget is
        not already transformed. A widget that layoutRow() gave a fixed axis carries an
        AffineTransform::scale(step) that already cascades to everything painted inside it, so
        scaling the edges here too would apply the step twice. An untransformed widget renders
        1:1 and must scale its own edges, or they would stay at full size while everything around
        them shrank.

        Clamped to a non-negative size, and throws on an unpopulated key, as getBorderBounds() is.
    */
    [[nodiscard]] juce::Rectangle<int> getContentBounds() const;

    /**
        This widget's total horizontal margin -- left + right -- scaled exactly as
        getBorderBounds() scales it. Zero when no margin key is set.

        For a parent sizing a slot: the margin lives INSIDE this widget's own bounds, so handing
        it a slot of exactly the size it should render at would render that size minus the margin.
        Add this to the intended render size to get the slot size instead.
    */
    [[nodiscard]] int getTotalMarginWidth() const;

    /** This widget's total vertical margin -- top + bottom -- scaled as getTotalMarginWidth() is. */
    [[nodiscard]] int getTotalMarginHeight() const;

    /**
        The left plus right padding this participant insets its content by, in resolved pixels.

        The padding counterpart of getTotalMarginWidth(), and public for the same reason: a caller
        sizing something to fit this participant's content needs the number, and resolving it from
        the config itself would miss the global scale step that resolveEdges() applies. Zero when no
        padding key is set.
    */
    [[nodiscard]] int getTotalPaddingWidth() const;

    /** The padding's top and bottom insets summed, the vertical twin of getTotalPaddingWidth(). */
    [[nodiscard]] int getTotalPaddingHeight() const;

    /**
        The font height this widget should actually render at, given the maximum its config
        authored.

        A config's textHeight is a MAXIMUM, not a fixed size (settled 2026-08-07). The authored
        value is what the text renders at whenever the box can hold it; a box too short to hold it
        caps it instead of letting the text overflow. That makes a widget self-consistent at any
        size rather than only at the one it was authored against.

        Constrained by the content box's HEIGHT only -- never by the measured width of the string
        being drawn. A width fit would make two widgets sharing one config render at different
        sizes whenever their text differed in length, and would resize a value mid-drag as it
        gained a digit or a minus sign. Text too wide for its box still overflows horizontally;
        that is deliberate, and is a width-allocation problem rather than a font-sizing one.

        @param maxTextHeight The config's authored textHeight, in unscaled pixels.
    */
    [[nodiscard]] float resolveTextHeight(int maxTextHeight) const;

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
};
