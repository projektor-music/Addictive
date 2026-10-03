/*
  ==============================================================================

    QwertyNoteInput.h
    Created: 3 Oct 2026 7:38:40pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <map>

#include "Keyboard/KeyboardInput.h"

//==============================================================================

/**
    Plays notes from the computer keyboard while enabled, for any key that reaches the component it listens on.

    Ableton's layout from KeyboardInput: A is the base C, Z and X shift the octave, every note at a fixed
    velocity. A key with Ctrl, Alt or Command held is never a note.

    Threading: message thread only.
*/
class QwertyNoteInput  : public juce::KeyListener,
                         private juce::Timer
{
public:
    /** `input` must outlive this. */
    explicit QwertyNoteInput(KeyboardInput& input);

    /** Releases every note it still holds. */
    ~QwertyNoteInput() override;

    /** Turns playing on or off; off releases every held note. */
    void setEnabled(bool shouldBeEnabled);

    [[nodiscard]] bool isEnabled() const noexcept { return enabled; }

    /** Starts a note or shifts the octave; consumes only the keys it uses. */
    bool keyPressed(const juce::KeyPress& key, juce::Component* originatingComponent) override;

    /** Releases every held note whose key is no longer down; never consumes the event. */
    bool keyStateChanged(bool isKeyDown, juce::Component* originatingComponent) override;

    /** How often held keys are re-checked, so a key released while the window lacked focus still ends its note. */
    static constexpr int releasePollMs = 30;

private:
    /** Releases every held note whose key is no longer down, and stops the poll once none are held. */
    void timerCallback() override;

    /** Releases every held note whose key is no longer down. */
    void releaseLiftedKeys();

    /** Releases every held note. */
    void releaseAll();

    KeyboardInput& input;
    bool enabled = false;
    int base = KeyboardInput::qwertyDefaultBase;

    // Key code -> the note it started, so a release ends the note it began even after an octave shift.
    std::map<int, int> heldNotes;
};
