/*
  ==============================================================================

    TextEntryComponent.cpp

  ==============================================================================
*/

#include <JuceHeader.h>
#include "TextEntryComponent.h"

#include "Core/Managers/ColorManager.h"
#include "Core/Managers/FontManager.h"
#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

TextEntryComponent::TextEntryComponent(const ConfigKeys::TextEntryType key)
    : config(ConfigFactory::getInstance().getTextEntryConfig(key))
{
    // Single-line throughout: Return is a commit gesture here, not a newline, which is what makes
    // onReturnKey usable as "the user is done" rather than as one more character.
    setMultiLine(false);
    setReturnKeyStartsNewLine(false);

    // Selecting on focus is what makes the field replace-by-default. It appears already holding the
    // current value, and typing is expected to overwrite rather than append to it.
    setSelectAllWhenFocused(true);

    setWantsKeyboardFocus(true);
}

void TextEntryComponent::paint(juce::Graphics& g)
{
    applyStyle();

    // Not juce::TextEditor::paint(), which asks the LookAndFeel to fill getWidth() x getHeight() --
    // the component's whole bounds, margin band included. That is the same defect fillAll() had in
    // the draggable label, and leaving the margin untouched is the one thing the box model asks of
    // a paint routine.
    g.setColour(resolveColour(config.getBackgroundKey()));
    g.fillRect(getBorderBounds());
}

void TextEntryComponent::paintOverChildren(juce::Graphics& g)
{
    // Chained for the placeholder text JUCE draws in this pass. Its outline pass draws nothing,
    // because applyStyle() points both outline colours at a transparent one -- ours is drawn below
    // instead, on the border box and at the config's width, neither of which LookAndFeel_V4 offers
    // (it draws over the full bounds, at a width of 1 or 2 depending on focus).
    juce::TextEditor::paintOverChildren(g);

    // drawRect contains its stroke inside the rectangle it is given, so the outline sits wholly
    // within the border box and none of it bleeds into the margin.
    g.setColour(resolveColour(config.getOutlineKey()));
    g.drawRect(getBorderBounds(), (int) config.getOutlineWidth());
}

void TextEntryComponent::resized()
{
    // juce::TextEditor lays its own text out inside its borderSize, which it insets from the full
    // component bounds -- so that one number has to carry this widget's margin AND its padding, or
    // the text would sit inside the margin band the parent's layout reserved. Derived from the box
    // model's own boxes rather than from the EdgeConfig directly, so the global-scale rule stays in
    // one place instead of being reimplemented here.
    const auto bounds = getLocalBounds();
    const auto content = getContentBounds();

    const juce::BorderSize<int> desired(content.getY() - bounds.getY(),
                                        content.getX() - bounds.getX(),
                                        bounds.getBottom() - content.getBottom(),
                                        bounds.getRight() - content.getRight());

    if (getBorder() != desired)
    {
        // setBorder() calls resized() itself. That re-enters here, finds the border already
        // matching, and falls through to the base call below -- so this returns rather than
        // running it twice. Without the comparison it would not terminate at all.
        setBorder(desired);
        return;
    }

    juce::TextEditor::resized();
}

void TextEntryComponent::visibilityChanged()
{
    if (isVisible())
    {
        takeFocusWhenShowing();
    }
    else
    {
        // Cleared here rather than in takeFocusWhenShowing(), so the next time this field is shown
        // it takes focus again -- one grab per showing, not one per lifetime.
        hasTakenFocus = false;
        returnFocus();
    }
}

void TextEntryComponent::parentHierarchyChanged()
{
    if (isVisible())
        takeFocusWhenShowing();
}

void TextEntryComponent::takeFocusWhenShowing()
{
    // grabKeyboardFocus() lands only on a component that is *showing*: visible, with every ancestor
    // visible, under a real window. An owner that builds this field in its own constructor makes it
    // visible before any of that is true, so becoming visible is the wrong moment to grab -- JUCE
    // drops the grab and only says so through an assertion that fires under a debugger, and the
    // field sits there unfocused until the user clicks it. Being parented is the other half of the
    // same event, which is why both callbacks route here and why the test is isShowing().
    if (! takesFocusWhenShown || hasTakenFocus || ! isShowing())
        return;

    // Captured at the moment focus actually moves, not at the visibility change -- with the grab now
    // deferred until the field is parented, those are two different moments and only this one is
    // about to be true.
    previouslyFocused = juce::Component::getCurrentlyFocusedComponent();
    hasTakenFocus = true;

    grabKeyboardFocus();
}

void TextEntryComponent::applyStyle()
{
    const auto textColour = resolveColour(config.getTextKey());

    setColour(juce::TextEditor::textColourId, textColour);
    setColour(juce::TextEditor::highlightColourId, resolveColour(config.getSelectionKey()));

    // Selected text keeps the ordinary text colour rather than inverting: the selection band is
    // what marks the selection, and a second colour change on top of it only costs legibility.
    setColour(juce::TextEditor::highlightedTextColourId, textColour);
    setColour(juce::CaretComponent::caretColourId, resolveColour(config.getCaretKey()));

    // JUCE's own outline is suppressed rather than configured -- see paintOverChildren().
    setColour(juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
    setColour(juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack);

    const auto font = FontManager::getInstance().get(config.getFont())
                          .withHeight(resolveTextHeight(config.getTextHeight()));

    // Both calls below repaint, and this runs from paint(), so both are guarded on the value
    // actually differing -- unguarded, either would schedule a repaint from inside every repaint.
    // They are separate because they answer separate questions: applyFontToAllText() re-colours as
    // a side effect, so it covers a colour change only when the font changed in the same pass.
    if (getFont() != font)
    {
        applyFontToAllText(font, true);
        appliedTextColour = textColour;
    }
    else if (appliedTextColour != textColour)
    {
        // setColour(textColourId) alone governs text added afterwards; JUCE's own documentation
        // notes that recolouring text already in the editor takes this second call.
        applyColourToAllText(textColour, true);
        appliedTextColour = textColour;
    }
}

juce::Colour TextEntryComponent::resolveColour(const ConfigKeys::StateColorType key) const
{
    // Single-state role: this widget never reads hover or select, so .getBase() is the whole of it.
    const auto& stateColor = ConfigFactory::getInstance().getStateColorConfig(key);

    return ColorManager::getInstance().get(stateColor.getBase());
}

void TextEntryComponent::returnFocus()
{
    // The SafePointer is the whole guard: whatever had focus when this field opened may have been
    // deleted while it was open, and a popup's own owner is the obvious case.
    if (previouslyFocused != nullptr && previouslyFocused != this)
        previouslyFocused->grabKeyboardFocus();

    previouslyFocused = nullptr;
}

bool TextEntryComponent::activate()
{
    grabKeyboardFocus();
    return true;
}
