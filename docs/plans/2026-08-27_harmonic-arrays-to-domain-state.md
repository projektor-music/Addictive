# The harmonic arrays move to domain state

**Status: FINISHED 2026-08-28.** All six chapters done. Left in `docs/plans/` for the developer's own
review and manual archiving.

- **What it did.** All three per-harmonic arrays are domain state. `createParameterLayout()` fell from
  **1,038 registered parameters to 14** — 1,024 of them, 98.7% of everything it held — and the three
  null-test fixtures from 1,033 lines to **9**. The typed-entry popup survived the move behind an
  `EditableParameter` façade, and the Frequency array the plugin was specified with at its inception
  finally exists.
- **What it cost in rendered audio: 36 samples of 176,400, by one float ULP each.** Chapters 2, 3 and 4
  were all bit-identical; only Chapter 5's arithmetic rearrangement moved anything, which is what
  isolating it there was for.
- **Follow-on plan:** `docs/plans/2026-08-28_computed-waveform-display.md`, written 2026-08-28. Its ⛔
  banner referenced this plan's Chapter 6 and is now clear.
- **Read the Known issues below before the next plan.** Three of them are live, and one — the stale
  aliasing baseline — is a measurement nobody has explained.

- **Decision 1's premise was wrong for volume, and the developer resolved it in Chapter 2.** The
  fixtures did *not* hold the raw saw defaults: harmonic volume carried an APVTS step of `0.0000001f`,
  so `NormalisableRange::snapToLegalValue` rounded every stored value onto a 1e-7 grid — 494 of 512
  elements differ from the raw formula, by up to 5.96e-08 (~4.5e-07 RMS in the render, which both
  passes the 1e-04 threshold *and* prints as `0.000000`, so the drift would have been invisible twice
  over). Offered "raw formula, accept the drift" or "snap and keep bit-identity", **the developer chose
  to snap.** `DomainStateConfigs::harmonicVolumeDefault()` reproduces the grid through
  `juce::NormalisableRange` itself — the obvious `std::round(v * 1e7f) / 1e7f` form disagrees with
  JUCE's rounding on 81 of the 512 elements, by up to a full step. Decision 4 holds as written.
- **Two things settled in Chapter 2 that the plan did not specify, and that Chapter 3 followed.** The
  domain adapter takes a `ParameterFormats::Unit` and a decimal count rather than a label string, so
  `getLabel()` and `getTextForValue()` agree by construction; and self-suppression is by remembered
  version rather than by a flag, because a polled echo arrives a tick after the write instead of
  inside it.
- **One behaviour changed in Chapter 2, deliberately.** Merging the slope handler and the listener path
  into `refreshVolumeBarsFromState()` means the slope path now reads the Ctrl key live too, so holding
  Ctrl while dragging the slope to exactly 1.0 no longer re-snaps bars onto the midpoint. The two
  callers disagreed before; the merged rule is "Ctrl suspends the snap everywhere". No baseline moved.
- **Drift/blockers:** none known. Verified against the codebase 2026-08-27: `HarmonicEditor` still
  registers 1,024 `APVTS::Listener`s and marshals each callback with `callAsync`; the popup stack is
  still hard-typed to `juce::RangedAudioParameter*`; the three null-test fixtures each carry 1,024
  `<PARAM>` elements, all at their saw defaults; and `OvertoneEngine` still computes
  `fundamentalFrequency * (h + 1) + frequencyOffset`.

**Where this came from.** `docs/plans/2026-08-25_overtone-generator-design.md`, decisions **D5**, **D6**,
**DS6** and **DS13**, plus a grilling session on 2026-08-27 that settled the migration itself. That file
holds the *why* for the design; this file holds the *what*, and the ten decisions below hold the *why*
for the migration.

**This is plan 3 of the OvertoneGenerator set.** Plans 1 and 2 (`2026-08-25_domain-state-layer.md`,
`2026-08-25_oscillator-output-module.md`) are finished. Plan 4 — the waveform display's computed view
(W1) — remains unwritten.

---

## The ten decisions this plan rests on (grilled 2026-08-27)

Read these before changing anything below. Several overturn what the design record assumed, and two
were settled against my recommendation.

