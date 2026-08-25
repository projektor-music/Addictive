# Typed Parameter Input — Plan A: Parameter Presentation

**Set:** A → B → C → D. This is **plan A of four**, produced in one grilling session on 2026-08-24.
The other three (`..._b-text-editor-family.md`, `..._c-parameter-popup.md`, `..._d-harmonic-bank.md`)
open with a ⛔ banner and must not be started before this one is finished.

---

## Status

**Finished 2026-08-25.** All six chapters complete, every checkbox ticked, everything committed.
Awaiting the developer's own review and manual archiving.

- **Last completed:** Chapter 6 — the two new mirrored docs written, nine existing ones corrected,
  `deferred.md`'s units entry removed, three glossary terms added.
- **Next:** nothing in this plan. Plan B (`..._b-text-editor-family.md`) is the next in the set;
  its ⛔ banner should come off when it starts.
- **What shipped:** every parameter now answers `getName()`, `getLabel()`, `getText()` and
  `getValueForText()` correctly, so units and real names appear on the AHDSR card, in the tuning
  row, and in the host. Nothing yet accepts a keystroke — that is B, C and D.
- **Verification at close:** full unit suite green (four new suites — `TempoSourceTests`,
  `ParameterFormatsTests`, `ParameterRegistryTests`, plus the existing ones), all screenshots
  passing, null tests bit-identical with nothing re-approved, `check_comments.py` and
  `check_doc_links.py` both at 0.
- **Drift/blockers:** none known. Two documentation defects were found while writing this plan and are
  fixed inside it (Chapter 6): `structure.md` misstates why `AhdsrConfig` carries two draggable-label
  keys, and `docs/deferred.md`'s units entry is closed by this plan.
- **Correction made while implementing:** this plan's "Files to be touched" listed the two new test
  suites as `.h` / `.cpp` pairs. `conventions.md` mandates one self-registering `juce::UnitTest`
  subclass per file and every existing suite under `src/Tests/UnitTests/` is a lone `.cpp`, so
  `TempoSourceTests` was created as a `.cpp` only. `ParameterFormatsTests` should follow suit. The
  list below is corrected to match.

---

## Why this plan exists

Typing a value into a control is impossible until the plugin can answer two questions about a
parameter that it currently cannot answer at all: **what is this called**, and **what unit is it in**.
Today `ParameterRegistry` passes each parameter's ID as its display name, so a host's automation list
reads `harmonic_7_volume` and `ampEnvAttack`; and no parameter carries a label, a formatter, or a
parser, so JUCE's generic ones apply and the AHDSR card prints `-12.0` where it means `-12.00 dB`.

The grilling session settled that **the parameter owns its own presentation** — name, unit, how it
turns into text, and how text turns back into it — rather than the config or the widget owning it.
One source of truth is what stops the popup, the draggable label, the host's parameter list and the
automation lane from printing the same parameter four different ways. Two alternatives were rejected:
**the config** (which `docs/deferred.md` already identified as widening a shared config and every
widget using it, and which is UI-side only, so the host keeps showing raw numbers), and **the widget**
(no shared truth at all).

This plan builds only that presentation layer. Nothing in it opens a popup or accepts a keystroke —
that is plans B, C and D. It is nonetheless independently valuable and independently verifiable: when
it is done, units and real names appear on the AHDSR card, in the tuning row, and in the host.

## Files to be touched

**Created**
- `src/Core/Timing/TempoSource.h` / `.cpp`
- `src/Core/Parameters/ParameterFormats.h` / `.cpp`
- `src/Tests/UnitTests/TempoSourceTests.cpp`
- `src/Tests/UnitTests/ParameterFormatsTests.cpp`
- `docs/human-documentation/src/Core/Timing/TempoSource.md`
- `docs/human-documentation/src/Core/Parameters/ParameterFormats.md`

