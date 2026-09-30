# MusicalScale.h / .cpp

## Related docs
- Parent module doc: [`docs/human-documentation/src/Core/MusicalScale/_module.md`](docs/human-documentation/src/Core/MusicalScale/_module.md).
- Its only consumer today: [`docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md`](docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md).
- The component that owns the settings it is handed: [`docs/human-documentation/src/Graphics/Units/MusicalScaleComponent.md`](docs/human-documentation/src/Graphics/Units/MusicalScaleComponent.md).
- Where those settings are declared and stored: [`docs/human-documentation/src/Core/Parameters/DomainStateConfigs.md`](docs/human-documentation/src/Core/Parameters/DomainStateConfigs.md).
- The other shared-scope-of-pure-arithmetic in the plugin: [`docs/human-documentation/src/Modulation/EnvelopeCurve.md`](docs/human-documentation/src/Modulation/EnvelopeCurve.md).
- [`docs/glossary.md`](docs/glossary.md) — **Key / Scale / Mode**, **Scale snap pipeline**.

## Role
Answers two questions about a key, an interval collection and a rotation: which pitches they admit, and which of those a given pitch is pulled to. Plus the display names a menu draws them with.

## Design reasoning

**The scale SNAPS a note to the nearest in-scale pitch. That is the feature, and the two alternatives are worse for concrete reasons.** Playing D♯ with C Diatonic Major selected sounds D or E.

*Rejected: retuning the twelve pitch classes to the collection's cent values* — true microtuning, and the theoretically purer answer. In a 12-TET-only v1 every standard collection is a subset of 12-TET, so every pitch class already sits at its 12-TET value and the feature would do **literally nothing** until custom scales land. That contradicts the developer's stated requirement outright: it has to start working the moment a setting is picked.

*Rejected: mapping keys onto scale degrees* — nothing becomes unreachable, but twelve keys stop spanning an octave, which breaks the MIDI-note-to-pitch relationship the whole pitch chain assumes.

**Intervals are stored in CENTS, not semitones, and `snap()` takes and returns a `double`.** In a 12-TET-only v1 every result is a whole semitone and an `int snap(int)` would be simpler today — and would have to be replaced wholesale the day a Scala-imported or otherwise microtonal collection arrives. [`docs/plugin-vision.md`](docs/plugin-vision.md) §8 S4 locks the data model as cents-based interval lists specifically so that drop-in is possible; the signature is the half of that which survives contact with a caller. It is also the future-proof-over-locally-simplest call the developer prefers by default.

The `double` earns its keep before microtonality arrives, incidentally: coarse pitch folds into the snap input when the component's toggle says so, and that is a fractional value.

**`Off` is a real enum member rather than a null state.** A component's stored value is therefore always a valid `Scale`, "inactive" needs no second field beside it, and `snap()` is an identity that no caller has to test for first. The alternative — an `std::optional<Scale>` or a separate `bool active` — puts the same fact in two places and lets them disagree.

**Chromatic is deliberately absent.** In a 12-TET plugin it admits every pitch, which is exactly what `Off` does, and two menu entries a user cannot tell apart is a UX smell. *Rejected: Chromatic as the default with no `Off` entry* — theoretically tidy, but "Chromatic" is a musical statement rather than a disabled state, and someone scanning the oscillator cannot tell whether scale correction is doing anything. *Rejected: keeping both*, which is the most vision-faithful and has a real future argument: once Scala import lands, Chromatic becomes a genuine twelve-note tuning table rather than an identity. **That is the trigger for adding it back** — custom-scale work, not a change of mind.

**Ties round DOWN, and the direction being arbitrary is the point.** D♯ in C whole-tone sits exactly between D and E; it resolves to D. What matters is that it is *fixed*: a tie broken by floating-point luck would make a note's tuning depend on how it was reached. The implementation gets it for free rather than special-casing it — candidates are generated in ascending order and only a strictly closer one replaces the incumbent.

**A mode index past a collection's rotation count is interpreted, not rejected.** `snap()` takes `mode % modeCount(scale)` internally. This is the reading half of the stale-mode rule: the domain-state layer declares **one** mode range across every collection, wide enough for the widest, so a rotation chosen on a seven-rotation collection survives a switch to a five-rotation one. *Rejected: resetting the mode to 0 whenever the collection changes* — it silently discards the user's rotation whenever they pass through a narrow collection on the way to another wide one, and §8 S5 already establishes the same instinct for the broadcast case. Reading defensively costs one modulo and loses nothing.

**`PentatonicMinor` is kept as its own collection even though it is mathematically rotation 5 of `PentatonicMajor`.** §8 S5 lists both, and a user reaching for "minor pentatonic" should not have to know that. `WholeTone` declares one rotation because every rotation of it is identical to it; `Blues` declares one because that is how it is used, not because its rotations are degenerate — two different reasons reaching the same number, which is why the count is stored per collection rather than derived from its length.

**The diatonic rotations are dual-labelled — "Major (Ionian)", "Minor (Aeolian)".** A scale-thinker and a mode-thinker each read the word they know off one control (§8 S5), which is what lets Scale and Mode share a single menu without a second selector explaining the first. The other five diatonic rotations carry only their mode name, because there is no scale word to bridge to — "Dorian" is what everybody calls it. The two minor collections' and the pentatonics' rotations have no names in common use and are numbered from one instead; inventing obscure names would be worse than being honest that they are rotations.

**A single-rotation collection answers `modeName()` with its own scale name**, so a caller drawing a menu never has to ask whether it is looking at a folder before it can produce a label.

