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
}

bool PianoKeysComponent::isBlackKey(int note) noexcept
{
    return juce::MidiMessage::isMidiNoteBlack(note);
}

bool PianoKeysComponent::isMarked(int note, MusicalScale::Choice choice)
{
    return choice.scale != MusicalScale::Off && MusicalScale::contains(note, choice);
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
    const auto keyOutline = factory.getStateColorConfig(config.getKeyOutlineKey()).getColor(std::nullopt);
    const auto marker = factory.getStateColorConfig(config.getScaleMarkerKey()).getColor(std::nullopt);
    const auto markerHeight = (float) config.getScaleMarkerHeight();

    const auto highest = highestVisibleNote();
    const auto colourOf = [this] (int note, const StateColorConfig& colours)
    {
        if (input.isNoteOn(note))
            return colours.getColor(StateColorConfig::State::Select);

        return colours.getColor(std::nullopt);
    };

    // White keys, then their markers, then black keys over both, so a black key covers the marker it overlaps.
    for (int note = config.getLowestNote(); note <= highest; ++note)
    {
        if (isBlackKey(note))
            continue;

        const auto bounds = keyBounds(note);
        g.setColour(colourOf(note, whiteColours));
        g.fillRect(bounds);
        g.setColour(keyOutline);
        g.fillRect(bounds.withLeft(bounds.getRight() - 1.0f));
    }

    g.setColour(marker);

    // Trimmed by the outline column so the line between two marked keys stays visible.
    for (int note = config.getLowestNote(); note <= highest; ++note)
        if (! isBlackKey(note) && isMarked(note, scaleChoice))
            g.fillRect(keyBounds(note).withTrimmedRight(1.0f).withHeight(markerHeight));

    for (int note = config.getLowestNote(); note <= highest; ++note)
    {
        if (! isBlackKey(note))
            continue;

        g.setColour(colourOf(note, blackColours));
        g.fillRect(keyBounds(note));
    }

    g.setColour(marker);

    for (int note = config.getLowestNote(); note <= highest; ++note)
        if (isBlackKey(note) && isMarked(note, scaleChoice))
            g.fillRect(keyBounds(note).withHeight(markerHeight));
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

void PianoKeysComponent::press(int note, juce::Point<float> position)
{
    const auto bounds = keyBounds(note);
    input.noteOn(note, (float) velocityFor(position.y, bounds.getY(), bounds.getHeight()) / 127.0f);

    mouseNote = note;
    pressY = position.y;
    lastPressure = 0;
}