1. **The three null-test fixtures are stripped, not regenerated.** All 1,024 `<PARAM>` elements in each
   are at their saw defaults, so the registry's *"an entry absent from the tree loads at its default"*
   tolerance rule reproduces them exactly. The fixtures lose ~2,048 lines each and become readable for
   the first time — which is the one property `PresetSerializer`'s plain-text flavour exists for, and
   which 2,048 lines of machine-written defaults were defeating. **The null tests thereby become the
   migration's own proof:** a correct migration renders bit-identical, a wrong one cannot.
   *Rejected:* regenerating them with a packed blob (exercises the array load path end to end, but a
   ~2.7 KB base64 string is opaque to reading, diffing and hand-editing, and encodes nothing a default
   does not). Coverage is not actually lost — `DomainStateSerializationTests` already round-trips a
   multi-element entry through the blob, through XML, and through the processor's own save/load.
2. **The façade lands first, the storage move second.** Chapter 1 extracts `EditableParameter` with
   only the APVTS adapter and changes no behaviour; `ParameterPopupComponentTests` and the
   `ParameterPopup` screenshot baseline already exist and are the proof. The payoff is attribution: a
   popup regression is either the refactor commit or a migration commit, never ambiguously both.
   *Rejected:* storage first (ships a knowing regression — right-click dead on every harmonic bar for
   several commits) and both together (one commit across ten files and two storage systems).
3. **D5 stays in scope and the offset folds in** — decided by the developer against my recommendation
   to defer it. I raised that folding costs the migration its bit-identity proof on two of three
   fixtures; the decision is to keep the design record's scope and accept that, mitigated by 4 below.
4. **The drift is confined to the last functional chapter.** Chapters 2, 3 and 4 are all bit-identical;
   only Chapter 5's arithmetic rearrangement moves a baseline, and by then it is the only thing that
   could have.
5. **The watch-driven refresh is suspended while a drag is in progress.** Every bar already wires
   `onDragStart`/`onDragEnd` for the viewport's scroll mode, so the hooks cost nothing new.
6. **The Frequency array gets no editor in this plan.** D5 says the UI shows the ratio but nothing has
   designed *where* — §22.8's top panel lists volume and phase bars only. Its real consumer is the
   remap insert, which is a later plan.
7. **Three entries at stride 1, not one entry at stride 3.** `getRange()` and `getKind()` are per
   entry, and the three arrays genuinely differ in both: volume defaults to `0.67/(h+1)` over 0..1,
   phase alternates over 0..1, ratio defaults to `h+1` over a much wider range. Three entries also give
   three version counters, so a phase edit does not repaint the volume bank.
8. **`harmonic_ratio` declares `0 .. 2 * Constants::harmonicAmount`.** The registry **clamps generated
   defaults to the entry's range** — there is a test for exactly that — so a range narrower than 512
   would silently collapse every default onto the fundamental and destroy the saw the plugin must open
   on. The headroom above `h+1` is free, because the engine already silences any partial above Nyquist,
   and it is what makes a stretched or inharmonic series expressible at the top partial.
9. **The façade owns subscription; both worlds implement it.** `EditableParameter` declares
   `addChangeListener`/`removeChangeListener`; the APVTS adapter wraps a real
   `AudioProcessorParameter::Listener`, the domain adapter wraps a watch. The popup branches on
   nothing, which is DS6's stated payoff.
10. **The migration runs one array per chapter — volume, then phase.** Volume carries all the hard
    design (the adapter, the watch, the drag guard, the naming move, the fixture surgery); phase
    follows into a pattern that exists. Both steps keep the editor writing and the engine reading the
    same storage for a given array, so no divergent intermediate exists at any commit.

---

## Files to be touched

**Created:**

| File | What |
|---|---|
| `src/Core/Parameters/EditableParameter.h` / `.cpp` | The abstract editable: the nine value operations plus subscription. |
| `src/Core/Parameters/ApvtsEditableParameter.h` / `.cpp` | Adapter over a `juce::RangedAudioParameter`. |
| `src/Core/Parameters/DomainStateEditableParameter.h` / `.cpp` | Adapter over a `(registry, handle, element)` triple, subscribing through a `DomainStateWatcher`. |
| `src/Tests/UnitTests/EditableParameterTests.cpp` | Both adapters against one shared set of assertions. |
| `docs/human-documentation/src/Core/Parameters/EditableParameter.md` | Mirrored design-reasoning doc. |
| `docs/human-documentation/src/Core/Parameters/ApvtsEditableParameter.md` | Mirrored design-reasoning doc. |
| `docs/human-documentation/src/Core/Parameters/DomainStateEditableParameter.md` | Mirrored design-reasoning doc. |

