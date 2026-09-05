# The per-oscillator musical scale component

## Status

**FINISHED 2026-09-05.** All seven chapters implemented, tested and committed. Written 2026-09-04
from a grilling session (ten decisions, recorded below).

- **Done:** Chapter 1 — the seven namespaces are classes with deleted constructors, `ConfigKeys` carries
  its documented exemption, `docs/conventions.md` carries the rule, and the seven mirrored docs no longer
  describe namespaces. All three suites pass with nothing moved: unit tests green, every screenshot at
  0.00% differing, all three null cases at RMS 0.000000.
- **Done:** Chapter 2 — `MusicalScale` exists with all ten test cases green. The tests were written
  first and verified red against a deliberately neutered `snap()` before the real one was restored, so
  the suite is known not to be vacuous. Nothing consumes the model yet.
- **Done:** Chapter 3 — the four domain-state entries are declared and serialize. Both the scale and
  mode ranges are derived from `MusicalScale` rather than authored. Unit tests green (including the
  new registry, init-preset and stale-mode cases) and all three null cases still at RMS 0.000000.
- **Done:** Chapter 4 — the feature is audible. The pitch rule was extracted as the public static
  `OvertoneEngine::tunedSemitoneOffset()` so it could be tested as arithmetic rather than inferred
  from rendered audio, with one engine-level render covering the wire. All three existing null cases
  are still **bit-identical** (RMS 0.000000), and a fourth was added and approved. Two departures
  from the chapter as written are recorded in Known issues.
- **Done:** Chapter 5 — `MusicalScaleConfig` and `MusicalScaleComponent` exist, with ten unit cases
  and three approved screenshot baselines (default, engaged, coarse toggle off). Nothing existing
  moved. The unit is not placed anywhere yet.
- **Done:** Chapter 6 — the panel holds both units, scale above tuning, both at their authored
  60px with the leftover height empty. Two new panel cases, and its screenshot baseline re-approved
  after looking at it.
- **Done:** Chapter 7 — four new mirrored docs, one new convention, three lessons, and the
  glossary's "Key / Scale / Mode" entry corrected from "not yet built". `plugin-vision.md`
  deliberately untouched.
- **Owed to the developer:** the one manual check Chapter 6 names — whether the pair reads right
  top-anchored with slack below, at the plugin's own size. Everything a suite can answer is green:
  unit tests all pass, every screenshot at 0.00% differing, all four null cases at RMS 0.000000,
  `check_comments.py` and `check_doc_links.py` both at 0. (`overtone_aliasing_tests.json` still
  fails its one case, as it has since it was written — its own name says it requires
  `frequencyOffsetAliasingEnabled` hand-flipped, and that switch is `false`.)
- **Feel values to retune if they read wrong:** `labelWidth` 48 on the scale unit's config, the
  menu's 130/220 column bounds, and the 11px toggle text.
- **Drift/blockers:** none. Every file, line number and count cited below was read against the working
  tree on 2026-09-04, immediately after the testing-round-fixes plan closed at commit `e2687ae`.
- **This plan deliberately breaks the one-implementation-per-plan rule.** The developer was offered a
  two-plan and a three-plan split and chose a single plan with chapters, so the whole feature and its
  reasoning stay in one file. Every chapter is still sized as one commit, which is the half of the
  rule that protects reviewability.

---

## What is being built, and why it is not what the vision says

An oscillator can be tuned to a musical key and scale: notes that fall outside the selected scale are
pulled to the nearest note inside it. The component that owns those settings is
`MusicalScaleComponent`, and it lives in `Graphics/Units/` because every future oscillator type needs
it — the same reasoning that moved `OutputSectionComponent` there on 2026-09-03.

The developer's description takes precedence over `docs/plugin-vision.md` §8 wherever the two differ,
and they differ in three places. **The vision is not being edited by this plan** — §8's locked
decisions still describe the family as a whole; what changes is what *this first member* of the family
does. The three divergences are recorded in the decisions below (D3, D4, D10) so a later session
reading §8 does not "correct" this component back toward it.

**The scale broadcast (§8 S2) is out of scope.** It is a global preset-menu action needing
infrastructure that does not exist, and it is a feature about *many* scale components at once — there
is currently one. Nothing in this plan blocks it: the data model stays orthogonal precisely so a
future broadcast can set one axis without touching the others.

---

## Files to be touched

*Created*
- `src/Core/MusicalScale/MusicalScale.h` / `.cpp` (Ch 2)
- `src/Graphics/Configs/Units/MusicalScaleConfig.h` (Ch 5)
- `src/Graphics/Units/MusicalScaleComponent.h` / `.cpp` (Ch 5)
- `src/Tests/UnitTests/MusicalScaleTests.cpp` (Ch 2)
- `src/Tests/UnitTests/MusicalScaleComponentTests.cpp` (Ch 5)
- `docs/human-documentation/src/Core/MusicalScale/MusicalScale.md` + `_module.md` (Ch 7)
- `docs/human-documentation/src/Graphics/Units/MusicalScaleComponent.md` (Ch 7)
- `docs/human-documentation/src/Graphics/Configs/Units/MusicalScaleConfig.md` (Ch 7)
- `tests/screenshots/MusicalScaleComponent/*.png` — new baselines (Ch 5)

*Modified*
- `src/Modulation/EnvelopeCurve.h` / `.cpp` (Ch 1)
- `src/Core/Analysis/WaveformTrigger.h` / `.cpp` (Ch 1)
- `src/Generate/Overtone/WaveformReconstruction.h` / `.cpp` (Ch 1)
- `src/Core/Parameters/ParameterFormats.h` (Ch 1)
- `src/Core/Util/Constants.h` (Ch 1)
- `src/Core/Parameters/ParameterConfigs.h` (Ch 1)
- `src/Core/Parameters/DomainStateConfigs.h` (Ch 1, Ch 3)
- `src/Graphics/Configs/ConfigKeys.h` — the documented exemption's file header only (Ch 1)
- `src/Tests/UnitTests/WaveformReconstructionTests.cpp` — one `using namespace` (Ch 1)
- `src/Generate/Overtone/OvertoneEngine.h` / `.cpp` (Ch 4)
- `src/Graphics/Configs/ConfigFactory.h` / `.cpp` — the new config's vendor and entry (Ch 5)
- `src/Graphics/Configs/ConfigKeys.h` — the new component's keys (Ch 5)
- `src/Generate/Overtone/TuningPanelComponent.h` / `.cpp` (Ch 6)
- `src/Tests/ScreenshotTestRunner.cpp` — the new component's entries (Ch 5)
- `src/Tests/UnitTests/TuningPanelComponentTests.cpp` (Ch 6)
- `src/Tests/UnitTests/ConfigFactoryTests.cpp` — the new config's round trip (Ch 5)
- `tests/audio/overtone_tests.json` — a scale-active case (Ch 4)
- `docs/conventions.md`, `docs/glossary.md`, `docs/structure.md`, `docs/lessons.md` (throughout)
- `docs/human-documentation/src/Generate/Overtone/TuningPanelComponent.md` (Ch 6)
- `docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md` (Ch 4)
- the mirrored doc of every file converted in Ch 1

