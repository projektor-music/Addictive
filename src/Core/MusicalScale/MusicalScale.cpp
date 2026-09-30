/*
  ==============================================================================

    MusicalScale.cpp
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include "MusicalScale.h"

#include <algorithm>
#include <array>
#include <cmath>

#include "Core/Util/Constants.h"

//==============================================================================

namespace
{
    // The widest collection here, and therefore the fixed capacity every interval buffer is given.
    constexpr int maxIntervals = 7;

    /**
        One interval collection: its pitches above its own tonic, and how many rotations it offers.

        Units: `cents` holds cents above the tonic, ascending, with only the first `size` entries
        meaningful. Cents rather than semitones because that is the representation a microtonal
        collection needs -- writing the tables in it now is what stops the data model from having to
        change when one arrives, and every v1 entry is simply a multiple of 100.

        `rotations` is deliberately independent of `size`: a collection may hold six pitches and
        still offer one rotation, which is how blues and whole tone are declared.

        A fixed-size array plus a length rather than a vector, so nothing in this file allocates and
        all of it stays callable from the audio thread.
    */
    struct Collection
    {
        std::array<int, maxIntervals> cents {};
        int size = 0;
        int rotations = 0;
    };

    // PentatonicMinor is mathematically the fifth rotation of PentatonicMajor and is listed as its
    // own collection anyway: a user reaching for "minor pentatonic" should not have to know that.
    //
    // Blues and WholeTone declare one rotation each for different reasons. Every rotation of a whole
    // tone collection is identical to it, so the others would be duplicates; blues is treated as a
    // single scale because that is how it is used, not because its rotations are degenerate.
    constexpr Collection collectionFor(const MusicalScale::Scale scale)
    {
        switch (scale)
        {
            case MusicalScale::Diatonic:        return { { 0, 200, 400, 500, 700, 900, 1100 }, 7, 7 };
            case MusicalScale::HarmonicMinor:   return { { 0, 200, 300, 500, 700, 800, 1100 }, 7, 7 };
            case MusicalScale::MelodicMinor:    return { { 0, 200, 300, 500, 700, 900, 1100 }, 7, 7 };
            case MusicalScale::PentatonicMajor: return { { 0, 200, 400, 700, 900 },            5, 5 };
            case MusicalScale::PentatonicMinor: return { { 0, 300, 500, 700, 1000 },           5, 5 };
            case MusicalScale::Blues:           return { { 0, 300, 500, 600, 700, 1000 },      6, 1 };
            case MusicalScale::WholeTone:       return { { 0, 200, 400, 600, 800, 1000 },      6, 1 };
            case MusicalScale::Off:             break;
        }

        return {};
    }

    // `collection` re-based so its rotation `mode` becomes the tonic, written into `out` and
    // returning how many entries were written.
    //
    // The mode index is taken modulo the rotation count rather than clamped or rejected, which is
    // what makes a stale index -- picked on a seven-rotation collection, then left behind by a
    // switch to a five-rotation one -- always mean something legal. Reading defensively costs one
    // modulo; correcting the stored value on write instead would silently discard a rotation the
    // user chose whenever they passed through a narrow collection on the way to another wide one.
    int rotatedCents(const Collection& collection, const int mode, std::array<int, maxIntervals>& out)
    {
        if (collection.size <= 0)
            return 0;

        const int rotation = ((mode % collection.rotations) + collection.rotations) % collection.rotations;

        // Wrapping into 0..1199 rather than sorting afterwards: taking each entry modulo the octave
        // leaves the rebased list already ascending, because the entries it was built from were.
        for (int i = 0; i < collection.size; ++i)
            out[(size_t) i] = ((collection.cents[(size_t) ((i + rotation) % collection.size)]
                                   - collection.cents[(size_t) rotation]) + 1200) % 1200;

        return collection.size;
    }

    // The lowest pitch of the octave `semitones` falls in, measured on a grid aligned to `key`
    // rather than to C -- so the members built on top of it are the key's own, in every octave.
    double octaveBaseFor(const double semitones, const int key)
    {
        const double octave = Constants::semitonesPerOctave;

        return std::floor((semitones - (double) key) / octave) * octave + (double) key;
    }
}

//==============================================================================