**Modified:**

| File | What |
|---|---|
| `src/Graphics/Components/ParameterEditable.h` / `.cpp` | `getEditableParameter()` returns `EditableParameter*`. |
| `src/Graphics/Units/ParameterPopupComponent.h` / `.cpp` | Holds an `EditableParameter&`; subscribes through it; loses its direct JUCE listener. |
| `src/Graphics/Components/InteractiveSlider/KnobComponent.h` / `.cpp` | Owns an `ApvtsEditableParameter` member and vends it. |
| `src/Graphics/Components/Interactive/TextLabelDraggableComponent.h` / `.cpp` | Same. |
| `src/Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.h` / `.cpp` | `setEditableParameter()` takes an `EditableParameter*`. |
| `src/Core/Parameters/DomainStateConfigs.h` | Three new entries and their default generators. |
| `src/Core/Parameters/ParameterConfigs.h` | Harmonic helpers retired as the arrays move; `frequencyOffset` survives. |
| `src/Core/Parameters/ParameterRegistry.cpp` / `.h` | Stop registering 1,024 (then 1,536) harmonic parameters; update `createParameterLayout()`'s doc. |
| `src/Generate/Overtone/OvertoneEngine.h` / `.cpp` | Read the arrays through handles; add the ratio; fold the offset. |
| `src/Generate/Overtone/Units/HarmonicEditor.h` / `.cpp` | 1,024 listeners become watches; drag guard; write through `set()`. |
| `src/Tests/UnitTests/ParameterRegistryTests.cpp` | The harmonic-naming case moves to the adapter's suite. |
| `src/Tests/UnitTests/OvertoneEngineAllocationTests.cpp` | `noteOn()` reads arrays through handles now. |
| `tests/presets/*.xml` | 1,024 `<PARAM>` elements stripped from each of the three. |
| `tests/audio/baselines/C4_tuned_2sec.wav`, `C4_aliased_1sec.wav` | Re-approved in Chapter 5 only. |
| `docs/structure.md`, `docs/conventions.md`, `docs/glossary.md`, `docs/lessons.md` | As the work makes them stale. |
| `docs/human-documentation/` — `HarmonicEditor.md`, `OvertoneEngine.md`, `ParameterRegistry.md`, `ParameterConfigs.md`, `DomainStateRegistry.md`, `DomainStateConfigs.md`, `ParameterPopupComponent.md`, `KnobComponent.md`, `TextLabelDraggableComponent.md`, `BoxSliderVerticalComponent.md` | Mirrored docs for every file above whose design reasoning changes. |
| `docs/plugin-vision.md` | §16 OPEN #1 — the 12,288-parameter risk is retired for the arrays. |
| `docs/plans/2026-08-25_overtone-generator-design.md` | Tick D5, D6, DS6, DS13. |

**Not touched, deliberately:** `OutputSectionComponent`, `DomainStateWatcher`, `DomainStateRegistry`
(consumed, not changed), `PresetSerializer`.

---

## Chapter 1 — The `EditableParameter` façade, APVTS only

DS6 settled that the popup's real dependency on `juce::RangedAudioParameter` is small — nine operations
— and that faking a parameter for domain state is dead on JUCE's own assertions. This chapter extracts
that interface and adapts the existing world to it, and **changes no behaviour at all**. Nothing
domain-state-related appears; the second adapter arrives in Chapter 2.

The contract of this chapter is *"every existing interaction behaves identically"*, which is unusually
checkable: `ParameterPopupComponentTests` covers seeding, parsing, clamping, refusing and dismissal, and
the `ParameterPopup` screenshot poses `ampEnvDecayID` — an APVTS parameter that stays one throughout
this plan, so that baseline stays valid as a control for every later chapter.

**Design pattern:** an abstract interface with two adapters. **Conventions:** `docs/conventions.md`'s
comment rules apply in full — three surfaces, and the rewrite test on every comment moved.

### The interface