## Testing

`MusicalScaleTests`, and it is written as **properties over the whole choice space** rather than as tables of expected pitches. There are 408 combinations, and a table for even one of them would have to be rewritten by hand the first time an interval was corrected — which is exactly when a test is supposed to be the thing that does not move. So the cases assert relationships: every snapped pitch is in the scale, an in-scale pitch never moves, no member is closer than the answer, and a key is a pure transposition. All four hold for any interval table, microtonal ones included.

Two cases are concrete because they pin a *choice* rather than a consequence: the downward tie-break, and the dual labelling. Neither can be derived from anything.

**The suite was verified red before it was trusted.** `snap()` was temporarily neutered to return its input, the run was confirmed to fail on the substantive assertions, and the real implementation was then restored. The first attempt at that also caught a bug in the *test*: `Off` is in the sweep on purpose, but it is an identity, so it passes a fractional input straight back out and cannot be asked to land on a whole semitone.

## History & evolution

**Created 2026-09-05**, as Chapter 2 of the per-oscillator musical scale plan, tests first and consumer second. It is the first new class written under the 2026-09-05 namespaces-are-classes rule rather than converted into it.

**A factual error in the plan was corrected while implementing.** The plan's mode-rotation test bullet read "C Diatonic mode 6 (Aeolian) contains the same pitch classes as A Diatonic mode 1 (Ionian)", which is false — C Aeolian is E♭ major, not A major. The key and the mode had been paired the wrong way round, and the indices were 1-based where the stored value is 0-based. The written case asserts the corrected pair (A Aeolian ≡ C Ionian) plus the general form: every rotation of a collection is that collection unrotated at some other key.

## Open questions / friction with Plugin-vision

- **Three deliberate divergences from §8**, all recorded in [`docs/glossary.md`](docs/glossary.md) so a later session does not "correct" them back: Scale and Mode merge into one menu (S5 specifies three selectors), Chromatic is dropped, and `Off` rather than Diatonic is the default. The first is presentation only — the data model stays three orthogonal values.
- **The scale broadcast (§8 S2) has no infrastructure.** Nothing here blocks it: the orthogonal data model is precisely what keeps a future per-axis "set every oscillator's key" action cheap.
- **`contains()` takes an `int`** where `snap()` takes a `double`. That is right for its one intended caller — a keyboard strip asks about a key, which is a whole semitone — and it is the first thing a microtonal collection would make awkward.

## Reference

All members are `static` members of `class MusicalScale`, whose constructor is deleted.

- `enum Scale { Off, Diatonic, HarmonicMinor, MelodicMinor, PentatonicMajor, PentatonicMinor, Blues, WholeTone }` — the parent interval collections. `Off` is a real member, not a null state. Chromatic is deliberately absent.
- `struct Choice { int key; Scale scale; int mode; }` — one component's complete settings. Passed by value, never held: the domain-state registry already owns these three values, and a second stored copy would either be rebuilt every block or drift out of date.
- `double snap(double semitones, Choice choice)` — the pitch pulled to the nearest member. Absolute semitones on the MIDI scale, not an offset, because a key is a pitch class and the answer depends on where the input sits within its octave. Returns its input unchanged when the collection is `Off`. Ties round down. Allocation-free and audio-thread safe.
- `bool contains(int semitone, Choice choice)` — whether a pitch is already a member. Always true when `Off`.
- `int modeCount(Scale scale)` — how many rotations a collection has; 1 for `Off`, `Blues` and `WholeTone`. A menu decides folder-versus-leaf from this number alone.
- `juce::String scaleName(Scale)` / `modeName(Scale, int)` / `keyName(int)` — the display names. `modeName()` dual-labels the two diatonic rotations that have a widely used second name, numbers the rotations that have none, and answers with the scale's own name for a single-rotation collection.

File-local in the `.cpp`, all in an anonymous namespace:

- `struct Collection { std::array<int, 7> cents; int size; int rotations; }` — one collection's intervals in cents above its own tonic, plus how many rotations it offers. `rotations` is deliberately independent of `size`. A fixed-size array plus a length rather than a vector, so nothing here allocates.
- `Collection collectionFor(Scale)` — the interval tables themselves.
- `int rotatedCents(const Collection&, int mode, std::array<int, 7>& out)` — the collection re-based so rotation `mode` becomes the tonic. Wraps into 0..1199 rather than sorting afterwards, because taking each entry modulo the octave leaves the rebased list already ascending.
- `double octaveBaseFor(double semitones, int key)` — the lowest pitch of the octave the input falls in, on a grid aligned to the key rather than to C.

## Source files

**Primary:**
- [`src/Core/MusicalScale/MusicalScale.h`](src/Core/MusicalScale/MusicalScale.h)
- [`src/Core/MusicalScale/MusicalScale.cpp`](src/Core/MusicalScale/MusicalScale.cpp)

**Related — source for files this doc refers to:**
- [`src/Tests/UnitTests/MusicalScaleTests.cpp`](src/Tests/UnitTests/MusicalScaleTests.cpp)
- [`src/Core/Parameters/DomainStateConfigs.h`](src/Core/Parameters/DomainStateConfigs.h)
- [`src/Generate/Overtone/OvertoneEngine.cpp`](src/Generate/Overtone/OvertoneEngine.cpp)

## A rotation is named for the note it starts on (2026-09-30)

`modeName()` takes the key and ends every multi-rotation name with "(Root: <note>)", because "Mode 3" repeated the index and said nothing about the rotation; `modeRootSemitone()` supplies the offset, rounded from the collection's cents.