**Modified**
- `src/PluginProcessor.h` / `.cpp` — owns the `TempoSource`, declared **before** the registry; updates it in `processBlock`
- `src/Core/Parameters/ParameterRegistry.h` / `.cpp` — display names, attributes, self-references
- `src/Graphics/Configs/Components/TextLabelDraggableConfig.h` — `decimalPlaces` removed
- `src/Graphics/Configs/ConfigFactory.cpp` — five `TextLabelDraggableConfig` constructions updated; one key dropped
- `src/Graphics/Configs/ConfigKeys.h` — `TuningTextLabelDraggable_CoarsePitch` removed
- `src/Graphics/Components/Interactive/TextLabelDraggableComponent.cpp` — paints `getText()` + `getLabel()`
- `src/Graphics/Configs/Units/TuningConfig.h`, `src/Graphics/Units/TuningComponent.cpp` — coarse-pitch key folded away
- `src/Tests/ScreenshotTestRunner.cpp` — the `_CoarsePitch` entry removed
- `src/Tests/UnitTests/ConfigFactoryTests.cpp` — `TextLabelDraggableConfig` construction updated
- `docs/structure.md`, `docs/conventions.md`, `docs/lessons.md`, `docs/deferred.md`
- `docs/human-documentation/src/Graphics/Components/Interactive/TextLabelDraggableComponent.md`
- `docs/human-documentation/src/Core/Parameters/ParameterRegistry.md`

---

## Chapter 1 — `TempoSource`

Note-value input (`1/8`, `1/4T`) is part of the parser, and it needs the host's tempo. JUCE is
categorical about how tempo may be obtained: `AudioProcessor::getPlayHead()`'s own documentation says
*"You can ONLY call this from your processBlock() method! Calling it at other times will produce
undefined behaviour."* Parsing happens on the message thread. So reading the playhead at parse time is
not a trade-off, it is undefined behaviour, and the tempo must be **cached from `processBlock` into an
atomic** and read from there.

This is the plugin's first audio-thread-to-message-thread data path, so it gets a named type rather
than a bare member. **Rejected alternative: a bare `std::atomic<double>` on `PluginProcessor`** — the
smaller change, but the fallback rule ("what BPM when the host reports none") ends up inline in a
lambda, and the next consumer (a tempo-synced LFO, an arpeggiator) has to reach into the processor for
it. A named seam is also directly unit-testable without a processor at all.

**Design pattern:** a plain value-semantics holder around one atomic. No manager, no singleton —
`conventions.md` reserves the Manager/singleton pattern for open-ended per-key runtime registration,
which this is not.

**Contract once done:** any thread may call `getBpmOrFallback()`; only `processBlock` may call
`setFromPlayHead()`; both are allocation-free and lock-free.

```cpp
class TempoSource
{
public:
    /** The tempo assumed when the host reports none -- standalone, or a host that does not provide it. */
    static constexpr double fallbackBpm = 120.0;

    /**
        Caches the host's current tempo.

        **Audio thread only** -- it dereferences the playhead, which JUCE permits only from
        processBlock(). Allocation-free and lock-free. A null playhead, or a host reporting no BPM,
        leaves the previously cached value untouched rather than resetting it.
    */
    void setFromPlayHead(juce::AudioPlayHead* playHead) noexcept;

    /**
        The last cached tempo in BPM, or fallbackBpm if none has ever been seen.

        Callable from any thread. Never returns zero or a negative value, so a caller can divide by
        it without a guard.
    */
    [[nodiscard]] double getBpmOrFallback() const noexcept;

private:
    // Zero means "no valid tempo has ever arrived", which is why the getter has a fallback rather
    // than this field having a default of 120 -- a real 120 and a never-set 120 would be
    // indistinguishable, and a test could not tell them apart.
    std::atomic<double> bpm { 0.0 };
};
```

- [x] Create `src/Core/Timing/TempoSource.h` / `.cpp` (`python scripts/new_file.py --type cpp`).
  - [x] `setFromPlayHead` reads `playHead->getPosition()`, takes `getBpm()`, and stores it only when the optional holds a value greater than zero.
  - [x] `getBpmOrFallback` returns the cached value when positive, `fallbackBpm` otherwise.