```cpp
// src/Core/Parameters/EditableParameter.h

class EditableParameter
{
public:
    /** Notified when the underlying value changes, however it changed. Message thread. */
    struct Listener
    {
        virtual ~Listener() = default;
        virtual void editableValueChanged() = 0;
    };

    virtual ~EditableParameter() = default;

    // The nine the popup actually uses (DS6), named for what they mean rather than mirroring JUCE.
    [[nodiscard]] virtual juce::String getName(int maximumLength) const = 0;
    [[nodiscard]] virtual juce::String getLabel() const = 0;
    [[nodiscard]] virtual juce::NormalisableRange<float> getNormalisableRange() const = 0;
    [[nodiscard]] virtual juce::String getTextForValue(float normalised, int maximumLength) const = 0;
    [[nodiscard]] virtual float convertTo0to1(float plain) const = 0;
    [[nodiscard]] virtual float getValue() const = 0;

    virtual void beginChangeGesture() = 0;
    virtual void setValueNotifyingHost(float normalised) = 0;
    virtual void endChangeGesture() = 0;

    virtual void addChangeListener(Listener* listener) = 0;
    virtual void removeChangeListener(Listener* listener) = 0;
};
```

`getNormalisableRange()` returns **by value**, not by const reference: the domain adapter has no stored
range object to return a reference to — it builds one from the entry's `getRange()`. That is the one
place the interface's shape is dictated by the second implementer rather than the first.

The gesture calls are carried even though the domain adapter no-ops them, per DS6. Their doc must say
so plainly: on a domain-state editable there is no host to open a gesture with, and that is not a gap
to be filled later.

### Steps

- [x] Create `EditableParameter.h`/`.cpp` via `python scripts/new_file.py --name EditableParameter --type cpp --dest src/Core/Parameters`.
      Declare the interface above with a full `/** */` on the class and on every method whose contract
      is not obvious from its name.
- [x] Create `ApvtsEditableParameter.h`/`.cpp`. It holds a `juce::RangedAudioParameter&`, forwards all
      nine operations, and implements subscription with a real `AudioProcessorParameter::Listener` —
      keeping the existing `callAsync` marshal, which is correct here because a host automation change
      genuinely arrives on the audio thread.
- [x] Change `ParameterEditable::getEditableParameter()` to return `EditableParameter*`. Update its
      `/** */`, which currently names `juce::RangedAudioParameter`.
- [x] Give `KnobComponent` and `TextLabelDraggableComponent` an `ApvtsEditableParameter` member built
      from the parameter they already hold, and return its address. **They own their adapter** — nothing
      else could, and the lifetime then matches the widget's exactly.
- [x] Change `BoxSliderVerticalComponent::setEditableParameter()` to take an `EditableParameter*`, and
      have `HarmonicEditor` hand it an `ApvtsEditableParameter` it owns per bar. A `std::vector` of
      1,024 adapters, built in the same loop that builds the bars.
- [x] Rewire `ParameterPopupComponent` to hold an `EditableParameter&` and implement
      `EditableParameter::Listener` instead of `AudioProcessorParameter::Listener`. Its `committing`
      guard and its `callAsync` move into the APVTS adapter, which is where the thread hop belongs.
- [x] Write `src/Tests/UnitTests/EditableParameterTests.cpp` covering the APVTS adapter: every
      operation forwards, a listener fires on an external write, and `removeChangeListener` stops it.
      Shape the suite so Chapter 2's adapter can be run through the *same* assertions.
- [x] Run `python scripts/run_unit_tests.py` — the whole suite, since this touches the typed-input stack.
- [x] Run `python scripts/run_screenshot_tests.py --details`. **Expect zero diffs.** A diff here means
      the refactor changed behaviour, which is the one thing it must not do.
- [x] Update `docs/human-documentation/` for `ParameterEditable`, `ParameterPopupComponent`,
      `KnobComponent`, `TextLabelDraggableComponent`, and write the two new mirrored docs.
- [x] Update `docs/structure.md`.
- [x] Run `python scripts/check_comments.py --details` and `python scripts/check_doc_links.py`.
- [x] Commit, scoped to this chapter.

---

## Chapter 2 — The volume array moves

The load-bearing chapter. It carries the second adapter, the entry declaration, the engine switch, the
editor's listeners becoming a watch, the drag guard, the harmonic naming move, and the fixture surgery
— for **one** array. Phase follows in Chapter 3 into a pattern that by then exists.

**The engine's arithmetic does not change.** It reads `note.volumes[h]` from a snapshot taken at
note-on either way; only where that snapshot comes from changes. So all three fixtures must render
bit-identical, and that is this chapter's real verification.