---

## Decisions from the grilling session (2026-09-04)

Recorded so a later session cannot silently re-open them. Each names the alternative that lost.

**D1 — The scale SNAPS a note to the nearest in-scale pitch.** Playing D♯ with C Diatonic Major
selected sounds D or E. *Rejected: retuning the twelve pitch classes to the scale's cent values*
(true microtuning) — in a 12-TET-only v1 every standard scale is a subset of 12-TET, so every pitch
class already sits at its 12-TET value and the feature would do **literally nothing** until custom
scales land post-v1, which contradicts "it starts working when the user selects a setting". *Also
rejected: mapping keys onto scale degrees* — nothing becomes unreachable, but twelve keys stop
spanning an octave, breaking the MIDI-note-to-pitch relationship the whole pitch chain assumes.

**D2 — The snap consumes the stepped transposition, and `coarsePitch` only when a toggle says so.**
The snap input is `midiNote + octave·12 + semitone`, plus `coarsePitch` when the component's new
coarse-pitch toggle is on, which is the default. `cent` **never** enters the snap. *This was the
developer's own answer, not one of the offered options.* The offered recommendation snapped only the
stepped part and always let `coarsePitch` slide; the developer added the toggle so both behaviours are
reachable. With it on, sliding coarse pitch walks the scale in steps — a scale-locked pitch slide;
with it off, coarse pitch glides freely over the snapped note. *Rejected: snapping the whole tuned
total including cents* — it silently zeroes both fine controls whenever a scale is active, so they
keep moving in the UI and change nothing. *Rejected: snapping the raw MIDI note before tuning* — the
conventional order, but it inverts what was asked and breaks the feature: the transposition then
happens *after* the correction and walks straight back out of the scale.

`cent` is excluded rather than toggled because its entire purpose is being off-pitch — a ±100-cent
detune that snapped would be a control that does nothing. `ParameterConfigs` already draws exactly
this line: `semitone` is documented as "stepped transposition" and `coarsePitch` as "continuous pitch
movement... so pitch can slide *smoothly*". The toggle is the developer's way of letting the
continuous control opt into the stepped world.

**D3 — Scale and mode share one nested menu; key gets its own.** Two controls, not three. The Scale
menu's entries are folders that open their modes. **This diverges from §8 S5**, which specifies three
separate selectors. The data model stays orthogonal — key, scale and mode are three separate
domain-state entries — so a future per-axis broadcast is unaffected; only the presentation merges.
The real win is that §8's "Mode is a dependent list, disabled for Chromatic and Whole Tone" stops
needing a disabled state at all: a scale with one rotation is simply a **leaf** instead of a folder.
*Rejected: three separate selectors* — the vision's literal shape and the one matching a future
"Set all" popup, but four controls in 200×60 alongside the coarse toggle is tight, and Mode needs a
real dead state for one-rotation scales. *Rejected: a flat named-scale list* (Major, Minor, Dorian…) —
what Serum and Ableton do, and what §8 S5 explicitly rejects, because it discards the orthogonal
structure and makes a future broadcast non-granular.

**D4 — "Off" is the first Scale entry and the default; Chromatic is dropped.** The component does
nothing until the user picks a scale, which is the developer's stated requirement. **This diverges
from §8 S5**, which lists Chromatic among the scales and makes Diatonic the default. Chromatic is
dropped because it is the same no-op wearing a theory name, and two entries a user cannot tell apart
is a UX smell. The Key selector stays live while Off rather than being greyed — same no-dead-controls
philosophy as D3. *Rejected: Chromatic as the default with no Off entry* — theoretically tidy, but
"Chromatic" is a musical statement rather than a disabled state, and someone scanning the oscillator
cannot tell whether scale tuning is doing anything. *Rejected: keeping both* — most vision-faithful,
and it has a real future argument (once Scala import lands, Chromatic becomes a genuine twelve-note
tuning table rather than an identity), but it ships two identical-looking no-ops today. **If custom
scales arrive, revisit D4 before adding Chromatic back** — that is the trigger.

**D5 — One plan with chapters.** *Rejected: a two-plan split* (headless model/state/engine, then the
visual component) which would have given each plan exactly one testing mode. *Rejected: a three-plan
split.* The developer chose the single plan after the small-plans rule was named as the cost.

**D6 — Core code lives in `src/Core/MusicalScale/`; the component is `MusicalScaleComponent` in
`src/Graphics/Units/`.** The `Musical` prefix is load-bearing: every existing use of "scale" in this
codebase means UI downscale (`GlobalScaleManager`, `Constants::componentScaleSteps`, the glossary's
"Scale step / ladder"), so an unprefixed name would read as the ladder at every call site.

**D7 — Classes over namespaces, and the existing ones are normalized first.** The developer's stated
preference. Seven namespaces convert; `ConfigKeys` is exempt. See Chapter 1.