- [x] Add a `TempoSource` member to `AddictiveAudioProcessor`, **declared before `ParameterRegistry`** — Chapter 3 captures a reference to it inside the parameter attributes, so it must be constructed first and outlive the registry. Note this ordering requirement in a comment at the declaration, since nothing else enforces it.
- [x] Call `tempoSource.setFromPlayHead(getPlayHead())` at the top of `processBlock`.
- [x] `src/Tests/UnitTests/TempoSourceTests` — fallback when never set; a stored tempo read back; a null playhead leaving a previously stored value intact.
  - Written against a `StubPlayHead`, since the three interesting host answers (no position at all, a position with tempo unset, a non-positive tempo) are not obtainable from a real host on demand. Seven cases, covering each of those plus the two "leaves the stored value intact" paths.
- [x] Run `python scripts/run_unit_tests.py --filter TempoSource`.
- [x] Commit.
- **Done ahead of Chapter 6:** the three new files are already listed in `docs/structure.md`, per `CLAUDE.md`'s "update it whenever a file is added" rule. Chapter 6's `structure.md` checkbox now covers only the `AhdsrConfig` correction and the Chapter 3 additions.

## Chapter 2 — the self-reference, and why it exists

JUCE's `valueFromString` is a `std::function<float(const String&)>`. It has **no failure channel** —
it must return a number for any input, including garbage. The plugin's own popup (plan C) will
validate through the same parser and simply refuse to close on bad text, so it never needs one. The
**host's** typed-entry box does not go through our popup: it calls `getValueForText()` directly, and
whatever that returns is what the parameter becomes.

The settled behaviour is that **unparseable text leaves the value where it is**. Two alternatives were
rejected: snapping to the parameter's **default** (predictable, but a typo silently discards the
value you were editing) and snapping to the **range minimum** (which on sustain means -60 dB, i.e.
silence, as the answer to a typo).

Doing it correctly needs the parser to read the parameter's current value, and the parameter does not
exist when its own attributes are built. A one-word indirection solves it: the factory captures a
shared cell, and the registry publishes the parameter's address into that cell immediately after
construction.

```cpp
namespace ParameterFormats
{
    /**
        A cell holding a parameter's own address, published after the parameter is constructed.

        Exists so a parser can fall back to "leave the value alone" -- it needs the current value,
        and JUCE's attributes are constructor-only, so the parameter cannot be captured directly.
        Atomic because the parser runs on the message thread while the cell is written during
        construction.
    */
    using SelfRef = std::shared_ptr<std::atomic<juce::RangedAudioParameter*>>;

    [[nodiscard]] inline SelfRef makeSelfRef()
    {
        return std::make_shared<std::atomic<juce::RangedAudioParameter*>>(nullptr);
    }
}
```

The registry uses one helper so the publish step cannot be forgotten:

```cpp
// In an anonymous namespace in ParameterRegistry.cpp.
template <typename ParamType, typename... Args>
std::unique_ptr<ParamType> makeParameter(const ParameterFormats::SelfRef& ref, Args&&... args)
{
    auto parameter = std::make_unique<ParamType>(std::forward<Args>(args)...);
    ref->store(parameter.get());
    return parameter;
}
```

- [x] Add `SelfRef` / `makeSelfRef()` to `ParameterFormats.h`.
- [x] Add the `makeParameter` helper to `ParameterRegistry.cpp` and route every parameter construction through it.
  - 15 sites: 2 in the harmonic loop, 5 tuning, 8 envelope. Each takes its own cell — a parser needs *its own* parameter's value.