**Design pattern:** the write choke point and the polled refresh, exactly as `OutputSectionComponent`
uses them. **Underlying systems:** `DomainStateRegistry`, `DomainStateWatcher`, `OvertoneEngine`.
**Conventions:** `docs/conventions.md` → "Domain state — one write path, and a UI that polls".

### The entry

```cpp
// DomainStateConfigs.h, inside createEntryDeclarations()

// The saw the plugin must open on, unchanged from ParameterConfigs::harmonicVolumeDefault().
const DefaultGenerator sawSeries = [](int element, int) { return 0.67f / (float) (element + 1); };

{ harmonicVolumeID, Kind::Float, Constants::harmonicAmount, 1, 0.0f, 1.0f, sawSeries },
```

`harmonicVolumeID` becomes a plain `inline juce::String harmonicVolumeID = "harmonic_volume"` — one id
for the whole array, where `ParameterConfigs` needed 512 built by concatenation. **That is the
allocation the 2026-08-19 note-on bug was about, deleted rather than worked around.**

### The domain adapter

```cpp
// src/Core/Parameters/DomainStateEditableParameter.h

class DomainStateEditableParameter  : public EditableParameter
{
public:
    /**
        @param registry the storage; must outlive this adapter.
        @param watcher  how this adapter learns about outside writes; must outlive it too.
        @param handle   the entry. Resolved by the owner, never here.
        @param element  which element of that entry this adapter edits.
        @param name     what the popup shows as its title, e.g. "Harmonic 7 Volume".
        @param label    the unit suffix, empty for a normalised value.
    */
    DomainStateEditableParameter(DomainStateRegistry& registry, DomainStateWatcher& watcher,
                                 DomainStateRegistry::Handle handle, int element,
                                 juce::String name, juce::String label);
    ...
};
```

**The name is passed in, not derived here.** `ParameterRegistryTests` currently asserts that harmonic
display names count partials from one where their IDs count from zero — that reasoning does not die
with the parameters, it moves to whoever constructs these adapters. Keep the `"Harmonic " + String(i + 1) + " Volume"`
construction in one place and assert it in the adapter's suite.

**Gestures are no-ops** and say so. **`setValueNotifyingHost(normalised)`** converts out of normalised
space and calls `registry.set(handle, element, plain)` — the single write path, no exceptions.

### The editor

1,024 `addParameterListener` calls and the `parameterChanged` override are deleted outright, taking
their two `callAsync` marshals with them. In their place:

```cpp
// One watch for the whole array, at divisor 4 -- the same rate the output module's toggles use.
watcher.watch(this, volumeHandle, 4, [this] { refreshVolumeBarsFromState(); });
```

`refreshVolumeBarsFromState()` is **the operation the slope slider's `onValueChange` already performs**
— recompute every bar's display value and double-click target from parameter space through
`calculateSlopedSliderValue()`. Extract that loop into one function and call it from both. A 512-bar
refresh at drag rate already ships today, so a 512-bar refresh at ≤15 Hz is provably affordable.

The drag guard, per decision 5:

```cpp
harmonic_volumes[i]->onDragStart = [this] { ...existing scroll-mode line...; refreshSuspended = true; };
harmonic_volumes[i]->onDragEnd   = [this] { ...existing scroll-mode line...;
                                            refreshSuspended = false;
                                            refreshVolumeBarsFromState(); };
```

and `refreshVolumeBarsFromState()` early-returns while `refreshSuspended` is set. One bool covers a bar
drag, a slope drag and a preset load arriving mid-gesture.

### Steps

- [x] Declare `harmonicVolumeID` and its entry in `DomainStateConfigs.h`, with the saw generator moved
      across from `ParameterConfigs::harmonicVolumeDefault()`. Include `Core/Util/Constants.h`.
- [x] Create `DomainStateEditableParameter.h`/`.cpp` implementing the full interface. Run it through
      Chapter 1's shared assertions plus its own: a write reaches the registry, an outside write fires
      the listener after a driven `timerCallback()`, and the gesture calls do nothing.
- [x] Resolve the volume handle once in `OvertoneEngine`'s constructor; replace
      `harmonicVolumePointers` reads in `noteOn()` with `domainState.get(volumeHandle, h)`. **Change no
      arithmetic.**
