/*
  ==============================================================================

    MusicalScaleTests.cpp
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include <cmath>
#include <vector>

#include "Core/MusicalScale/MusicalScale.h"

//==============================================================================

/**
    Pins the pitch arithmetic that the engine, and later the keyboard strip, the arp and the
    scale-repeater effect, all have to agree on.

    **Written as properties over the whole choice space, not as tables of expected pitches.** There
    are seven collections, up to seven rotations each and twelve keys -- 408 combinations -- and a
    table of expected values for even one of them would have to be rewritten by hand the first time
    an interval is corrected, which is exactly when a test is supposed to be the thing that does not
    move. So the cases assert relationships instead: every snapped pitch is in the scale, an
    in-scale pitch never moves, nothing in the scale is closer than the answer, and a key transposes
    the whole collection. All four hold for any interval table, including the microtonal ones the
    cents-based data model exists to allow.

    Two cases are deliberately concrete rather than general, because they pin a *choice* rather
    than a consequence: the tie-break direction, and the dual labelling of the diatonic modes.
    Neither can be derived from anything, so both are stated as the literal values they were decided
    as.

    Mode indices are **0-based** throughout, matching the stored domain-state value. So diatonic
    mode 0 is Ionian and mode 5 is Aeolian; the display names count from one, which is a separate
    fact asserted in its own case.

    Deliberately not covered here: the stale-mode clamp (it is a property of how the domain-state
    value is read, and is asserted where that entry is declared) and anything about how a menu
    presents a collection.
*/
class MusicalScaleTests : public juce::UnitTest
{
public:
    MusicalScaleTests() : juce::UnitTest("MusicalScale", "Core") {}

