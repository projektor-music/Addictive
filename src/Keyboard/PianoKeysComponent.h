/*
  ==============================================================================

    PianoKeysComponent.h
    Created: 3 Oct 2026 12:55:12pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <bitset>
#include <map>
#include <optional>

#include "Core/MusicalScale/MusicalScale.h"
#include "Graphics/Components/BaseComponent.h"
#include "Keyboard/KeyboardInput.h"
#include "Keyboard/KeyboardStripConfig.h"

//==============================================================================

/**
    The playable keys: drawn from the strip's config, played with the mouse, and lit for any sounding note.

    The leftmost key is the config's lowest note and keys continue rightward until the bounds run out;
    the last one is cut off at the right edge rather than squeezed, and once every key up to MIDI 127
    fits, all of them widen evenly so the strip stays full. Velocity follows where a key is
    pressed, top soft to bottom 127; dragging down on a held key sends aftertouch, and dragging onto
    another key plays it instead.
*/
class PianoKeysComponent  : public BaseComponent,
                            private juce::Timer
{
public:
    /** `config` and `input` must outlive this. */
    PianoKeysComponent(const KeyboardStripConfig& config, KeyboardInput& input);

    /** Releases a note still held by the mouse. */
    ~PianoKeysComponent() override;

    void paint(juce::Graphics& g) override;

    /** Settles the key widths for the new bounds. */
    void resized() override;

    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;

    /** The scale keys are dimmed against; Off dims nothing. Repaints. */
    void setScaleChoice(MusicalScale::Choice choice);

    /** Turns computer-keyboard playing on or off; turning it off releases every note it holds. */
    void setQwertyEnabled(bool enabled);

    bool keyPressed(const juce::KeyPress& key) override;
    /** Releases every computer-keyboard note whose key is no longer down; never consumes the event. */
    bool keyStateChanged(bool isKeyDown) override;
    void focusLost(FocusChangeType cause) override;

    /** Whether `note` is a black key. */
    [[nodiscard]] static bool isBlackKey(int note) noexcept;

    /** The velocity, 1..127, of a press `y` pixels into a key spanning `keyTop` to `keyTop + keyHeight`. */
    [[nodiscard]] static int velocityFor(float y, float keyTop, float keyHeight) noexcept;

    /** How many white keys lie from `lowestNote` up to MIDI 127. */
    [[nodiscard]] static int whiteKeyCount(int lowestNote) noexcept;

    /** How often lit keys are re-checked. */
    static constexpr int pollIntervalMs = 33;

private:
    void timerCallback() override;

    /** The note under `position`, black keys first, or std::nullopt when it is over no key. */
    [[nodiscard]] std::optional<int> noteAt(juce::Point<float> position) const;

    /** The rectangle of `note` in local coordinates; empty when the note is left of the lowest. */
    [[nodiscard]] juce::Rectangle<float> keyBounds(int note) const;

    /** The highest note whose key starts inside the bounds. */
    [[nodiscard]] int highestVisibleNote() const;

    /** Starts `note` with the velocity `position` gives it. */
    void press(int note, juce::Point<float> position);

    /** Releases every note the computer keyboard holds. */
    void releaseQwertyNotes();

    const KeyboardStripConfig& config;
    KeyboardInput& input;

    // The note the mouse holds, and where it was pressed, for aftertouch and glissando.
    std::optional<int> mouseNote;
    float pressY = 0.0f;
    int lastPressure = 0;

    // Which notes were lit at the last poll, so a repaint happens only on a change.
    std::bitset<128> lit;

    // The widths resized() settled on: the config's, or wider so every key up to MIDI 127 fills the bounds.
    float whiteWidth = 0.0f;
    float blackWidth = 0.0f;

    // Dims the keys outside it; never changes what a key plays.
    MusicalScale::Choice scaleChoice;

    bool qwertyEnabled = false;
    int qwertyBase = KeyboardInput::qwertyDefaultBase;

    // Key code -> the note it started, so a release ends the note it began even after an octave shift.
    std::map<int, int> qwertyNotes;
};