- [x] Replace `HarmonicEditor`'s 512 volume listeners with one watch; delete the volume half of
      `parameterChanged()`; extract `refreshVolumeBarsFromState()` and call it from the slope handler
      too; add the `refreshSuspended` guard.
- [x] Rewire each volume bar's `onValueChange` to write through `DomainStateRegistry::set()` after the
      inverse slope conversion. The snap-to-half behaviour is unchanged.
- [x] Give each volume bar a `DomainStateEditableParameter` carrying its display name.
- [x] Remove the 512 volume parameters from `createParameterLayout()` and update its doc comment.
- [x] Move `ParameterRegistryTests`' harmonic-naming case into `EditableParameterTests`, asserting the
      same thing about the adapter's name. **Relocate, do not delete.**
- [x] Strip every `harmonic_N_volume` `<PARAM>` element from the three fixtures in `tests/presets/`.
- [x] Run `python scripts/run_unit_tests.py`.
- [x] Run `python scripts/run_null_tests.py tests/audio/overtone_tests.json --details` and
      `tests/audio/overtone_aliasing_tests.json`. **All three cases must be bit-identical (RMS diff
      0.000000).** A non-zero diff is a defect in this chapter, not a baseline to approve.
- [x] Run `python scripts/run_screenshot_tests.py --details` — `HarmonicEditor` has a baseline.
- [x] Update the mirrored docs for `HarmonicEditor`, `OvertoneEngine`, `ParameterRegistry`,
      `ParameterConfigs`, `DomainStateConfigs`, and write `DomainStateEditableParameter.md`.
- [x] Run `python scripts/check_comments.py --details` and `python scripts/check_doc_links.py`.
- [x] Commit, scoped to this chapter.

---

## Chapter 3 — The phase array moves

The same move into a pattern that now exists. Deliberately a separate commit rather than folded into
Chapter 2: it is the confirmation that the volume chapter's shape generalises rather than being fitted
to one array, and it keeps the load-bearing diff reviewable.

Phase is the easier of the two — it is untransformed, so display space and parameter space coincide and
there is no slope conversion on either side of the write.

### Steps

- [x] Declare `harmonicPhaseID` and its entry: `Kind::Float`, `Constants::harmonicAmount`, stride 1,
      range 0..1, generator `0.5f` on even elements and `0.0f` on odd — the low-crest-factor
      construction, moved across from `ParameterConfigs::harmonicPhaseDefault()`.
- [x] Resolve the phase handle in `OvertoneEngine`'s constructor and read through it in `noteOn()`.
- [x] Replace the 512 phase listeners with one watch at divisor 4; delete the rest of
      `parameterChanged()` and the `AudioProcessorValueTreeState::Listener` base with it.
- [x] Rewire each phase bar's `onValueChange` to `set()`, and give it a `DomainStateEditableParameter`.
- [x] Remove the 512 phase parameters from `createParameterLayout()`; retire the now-unused
      `harmonicPhaseID(int)`, `harmonicIndexFromPhaseID()` and their volume counterparts from
      `ParameterConfigs.h`, along with the `harmonicVolumeMin/Max/Step` and `harmonicPhaseMin/Max/Step`
      constants the ranges no longer read.
- [x] Strip every `harmonic_N_phase` element from the three fixtures.
- [x] Run the unit suite, both null-test files (**still bit-identical**) and the screenshot suite.
- [x] Update the mirrored docs and `docs/structure.md`.
- [x] Run `python scripts/check_comments.py --details` and `python scripts/check_doc_links.py`.
- [x] Commit, scoped to this chapter.

---

## Chapter 4 — The Frequency array exists

D5's third array, as storage only. No editor, per decision 6: its real consumer is the remap insert,
and designing a third bar row against no user is what decision 6 declines to do.

**This chapter is still bit-identical**, which is the reason it is separate from Chapter 5. The default
ratio is `h + 1`, exactly representable as a float for every `h` below 1024, so
`fundamentalFrequency * (double) ratio[h]` reproduces `fundamentalFrequency * (h + 1)` bit-for-bit. The
offset stays additive and untouched until the next chapter.

**Contract once done:** a third per-harmonic array exists, is serialized, is modulation-targetable, and
is read by the engine — and nothing sounds different.

### The entry

