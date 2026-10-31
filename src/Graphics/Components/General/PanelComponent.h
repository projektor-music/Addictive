/*
  ==============================================================================

    PanelComponent.h
    Created: 26 Oct 2025 5:54:53pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <string.h>
#include <set>

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Components/PanelConfig.h"

#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/Interactive/ButtonTextComponent.h"
#include "Graphics/Components/General/HeaderComponent.h"

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"

//==============================================================================
/**
    The base container widget for the plugin's panelled UI.

    It draws its own background and outline, optionally owns a header, and hands subclasses a
    getContentTop() layout anchor plus minimize, floating and close behaviour for free.

    A subclass laying out its own children MUST place them at getContentTop() or below. That Y is
    also the visibility threshold, so a child positioned above it is hidden as "inside the header"
    -- silently, with no error.

    Call order for a subclass's resized(): position your own children first, then call this class's
    resized() last. Its child-visibility pass reads the positions your pass just set, so running it
    first hides everything still sitting at y = 0.

    Whether the panel draws an outline is derived from a colour, not from a flag: paint() skips the
    border when the outline role resolves to the palette's transparent colour. PanelConfig has no
    hasOutline field and cannot have one, because answering the question needs a ConfigFactory
    lookup that would make the include circular -- so the check lives where the colour is already
    being resolved in order to paint it.
*/
class PanelComponent  : public BaseComponent
{
public:
    /**
        Resolves `key`'s config and builds a header if that config names one.

        Holds the config by reference for this object's lifetime. Throws if `key` was never
        registered. Both header callbacks are wired unconditionally -- the header only creates, and
        so only ever fires, a button it actually has, which keeps this class from needing to read
        the header's own config.
    */
    explicit PanelComponent(ConfigKeys::PanelType key);

    ~PanelComponent() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    /**
        Forwards the config's own per-axis optional verbatim.

        std::nullopt forwards as cleanly as a real value, so making a panel fixed on one axis is
        purely a config edit -- no subclass needs to override this pair again.
    */
    [[nodiscard]] std::optional<int> getFixedWidth() const override { return config.getFixedWidth(); }

    /** Forwards the config's own per-axis optional verbatim. */
    [[nodiscard]] std::optional<int> getFixedHeight() const override { return config.getFixedHeight(); }

    /**
        Forwards the config's padding key.

        Note this panel does NOT lay its own children out from getContentBounds(): the header is a
        child placed across the panel's full top edge, which is inside the padding band. The padding
        is read through getContentTop() instead -- see that method.
    */
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override { return config.getPaddingKey(); }

    /**
        Closes the panel, which may destroy it.

        Two distinct behaviours depending on the parent. Under the plugin editor it closes the
        surrounding window, or quits when running standalone -- it does not detach itself. Under any
        other parent it detaches AND calls delete on itself. A caller must therefore treat this
        object as dead afterwards.
    */
    void close();

    /**
        Toggles between full height and header-only height, plus the kept child's height when one is
        set, keeping the edge its config names.

        Restoring returns to the height captured at the moment of minimizing rather than to a
        configured one, so a resize while minimized is discarded on restore -- and, for a
        bottom-anchored panel, to the position captured with it.

        Which edge survives comes from PanelConfig::minimizesToBottom(): the top by default, the
        bottom for a panel pinned to the bottom of the window. Both branches are computed here rather
        than left to an owner, so a panel nobody lays out still minimizes in the declared direction.

        Fires onMinimizeChanged() after the new bounds are set and BEFORE the visibility pass, which
        runs last: that pass reads child positions, and the owner's layout is what decides them.
    */
    void minimize();

    /**
        The height this panel should be given out of the `fullHeight` its owner would otherwise
        assign: header-only, plus the kept child's height when one is set, when minimized; `fullHeight`
        unchanged otherwise.

        Exists so an owner can size a minimized panel without either of them writing the other's
        numbers -- the panel owns whether it is minimized, the owner owns how much space there is.

        The full height is a parameter rather than the panel's own getHeight() because a panel laid
        out by its owner has no independent full height to report: on the first layout pass it has no
        bounds at all, so reporting its own height would ask for zero, be given zero, and stay at zero
        for the editor's whole life.

        @param fullHeight the height the owner intends to give it while it is not minimized.
    */
    [[nodiscard]] int getEffectiveHeight(int fullHeight) const;

    /**
        Keeps `child` showing while minimized, the minimized height growing by `height` to hold it below the header.
        `child` must be this panel's child; nullptr clears it.
    */
    void setKeptWhenMinimized(juce::Component* child, int height);

    /**
        Fired after minimize() has toggled, so an owner can re-run its own layout.

        The owner's layout is authoritative for position: a panel that moved its own Y would be
        overwritten by the next resize and would visibly jump back. Left unwired on every panel
        nobody lays out, in which case minimize()'s own bounds are the final word.

        It must leave every child at the position it should hold once restored, because minimize()
        runs its visibility pass on whatever this leaves behind.
    */
    std::function<void()> onMinimizeChanged;