    void runTest() override
    {
        beginTest("Off returns its input untouched");
        {
            // Swept across keys and modes as well as pitches, because "does nothing" has to hold for
            // every stored value the other two axes can be left holding -- a user who picks a scale,
            // sets a mode and then goes back to Off must land exactly where they started.
            for (int key = 0; key < 12; ++key)
            {
                for (int mode = 0; mode < 7; ++mode)
                {
                    const MusicalScale::Choice choice { key, MusicalScale::Off, mode };

                    for (double semitones = 24.0; semitones <= 96.0; semitones += 0.5)
                        expectEquals(MusicalScale::snap(semitones, choice), semitones,
                                     "Off is the inactive state and must be arithmetically absent");
                }
            }
        }

        beginTest("every snapped pitch is in the scale");
        {
            for (const auto& choice : everyChoice())
            {
                for (double input = lowestSweptPitch; input <= highestSweptPitch; input += 0.25)
                {
                    const double snapped = MusicalScale::snap(input, choice);

                    // Off is in the sweep on purpose -- the property has to hold for the whole
                    // choice space -- but it is an identity, so it passes a fractional input
                    // straight back out and cannot be asked to land on a semitone.
                    if (choice.scale == MusicalScale::Off)
                    {
                        expectEquals(snapped, input, "Off is an identity for a fractional input too");
                        continue;
                    }

                    // A whole semitone in v1: every collection is a subset of 12-TET, so a result
                    // that is not an integer means the rotation arithmetic drifted rather than that
                    // a microtonal scale was reached.
                    expect(std::abs(snapped - std::round(snapped)) < tolerance,
                           "a v1 snap always lands on a whole semitone");

                    expect(MusicalScale::contains((int) std::llround(snapped), choice),
                           "the whole point of the feature: the result is a member of the scale");
                }
            }
        }

        beginTest("an in-scale pitch is never moved");
        {
            // The other half of the property above. Without it, a snap that always returned the
            // tonic would pass "every snapped pitch is in the scale" perfectly.
            for (const auto& choice : everyChoice())
            {
                for (int semitone = (int) lowestSweptPitch; semitone <= (int) highestSweptPitch; ++semitone)
                {
                    if (! MusicalScale::contains(semitone, choice))
                        continue;

                    expectEquals(MusicalScale::snap((double) semitone, choice), (double) semitone,
                                 "a pitch already in the scale has nothing to correct");
                }
            }
        }

        beginTest("the snap is nearest, not merely in-scale");
        {
            for (const auto& choice : everyChoice())
            {
                for (double input = lowestSweptPitch; input <= highestSweptPitch; input += 0.5)
                {
                    const double distance = std::abs(MusicalScale::snap(input, choice) - input);

                    // Searched over the members rather than compared against expected pitches, so
                    // the case keeps meaning the same thing if an interval table is ever edited.
                    // The range reaches an octave past the sweep on both sides, so a member in a
                    // neighbouring octave cannot be missed at the sweep's edges.
                    for (int candidate = (int) lowestSweptPitch - 12; candidate <= (int) highestSweptPitch + 12; ++candidate)
                    {
                        if (! MusicalScale::contains(candidate, choice))
                            continue;

                        expect(std::abs((double) candidate - input) >= distance - tolerance,
                               "no member of the scale is closer to the input than the answer is");
                    }
                }
            }
        }

        beginTest("ties round down");
        {
            // D#4 sits exactly between D and E, and both are members of C whole tone. The direction
            // is arbitrary but fixed: a tie broken by floating-point luck would make a note's pitch
            // depend on how it was reached.
            expectEquals(MusicalScale::snap(63.0, { 0, MusicalScale::WholeTone, 0 }), 62.0,
                         "an exact tie resolves to the lower member");

            // The same tie inside a seven-note collection, so the rule is not an artifact of the
            // whole-tone table's symmetry.
            expectEquals(MusicalScale::snap(63.0, { 0, MusicalScale::Diatonic, 0 }), 62.0,
                         "an exact tie resolves to the lower member in every collection");

            // A fractional input landing exactly midway, which is the case the double signature
            // makes reachable once coarse pitch folds into the snap. E and F are a semitone apart in
            // C Diatonic Major, so 64.5 is the tie between them.
            expectEquals(MusicalScale::snap(64.5, { 0, MusicalScale::Diatonic, 0 }), 64.0,
                         "a fractional tie resolves the same way an integer one does");
        }

        beginTest("key transposes the whole scale");
        {
            // The relationship rather than a table: snapping X in C must equal snapping X+k in the
            // key k semitones up, brought back down by k. It holds for any interval table, and it
            // is what makes the key selector a pure transposition rather than a second scale list.
            for (int scale = MusicalScale::Off; scale <= MusicalScale::WholeTone; ++scale)
            {
                const auto asScale = (MusicalScale::Scale) scale;

                for (int mode = 0; mode < MusicalScale::modeCount(asScale); ++mode)
                {
                    for (int key = 0; key < 12; ++key)
                    {
                        for (double input = lowestSweptPitch; input <= highestSweptPitch; input += 0.5)
                        {
                            const double atC   = MusicalScale::snap(input, { 0, asScale, mode });
                            const double atKey = MusicalScale::snap(input + key, { key, asScale, mode });

                            expectEquals(atKey - (double) key, atC,
                                         "the key transposes the collection and does nothing else");
                        }
                    }
                }
            }
        }

        beginTest("mode rotates within the collection");
        {
            // A natural minor is the same seven pitch classes as the major a minor third below it.
            // This is the orthogonality the data model rests on -- key and mode are separate axes
            // that can reach the same set two ways -- and it is the concrete case the dual mode
            // labelling exists to make legible.
            expect(samePitchClasses({ 9, MusicalScale::Diatonic, 5 }, { 0, MusicalScale::Diatonic, 0 }),
                   "A Aeolian and C Ionian are the same seven pitch classes");

            // The general form of it. Every rotation of a collection must be reachable as its own
            // mode 0 at some key; a rotation that is not is an off-by-one in the rebasing.
            for (int scale = MusicalScale::Diatonic; scale <= MusicalScale::WholeTone; ++scale)
            {
                const auto asScale = (MusicalScale::Scale) scale;

                for (int mode = 0; mode < MusicalScale::modeCount(asScale); ++mode)
                {
                    bool foundEquivalentKey = false;

                    for (int key = 0; key < 12 && ! foundEquivalentKey; ++key)
                        foundEquivalentKey = samePitchClasses({ 0, asScale, mode }, { key, asScale, 0 });

                    expect(foundEquivalentKey,
                           "every rotation is the unrotated collection at some other key: "
                               + MusicalScale::scaleName(asScale) + " mode " + juce::String(mode));
                }
            }
        }

        beginTest("an out-of-range mode is interpreted, not rejected");
        {
            // The stale-mode rule. The mode index is one domain-state entry with one range, wide
            // enough for the widest collection -- so choosing rotation 6 on a seven-rotation
            // collection and then switching to a five-rotation one leaves a stored value that is
            // out of range for what is now selected. It is interpreted where it is read rather than
            // corrected where it is written, which costs one modulo and never silently discards a
            // rotation the user chose while passing through a narrow collection.
            for (int mode = 0; mode < 24; ++mode)
            {
                const MusicalScale::Choice stale { 0, MusicalScale::PentatonicMajor, mode };
                const MusicalScale::Choice legal { 0, MusicalScale::PentatonicMajor, mode % 5 };

                for (double input = lowestSweptPitch; input <= highestSweptPitch; input += 0.5)
                    expectEquals(MusicalScale::snap(input, stale), MusicalScale::snap(input, legal),
                                 "a stale mode index must mean the rotation it wraps onto");
            }

            // Negative too. Nothing prevents one arriving from a preset written by another build,
            // and C's % operator would give a negative remainder that indexes before the table.
            expectEquals(MusicalScale::snap(61.0, { 0, MusicalScale::Diatonic, -1 }),
                         MusicalScale::snap(61.0, { 0, MusicalScale::Diatonic, 6 }),
                         "a negative mode index wraps upward rather than reading backwards");

            // The naming path indexes a table of its own, so it needs the same guard.
            expectEquals(MusicalScale::modeName(MusicalScale::Diatonic, 9, 0),
                         MusicalScale::modeName(MusicalScale::Diatonic, 2, 0),
                         "modeName must wrap the same way snap does");

            expect(MusicalScale::keyName(14) == MusicalScale::keyName(2),
                   "keyName must wrap rather than read past its table");
        }

        beginTest("modeCount matches each table's length, and is 1 for the leaf scales");
        {
            // The menu decides folder-versus-leaf from this number alone, so a wrong count is a
            // wrong menu shape rather than a wrong pitch, and nothing else would catch it.
            expectEquals(MusicalScale::modeCount(MusicalScale::Off), 1);
            expectEquals(MusicalScale::modeCount(MusicalScale::Diatonic), 7);
            expectEquals(MusicalScale::modeCount(MusicalScale::HarmonicMinor), 7);
            expectEquals(MusicalScale::modeCount(MusicalScale::MelodicMinor), 7);
            expectEquals(MusicalScale::modeCount(MusicalScale::PentatonicMajor), 5);
            expectEquals(MusicalScale::modeCount(MusicalScale::PentatonicMinor), 5);
            expectEquals(MusicalScale::modeCount(MusicalScale::Blues), 1);
            expectEquals(MusicalScale::modeCount(MusicalScale::WholeTone), 1);

            // And that those counts are the tables' own lengths rather than numbers typed beside
            // them. Blues and whole tone are excluded because their single mode is a decision about
            // how they are used, not a consequence of how many notes they hold.
            const MusicalScale::Scale rotatable[] { MusicalScale::Diatonic, MusicalScale::HarmonicMinor,
                                                    MusicalScale::MelodicMinor, MusicalScale::PentatonicMajor,
                                                    MusicalScale::PentatonicMinor };

            for (const auto scale : rotatable)
                expectEquals(MusicalScale::modeCount(scale), memberCountInAnOctave({ 0, scale, 0 }),
                             "a collection has exactly as many rotations as it has notes");
        }

        beginTest("every scale and mode has a non-empty name");
        {
            // A missing case in a naming switch is silent at compile time and shows as a blank menu
            // row at runtime, which is why this sweeps the whole enum rather than spot-checking.
            for (int scale = MusicalScale::Off; scale <= MusicalScale::WholeTone; ++scale)
            {
                const auto asScale = (MusicalScale::Scale) scale;

                expect(MusicalScale::scaleName(asScale).isNotEmpty(),
                       "scale " + juce::String(scale) + " has no name");

                for (int mode = 0; mode < MusicalScale::modeCount(asScale); ++mode)
                    expect(MusicalScale::modeName(asScale, mode, 0).isNotEmpty(),
                           "scale " + juce::String(scale) + " mode " + juce::String(mode) + " has no name");
            }

            for (int key = 0; key < 12; ++key)
                expect(MusicalScale::keyName(key).isNotEmpty(), "key " + juce::String(key) + " has no name");

            // Distinctness is the half a fall-through default would still pass above: twelve keys
            // all named "C" are all non-empty.
            expectEquals(distinctCount(scaleNames()), 8, "every collection has its own name");
            expectEquals(distinctCount(keyNames()), 12, "every key has its own name");
            expectEquals(distinctCount(modeNames(MusicalScale::Diatonic)), 7, "every diatonic mode has its own name");
        }

        beginTest("the Diatonic mode names are dual-labelled");
        {
            // The vocabulary bridge: a scale-thinker and a mode-thinker each read the word they
            // know off one control, without a second selector explaining the first.
            const juce::String ionian = MusicalScale::modeName(MusicalScale::Diatonic, 0, 0);
            const juce::String aeolian = MusicalScale::modeName(MusicalScale::Diatonic, 5, 0);

            expect(ionian.contains("Major") && ionian.contains("Ionian"), "mode 0 reads as both Major and Ionian");
            expect(aeolian.contains("Minor") && aeolian.contains("Aeolian"), "mode 5 reads as both Minor and Aeolian");
        }

        beginTest("a rotation is named for the note it starts on");
        {
            // Asserted against the pitch sets rather than against a table of roots: a rotation
            // starting on `root` is the parent collection re-keyed there, so the two must admit the
            // same pitch classes -- and the label must name that note in the current key.
            for (int scale = MusicalScale::Diatonic; scale <= MusicalScale::WholeTone; ++scale)
            {
                const auto asScale = (MusicalScale::Scale) scale;
                const int rotations = MusicalScale::modeCount(asScale);

                if (rotations <= 1)
                    continue;

                for (int mode = 0; mode < rotations; ++mode)
                {
                    const int root = MusicalScale::modeRootSemitone(asScale, mode);

                    for (int key = 0; key < 12; ++key)
                    {
                        const juce::String where = "scale " + juce::String(scale) + " mode " + juce::String(mode)
                                                 + " key " + juce::String(key);

                        expect(samePitchClasses({ key, asScale, 0 }, { (key + root) % 12, asScale, mode }),
                               where + ": the rotation must be the parent collection re-keyed on its root");

                        expect(MusicalScale::modeName(asScale, mode, key)
                                   .endsWith("(Root: " + MusicalScale::keyName(key + root) + ")"),
                               where + ": the label must name the key transposed by the root");
                    }
                }
            }

            expectEquals(MusicalScale::modeName(MusicalScale::Diatonic, 1, 0), juce::String("Dorian (Root: D)"));
        }

        beginTest("key names stay uppercase");
        {
            // The stated exception to the Title Case label rule: a note name is uppercase in the
            // world outside the plugin, so a sweep that lower-cased labels must not have reached
            // these. Asserted as the twelve literals, because "C#" is the whole point and a case
            // predicate would accept "C#" spelt any way at all.
            const juce::StringArray expected { "C", "C#", "D", "D#", "E", "F",
                                               "F#", "G", "G#", "A", "A#", "B" };

            for (int key = 0; key < expected.size(); ++key)
                expectEquals(MusicalScale::keyName(key), expected[key]);
        }
    }

private:
    // The sweep's bounds, three octaves either side of middle C, and the slack every floating-point
    // comparison here is made with. A whole semitone is 1.0, so a tolerance this small can only
    // absorb accumulated rounding, never a wrong pitch.
    static constexpr double lowestSweptPitch = 48.0;
    static constexpr double highestSweptPitch = 84.0;
    static constexpr double tolerance = 1.0e-9;

