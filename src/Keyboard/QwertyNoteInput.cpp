/*
  ==============================================================================

    QwertyNoteInput.cpp
    Created: 3 Oct 2026 7:38:40pm
    Author:  Projektor

  ==============================================================================
*/

#include "QwertyNoteInput.h"

//==============================================================================

QwertyNoteInput::QwertyNoteInput(KeyboardInput& input)
    : input(input)
{
}

QwertyNoteInput::~QwertyNoteInput()
{
    releaseAll();
}

void QwertyNoteInput::setEnabled(bool shouldBeEnabled)
{
    enabled = shouldBeEnabled;

    if (! enabled)
        releaseAll();
}

bool QwertyNoteInput::keyPressed(const juce::KeyPress& key, juce::Component*)
{
    if (! enabled)
        return false;

    // A modified key is a shortcut, never a note.
    const auto modifiers = key.getModifiers();

    if (modifiers.isCtrlDown() || modifiers.isAltDown() || modifiers.isCommandDown())
        return false;

    const auto character = juce::CharacterFunctions::toLowerCase(key.getTextCharacter());

    if (character == 'z' || character == 'x')
    {
        base = KeyboardInput::shiftQwertyBase(base, character == 'z' ? -1 : 1);
        return true;
    }

    const auto semitone = KeyboardInput::qwertySemitone(character);

    // Anything outside the layout falls through, so navigation keeps its keys.
    if (! semitone.has_value())
        return false;

    // A held key auto-repeats; only its first press starts a note.
    if (heldNotes.contains(key.getKeyCode()))
        return true;

    if (const auto note = base + *semitone; note >= 0 && note < 128)
    {
        input.noteOn(note, KeyboardInput::qwertyVelocity);
        heldNotes[key.getKeyCode()] = note;
        startTimer(releasePollMs);
    }

    return true;
}

bool QwertyNoteInput::keyStateChanged(bool, juce::Component*)
{
    releaseLiftedKeys();
    return false;
}

void QwertyNoteInput::timerCallback()
{
    releaseLiftedKeys();

    if (heldNotes.empty())
        stopTimer();
}

void QwertyNoteInput::releaseLiftedKeys()
{
    for (auto it = heldNotes.begin(); it != heldNotes.end();)
    {
        if (juce::KeyPress::isKeyCurrentlyDown(it->first))
        {
            ++it;
            continue;
        }

        input.noteOff(it->second);
        it = heldNotes.erase(it);
    }
}

void QwertyNoteInput::releaseAll()
{
    for (const auto& [keyCode, note] : heldNotes)
        input.noteOff(note);

    heldNotes.clear();
    stopTimer();
}
