/*
  ==============================================================================

    TextEntryComponent.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <optional>

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Components/TextEntryConfig.h"

#include "Graphics/Components/BaseTextEditorComponent.h"
#include "Graphics/Navigation/Navigable.h"

//==============================================================================
/**
    A single-line, styled, config-driven field the user can type into.

    The first component in the plugin that accepts a keystroke. It is built as general
    infrastructure rather than as part of whatever places it first -- a parameter-value popup, a
    preset-name field, a menu search box and the config editor all want the same widget, and the
    alternative was each of them growing its own.

    Behaviour comes from juce::TextEditor unchanged: caret placement, selection, clipboard, IME,
    Home/End and in-field undo are all inherited rather than reimplemented. What this class adds is
    the plugin's box model, its colour roles, and the focus handling below. Its owner reads results
    through JUCE's own onReturnKey / onEscapeKey / onFocusLost callbacks, which are deliberately
    left untouched so the owner decides what committing and cancelling mean.

    Threading: message thread only, like every other component here.

    Focus, and the contract an owner has to know:
      - It takes keyboard focus **once, as soon as it is both visible and parented into a showing
        window** -- not merely on becoming visible. An owner that builds the field inside its own
        constructor and parents itself afterwards gets focus anyway, which is the ordinary case and
        was the one the visible-only rule silently failed. Focus is taken once per showing; a field
        the user has clicked away from is not taken back.
      - It hands focus back to whatever held it when it becomes invisible. **Hiding is what returns
        focus** -- an owner that destroys the field without hiding it first leaves focus wherever it
        was. That is deliberate: reaching for another component from inside a destructor, when the
        thing being torn down may be that component's own parent, is the more dangerous of the two
        behaviours.
      - **Focus is not guaranteed inside a DAW.** Key capture in a plugin window is host-dependent
        and best-effort; some hosts swallow keystrokes for their own shortcuts before the plugin
        sees them. This is a real, user-visible failure mode rather than a note about the future,
        and no amount of correctness here fixes it.
      - There is no keyboard route *to* this field yet. It takes focus when shown; nothing lets a
        user tab or arrow onto it, because the focus-order substrate that would allow it belongs to
        the keyboard-navigation work rather than here.
*/
class TextEntryComponent  : public BaseTextEditorComponent, public Navigable
{
public:
    /**
        Resolves `key`'s config and configures the editor as a single-line field.

        Holds the config by reference for this object's lifetime, so a later style edit is tracked
        rather than snapshotted. Throws if `key` was never registered. Does not set any text --
        the owner does that.
    */
    explicit TextEntryComponent(ConfigKeys::TextEntryType key);

    /**
        This widget's fixed size per axis, forwarded straight from its config.

        The config's two per-axis optionals are the single source of truth; there is deliberately
        no isResizable() field of its own for them to disagree with.
    */
    [[nodiscard]] std::optional<int> getFixedWidth()  const override { return config.getFixedWidth();  }
    [[nodiscard]] std::optional<int> getFixedHeight() const override { return config.getFixedHeight(); }

    /**
        This field's margin and padding keys, forwarded straight from its config.

        The padding is not only forwarded: resized() also feeds it to juce::TextEditor::setBorder(),
        so the inset the text is actually laid out within is the one the config authored.
    */
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey()  const override { return config.getMarginKey();  }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override { return config.getPaddingKey(); }

    /**
        Fills the field's background, having first re-read every colour from the config.

        Deliberately does not chain to juce::TextEditor::paint(), which fills the component's whole
        bounds -- margin band included. See the implementation for why that matters.
    */
    void paint(juce::Graphics& g) override;

    /** Draws the outline, over JUCE's own placeholder-text pass. */
    void paintOverChildren(juce::Graphics& g) override;

    /** Re-derives JUCE's text inset from the box model, then lets juce::TextEditor lay itself out. */
    void resized() override;

    /** Takes keyboard focus if it is now showing; returns it on becoming invisible. */
    void visibilityChanged() override;

    /** Takes keyboard focus if being parented is what made this field showing. */
    void parentHierarchyChanged() override;

    /** This field as a component. */
    [[nodiscard]] juce::Component& asNavigableComponent() override { return *this; }

    /** A leaf: Enter starts typing into it. */
    [[nodiscard]] Role getNavigationRole() const override { return Role::Leaf; }

    /** False: selecting the field leaves arrows to navigation until Enter starts typing. */
    [[nodiscard]] bool takesFocusWhenSelected() const override { return false; }

    /** Enter or Space: takes keyboard focus, so typing begins. */
    bool activate() override;

    /** Whether the field takes keyboard focus as soon as it is showing; call before it is shown. */
    void setTakesFocusWhenShown(bool takesFocus) { takesFocusWhenShown = takesFocus; }

private:
    /**
        Pushes every config colour and the resolved font onto juce::TextEditor.

        Called from paint() rather than from the constructor, so a live style edit is picked up on
        the next repaint instead of being frozen at construction. Safe to call every repaint: the
        colour setters are no-ops when the value is unchanged, and the two calls that would repaint
        are guarded on the value actually differing.
    */
    void applyStyle();

    /** One StateColorType key resolved through ConfigFactory to a live juce::Colour. */
    [[nodiscard]] juce::Colour resolveColour(ConfigKeys::StateColorType key) const;

    /**
        Takes keyboard focus, and records what held it, the first time this field is showing.

        Does nothing while the field is not showing, and nothing once it has already taken focus for
        this showing -- so it is safe to call from every callback that might be the moment the field
        became showing.
    */
    void takeFocusWhenShowing();

    /** Hands focus back to whatever held it before this field took it, if that component still exists. */
    void returnFocus();

    const TextEntryConfig& config;

    // Whatever had focus at the moment this field took it, captured rather than assumed to be the
    // top-level component -- the field can be opened from anywhere. A SafePointer because that
    // component may be gone by the time the field is dismissed.
    juce::Component::SafePointer<juce::Component> previouslyFocused;

    // Whether focus has already been taken for the current showing. Both callbacks that can be the
    // moment the field starts showing route through the same grab, and a hierarchy change can fire
    // long afterwards -- without this, a field the user had clicked away from would take focus back.
    bool hasTakenFocus = false;

    // False for a field that waits for Enter instead of grabbing focus when shown.
    bool takesFocusWhenShown = true;

    // The colour existing text was last painted with. juce::TextEditor's textColourId only affects
    // text added afterwards, so recolouring what is already there takes a separate call -- and that
    // call repaints, so it needs something to compare against.
    juce::Colour appliedTextColour;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TextEntryComponent)
};
