/*
  ==============================================================================

    PianoKeysComponent.cpp
    Created: 3 Oct 2026 12:55:12pm
    Author:  Projektor

  ==============================================================================
*/

#include "PianoKeysComponent.h"

#include "Core/Managers/ColorManager.h"
#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

PianoKeysComponent::PianoKeysComponent(const KeyboardStripConfig& config, KeyboardInput& input)
    : config(config), input(input)
{
    setWantsKeyboardFocus(true);
    startTimer(pollIntervalMs);
}

PianoKeysComponent::~PianoKeysComponent()
{
    if (mouseNote.has_value())
        input.noteOff(*mouseNote);

    releaseQwertyNotes();
}

bool PianoKeysComponent::isBlackKey(int note) noexcept
{
    return juce::MidiMessage::isMidiNoteBlack(note);
}

int PianoKeysComponent::velocityFor(float y, float keyTop, float keyHeight) noexcept
{
    return juce::jlimit(1, 127, 1 + juce::roundToInt(126.0f * (y - keyTop) / keyHeight));
}

int PianoKeysComponent::whiteKeyCount(int lowestNote) noexcept
{
    int count = 0;

    for (int note = juce::jmax(0, lowestNote); note < 128; ++note)
        if (! isBlackKey(note))
            ++count;

    return count;
}

void PianoKeysComponent::resized()
{
    const auto configWhite = (float) config.getWhiteKeyWidth();

    whiteWidth = juce::jmax(configWhite, (float) getWidth() / (float) juce::jmax(1, whiteKeyCount(config.getLowestNote())));
    blackWidth = (float) config.getBlackKeyWidth() * whiteWidth / configWhite;
}

void PianoKeysComponent::paint(juce::Graphics& g)
{
    auto& factory = ConfigFactory::getInstance();
    const auto& whiteColours = factory.getStateColorConfig(config.getWhiteKeyKey());
    const auto& blackColours = factory.getStateColorConfig(config.getBlackKeyKey());
    const auto dimmedWhite = factory.getStateColorConfig(config.getDimmedWhiteKeyKey()).getColor(std::nullopt);
    const auto dimmedBlack = factory.getStateColorConfig(config.getDimmedBlackKeyKey()).getColor(std::nullopt);
    const auto keyOutline = factory.getStateColorConfig(config.getKeyOutlineKey()).getColor(std::nullopt);

    const auto highest = highestVisibleNote();
    // A pressed key shows its pressed colour whether or not it is dimmed.
    const auto colourOf = [this] (int note, const StateColorConfig& colours, juce::Colour dimmed)
    {
        if (input.isNoteOn(note))
            return colours.getColor(StateColorConfig::State::Select);

        if (! MusicalScale::contains(note, scaleChoice))
            return dimmed;

        return colours.getColor(std::nullopt);
    };

    // White keys first, so every black key draws over the two it sits between.
    for (int note = config.getLowestNote(); note <= highest; ++note)
    {
        if (isBlackKey(note))
            continue;

        const auto bounds = keyBounds(note);
        g.setColour(colourOf(note, whiteColours, dimmedWhite));
        g.fillRect(bounds);
        g.setColour(keyOutline);
        g.fillRect(bounds.withLeft(bounds.getRight() - 1.0f));
    }

    for (int note = config.getLowestNote(); note <= highest; ++note)
    {
        if (! isBlackKey(note))
            continue;

        g.setColour(colourOf(note, blackColours, dimmedBlack));
        g.fillRect(keyBounds(note));
    }
}

void PianoKeysComponent::mouseDown(const juce::MouseEvent& event)
{
    grabKeyboardFocus();

    if (const auto note = noteAt(event.position))
        press(*note, event.position);
}

void PianoKeysComponent::mouseDrag(const juce::MouseEvent& event)
{
    if (! mouseNote.has_value())
        return;

    // Over no key the held note keeps sounding, so a drag that wanders off the strip does not cut it.
    const auto note = noteAt(event.position);

    if (! note.has_value())
        return;

    if (*note != *mouseNote)
    {
        input.noteOff(*mouseNote);
        press(*note, event.position);
        return;
    }

    const auto travel = juce::jmax(1.0f, keyBounds(*note).getBottom() - pressY);
    const auto pressure = juce::jlimit(0, 127, juce::roundToInt(127.0f * (event.position.y - pressY) / travel));

    if (pressure != lastPressure)
    {
        input.aftertouch(*note, (float) pressure / 127.0f);
        lastPressure = pressure;
    }
}