**D8 — `GlobalScaleManager` is NOT renamed.** A `GlobalDownscaleManager` rename was discussed and then
**cancelled outright** by the developer. It is not deferred and does not belong in `docs/deferred.md`
— it is a closed question. The disambiguation D6 provides is sufficient. Note the upscale concern
raised alongside it is *already documented* in two places — `GlobalScaleManager`'s own class comment
("a user-facing zoom above 1.0 would need its own separate set of values applied on top, not an
extension of this ladder") and `docs/glossary.md`'s "Scale step / ladder" entry — so nothing is owed
there either.

**D9 — Three 20px rows: Key, Scale, then a full-width lit toggle.** Chosen for consistency with both
immediate neighbours: the row pitch matches `TuningComponent`'s left column directly below, and the
lit full-width toggle is how `OutputSectionComponent` draws MUTE and INVERT. *Rejected: two 30px rows*
— bigger hit targets, but the pitch lines up with nothing and the toggle shrinks to a checkbox,
introducing a second toggle idiom in one oscillator. *Rejected: two columns with stacked descriptors*
— reads as its own block, but leaves the scale menu ~95px, which ellipsizes "Major (Ionian)": the
exact failure the 2026-09-03 menu-width work fixed.

**D10 — The pair is top-anchored in `TuningPanelComponent`, slack below.** The panel's height flexes
to the generator's top row (3/5 of the oscillator panel, so roughly 300px at the default editor size)
while the two units total 120px. Scale takes the position tuning has today; tuning sits directly below
it. **Decided while writing this plan, not put to the developer** — it is the minimal reading of "move
the tuning component down", it matches the panel's current top-anchored behaviour, and it is trivially
retunable. Flagged in "Known issues" as the one layout choice nobody explicitly chose.

---

## Chapter 1 — Seven namespaces become classes

The developer prefers classes over namespaces and asked that the existing ones be normalized before
any feature work starts. This chapter is that pass. It is first for a second reason too: Chapter 2
introduces a new pure-function type, and it should be born in the shape the codebase is moving toward
rather than in the one it is moving away from.

**The conversion touches no call sites.** `ConfigKeys::TuningComponent` reads identically whether
`ConfigKeys` is a namespace or a class, and even a `.cpp` definition written `int X::f() { }` is valid
for both a namespace member and a class static. The 1,597 qualified references across `src/` are
therefore untouched; only the declaration files change. This is what makes a pass over eight files
cheap rather than enormous, and it is worth stating because the reference count suggests otherwise.

### The eight namespaces, and why one is exempt

| namespace | shape | refs | declared in |
|---|---|---|---|
| `EnvelopeCurve` | functions | 33 | `.h` only |
| `WaveformTrigger` | functions | 11 | `.h` **and** `.cpp` |
| `WaveformReconstruction` | functions | 26 | `.h` **and** `.cpp` |
| `ParameterFormats` | functions | 152 | `.h` only |
| `Constants` | data | 226 | `.h` only |
| `ParameterConfigs` | data | 219 | `.h` only |
| `DomainStateConfigs` | data + nested types | 129 | `.h` only |
| `ConfigKeys` | data | 801 | `.h` only — **EXEMPT** |

**`ConfigKeys` is exempt because `ConfigFactory.cpp:17` does `using namespace ConfigKeys;`**, which a
class cannot support. That file uses **218 enumerators unqualified across 456 occurrences**; a class
would force a `ConfigKeys::` prefix onto every one, in the single 1,216-line file whose readability
matters most for authoring new components. The developer chose the exemption over the prefix.

The argument for the exemption, recorded so it is not re-litigated: the other seven are namespaces
used *as classes* — grouped functions and grouped state — which is the thing being normalized away.
`ConfigKeys` is a namespace used *as a namespace*: 218 enumerators whose whole purpose is to be pulled
in unqualified by the one file that authors them. *Rejected: converting all eight* — full consistency
with no exception to explain, and completely safe since the compiler flags every missed name, but a
456-occurrence diff and a permanently noisier config table. *Rejected: converting only the four
function namespaces* — smallest chapter, but four namespaces would remain and the convention would
read as a preference rather than a rule.

### The conversion pattern

```cpp
// Before
namespace EnvelopeCurve
{
    inline float minShape = 0.001f;
    float apply(float progression, float shape);
}

// After
class EnvelopeCurve
{
public:
    // Nothing to construct: this type is a named scope for shared arithmetic, not an object.
    EnvelopeCurve() = delete;

    static inline float minShape = 0.001f;
    static float apply(float progression, float shape);
};
```

Three mechanical rules cover every case:

- **`inline` becomes `static inline`; `constexpr` becomes `static constexpr`.** Same semantics under
  C++17, same call syntax.
- **Free functions become `static` members.** The `.cpp` definition `float EnvelopeCurve::apply(...)`
  is already correct and does not change.
- **Nested types just nest.** `DomainStateConfigs`' `Kind` enum, its `EntryDeclaration` struct and its
  `DefaultGenerator` alias all move inside the class unchanged, and `DomainStateConfigs::Kind::Bool`
  still reads the same.

**Two files reopen their namespace in the `.cpp`** — `WaveformTrigger.cpp:18` and
`WaveformReconstruction.cpp:15`. A class cannot be reopened, so each `.cpp` instead defines its
members qualified (`float WaveformTrigger::f(...)`) and moves any namespace-scope helper into an
anonymous namespace, which is where file-local helpers belong anyway.

**One test does `using namespace`** — `WaveformReconstructionTests.cpp:40` — and its uses need
qualifying. This is the only call-site edit in the whole chapter.

### Steps

- [x] **No new tests.** This is a pure refactor with a hard success criterion instead: every existing
      suite passes unchanged and no screenshot moves. A conversion that needed a new test would mean
      behaviour changed, which is the thing being ruled out. State this in the commit rather than
      leaving the absence unexplained.
- [x] Convert the four function-shaped namespaces, one commit each or one commit together — they are
      small and independent:
    - [x] `EnvelopeCurve` (`.h` only).
    - [x] `ParameterFormats` (`.h` only).
    - [x] `WaveformTrigger` — also move the `.cpp`'s namespace-scope helpers into an anonymous
          namespace.
    - [x] `WaveformReconstruction` — same, plus qualify the uses in `WaveformReconstructionTests.cpp`
          after removing its `using namespace`.
- [x] Convert the three data-shaped namespaces: `Constants`, `ParameterConfigs`, `DomainStateConfigs`.
      Watch for `DomainStateConfigs`' nested `Kind`, `EntryDeclaration` and `DefaultGenerator`, and for
      the lambdas inside `declaredEntries()` that capture nothing and stay as they are.
- [x] Add a file-header note to `ConfigKeys.h` recording that it is the deliberate exemption and why,
      naming `ConfigFactory.cpp`'s `using namespace` as the reason.
- [x] Add a `docs/conventions.md` entry under the code-architecture heading: *a scope holding shared
      functions or shared constants is a class with deleted construction, not a namespace* — with the
      `ConfigKeys` exemption and its 456-occurrence justification stated in the same entry, since a
      rule with an undocumented exception is worse than no rule.
- [x] `python scripts/run_unit_tests.py`, `run_screenshot_tests.py`, and
      `run_null_tests.py tests/audio/overtone_tests.json` — all must pass with **nothing moved**.
- [x] `python scripts/check_comments.py` and `check_doc_links.py` — both at 0.
- [x] Update the mirrored doc of every converted file: each says "namespace" today and would be a
      stale claim about the type's own shape.
- [x] Commit.

### Contract after this chapter

Seven shared scopes are classes with deleted constructors; `ConfigKeys` remains a namespace with its
exemption documented in two places. No call site, no behaviour and no rendered pixel changed.

### Conventions that apply

- `docs/conventions.md` → the new namespaces-are-classes entry this chapter writes.
- `docs/conventions.md` → "Code comments" — a converted file's class comment must describe a class;
  several currently open with "This namespace exists so…".

---

## Chapter 2 — The MusicalScale model

The pitch arithmetic has to be shared by two consumers that must never disagree: the engine that snaps
a played note, and — later — the keyboard strip that dims out-of-scale keys (§4.7), the arp that
quantizes to a scale (§6.1.1), the scale-repeater effect and the Random Pitcher. That is exactly why
`EnvelopeCurve` exists as a shared scope rather than as logic duplicated between the DSP and the
graph, and this is the same shape, born as a class per D7.

**Intervals are stored in cents, not semitones.** §8 S4 locks the data model as cents-based interval
lists specifically so custom scales and microtonality drop in later with no data-model change, and
`snap()` therefore takes and returns a `double` in semitones rather than an `int`. For v1 every result
is a whole semitone; the signature is what survives Scala import. This is the future-proof-over-
locally-simplest call the developer prefers by default — an `int snap(int)` would be simpler today and
would have to be replaced wholesale later.

### The type

```cpp
class MusicalScale
{
public:
    /** Nothing to construct: a named scope for pitch arithmetic shared by every scale consumer. */
    MusicalScale() = delete;

    /**
        The parent interval collections. Off is a real member rather than a null state, so a
        component's stored value is always a valid Scale and "inactive" needs no second field.

        Chromatic is deliberately absent -- it is Off wearing a theory name. See the plan's D4 for
        the condition under which it comes back.
    */
    enum Scale
    {
        Off,
        Diatonic,
        HarmonicMinor,
        MelodicMinor,
        PentatonicMajor,
        PentatonicMinor,
        Blues,
        WholeTone
    };

    /**
        One component's complete scale settings.

        Passed by value rather than held, because the DomainStateRegistry already owns this state and
        a second stored copy would either be rebuilt every block or drift out of date -- which is the
        bug class the polling model exists to avoid.
    */
    struct Choice
    {
        int   key   = 0;    // Semitones above C, 0..11. C is 0.
        Scale scale = Off;
        int   mode  = 0;    // Rotation within the collection, 0-based.
    };

    /**
        `semitones` pulled to the nearest pitch inside `choice`.

        Absolute semitones on the MIDI scale, not an offset -- 60 is middle C -- because the key is a
        pitch class and the answer depends on where the input sits within its octave.

        Returns `semitones` unchanged when the scale is Off, which is the whole of the inactive
        behaviour: no caller needs to test for it.

        TIES ROUND DOWN. A pitch exactly between two scale members (D# in a whole-tone scale) resolves
        to the lower one. Arbitrary but fixed, so the same input always gives the same pitch -- a
        tie-break decided by floating-point luck would make a note's tuning depend on its history.

        Takes and returns a double so a fractional input (coarse pitch, when the component's toggle
        folds it into the snap) is handled, and so a post-v1 microtonal scale can return a pitch that
        is not a whole semitone. Every v1 result is a whole number.
    */
    [[nodiscard]] static double snap(double semitones, Choice choice);

    /**
        Whether `semitone` is already a member of `choice`.

        The query the keyboard strip's out-of-scale dimming wants. Always true when the scale is Off.
    */
    [[nodiscard]] static bool contains(int semitone, Choice choice);

    /** How many rotations `scale` has. 1 for Off, Blues and WholeTone -- those are menu leaves. */
    [[nodiscard]] static int modeCount(Scale scale);

    /** `scale`'s display name, as the menu draws it. */
    [[nodiscard]] static juce::String scaleName(Scale scale);

    /**
        `mode`'s display name within `scale`.

        Diatonic modes are DUAL-LABELLED -- "Major (Ionian)", "Minor (Aeolian)" -- so a scale-thinker
        and a mode-thinker read the label each knows off one control (§8 S5). The two minor
        collections' rotations have no names in common use and are numbered instead; naming them
        obscurely would be worse than numbering them honestly.
    */
    [[nodiscard]] static juce::String modeName(Scale scale, int mode);

    /** A key's display name, 0..11 -> "C", "C#", ... "B". Sharps, never flats. */
    [[nodiscard]] static juce::String keyName(int key);
};
```

### The interval tables

Authored in the `.cpp` in cents from the tonic, one row per collection:

| Scale | cents | modes |
|---|---|---|
| `Diatonic` | 0, 200, 400, 500, 700, 900, 1100 | 7, named |
| `HarmonicMinor` | 0, 200, 300, 500, 700, 800, 1100 | 7, numbered |
| `MelodicMinor` | 0, 200, 300, 500, 700, 900, 1100 | 7, numbered |
| `PentatonicMajor` | 0, 200, 400, 700, 900 | 5, numbered |
| `PentatonicMinor` | 0, 300, 500, 700, 1000 | 5, numbered |
| `Blues` | 0, 300, 500, 600, 700, 1000 | 1 |
| `WholeTone` | 0, 200, 400, 600, 800, 1000 | 1 |

`PentatonicMinor` is mathematically rotation 5 of `PentatonicMajor`, and is kept as its own entry
anyway because §8 S5 lists both and because a user reaching for "minor pentatonic" should not have to
know that. `WholeTone` has one mode because every rotation of it is identical; `Blues` is treated as a
single scale, which is how it is used in practice.

Rotation, for mode `m` of an `n`-note collection:

```cpp
// The collection re-based so degree m becomes the tonic. Wrapping into 0..1199 rather than
// sorting: the rotated list is already ascending once each entry is taken modulo the octave.
const int rotated = (base[(i + m) % n] - base[m] + 1200) % 1200;
```

### Steps

- [x] **Test first.** Create `src/Tests/UnitTests/MusicalScaleTests.cpp`. Everything here is a pure
      static, so no fixture, no component and no mouse:
    - [x] *"Off returns its input untouched"* — sweep semitones across several octaves and every key;
          assert equality. This is the developer's "does nothing by default", as a test.
    - [x] *"every snapped pitch is in the scale"* — for every scale, every mode and every key, sweep
          an octave of inputs and assert `contains(snap(x))`. The property that makes the feature
          mean anything, stated once for all combinations rather than per scale.
    - [x] *"an in-scale pitch is never moved"* — the other half: a note already in the scale snaps to
          itself. Catches an off-by-one in the rotation that a nearest-match test alone would not.
    - [x] *"the snap is nearest, not merely in-scale"* — assert the result is no further from the
          input than any other member. Written as a search over the members rather than as expected
          values, so it holds for any future table.
    - [x] *"ties round down"* — D# in C whole-tone snaps to D, not E. Pins the documented rule.
    - [x] *"key transposes the whole scale"* — C Diatonic Major snapping X equals D Diatonic Major
          snapping X+2, minus 2. The relationship, not a table of values.
    - [x] *"mode rotates within the collection"* — **A** Diatonic mode 5 (Aeolian) contains the same
          pitch classes as **C** Diatonic mode 0 (Ionian). The orthogonality claim §8 S5 rests on.
          *(Corrected while implementing: this bullet originally read "C … mode 6 (Aeolian)" and "A …
          mode 1 (Ionian)", which is false — C Aeolian is E♭ major, not A major. The key and the mode
          had been paired the wrong way round, and the indices were 1-based where the stored value is
          0-based. The written case asserts the corrected pair, plus the general form: every rotation
          of a collection is that collection unrotated at some other key.)*
    - [x] *"modeCount matches each table's length, and is 1 for the leaf scales"* — guards the menu,
          which decides folder-vs-leaf from this number.
    - [x] *"every scale and mode has a non-empty name"* — sweep `scaleName`/`modeName` over the whole
          enum, since a missing case in a switch is silent and shows as a blank menu row.
    - [x] *"the Diatonic mode names are dual-labelled"* — mode 0 contains both "Major" and "Ionian",
          mode 5 both "Minor" and "Aeolian". The §8 S5 vocabulary bridge, asserted rather than hoped.
- [x] Create `src/Core/MusicalScale/MusicalScale.h` / `.cpp` as above.
- [x] `python scripts/run_unit_tests.py` — the new suite passes and nothing else moves.
- [x] `docs/structure.md` — the new folder and its two files.
- [x] Commit.

### Contract after this chapter

`MusicalScale::snap()` maps any pitch to the nearest member of a key/scale/mode, returning its input
unchanged when the scale is `Off`. Nothing consumes it yet. `contains()` and the three naming
functions exist for the component and for the future keyboard, arp and effect consumers §8 names.

### Conventions that apply

- `docs/conventions.md` → the namespaces-are-classes entry from Chapter 1 — this is its first new
  instance rather than a conversion.
- `docs/conventions.md` → "Testing (`src/Tests/`)" — properties over expected-value tables, so the
  cases survive the interval tables being edited.

---

## Chapter 3 — Four domain-state entries

Key, scale and mode are discrete structural choices, and §8 S3 locks them as **non-automatable domain
state** — serialized into the preset's domain-state tree, never APVTS parameters, keeping §16's tight
parameter budget for actual sound params. The coarse-pitch toggle joins them for the same reason
`oscMute` and `oscPolarity` are domain state: it is a boolean, and the tier rule puts a boolean in the
modulatable-only tier.

### The entries

Added to `DomainStateConfigs`' declared list, beside `oscMuteID` and `oscPolarityID`:

```cpp
{ oscScaleKeyID,    Kind::Enum, 1, 1, 0.0f, 11.0f, alwaysZero },
{ oscScaleTypeID,   Kind::Enum, 1, 1, 0.0f, (float) MusicalScale::WholeTone, alwaysZero },
{ oscScaleModeID,   Kind::Enum, 1, 1, 0.0f, 6.0f,  alwaysZero },
{ oscScaleCoarseID, Kind::Bool, 1, 1, 0.0f, 1.0f,  alwaysTrue }
```

Four things worth stating rather than discovering:

- **`alwaysZero` is `alwaysFalse` renamed, or a second lambda beside it.** The existing one is
  `[](int, int) { return 0.0f; }` and its name reads as a boolean claim; three of these four entries
  are enums whose default is index 0, not "false". Adding `alwaysZero` beside it and leaving the
  boolean one alone is the smaller change.
- **`alwaysTrue` is new.** The coarse toggle defaults **on** (D2), and no existing entry defaults to 1.
- **The scale entry's max is derived from the enum's last member**, not written as `7`. A scale added
  later must not silently fall outside the declared range and get clamped on load.
- **The mode entry's max is 6** — the largest `modeCount` minus one, across all collections. It is
  deliberately *not* per-scale: domain state declares one range per entry, and a mode index that is
  legal for Diatonic but not for Pentatonic is handled where it is *read*, not where it is stored.
  See the clamp rule below.

### The stale-mode rule

Selecting a scale with fewer rotations than the current mode index leaves the stored mode out of
range — pick Diatonic mode 6, then switch to Pentatonic, which has 5. **The stored value is clamped
where it is read, not corrected where it is written.** `MusicalScale::snap()` takes
`mode % modeCount(scale)` internally, so an out-of-range index is always interpreted as something
legal and the engine can never index past a table.

*The alternative — resetting mode to 0 whenever scale changes — was considered and rejected while
writing this plan:* it silently discards the user's rotation when they pass through a narrow scale on
the way to another wide one, and §8 S5 already establishes the same instinct for the broadcast case
("if a broadcast mode doesn't fit a component's current scale, no change is applied to that
component's mode"). Reading defensively costs one modulo and loses nothing.

### Steps

- [x] **Test first.** Extend the domain-state suite (or `MusicalScaleTests` if the registry suite has
      no natural home for these):
    - [x] *"all four entries are declared, with the documented defaults"* — key 0, scale Off, mode 0,
          coarse **on**. The last one is the case a copy-pasted `alwaysFalse` would break silently.
    - [x] *"the scale entry's range covers every enum member"* — assert the declared max equals the
          last `Scale` value, so adding a scale without widening the range fails here rather than
          clamping on load.
    - [x] *"an out-of-range mode is interpreted, not rejected"* — `snap()` with mode 6 on Pentatonic
          equals `snap()` with mode 1, and does not read out of bounds. The stale-mode rule.
    - [x] *"resetToDefaultState restores all four"* — the init preset must reach them; the 2026-09-03
          init-preset work walked every registered entry, so this should pass for free and is worth
          pinning because "for free" is exactly what a later change breaks.
- [x] Add the four IDs and their declarations to `DomainStateConfigs`, plus `alwaysZero`/`alwaysTrue`.
- [x] `python scripts/run_unit_tests.py` — including `InitPresetTests`, which walks the registry.
- [x] `docs/glossary.md` — extend the existing "Key / Scale / Mode" entry: it says *"pitch model, not
      yet built"*, which this chapter makes false. Record the three divergences (D3, D4) there too,
      since the glossary is where a later session looks first.
- [x] Commit.

### Contract after this chapter

Four domain-state entries exist, default to an inactive scale with coarse-pitch snapping armed, and
serialize into the preset tree. Nothing reads them yet. An out-of-range mode is always interpretable.

---

## Chapter 4 — The engine snaps

This is where the feature becomes audible. `OvertoneEngine::computeTunedFrequency()` currently sums
every tuning contribution into one semitone total and applies it as a ratio over
`getMidiNoteInHertz(midiNote)`. The snap has to sit *between* the stepped contributions and the fine
ones (D2), which means the function stops being one sum.

### The change

```cpp
double OvertoneEngine::computeTunedFrequency(int midiNote) const
{
    const double baseFrequency = juce::MidiMessage::getMidiNoteInHertz(midiNote);

    const int   octave      = roundToInt(tuningParams.octave->load());
    const int   semitone    = roundToInt(tuningParams.semitone->load());
    const int   cent        = roundToInt(tuningParams.cent->load());
    const float coarsePitch = tuningParams.coarsePitch->load();

    // Read the same way the output module's mute is read in this file.
    const MusicalScale::Choice choice = currentScaleChoice();
    const bool snapsCoarsePitch = /* oscScaleCoarse handle, > 0.5f */;

    // ABSOLUTE, not an offset: the key is a pitch class, so the snap needs to know where the note
    // sits within its octave, which an offset from the played note cannot say.
    double stepped = midiNote + (octave * Constants::semitonesPerOctave) + semitone;
    if (snapsCoarsePitch)
        stepped += coarsePitch;

    const double snapped = MusicalScale::snap(stepped, choice);

    // Back to an offset from the played note, so the base-frequency path below is untouched -- with
    // the scale Off the total is arithmetically identical to what this function produced before.
    double totalSemitones = (snapped - midiNote) + (cent / Constants::centsPerSemitone);

    // Only when the snap did NOT consume it. Adding it here is what makes coarse pitch slide freely
    // over the snapped note rather than walking the scale in steps.
    if (! snapsCoarsePitch)
        totalSemitones += coarsePitch;

    return baseFrequency * std::pow(2.0, totalSemitones / Constants::semitonesPerOctave);
}
```

**Deliberately unchanged: `frequencyOffset`.** It is applied per harmonic as an additive Hz shift by
`computeActiveHarmonicCount()` and `offsetAsRatio()`, not to the fundamental — it is an inharmonicity
control, not a transposition — so it sits downstream of the snap and has nothing to do with which
semitone is being played.

**Deliberately unchanged: the A4 = 440 reference.** `getMidiNoteInHertz()` stays the base. §23 lists
the tuning reference as a still-open item explicitly not covered by the §8 scale pass, and this plan
does not open it.

**The engine reads scale state per note, not per block.** `computeTunedFrequency()` already runs on
`noteOn` and on retune; the three handles are resolved once in the constructor the way
`outputMuteHandle` is. No new polling and no new allocation — `OvertoneEngineAllocationTests` holds
`noteOn()` to zero heap allocations, and `MusicalScale::snap()` allocates nothing.

### Steps

- [x] **Test first.**
    - [x] Extend `src/Tests/UnitTests/` with engine-level cases over `computeTunedFrequency`, or
          assert through the rendered result if the function is not reachable — check which before
          writing, and prefer the direct call if it is public or can be reached the way the tuning
          tests already reach the engine:
        - [x] *"with the scale Off, every frequency is what it was"* — sweep notes and tuning values;
              assert bit-identical results against the pre-change formula. The regression guard for
              the whole chapter, and the one that must never be relaxed.
        - [x] *"a snapped note lands on a scale member"* — with a scale active, the result's semitone
              distance from the played note is a whole number and is in the scale.
        - [x] *"cent survives the snap"* — the same note with cent 0 and cent +20 differ by exactly 20
              cents when a scale is active. This is D2's promise, and the case that fails if the snap
              is ever moved to consume the whole total.
        - [x] *"the coarse toggle changes what the snap consumes"* — with the toggle on, sweeping
              coarse pitch produces a staircase of frequencies; with it off, a continuous ramp. The
              developer's own addition, and the only test that distinguishes the two behaviours.
        - [x] *"octave and semitone are corrected by the scale, not applied after it"* — playing C in
              C Diatonic Major with semitone +1 sounds an in-scale note, not C#. The D2 ordering,
              which is exactly what the rejected raw-note-first design got wrong.
- [x] Resolve the three handles in the constructor and add `currentScaleChoice()`.
- [x] Make the `computeTunedFrequency()` change above.
- [x] `python scripts/run_unit_tests.py` — `OvertoneEngineAllocationTests` in particular: `noteOn()`
      must still allocate nothing.
- [x] `python scripts/run_null_tests.py tests/audio/overtone_tests.json` — **all three existing cases
      must stay at RMS 0.000000.** They render with the scale at its default, which is Off, so any
      movement means the inactive path is not actually inactive.
- [x] Add a **new** null-test case to `tests/audio/overtone_tests.json` rendering a chromatic run
      through an active scale, and approve its baseline. This is the only test that proves the whole
      chain — domain state through model through engine into audio — and it is worth a baseline
      precisely because nothing else covers the composition.
- [x] Update `docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md`: the pitch chain's new
      shape, why the snap sits between the stepped and fine contributions, why `frequencyOffset` and
      the A4 reference are outside it, and D2's rejected alternatives.
- [x] Commit.

### Contract after this chapter

An oscillator's pitch is snapped to its selected key/scale/mode, after stepped transposition and
before fine detune, with coarse pitch on either side of that line depending on its toggle. With the
scale Off — the default — every frequency is bit-identical to before this chapter. `frequencyOffset`,
the A4 reference and the allocation contract are untouched.

---

## Chapter 5 — MusicalScaleConfig and MusicalScaleComponent

The component itself: 200×60, three 20px rows, two menus and a lit toggle (D9). It goes in
`Graphics/Units/` and its config in `Graphics/Configs/Units/`, which is the split
`OutputSectionComponent` established on 2026-09-03 — a module shared by every oscillator type is part
of the reusable library, and the library's own rule puts its config in `Graphics/Configs/`.

**Rows are equal thirds of the content, not an authored height.** Three equal rows in
`TuningComponent`'s own padded 58px content is exactly the pitch its left column uses, so the two
stacked units line up *by construction* rather than by two numbers that have to be kept equal. This is
the one place this plan deliberately does not author a pixel: authoring `rowHeight` here would create
a second source of truth for a relationship whose whole point is that it matches.

The config therefore authors only `labelWidth` — the descriptor column's width — alongside the child
keys, the colour keys, its fixed size and its padding key.

### The component

```cpp
class MusicalScaleComponent  : public BaseComponent
{
public:
    MusicalScaleComponent(ConfigKeys::MusicalScaleType key,
                          DomainStateRegistry& domainState,
                          DomainStateWatcher& watcher);

    void paint(juce::Graphics&) override;
    void resized() override;

    [[nodiscard]] std::optional<int> getFixedWidth()  const override { return config.getFixedWidth(); }
    [[nodiscard]] std::optional<int> getFixedHeight() const override { return config.getFixedHeight(); }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override
    {
        return config.getPaddingKey();
    }

private:
    /** Rebuilds the Scale menu's node tree: a folder per multi-mode collection, a leaf per single. */
    [[nodiscard]] std::vector<MenuNode> buildScaleNodes() const;

    /** Pushes all three controls back to what the registry holds. Called from the watch and as seed. */
    void refreshFromState();

    const MusicalScaleConfig& config;
    DomainStateRegistry& domainState;
    DomainStateWatcher& watcher;

    std::unique_ptr<TextLabelStaticComponent>  keyLabel;
    std::unique_ptr<TextLabelStaticComponent>  scaleLabel;
    std::unique_ptr<MenuDropdownComponent>     keyMenu;
    std::unique_ptr<MenuDropdownComponent>     scaleMenu;
    std::unique_ptr<ButtonTextComponent>       coarseToggle;

    DomainStateRegistry::Handle keyHandle, scaleHandle, modeHandle, coarseHandle;
};
```

**The Scale menu's ids encode both axes.** `MenuDropdownComponent::onSelect` hands back one leaf id,
and one selection has to set two domain-state entries — so a leaf's id is `"<scale>:<mode>"` (e.g.
`"1:5"` for Diatonic Aeolian), parsed in the handler. A single-mode scale's leaf is `"6:0"`. The
alternative — a menu that fires the folder as well — does not exist and should not: `MenuListComponent`
documents opening a folder as navigation, never selection, and that is the right rule.

The `Off` leaf is id `"0:0"` and is the first entry, outside any folder.

**Everything is domain state read by polling**, exactly as `OutputSectionComponent` does it: seed the
three controls from the registry *before* registering the watches (a watch never fires on
registration, so a component rebuilt over engaged state would otherwise open showing Off), then refresh
on the watch at the same divisor. Writes go through `DomainStateRegistry::set()` and nothing else.

### Steps

- [x] **Baseline first:** `python scripts/run_screenshot_tests.py --details`, to confirm the tree is
      current before adding to it.
- [x] **Test first.** Create `src/Tests/UnitTests/MusicalScaleComponentTests.cpp`:
    - [x] *"it claims its authored fixed size on both axes"* — 200×60, read from the config.
    - [x] *"the three rows are equal thirds of the content"* — and, the point of the case, that the
          row height **equals `TuningComponent`'s own row height** at the same authored size. Asserted
          against the sibling rather than against 20, because the number is a consequence of the
          relationship and the relationship is what must hold.
    - [x] *"the toggle spans the content width"* — the `OutputSectionComponent` idiom, so a future
          change that narrows it is caught.
    - [x] *"the scale menu is built as folders and leaves"* — a multi-mode collection is a folder with
          `modeCount` children, a single-mode one is a leaf, and `Off` is the first entry. Drives
          straight off `MusicalScale::modeCount()`, so adding a scale cannot produce a folder with one
          child.
    - [x] *"selecting a leaf writes both scale and mode"* — the id-parsing rule, asserted through a
          real selection rather than by calling the parser.
    - [x] *"a selection writes only its own entries"* — picking a key must not touch scale, mode or the
          toggle. The 2026-09-03 output-module case that caught a real bug, applied here.
    - [x] *"an entry written from outside moves the control on the next poll"* — the watch path.
    - [x] *"a component built over an engaged scale opens showing it"* — the seed-before-watch rule,
          which is the case that fails if the two are ordered the other way.
    - [x] *"a destroyed component leaves no watch behind"* — the same lifetime case the output module
          carries.
- [x] Add `MusicalScaleConfig` with its `@param` block, the new `ConfigKeys` entries, the
      `ConfigFactory` vendor and its authored entry.
- [x] Add the round trip to `ConfigFactoryTests.cpp`, which the field-by-field `operator==` covers as
      soon as the config is added.
- [x] Build the component.
- [x] Register screenshot entries: an idle default (Off), one with a scale active, and one with the
      coarse toggle off — the three states whose rendering differs.
- [x] `python scripts/run_unit_tests.py` and `run_screenshot_tests.py --details`; approve the new
      baselines after **looking at each**, and confirm nothing existing moved.
- [x] `docs/structure.md` for the three new files.
- [x] Commit.

### Contract after this chapter

`MusicalScaleComponent` is a 200×60 fixed-size unit with a key menu, a nested scale/mode menu and a
coarse-pitch toggle, reading and writing the four domain-state entries by polling. It is not yet
placed anywhere.

### Conventions that apply

- `docs/conventions.md` → "Component and config architecture" — every layout number authored in a
  config; the equal-thirds row split is the documented exception and says why in its own comment.
- `docs/conventions.md` → "A floating element sizes itself from its content, never from its anchor" —
  the scale menu anchors on a ~150px trigger near the editor's left, so both the 2026-09-03 sizing
  rule and the 2026-09-04 placement rule apply for free. Nothing new is needed; this is a note that
  they were checked.

---

## Chapter 6 — The panel holds both units

`TuningPanelComponent` was built with a reserved empty bottom half and a class comment that names the
future scale component. This chapter fills it — and inverts it, because the developer wants scale
*above* tuning (D10), so tuning moves down into the half that was reserved and scale takes the half
tuning occupies today.

```cpp
void TuningPanelComponent::resized()
{
    auto bounds = getLocalBounds();

    // Scale ABOVE tuning, both at their own authored sizes read from the components themselves.
    // The order is the developer's: tuning's offsets are applied to the pitch BEFORE the scale snaps
    // it, and the stack reads bottom-up as that pipeline. Whatever is left below stays empty.
    musicalScaleComponent->setBounds(bounds.removeFromTop(*musicalScaleComponent->getFixedHeight()));
    tuningComponent->setBounds(bounds.removeFromTop(*tuningComponent->getFixedHeight()));

    PanelComponent::resized();
}
```

### Steps

- [x] **Test first.** Extend `src/Tests/UnitTests/TuningPanelComponentTests.cpp`:
    - [x] *"the scale unit sits above the tuning unit"* — scale's bottom equals tuning's top, and
          scale's top is the panel's own. **This fails today**, where tuning is at the top and there
          is no scale unit at all.
    - [x] *"both units keep their authored sizes"* — 200×60 each, read from the components. The
          developer's explicit constraint, and the thing a future "make it fill the panel" change
          would quietly break.
    - [x] Update whatever existing case asserts tuning is at the panel's top — it is now the second
          row, and leaving it would be a false claim that fails rather than a stale one that passes.
- [x] Build and place the component; pass the `DomainStateRegistry` and `DomainStateWatcher` through
      the panel's constructor, which today takes only a `ParameterRegistry`.
- [x] Thread the two new references from `OvertoneComponent` down to the panel.
- [x] `python scripts/run_unit_tests.py`.
- [x] `python scripts/run_screenshot_tests.py --details` — the `TuningPanelComponent` baseline moves
      **and so does the whole-editor one if it exists**; look at each before approving.
- [ ] Manual check: the two units in the real generator row, at the plugin's own size — whether the
      pair reads right top-anchored with slack below is the half no suite can answer. **Left for the
      developer.**
- [x] Update `docs/human-documentation/src/Generate/Overtone/TuningPanelComponent.md`: its whole "Role"
      and "Design reasoning" describe a wrapper with a reserved empty half, which this chapter makes
      false. Record D10 and the fact that the reserved slot was filled inverted.
- [x] Commit.

### Contract after this chapter

`TuningPanelComponent` holds two 200×60 units — scale above tuning — both top-anchored, with the
panel's remaining height empty. The panel's own fixed width (200) and flexing height are unchanged.

---

## Chapter 7 — The documentation pass

Everything the earlier chapters could not update in place, plus the entries that only make sense once
the whole feature exists. Split out rather than folded in because several of these describe the
*composition* — the pitch pipeline end to end — which no single chapter owns.

### Steps

- [x] `docs/human-documentation/src/Core/MusicalScale/MusicalScale.md` and its `_module.md` — the
      model's design reasoning: cents-not-semitones and why, the tie-break rule, `Off` as a real enum
      member, and D1's two rejected semantics.
- [x] `docs/human-documentation/src/Graphics/Units/MusicalScaleComponent.md` and
      `.../Graphics/Configs/Units/MusicalScaleConfig.md` — D3, D4, D9, the id-encoding rule for the
      nested menu, and the equal-thirds row exception.
- [x] `docs/conventions.md` — confirm the Chapter 1 entry is in place, and add nothing else unless a
      new rule was actually settled during implementation.
- [x] `docs/glossary.md` — "Key / Scale / Mode" updated from "not yet built"; a new entry for the
      **scale snap pipeline** (stepped → snap → fine) since that ordering is the thing most likely to
      be misremembered.
- [x] `docs/lessons.md` — whatever was actually learned. Do not write this entry in advance.
- [x] `docs/structure.md` — confirm every added file is listed.
- [x] `python scripts/check_doc_links.py` and `check_comments.py` — both at 0.
- [x] **Do not edit `docs/plugin-vision.md`.** §8's locked decisions still describe the family; this
      component diverges from three of them and those divergences are recorded here and in the
      glossary. Changing the vision is a separate conversation with the developer.
- [x] Commit.

---

## Known issues

Recorded as found; inputs to whatever plan comes next, not scope for this one.

- **`Off` had to be excluded from one property sweep, and that is worth knowing before Chapter 5.**
  The Chapter 2 case *"every snapped pitch is in the scale"* sweeps all 408 choices, and `Off` is one
  of them — but `Off` is an identity, so a fractional input comes straight back out and cannot be
  asked to land on a whole semitone. The case now asserts the identity for `Off` and the semitone
  property for the rest. Any future property written over `everyChoice()` needs the same split.
- **The chapter's `computeTunedFrequency()` sketch is not bit-identical, and the implementation
  departs from it deliberately.** The sketch computes `stepped` absolutely, snaps it, and returns
  `(snapped - midiNote) + cent/100`. That is correct mathematically and **not** the same double as
  the old sum: adding a note number in the 60s to a hundredth of a semitone and subtracting it again
  rounds the small term away, which would have moved the "all four tuning params active" null
  baseline. The implemented form keeps the original four-term sum untouched and adds
  `snap(stepped) - stepped`, which is exactly `0.0` when nothing is selected. It also expresses both
  toggle positions in one line, because whichever contribution the snap consumed is already inside
  the untouched sum.
- **The null-test harness could not carry a scale-active fixture at all, and was fixed to.**
  `NullTestRunner::render()` called `PresetSerializer::loadXmlFile()`, which applies only the APVTS
  half of a preset — so a fixture setting a scale, a harmonic array or the output mute was silently
  rendered as though it had not. It now parses the tree and calls `readFrom()` before
  `replaceState()`, mirroring the processor. All three pre-existing fixtures stayed bit-identical.
  **`writeDefaultPreset()` was deliberately left alone** and still emits only the APVTS half, so a
  fixture author gets no domain-state template; emitting it would mean three 512-element blobs in
  every generated fixture. Worth revisiting if hand-authoring a domain-state fixture becomes common.
- **The runner plays one note, so "a chromatic run through an active scale" was not expressible.**
  The added case is a single out-of-scale note (C#4 through C Diatonic Major, with coarse pitch
  folded into the snap and 50 cents of detune on top), which still exercises the whole chain —
  domain state through model through engine into audio. A run would need the fixture format to
  carry more than one note, which is the same gap the missing note-off already represents.
- **The Chapter 2 mode-rotation example in this plan was wrong and is corrected in place.** It
  paired the key and the mode the wrong way round (C Aeolian is E-flat major, not A major) and used
  1-based indices where the stored value is 0-based. The written case asserts the corrected pair
  plus the general form.
- **`MenuDropdownComponent` had no way to be set programmatically, and gained one.** It accepted an
  initial id at construction and a user click, but nothing in between — which is exactly what a
  component whose value lives in polled domain state needs. `setSelectedId()` was added: it ignores
  an id naming no leaf (where `setNodes()` clears the selection in the same situation, because there
  the old selection is genuinely gone and a caller pushing state in has a real value to lose), tells
  the open list as well as the trigger, and does not fire `onSelect`.
- **`ConfigKeys::OutputToggleButton_Margin` is now WIREABLE, and deliberately still not wired.**
  `ButtonTextConfig` gained a `marginKey` on 2026-09-05 when the developer asked for the scale
  toggle to stop running its full width, which closes the half of this finding that was a missing
  mechanism. The key itself is still registered at `EdgeConfig(3)` and read by nobody: passing it to
  the `OutputToggleButton` config would inset that module's two toggles by 3px on every edge, which
  is a visible change to a baseline the developer already approved and was not part of what they
  asked for. **Their call: wire it, or delete the key.**
- **A hidden view still polls, and that half is deliberately not fixed.** The 2026-09-05 timer fix
  makes both measured views start correctly, by re-evaluating on `parentHierarchyChanged()` as well
  as on `visibilityChanged()`. The symmetric hole is still open: `juce::Component::setVisible()`
  notifies only the component whose own flag changed, so **hiding a parent does not reach its
  children** — a measured view whose ancestor is hidden keeps its timer running, and for the
  spectrum that is a 4096-point transform per tick for nobody. The tab machinery's own
  `updateChildVisibility()` may already cover the case that matters in practice; nothing verifies
  that. Fixing it needs either a `ComponentListener` on the parent or a self-healing `stopTimer()`
  inside `timerCallback()`, and neither is testable headlessly — a tick needs a message loop, which
  `JUCE_MODAL_LOOPS_PERMITTED` compiles out of the plugin build.
- **The panel's leftover height is unchosen.** D10 top-anchors the pair, leaving roughly 180px empty
  below it at the default editor size. That matches the panel's behaviour today and nobody explicitly
  picked it — centring the pair, or letting the panel shrink to its content, are both open.
- **The scale broadcast (§8 S2) has no infrastructure.** Out of scope here. The orthogonal data model
  is what keeps it cheap later.
- **Chromatic is absent and the trigger for its return is D4.** If Scala import or any custom-scale
  work starts, Chromatic stops being an identity and has to come back as a real collection.
- **`ConfigKeys` remains a namespace.** The documented exemption from Chapter 1. If `ConfigFactory.cpp`
  is ever split into smaller files, the `using namespace` may stop being load-bearing and the
  exemption is worth revisiting.
- **The A4 = 440 reference is still hardcoded** via `getMidiNoteInHertz()`. §23 lists it as open and
  this plan does not touch it, but a scale system is the feature that makes a user notice it.