    /** Draws `title` in this panel's header instead of its config's name; does nothing without a header. */
    void setHeaderTitle(const juce::String& title);

    /** This panel's header's preset browser, or nullptr when it has none. */
    [[nodiscard]] PresetBrowserComponent* getPresetBrowser() const noexcept;

    /** Offers a "Manual" entry in this panel's header's preset menu that calls `handler`; an empty function removes it. Does nothing without a preset browser. */
    void setOpenManualHandler(std::function<void()> handler);

    /**
        The outline's width in whole pixels -- exactly what paint() strokes with.

        Units: pixels, already truncated from the config's float, so a caller inseting content off
        the border does not repeat that cast and cannot drift from what is actually drawn. paint()
        reads this same accessor, so there is one truncation rather than two.

        This is a *stroke-derived* measurement, not authored spacing: content that must clear the
        outline tracks it through here, where content that is deliberately spaced from an edge
        belongs in an EdgeConfig band instead.
    */
    [[nodiscard]] int getOutlineWidth() const { return static_cast<int>(config.getOutlineWidth()); }

    /** Leaves the outline's top edge undrawn, for a panel whose top edge another element's line already draws. */
    void setTopOutlineDrawn(bool shouldDraw) { topOutlineDrawn = shouldDraw; repaint(); }

    /** Makes this panel a navigation level; a panel is Transparent until told. */
    void setNavigationLevel(bool isLevel) { setNavigationRole(isLevel ? Role::Level : Role::Transparent); }

    /** Whether this panel is currently floating. The panel is the source of truth for that state. */
    [[nodiscard]] bool isFloating() const { return floating; }

    /**
        Sets the floating state and pushes it down to the header, which restyles its bars.

        The panel owns this state and the header only mirrors it, so never set it on the header
        directly -- the two would disagree with nothing to detect it.

        **What this DOES mean:** the header draws its floating bar style instead of its docked one.
        That is the whole of it, and it is what FloatingWindowComponent sets the flag for -- a window
        reads as lifted off the interface without needing a second palette.

        **What it does NOT mean, and this is the part worth stating:** setting it on an ordinary
        laid-out panel does not detach that panel. There is no detach-in-place feature. A panel is
        positioned by its parent's resized(), and a flag on the child cannot change that -- so a panel
        with this set stays exactly where it was, drawn slightly differently. Floating windows are a
        separate thing entirely: content HOSTED by a FloatingWindowComponent, which lives in the
        editor's own overlay layer rather than in any panel's layout.
    */
    void setFloating(bool shouldFloat);

    /**
        The Y at which child content must start: below the header strip -- zero-height when
        headerless -- plus the config's top padding.

        This is the same threshold the visibility pass uses, which is why placing a child above it
        hides the child rather than merely overlapping the header.

        A headerless panel returns 0 regardless of what its config says, because this padding means
        "clear of the header" specifically rather than "inset from my top edge".

        Public rather than protected because an OWNER laying out the panel's children itself reads
        this rather than re-deriving the header's height, which leaves out the padding band.
    */
    [[nodiscard]] int getContentTop() const;

    /**
        This panel's header strip, or nullptr when its config declares none.

        A read-only accessor rather than protected ownership: an owner may need to restyle a header at
        runtime -- an insert slot retitles its header to whatever effect occupies it, and rewires the
        close button to empty the slot rather than delete the panel -- but nothing but this class may
        create, destroy or reposition it.
    */
    [[nodiscard]] HeaderComponent* getHeader() const noexcept { return header.get(); }

protected:
    const PanelConfig& config;

private:

    // Captured on minimize so restore can return to it. Only ever read after being written, since
    // minimized starts false.
    int oldHeight;

    bool minimized = false;
    bool floating = false;
    bool topOutlineDrawn = true;

    // The one child minimize() leaves showing, and the height it is given below the header.
    juce::Component::SafePointer<juce::Component> keptChild;
    int keptHeight = 0;

    std::unique_ptr<HeaderComponent> header;

    /** The header strip's height, or 0 when headerless. Resolves the header's own config to ask. */
    int headerStripHeight() const;

    /** getContentTop(), plus the kept child's height when one is set. */
    [[nodiscard]] int minimizedHeight() const;

    /**
        Re-evaluates which children should be visible, hiding any sitting above getContentTop().

        `force` distinguishes an explicit action from a routine pass. Forced, visibility is applied
        authoritatively -- that is what lets restoring from minimized re-show what minimizing hid.
        Unforced, an already-hidden child is left alone *unless this panel is the one that hid it*.

        That distinction is the whole point and cannot be inferred from isVisible() alone: a child
        hidden by external logic (an inactive tab, managed by its parent) must stay hidden through a
        resize, while a child this panel transiently starved must come back once its bounds are
        valid again. Treating both the same way made a transient starvation permanent.
    */
    void updateChildVisibility(bool force = false);

    // The children this panel's own visibility pass hid, as opposed to ones hidden externally.
    // Re-evaluated on every pass regardless of `force`, so a transient starvation can never swallow
    // a child permanently.
    std::set<juce::Component*> childrenHiddenBySelf;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PanelComponent)
};