    /** Every (key, scale, mode) triple a component can produce, Off included. 408 of them. */
    [[nodiscard]] static std::vector<MusicalScale::Choice> everyChoice()
    {
        std::vector<MusicalScale::Choice> choices;

        for (int scale = MusicalScale::Off; scale <= MusicalScale::WholeTone; ++scale)
        {
            const auto asScale = (MusicalScale::Scale) scale;

            for (int mode = 0; mode < MusicalScale::modeCount(asScale); ++mode)
                for (int key = 0; key < 12; ++key)
                    choices.push_back({ key, asScale, mode });
        }

        return choices;
    }

    /** Whether two choices admit exactly the same twelve pitch classes. */
    [[nodiscard]] static bool samePitchClasses(MusicalScale::Choice a, MusicalScale::Choice b)
    {
        for (int semitone = 60; semitone < 72; ++semitone)
            if (MusicalScale::contains(semitone, a) != MusicalScale::contains(semitone, b))
                return false;

        return true;
    }

    /** How many of the twelve pitch classes `choice` admits. */
    [[nodiscard]] static int memberCountInAnOctave(MusicalScale::Choice choice)
    {
        int members = 0;

        for (int semitone = 60; semitone < 72; ++semitone)
            if (MusicalScale::contains(semitone, choice))
                ++members;

        return members;
    }

    /** Every collection's display name, in enum order. */
    [[nodiscard]] static juce::StringArray scaleNames()
    {
        juce::StringArray names;

        for (int scale = MusicalScale::Off; scale <= MusicalScale::WholeTone; ++scale)
            names.add(MusicalScale::scaleName((MusicalScale::Scale) scale));

        return names;
    }

    /** Every key's display name, 0..11. */
    [[nodiscard]] static juce::StringArray keyNames()
    {
        juce::StringArray names;

        for (int key = 0; key < 12; ++key)
            names.add(MusicalScale::keyName(key));

        return names;
    }

    /** Every rotation's display name within one collection. */
    [[nodiscard]] static juce::StringArray modeNames(MusicalScale::Scale scale)
    {
        juce::StringArray names;

        for (int mode = 0; mode < MusicalScale::modeCount(scale); ++mode)
            names.add(MusicalScale::modeName(scale, mode, 0));

        return names;
    }

    /** How many of `names` are unique. Equal to the array's size only when none repeats. */
    [[nodiscard]] static int distinctCount(juce::StringArray names)
    {
        names.removeDuplicates(false);

        return names.size();
    }
};

static MusicalScaleTests musicalScaleTests;
