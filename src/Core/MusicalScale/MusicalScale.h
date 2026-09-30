/*
  ==============================================================================

    MusicalScale.h
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================
/**
    The pitch arithmetic every consumer of a musical scale shares: which pitches a key, collection
    and rotation admit, and which of them a played note is pulled to.

    It exists as a shared scope rather than as logic inside the engine because more than one thing
    has to agree about it and they must never disagree. The engine snaps a played note; a keyboard
    strip will dim the keys that are out of scale; an arpeggiator will quantize to the same set, as
    will a scale-repeater effect and a random pitcher. A second implementation on any of those sides
    would be a defect even if it were correct on the day it was written -- the same reasoning that
    keeps the envelope's bend function out of both the DSP and the graph.

    **Intervals are stored in cents, not semitones**, and that costs nothing today while being the
    whole of the future-proofing. In a 12-TET-only v1 every collection here is a subset of the twelve
    semitones, so every result is a whole number; the cents representation and the `double` signature
    are what let a Scala-imported or otherwise microtonal collection drop in later without changing
    the data model, the stored state, or a single caller.

    Units and ranges: pitches are **absolute semitones on the MIDI scale**, so 60 is middle C. That
    is deliberate rather than incidental -- a key is a pitch class, so an answer depends on where the
    input sits within its octave, which an offset from the played note cannot say. A key is 0..11
    semitones above C. A mode is a 0-based rotation index within its collection; an index past the
    collection's own rotation count is interpreted rather than rejected, so a value left stale by a
    scale change can never index past a table.

    Threading: every function here is pure, stateless and allocation-free, so all of them are safe
    from the audio thread as well as from the message thread.

    Deliberately not handled: any tuning reference. Nothing here knows what A4 is, or what a
    frequency is at all -- it works entirely in semitones, and turning a semitone into a frequency
    stays where it already is.
*/
class MusicalScale
{
public:
    /** Nothing to construct: this type is a named scope for shared arithmetic, not an object. */
    MusicalScale() = delete;

    /**
        The parent interval collections.

        `Off` is a real member rather than a null state, so a stored value is always a valid Scale
        and "inactive" needs no second field beside it.

        Chromatic is deliberately absent: in a 12-TET-only plugin it admits every pitch, which is
        exactly what `Off` does, and two menu entries a user cannot tell apart is worse than one.
        It becomes a genuine twelve-note tuning table only once custom scales exist, which is the
        condition under which it comes back.
    */
    enum Scale
    {
        Off,                // No correction at all, and the default
        Diatonic,           // The seven-note major collection and its six other rotations
        HarmonicMinor,      // Natural minor with a raised seventh
        MelodicMinor,       // Natural minor with a raised sixth and seventh
        PentatonicMajor,    // The five-note major collection
        PentatonicMinor,    // The five-note minor collection
        Blues,              // The minor pentatonic plus its flat fifth
        WholeTone           // Six equal whole steps
    };

    /**
        One component's complete scale settings.

        Passed by value rather than held anywhere, because the domain-state registry already owns
        these three values -- a second stored copy would either be rebuilt every block or drift out
        of date, which is the bug class the polling model exists to avoid.
    */
    struct Choice
    {
        /** Semitones above C, 0..11. C is 0. */
        int key = 0;

        /** Which interval collection is active. `Off` means no correction. */
        Scale scale = Off;

        /** Rotation within the collection, 0-based. An out-of-range index is interpreted, not rejected. */
        int mode = 0;
    };

    /**
        `semitones` pulled to the nearest pitch inside `choice`.

        Returns `semitones` unchanged when the scale is `Off`, which is the whole of the inactive
        behaviour -- no caller needs to test for it first.

        **Ties round down.** A pitch exactly between two members (D# in a whole-tone collection)
        resolves to the lower one. The direction is arbitrary but fixed, so the same input always
        gives the same pitch; a tie broken by floating-point luck would make a note's tuning depend
        on how it was reached.

        Takes and returns a double so that a fractional input is handled -- coarse pitch folds into
        the snap when a component asks it to -- and so a microtonal collection can one day return a
        pitch that is not a whole semitone. Every result today is a whole number.

        Units: absolute semitones on the MIDI scale, 60 being middle C, for both the argument and
        the result. Not an offset.

        Allocation-free and safe to call from the audio thread.

        @param semitones the pitch to correct, absolute on the MIDI scale.
        @param choice    the key, collection and rotation to correct it into.
    */
    [[nodiscard]] static double snap(double semitones, Choice choice);

    /**
        Whether `semitone` is already a member of `choice`.

        Always true when the scale is `Off`, for the same reason `snap()` is an identity there.

        Units: absolute semitones on the MIDI scale, as `snap()`. Allocation-free and safe to call
        from the audio thread.

        @param semitone the pitch to test, absolute on the MIDI scale.
        @param choice   the key, collection and rotation to test it against.
    */
    [[nodiscard]] static bool contains(int semitone, Choice choice);

    /**
        How many rotations `scale` has.

        1 for `Off`, `Blues` and `WholeTone`. A menu decides folder-versus-leaf from this number, so
        a collection with one rotation draws as a leaf rather than as a folder holding one child.

        @param scale the collection to count the rotations of.
    */
    [[nodiscard]] static int modeCount(Scale scale);

    /**
        `scale`'s display name, as a menu draws it.

        @param scale the collection to name.
    */
    [[nodiscard]] static juce::String scaleName(Scale scale);

    /**
        `mode`'s display name within `scale`.

        The diatonic rotations are **dual-labelled** -- "Major (Ionian)", "Minor (Aeolian)" -- so a
        scale-thinker and a mode-thinker each read the word they know off one control. The two minor
        collections' and the pentatonics' rotations have no names in common use and are numbered
        from one instead; naming them obscurely would be worse than numbering them honestly.

        A single-rotation collection answers with its own scale name, so no caller has to special-case
        a leaf.

        Every multi-rotation name ends with the note the rotation starts on given `key` -- "Dorian
        (Root: D)" -- because a degree number is the mode index again and says nothing about the
        rotation. That makes a label depend on the key, so a caller showing these has to rebuild them
        when the key moves.

        @param scale the collection the rotation belongs to.
        @param mode  the 0-based rotation index; out of range is interpreted, as in `snap()`.
        @param key   the scale's key, 0..11, as keyName() numbers them.
    */
    [[nodiscard]] static juce::String modeName(Scale scale, int mode, int key);

    /**
        The semitone `mode` starts on, measured from `scale`'s own first degree.

        Rounded from the collection's cents, which is exact for every v1 collection and the nearest
        semitone for a microtonal one added later -- a note name has no finer resolution to report.
        0 for `Off`.

        @param scale the collection the rotation belongs to.
        @param mode  the rotation index, wrapped the way modeName() wraps it.
    */
    [[nodiscard]] static int modeRootSemitone(Scale scale, int mode);

    /**
        A key's display name: 0 -> "C", 1 -> "C#", ... 11 -> "B". Sharps, never flats.

        @param key semitones above C, 0..11. Out of range wraps rather than failing.
    */
    [[nodiscard]] static juce::String keyName(int key);
};