```cpp
// The harmonic series itself. The range carries an octave of headroom above the top partial's default:
// a stretched or inharmonic series needs to place a partial ABOVE its harmonic number, and the engine
// already silences anything past Nyquist, so the headroom costs nothing it does not already police.
const DefaultGenerator harmonicSeries = [](int element, int) { return (float) (element + 1); };

{ harmonicRatioID, Kind::Float, Constants::harmonicAmount, 1,
  0.0f, 2.0f * (float) Constants::harmonicAmount, harmonicSeries },
```

### Steps

- [x] Declare `harmonicRatioID` and the entry above.
- [x] Add a `ratios[]` snapshot to `ActiveNote` beside `volumes[]` and `phases[]`, filled in `noteOn()`
      from the handle.
- [x] Change **both** frequency computations — `computeActiveHarmonicCount()` and `retuneHarmonics()` —
      from `fundamentalFrequency * (h + 1) + frequencyOffset` to
      `fundamentalFrequency * note.ratios[h] + frequencyOffset`. Note the two further `(h + 1)` uses in
      the retune's old-frequency reconstruction, which must move in step or a retune will mis-seed.
- [x] Add a unit test asserting the default ratio array reproduces the harmonic series exactly —
      `expectEquals(ratio, (float) (h + 1))` for a sample of indices including 0 and 511.
- [x] Run the unit suite and **both null-test files. Still bit-identical.** This is the assertion that
      the multiply by `h+1` changed no rounding, and it is worth stating in the commit message.
- [x] Update `OvertoneEngine.md` and `DomainStateConfigs.md`.
- [x] Run `python scripts/check_comments.py --details` and `python scripts/check_doc_links.py`.
- [x] Commit, scoped to this chapter.

---

## Chapter 5 — The offset folds into the ratio

The only chapter that changes rendered audio, isolated here on purpose so the drift has exactly one
possible cause.

**What folds and what does not.** D5's `ratio_h = (h+1) + offset/f0` is a **per-voice evaluation**, not
a stored form: `f0` differs per note, so baking an Hz offset into the stored ratios would make a patch
pitch-dependent — destroying the very property D5 chose ratios for. So `frequencyOffset` **survives as
an APVTS parameter and keeps its tuning control**; only the engine's arithmetic changes, converting it
once per voice as D3's per-voice evaluation makes cheap.

**Expected drift.** `f0 * (ratio + offset/f0)` is algebraically identical to `f0 * ratio + offset` and
differs only in rounding. `C4_tuned_2sec` (offset 100) and `C4_aliased_1sec` (offset −1000) will move;
`C4_2sec` and `A4_1sec_8x` (offset 0) must not, because `offset/f0` is exactly 0 and the extra add
changes nothing. **If a zero-offset case drifts, the fold is wrong** — that is the check that makes
this chapter's approval safe rather than blind.

### Steps

- [x] Change both frequency computations to `fundamentalFrequency * (note.ratios[h] + offsetRatio)`,
      where `offsetRatio = frequencyOffset / fundamentalFrequency`, computed once per voice per retune
      rather than per harmonic.
- [x] Guard `fundamentalFrequency == 0`, which no MIDI note produces but which a default-constructed
      `ActiveNote` does — today's additive form never divides, so this is a new failure mode.
- [x] Run both null-test files with `--details`. **Confirm the two zero-offset cases are still
      0.000000** before approving anything.
- [x] Approve the two drifting baselines with `--approve`, after confirming the diff magnitude is
      consistent with rounding rather than with a behavioural change (expect an RMS diff several orders
      of magnitude below the signal, not a phase-shifted waveform).
      **Done for `C4_tuned_2sec` only.** Its drift is one float ULP on 36 of 176,400 samples, which
      meets the condition. `C4_aliased_1sec` does not meet it — its 0.009655 predates this plan
      entirely and is not rounding — so it was left unapproved on purpose.
- [x] Run the unit suite and the screenshot suite.
- [x] Update `OvertoneEngine.md` with the evaluation change and the reason storage stays
      pitch-independent.
- [x] Run `python scripts/check_comments.py --details` and `python scripts/check_doc_links.py`.
- [x] Commit, scoped to this chapter, with the drift and its justification in the message.

---

## Chapter 6 — Documentation the migration makes stale

Most doc work is folded into the chapters above; this is what is left over and cross-cutting.