- [x] Commit (folds into Chapter 3's commit if the two land together).
  - Kept separate. The cells are inert for the length of one commit, which is the price of a mechanical diff that does not obscure Chapter 3's.
- **Carried into Chapter 3:** `ParameterFormats` is header-only for now and `structure.md` lists it as `ParameterFormats.h`. When Chapter 3 adds the `.cpp`, that entry must drop the extension to match the doc's convention for a pair.

## Chapter 3 — `ParameterFormats`

Formatting and parsing vary by the **kind of quantity**, not per parameter: four times in
milliseconds behave alike, and `1/8` is meaningful on a time and meaningless on a decibel level or a
semitone offset. `ParameterConfigs.h` already comments on exactly this grouping ("this is the first
group that mixes units"). So the factories are named after quantities, and registration reads as
*"this parameter is a time"*.

**Rejected alternatives.** *One universal parser branching on `getLabel()`* — one place to look, but
it makes the unit string load-bearing logic rather than display text, so renaming a label silently
changes parsing. *Hand-written lambdas per registration site* — the note-value grammar would be
written four times for four envelope times, in a function that is already long.

**Design pattern:** free factory functions returning JUCE attribute objects. No state, no owner. The
one dependency (tempo) is injected into the one factory that needs it, rather than reached globally.

**Contract once done:** every parameter in the plugin answers `getName()`, `getLabel()`, `getText()`
and `getValueForText()` correctly, and `ParameterFormats`' parsing entry point is available to the UI
for validation without going through a parameter at all.

```cpp
namespace ParameterFormats
{
    /**
        Parses `text` as a quantity in `unit`'s own units, or returns nullopt if it cannot.

        The UI's validation entry point: plan C's popup calls this so it can refuse bad input, where
        JUCE's valueFromString has to return a number regardless. `bpm` is used only by Milliseconds
        and only for note-value forms; other units ignore it.
    */
    enum class Unit { Milliseconds, Decibels, Semitones, Cents, Octaves, Hertz, Normalised };

    [[nodiscard]] std::optional<double> parse(Unit unit, const juce::String& text, double bpm);

    /** Renders `value` (in `unit`'s own units) to `decimals` places, without the unit suffix. */
    [[nodiscard]] juce::String format(Unit unit, double value, int decimals);

    /** The suffix shown after a value in `unit` -- "ms", "dB", "st", "ct", "oct", "Hz", or empty. */
    [[nodiscard]] juce::String label(Unit unit);

    juce::AudioParameterFloatAttributes milliseconds (const SelfRef& self, const TempoSource& tempo, int decimals);
    juce::AudioParameterFloatAttributes decibels     (const SelfRef& self, int decimals);
    juce::AudioParameterFloatAttributes semitones    (const SelfRef& self, int decimals);
    juce::AudioParameterFloatAttributes normalised   (const SelfRef& self, int decimals);
    juce::AudioParameterIntAttributes   integerUnit  (const SelfRef& self, Unit unit);
}
```

### 3.1 The number grammar

Tolerance was settled as: **clamp out of range, ignore a typed unit, refuse unparseable text.**
Clamping matches what dragging already does — both drag paths `jlimit` to `0..1` — so typed and
dragged input behave alike. Ignoring a typed unit matters because the fields now *print* their unit,
so retyping what you just read must work.

- Leading/trailing whitespace is trimmed.
- A trailing run of letters is stripped before conversion, so `500`, `500ms` and `500 ms` agree.
- Text containing no digit at all is a refusal, not a zero.
- The result is clamped to the parameter's own range by the caller, not by `parse()`.

### 3.2 The note-value grammar

Settled as **any fraction, with an optional triplet or dotted marker, case-insensitively** — rather
than a fixed table of standard divisions. A general fraction gives `3/16` (a dotted-eighth feel) for
free without anybody maintaining a list, and there is nothing to keep in sync.

- Shape: optional whitespace, digits, `/`, digits, an optional `T` or `D`, optional whitespace.
- A whole note is four beats: `wholeNoteMs = 60000.0 / bpm * 4.0`. **No time signature is needed** —
  note values are absolute durations, not bar-relative ones, so a whole note is four beats in 3/4 too.
- `ms = wholeNoteMs * numerator / denominator`, then `x 2/3` for `T`, `x 3/2` for `D`.
- A zero denominator is a refusal, not a division.
- Only `Unit::Milliseconds` accepts this form; every other unit refuses it.

### 3.3 Checkboxes

- [x] Create `src/Core/Parameters/ParameterFormats.h` / `.cpp`.
- [x] Implement `parse`, `format`, `label`, and the number grammar (3.1).
- [x] Implement the note-value grammar (3.2), gated to `Unit::Milliseconds`.
- [x] Implement the attribute factories, each wiring `withLabel`, `withStringFromValueFunction` and `withValueFromStringFunction`, with the failure path reading the `SelfRef` and returning the current denormalised value.
- [x] `src/Tests/UnitTests/ParameterFormatsTests` covering, at minimum:
  - [x] format/parse round-trip for every `Unit`.
  - [x] `500`, `500ms`, `500 ms`, ` 500 ` all parse identically.
  - [x] `abc`, empty text, and `1/0` all refuse.
  - [x] `1/8` at 120 BPM is 250 ms; `1/4T` is 333.33 ms; `1/2d` is 1500 ms; lower-case forms match upper-case.
  - [x] `3/16` parses (the general-fraction claim).
  - [x] `1/8` refuses on every non-`Milliseconds` unit.
  - [x] Note-value results scale correctly at a second BPM (e.g. 140).
  - [x] Added beyond the list: the fallback path on real parameters (float and int) — printing, parsing a value with its unit attached, and refused text leaving the value where it was. This is the only thing that exercises `SelfRef` end to end, and it cannot be seen from the free functions.
- [x] Run `python scripts/run_unit_tests.py --filter ParameterFormats`.
- [x] Commit.

### Decisions taken while implementing 3.1–3.3

- **The number grammar is stricter than 3.1 states.** 3.1 said "text containing no digit at all is a
  refusal"; that would still have let `12ab34` and `ms500` through `getDoubleValue()` as numbers
  nobody typed. The remainder is now validated in full — optional sign, digits, at most one decimal
  point — which subsumes the stated rule.
- **Every slash routes to the note-value parser, not only well-formed ones.** Otherwise `5/` reads as
  5 on a time field and `1/8` reads as 1 on a decibel one. A slash means a fraction was intended, and
  a fraction only means something as a duration.
- **`format` takes a `Unit` it does not currently use.** Kept for the reason the triple exists — a
  unit that eventually renders differently (a normalised value shown as a percentage, a time that
  switches to seconds past a threshold) then has one home rather than a branch at every call site.
- **The attribute lambdas do not clamp.** 3.1 assigns clamping to the caller; for a caller going
  through a parameter, JUCE already does it in `RangedAudioParameter::convertTo0to1()`, which snaps
  to the interval *and* clamps to the ends. A second clamp would only hide where it happens. The
  popup, which does not go through a parameter, still has to clamp for itself.
- **The integer path prints via `juce::String(int)` rather than `format()`.** There is no decimals
  decision to share for an integer; what the two paths do share is the parser and the label, which is
  where a disagreement would actually show.

## Chapter 4 — wiring the registry

With the factories in place, every parameter gains a **display name** and an attribute set. Display
names were settled as part of this work rather than left to call sites, because the registry is
already the one place that knows every parameter, and 1024 harmonic names have to be generated
somewhere regardless. Note that a display name is what a host stores in its automation UI, so these
are worth getting right once.

Names to use: `Attack`, `Hold`, `Decay`, `Sustain`, `Release`, `Attack Curve`, `Decay Curve`,
`Release Curve`, `Octave`, `Semitone`, `Cent`, `Coarse Pitch`, `Frequency Offset`, and
`Harmonic <n+1> Volume` / `Harmonic <n+1> Phase` — **1-based in the display name**, since the
parameter IDs are 0-based and a user counting partials starts at one. State that inversion in a
comment at the generator, because it is the kind of thing a later reader will "fix".

Unit assignment: the four envelope times → `milliseconds`; sustain → `decibels`; the three tensions,
harmonic volume and harmonic phase → `normalised`; `coarsePitch` → `semitones`; `octave`, `semitone`,
`cent`, `frequencyOffset` → `integerUnit` with `Octaves`, `Semitones`, `Cents`, `Hertz`.

Decimal places come from the parameter's step, per `conventions.md`'s settled relationship *"a
parameter's step matches the decimal places its field prints."* Until this plan that relationship was
a coincidence held across two files; now the registry is the single place it is expressed.

- [x] Give every parameter a display name distinct from its ID.
- [x] Give every parameter its attribute set from `ParameterFormats`.
- [x] Derive each `decimals` argument from the parameter's step rather than restating a number.
  - **Not universally possible, and the developer chose the exception (2026-08-24).** `harmonicVolumeStep` and `harmonicPhaseStep` are `0.0000001f`, which derives to **7** places. `conventions.md` already names that value as the *deliberately kept rejected alternative* to the step-matches-decimals rule, so there was nothing to derive from. The harmonics now state `3` explicitly; everything else derives. Rejected: capping the derivation at 3 (a second authored number, dressed as a rule) and changing the step to `0.001f` (changes what the engine reads, moves every null baseline).
- [x] **Added:** `src/Tests/UnitTests/ParameterRegistryTests.cpp`. Chapter 4 changes runtime behaviour with nothing testing it — a wrong unit assignment parses, saves and sounds identical, so no existing suite would notice. It asserts that no parameter is still named after its ID, plus the name/unit/printed text of every group. It immediately caught a real bug (below).
- [x] Confirm `PresetSerializerTests` still passes unchanged — APVTS persists by **ID**, not by display name, so renaming must not move a preset. If it does, stop and report rather than re-approving.
- [x] Run `python scripts/run_unit_tests.py` and `python scripts/run_null_tests.py` (values are untouched, so null tests must pass with no re-approval).
  - All three null cases at RMS diff 0.000000, every window peak diff 0.000000. Nothing re-approved.
- [x] Commit.

### Decisions and findings from Chapter 4

- **`decimalsForStep` must use a logarithm, not repeated multiplication.** The first draft counted
  places by multiplying the step by ten until it reached 1. That is wrong for `0.01f`, which is
  stored a hair *below* a hundredth: it takes three multiplications and reports three places where
  it means two. `0.001f` is stored a hair *above* a thousandth and reported three correctly, so the
  bug was invisible on half the inputs. `roundToInt(-log10(step))` has no such edge. Recorded in
  `lessons.md`; the only thing that caught it was the new suite asserting exact printed text.
- **The AHDSR card's fields move from 1 decimal to 2**, as a consequence of deriving from
  `ampEnvTimeStepMs = 0.01`. This is what Chapter 5's `80.00 ms` / `-12.00 dB` already assumed, so
  it is intended rather than drift — but it is a visible change, and the width re-check in Chapter 5
  now has two characters more to accommodate than the old baseline suggests.
- **`ParameterRegistry`'s constructors now take a `const TempoSource&`**, forwarded to
  `createParameterLayout(tempo)`. It could not be read off a member, because the layout is built in
  the member-initializer list before anything else exists. The only construction site is
  `AddictiveAudioProcessor`; every other reference to the registry is a reference, not a
  construction, so nothing else needed touching.
- **Harmonic phase defaults to 0.5, not 0**, and `Harmonic 7 Volume` is `0.67 / 7` — the index-6
  parameter. Both were wrong in the first draft of the test and are worth knowing, since they are
  what makes the 1-based naming internally consistent.

## Chapter 5 — the config and label changes

`decimalPlaces` leaves `TextLabelDraggableConfig` entirely: the parameter is now the only source, and
two copies that can disagree is exactly what the previous chapters removed. The labels also start
printing their unit — `80.00 ms`, `-12.00 dB` — which is what `docs/deferred.md`'s entry asked for.

**Two concrete consequences, both verified against `ConfigFactory.cpp` while writing this plan:**

- `TuningTextLabelDraggable` and `TuningTextLabelDraggable_CoarsePitch` are identical apart from
  decimals (`0` vs `2`); same sensitivity `0.0005`. **This pair collapses** — the variant key goes.
- `AhdsrTextLabelDraggable` and `AhdsrTextLabelDraggable_Sustain` both use **1 decimal place** and
  differ only in sensitivity (`0.0025` vs `0.005`). **This pair survives**, and `structure.md`'s claim
  that they are split "since the times read in ms and sustain in dB" is wrong and gets corrected in
  Chapter 6.

`conventions.md` warns that a field's text is constrained by height only and "text too wide for its
box still overflows horizontally", so appending a unit is not free — the AHDSR card's and tuning
row's field widths need re-checking by eye, not just by baseline diff.

- [x] **Before touching anything**, run `python scripts/run_screenshot_tests.py --details` to capture a current "before" baseline.
  - All-pass before the change, so the baseline was current and every later diff is attributable to this chapter.
- [x] Remove `decimalPlaces` from `TextLabelDraggableConfig` (field, getter, `@param`, constructor).
- [x] Update all five constructions in `ConfigFactory.cpp` — now four, since one collapsed away.
- [x] Remove `TuningTextLabelDraggable_CoarsePitch` from `ConfigKeys.h`, `ConfigFactory.h`/`.cpp`, `TuningConfig.h`, `TuningComponent.cpp`, and its `ScreenshotTestRunner` entry.
  - `ConfigFactory.h` needed no change: the getters take the enum, so dropping a value does not move a signature. `ConfigKeys.h` needed two extra edits the list did not name — the key appears twice in the file's own naming-rules preamble, as a rule-4 example and a rule-9 one.
  - **Beyond the list:** `TuningConfig`'s remaining two keys are renamed `wholeFieldKey` → `fieldKey` and `wholeFieldOctaveKey` → `octaveFieldKey`. "Whole" named the distinction that just disappeared, and the key now serves the fractional field too — leaving the name would have been knowingly wrong.
- [x] `TextLabelDraggableComponent::paint` renders `parameter.getText(parameter.getValue(), 0)` followed by `parameter.getLabel()`, separated by a space, with the space and suffix omitted when the label is empty.
- [x] Update `ConfigFactoryTests`' `TextLabelDraggableConfig` construction — and its `TuningConfig` one, which the list did not name but which loses an argument.
- [x] Re-check the AHDSR card and tuning row widths visually in the standalone build; widen fixed widths if a unit overflows.
  - **Done as two permanent screenshot entries instead of a one-off look**, `Ahdsr_WidestValues` and `TuningComponent_WidestValues`, posing every readout at its widest legal string. The manual check could only ever cover the values on screen at that moment, and the existing entries pose comfortable ones; a baseline guards it for every future change. See the findings below.
- [x] Run `python scripts/run_screenshot_tests.py --details`, review every diff by eye, then `--approve` each.
  - Every render inspected as an image, before and after. Six baselines moved for the unit suffix, two are new.
- [x] Commit.

### Findings from Chapter 5

- **`-100 ct` did not fit the cent field**, and `drawText` clips with an ellipsis rather than
  shrinking — so the cent field silently lost its unit at its widest value. Nothing else would have
  caught this: the field flexes, so there is no fixed width to check, and the default `0 ct` fits
  comfortably. **The developer chose (2026-08-24) to rebalance the left column**, `descriptorRatio`
  0.6 → 0.5. That ratio's own comment justified it with "the field beside it only ever holds a few
  digits", which this chapter made false. Rejected: shrinking the tuning fields' text height 18 → 15
  (the value would stop reading as the emphasised half of the descriptor/field pair) and widening
  `TuningComponent` 200 → 220 (the panel is a fixed-width member of `OvertoneComponent`'s row, so
  the harmonic editor would pay for it).
- **`16000.00 ms` fits the AHDSR field, but with almost nothing to spare.** It is the widest string
  the card can produce and it very nearly touches both edges. Worth knowing before anything widens
  those strings again — a seconds suffix, a thousands separator, or a wider font would all overflow.
- **Adding a posing entry exposed a latent ordering fragility in the screenshot runner.** Every entry
  shares one processor, so the extremes leaked into the tuning entries rendering afterwards, which
  had been relying on the defaults still being in place. `poseTuningDefaults()` now makes each of
  them state what it renders, which is what `poseParameter`'s own contract already required. This
  was pre-existing and latent, not caused by the new entry — the new entry is just the first thing
  that ever disturbed the tuning parameters.

## Chapter 6 — documentation

- [x] `docs/deferred.md` — remove the "envelope's value readouts show no units" entry; it is resolved.
- [x] `docs/structure.md` — add `Core/Timing/`, `ParameterFormats`, the two new test suites; **correct** the `AhdsrConfig` line, which currently says the two draggable-label keys exist because the times read in ms and sustain in dB. They differ in sensitivity, not in units or decimals.
  - The additions were done as each chapter landed, per `CLAUDE.md`'s "update it whenever a file is added" rule; only the `AhdsrConfig` correction and the new baselines were left for here. A third suite, `ParameterRegistryTests`, was added beyond the two the list anticipated.
- [x] `docs/conventions.md` — record that a parameter owns its own name, unit, formatting and parsing, with the config and widget alternatives and why they lost; note that the "step matches printed decimals" rule now has one home. *(Done in Chapter 4, where the rule was actually settled.)*
- [x] `docs/lessons.md` (via `scripts/manage_lessons.py`) — `getPlayHead()` is `processBlock`-only per JUCE's own header, so tempo must be cached into an atomic; and `valueFromString` has no failure channel, hence the `SelfRef`. *(Done in Chapter 4, plus a third lesson on the `decimalsForStep` float bug.)*
- [x] Write the two new `docs/human-documentation/` docs; update `ParameterRegistry.md` and `TextLabelDraggableComponent.md`.
  - **Nine existing docs were stale, not two.** A grep of the doc tree for the removed terms found `TextLabelDraggableConfig.md`, `TuningConfig.md`, `TuningComponent.md`, `AhdsrComponent.md`, `AhdsrConfig.md`, `ParameterConfigs.md`, `PluginProcessor.md`, `ScreenshotTestRunner.md` and `Core/_module.md` on top of the two named. All corrected in place rather than appended to.
- [x] `docs/glossary.md` — **added beyond the list:** *parameter presentation*, *self-reference cell (`SelfRef`)*, *widest-value baseline*. Plans B, C and D all lean on the first two, so defining them once is cheaper than re-explaining them in three sessions.
- [x] `python scripts/check_doc_links.py` and `python scripts/check_comments.py` both clean.
- [x] Commit.

### Two documentation defects found by checking claims rather than trusting them

- **`AhdsrConfig.md` and `structure.md` both said the two envelope draggable-label keys differ in
  decimal places.** The plan already suspected the `structure.md` half. Checking it while removing
  `decimalPlaces` from the config showed the claim had been wrong *all along* — both keys specified
  1 decimal place the whole time — so this was never a claim that went stale, it was one that was
  never true. What actually differs is drag sensitivity, and `AhdsrComponent.md` carried the same
  error a third time.
- **`ScreenshotTestRunner.md` claimed a colour change "fails all 25 entries".** The suite has 38.
  That count had gone stale long before this work and nothing would ever have flagged it; it is now
  phrased so it cannot go stale again. **The general lesson is the one `_process.md` already
  states** — a doc's own claim is not evidence — and it applies to counts as much as to status
  lines.

---

## Known issues

- **Decimal commas are refused.** `parse()` accepts `12.5` and rejects `12,5`. In a Dutch keyboard
  layout the numeric keypad's decimal key produces a comma, so this is a real papercut rather than a
  theoretical one. Not fixed here because it is a behaviour decision, not an oversight: accepting a
  comma means deciding whether `1,5` is one-and-a-half or a thousands separator, and whether the
  fields should also *print* a comma. Worth settling before the popup ships.
- **No parse of a value shown in another scale.** A field printing `2000.00 ms` cannot be retyped as
  `2 s`; `format` renders one unit per quantity and `parse` reads one. Fine while every time field is
  in milliseconds, worth revisiting if any field ever prints seconds.