void PianoKeysComponent::mouseUp(const juce::MouseEvent&)
{
    if (mouseNote.has_value())
        input.noteOff(*mouseNote);

    mouseNote.reset();
}

void PianoKeysComponent::setScaleChoice(MusicalScale::Choice choice)
{
    scaleChoice = choice;
    repaint();
}

void PianoKeysComponent::setQwertyEnabled(bool enabled)
{
    qwertyEnabled = enabled;

    if (! enabled)
        releaseQwertyNotes();
}

bool PianoKeysComponent::keyPressed(const juce::KeyPress& key)
{
    if (! qwertyEnabled)
        return false;

    const auto character = juce::CharacterFunctions::toLowerCase(key.getTextCharacter());

    if (character == 'z' || character == 'x')
    {
        qwertyBase = KeyboardInput::shiftQwertyBase(qwertyBase, character == 'z' ? -1 : 1);
        return true;
    }

    const auto semitone = KeyboardInput::qwertySemitone(character);

    // Anything outside the layout falls through, so navigation keeps its keys.
    if (! semitone.has_value())
        return false;

    // A held key auto-repeats; only its first press starts a note.
    if (qwertyNotes.contains(key.getKeyCode()))
        return true;

    if (const auto note = qwertyBase + *semitone; note >= 0 && note < 128)
    {
        input.noteOn(note, KeyboardInput::qwertyVelocity);
        qwertyNotes[key.getKeyCode()] = note;
    }

    return true;
}

bool PianoKeysComponent::keyStateChanged(bool)
{
    for (auto it = qwertyNotes.begin(); it != qwertyNotes.end();)
    {
        if (juce::KeyPress::isKeyCurrentlyDown(it->first))
        {
            ++it;
            continue;
        }

        input.noteOff(it->second);
        it = qwertyNotes.erase(it);
    }

    return false;
}

void PianoKeysComponent::focusLost(FocusChangeType)
{
    releaseQwertyNotes();
}

void PianoKeysComponent::timerCallback()
{
    std::bitset<128> now;
    const auto highest = highestVisibleNote();

    for (int note = config.getLowestNote(); note <= highest; ++note)
        if (input.isNoteOn(note))
            now.set((size_t) note);

    if (now != lit)
    {
        lit = now;
        repaint();
    }
}

std::optional<int> PianoKeysComponent::noteAt(juce::Point<float> position) const
{
    const auto highest = highestVisibleNote();

    // Black keys first, since each one overlaps the white keys either side of it.
    for (int note = config.getLowestNote(); note <= highest; ++note)
        if (isBlackKey(note) && keyBounds(note).contains(position))
            return note;

    for (int note = config.getLowestNote(); note <= highest; ++note)
        if (! isBlackKey(note) && keyBounds(note).contains(position))
            return note;

    return std::nullopt;
}

juce::Rectangle<float> PianoKeysComponent::keyBounds(int note) const
{
    if (note < config.getLowestNote())
        return {};

    int whiteKeysBefore = 0;

    for (int below = config.getLowestNote(); below < note; ++below)
        if (! isBlackKey(below))
            ++whiteKeysBefore;

    if (! isBlackKey(note))
        return { (float) whiteKeysBefore * whiteWidth, 0.0f, whiteWidth, (float) getHeight() };

    // Centred on the boundary after the white key below it.
    return { (float) whiteKeysBefore * whiteWidth - blackWidth * 0.5f, 0.0f, blackWidth,
             config.getBlackKeyHeightRatio() * (float) getHeight() };
}

int PianoKeysComponent::highestVisibleNote() const
{
    int highest = config.getLowestNote();

    for (int note = config.getLowestNote(); note < 128; ++note)
    {
        if (keyBounds(note).getX() >= (float) getWidth())
            break;

        highest = note;
    }

    return highest;
}

void PianoKeysComponent::releaseQwertyNotes()
{
    for (const auto& [keyCode, note] : qwertyNotes)
        input.noteOff(note);

    qwertyNotes.clear();
}

void PianoKeysComponent::press(int note, juce::Point<float> position)
{
    const auto bounds = keyBounds(note);
    input.noteOn(note, (float) velocityFor(position.y, bounds.getY(), bounds.getHeight()) / 127.0f);

    mouseNote = note;
    pressY = position.y;
    lastPressure = 0;
}