- [x] `docs/plugin-vision.md` §16 — **OPEN #1, "DAW parameter count limits — the primary risk", is
      retired for the arrays.** The plugin's registered parameter count falls from 1,037 to 13. Record
      that the risk is now bounded by insert parameters rather than by array data, and that the
      question is not closed in general — it is simply no longer this design's primary exposure.
- [x] `docs/plugin-vision.md` §22.8 — the harmonic editor now edits domain state; note that
      per-partial host automation is gone, which D6 accepted explicitly.
- [x] `docs/glossary.md` — extend *"Automatable-and-modulatable vs. modulatable-only"* with the fact
      that its third kind now has its shipping instance, and add **parameter space vs. display space**
      if the slope transform's two spaces are not already a defined term.
- [x] `docs/conventions.md` — record that a widget owns its `EditableParameter` adapter, and that a
      typed-input widget must be written against `EditableParameter` rather than against
      `juce::RangedAudioParameter`, so it works on both storage tiers with no branching.
- [x] `docs/lessons.md` via `python scripts/manage_lessons.py` — the fixture finding: 1,024 lines of
      machine-written default data had been defeating the one property the plain-text preset flavour
      exists for, and nobody noticed because the file was never read by a human.
- [x] `docs/plans/2026-08-25_overtone-generator-design.md` — tick D5, D6, DS6 and DS13. While that file
      is open, its "resulting plan order" list still calls plan 4 *(not yet written)*; it was written on
      2026-08-28 as `docs/plans/2026-08-28_computed-waveform-display.md`, so name it there.
- [x] Run `python scripts/check_doc_links.py` and `python scripts/check_comments.py --details`.
- [x] Commit, scoped to this chapter.

---

## Known issues

*Appended to as work proceeds. First input to whatever plan comes next.*

- **The Frequency array ships with no editor.** Deliberate (decision 6), and the first thing plan 4 or
  the remap-insert plan has to face.
- **`PanelComponent::OscillatorPanel` renders 0.07% different from its baseline and has done throughout
  Chapter 1** — before the first line was written and after the last. It passes, so it is under the
  suite's tolerance, but it is the only key in the suite that is not exactly 0.00%. Nothing in Chapter 1
  touches that entry (it builds a bare panel with no parameter in sight), so it predates this plan.
  Worth finding out what it is before a real regression hides behind it.
- **`ApvtsEditableParameter::getParameter()` has no caller.** Added so a consumer needing the JUCE type
  is not forced to hold a second reference. If nothing uses it by the end of Chapter 5, delete it.
- **`tests/audio/overtone_aliasing_tests.json`'s baseline is stale, and predates this plan.** With
  `frequencyOffsetAliasingEnabled` hand-flipped to true it fails at **RMS diff 0.009655** — and it
  fails at *exactly* that figure on `HEAD` before Chapter 2 as well, verified by stashing that
  chapter's work and re-rendering, so nothing here caused it. Re-checked after Chapter 3: still
  exactly 0.009655, so the phase move did not touch it either. Something between the 2026-08-20
  approval and now moved that render and was never noticed, because the case only runs behind a
  hand-edited compile-time flag. Do not re-approve it as part of Chapter 5's baseline work without
  first finding out what changed: an unexplained 0.0097 hidden inside an approved baseline is worth
  more than the approval. The flag itself is the root cause and is already known — permanent coverage
  is blocked until it moves into the configurable-constants system.
- **`computeActiveHarmonicCount()`'s early break, and the five-value tuning dirty check, both come due
  with the remap insert.** The break assumes the ratio array is non-decreasing in `h`; the dirty check
  compares five tuning values and does not scale to 512 independently editable frequencies. Neither is
  wrong today — nothing can write a ratio — and both were predicted as the cost of adding the third
  array long before it was added. The insert is the first thing that can violate either, so it has to
  face both. Nothing enforces or detects the assumption in the meantime.
- **The ratio array has no editor, and that is decision 6 rather than an omission.** It also has no
  display-name or decimals helper, since those exist for the two arrays that have bars. Whatever gives
  it an editor supplies them.
- **The watch fires per entry, not per element.** A `DomainStateEditableParameter` on element 7 is
  called when element 8 changes, and `refreshVolumeBarsFromState()` rewrites all 512 bars whichever
  one moved. Affordable today and measured as such; the fix would be per-element versioning in
  `DomainStateRegistry`, which nothing yet justifies.