double MusicalScale::snap(const double semitones, const Choice choice)
{
    if (choice.scale == Off)
        return semitones;

    const Collection collection = collectionFor(choice.scale);

    std::array<int, maxIntervals> intervals {};
    const int count = rotatedCents(collection, choice.mode, intervals);

    if (count <= 0)
        return semitones;

    const double base = octaveBaseFor(semitones, choice.key);

    double best = 0.0;
    double bestDistance = 0.0;
    bool haveBest = false;

    // Three octaves are searched because the input sits somewhere inside the middle one, so its
    // nearest member can be the last entry of the octave below or the first of the octave above.
    //
    // The candidates are generated in ascending order and only a STRICTLY closer one replaces the
    // incumbent, which is what makes an exact tie resolve downward without a special case.
    for (int octave = -1; octave <= 1; ++octave)
    {
        for (int i = 0; i < count; ++i)
        {
            const double candidate = base + (double) octave * Constants::semitonesPerOctave
                                        + (double) intervals[(size_t) i] / Constants::centsPerSemitone;
            const double distance = std::abs(candidate - semitones);

            if (! haveBest || distance < bestDistance)
            {
                best = candidate;
                bestDistance = distance;
                haveBest = true;
            }
        }
    }

    return haveBest ? best : semitones;
}

bool MusicalScale::contains(const int semitone, const Choice choice)
{
    if (choice.scale == Off)
        return true;

    const Collection collection = collectionFor(choice.scale);

    std::array<int, maxIntervals> intervals {};
    const int count = rotatedCents(collection, choice.mode, intervals);

    if (count <= 0)
        return false;

    // Compared in cents rather than in semitones, so the test stays exact integer arithmetic for
    // every collection a cents-based table can hold, microtonal ones included.
    const int centsPerOctave = (int) (Constants::semitonesPerOctave * Constants::centsPerSemitone);
    const int offsetInCents = (int) (Constants::centsPerSemitone) * (semitone - choice.key);
    const int pitchClass = ((offsetInCents % centsPerOctave) + centsPerOctave) % centsPerOctave;

    return std::find(intervals.begin(), intervals.begin() + count, pitchClass) != intervals.begin() + count;
}

int MusicalScale::modeCount(const Scale scale)
{
    if (scale == Off)
        return 1;

    return std::max(1, collectionFor(scale).rotations);
}

juce::String MusicalScale::scaleName(const Scale scale)
{
    switch (scale)
    {
        case Off:               return "Off";
        case Diatonic:          return "Diatonic";
        case HarmonicMinor:     return "Harmonic Minor";
        case MelodicMinor:      return "Melodic Minor";
        case PentatonicMajor:   return "Pentatonic Major";
        case PentatonicMinor:   return "Pentatonic Minor";
        case Blues:             return "Blues";
        case WholeTone:         return "Whole Tone";
    }

    return {};
}

juce::String MusicalScale::modeName(const Scale scale, const int mode, const int key)
{
    const int rotations = modeCount(scale);
    const int rotation = ((mode % rotations) + rotations) % rotations;

    // A leaf answers with its own scale name, so a caller drawing a menu never has to ask whether it
    // is looking at a folder before it can produce a label.
    if (rotations <= 1)
        return scaleName(scale);

    // keyName() wraps its own argument modulo twelve, so the sum needs no wrap of its own here.
    const juce::String root = " (Root: " + keyName(key + modeRootSemitone(scale, rotation)) + ")";

    if (scale == Diatonic)
    {
        // Dual-labelled on the two rotations that have a second, far more widely used name. The
        // other five carry only their mode name because there is no scale word for them to bridge
        // to -- "Dorian" is what everybody calls it.
        static const juce::String diatonicNames[]
        {
            "Major (Ionian)", "Dorian", "Phrygian", "Lydian", "Mixolydian", "Minor (Aeolian)", "Locrian"
        };

        return diatonicNames[rotation] + root;
    }

    // Numbered from one, matching how a musician counts degrees, while the stored index counts from
    // zero. Numbering is deliberate: these rotations have no names in common use, and inventing
    // obscure ones would be worse than being honest that they are rotations.
    return "Mode " + juce::String(rotation + 1) + root;
}

int MusicalScale::modeRootSemitone(const Scale scale, const int mode)
{
    const Collection collection = collectionFor(scale);

    if (collection.size <= 0 || collection.rotations <= 0)
        return 0;

    const int rotation = ((mode % collection.rotations) + collection.rotations) % collection.rotations;

    return (int) std::lround((double) collection.cents[(size_t) rotation] / Constants::centsPerSemitone);
}

juce::String MusicalScale::keyName(const int key)
{
    static const juce::String names[] { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };

    const int semitonesPerOctave = (int) Constants::semitonesPerOctave;

    return names[((key % semitonesPerOctave) + semitonesPerOctave) % semitonesPerOctave];
}
