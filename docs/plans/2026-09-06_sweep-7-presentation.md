# Sweep plan 7 — Presentation: capitalisation, the shared label split, the count scrim

> ⛔ **DO NOT START THIS PLAN YET.**
> This is plan **7 of a sequenced set of nine** cut from the 2026-09-06 testing sweep. The order is
> fixed: **1 phase engine → 2 locked slot → 3 empty slot → 4 vertical viewport → 5 editor layout →
> 6 insert face → 7 presentation → 8 parameter scopes → 9 testing dial-back.**
> Finish [`2026-09-06_sweep-6-insert-face.md`](docs/plans/2026-09-06_sweep-6-insert-face.md) first.

Three small, independent changes across the same component families, grouped so that five nearly
trivial plans do not accumulate against the 1–2 plan cap. Each is verifiable by a screenshot
baseline; none depends on the others.

Settled in
[`docs/overviews/2026-09-06_testing-sweep-triage.md`](docs/overviews/2026-09-06_testing-sweep-triage.md)
§3 (D3, D4, D5). Do not re-open them.

---

## Status

**Last completed:** nothing — blocked on plan 6.
**Next:** Chapter 1.
**Drift/blockers:** none known. Verified against the tree on 2026-09-06.

---

## Files to be touched

| File | What happens to it |
|---|---|
| `docs/conventions.md` | **New section**: label capitalisation |
| `src/Generate/Overtone/Units/HarmonicGlobalsComponent.cpp` | `PHASE RANDOM COUNT` → Title Case |
| `src/Generate/Overtone/Units/InsertSlotComponent.cpp` | `VOL PHS RAT` → Title Case |
| `src/Graphics/Units/MusicalScaleComponent.cpp` / `.h` | Labels; adopts the shared label-band arithmetic |
| `src/Graphics/Units/OutputSectionComponent.cpp` | `VOLUME MUTE INVERT` → Title Case |
| `src/PluginEditor.cpp` | Tab button labels → Title Case |
| `src/Graphics/Units/TuningComponent.h` / `.cpp` | The shared arithmetic becomes a public pure static |
| `src/Graphics/Configs/Units/MusicalScaleConfig.h` | `labelWidth` removed |
| `src/Generate/Overtone/Units/HarmonicEditor.h` / `.cpp` | `setHarmonicCount()`, the scrim |
| `src/Generate/Overtone/Units/HarmonicEditorConfig.h` | `scrimKey`, `scrimOpacity` |
| `src/Generate/Overtone/OvertoneComponent.h` / `.cpp` | Polls the count and pushes it |
| `src/Graphics/Configs/ConfigKeys.h`, `ConfigFactory.cpp` | Scrim colour key; scale config registration |
| `src/Tests/UnitTests/MusicalScaleComponentTests.cpp`, `TuningPanelComponentTests.cpp`, `ConfigFactoryTests.cpp`, `HarmonicEditorParameterSpaceTests.cpp` | Updated and extended |
| `src/Tests/ScreenshotTestRunner.cpp` | Entries whose posed strings are all-caps |

---

## Chapter 1 — Capitalisation, and the rule behind it

The rule, settled as D3 and to be written into `docs/conventions.md` so it binds future components
rather than being re-litigated per label:

> **Labels are Title Case.** All-caps is reserved for tokens that are uppercase in the world outside
> the plugin: **note names** (C, F#, Bb), **unit symbols** (Hz, dB, ms, ct, %) and **acronyms** (LFO,
> MIDI, AHDSR, FFT). No widget category is an exception — a tab button, a latching toggle and a
> descriptor label all follow the same rule.

The exception is about the **token**, not about emphasis or about which widget it sits on. `C#` is
uppercase because that is how a note name is written; `MUTE` was uppercase because someone wanted it
to look like a state.

**Preserve the abbreviations while changing the case.** `HarmonicGlobalsComponent.cpp` L51–L55
justifies `RANDOM` over `RANDOMIZE` on width grounds — the column is about 55 px and `drawText` clips
with an ellipsis rather than shrinking, so a label that does not fit silently loses its end. That
reasoning survives the case change untouched. `Random`, not `Randomize`.

### The full inventory

| File | Before | After |
|---|---|---|
| `HarmonicGlobalsComponent.cpp` | `PHASE` `RANDOM` `COUNT` | `Phase` `Random` `Count` |
| `InsertSlotComponent.cpp` | `VOL` `PHS` `RAT` | `Vol` `Phs` `Rat` |
| `MusicalScaleComponent.cpp` | `KEY` `SCALE` `LOCK` `COARSE` `FREQ` | `Key` `Scale` `Lock` `Coarse` `Freq` |
| `OutputSectionComponent.cpp` | `VOLUME` `MUTE` `INVERT` | `Volume` `Mute` `Invert` |
| `PluginEditor.cpp` | `GENERATE` `MIX` `EFFECT` `ASSIGN` | `Generate` `Mix` `Effect` `Assign` |

Key names (`C`, `C#`, …) come from `MusicalScale::keyName()` and are **unchanged** — they are the
stated exception.

### Steps

- [ ] Write the rule into `docs/conventions.md`, under a new heading. Include the *why*: the
      exception is a property of the token, not of the widget, so that "is this navigation chrome?"
      never becomes a judgment call. Record the two rejected shapes — tab buttons as an exception,
      and toggles as an exception — and why a category-level carve-out was refused.
- [ ] **Test first.** In `src/Tests/UnitTests/` — extend whichever suite owns each component:
    - [ ] `descriptor labels are Title Case` — for the locked slot, the scale unit and the output
          section, assert each label's text against the literal expected string. Assert the string,
          not a case predicate: a predicate would pass on `Randomize` as readily as on `Random`, and
          the abbreviation is part of the contract.
    - [ ] `key names stay uppercase` — `MusicalScale::keyName()` still returns `C#` and not `C#`
          lower-cased by an over-eager sweep.
- [ ] Watch the label cases fail.
- [ ] Change the five files' literals.
- [ ] Update `ScreenshotTestRunner.cpp`, which poses `"OCT"` for the
      `TextLabelStaticComponent`/`TuningTextLabelStatic` entry (≈ L606). A posed string is content,
      so it follows the rule too — `"Oct"`.
- [ ] Grep for the changed strings across `src/`, `docs/` and `tests/` before committing. A label
      named in a comment or a mirrored doc is a reference that goes stale silently — the
      "deleting or renaming means grepping for comments that name it" rule applies to strings too.
- [ ] Run `python scripts/run_unit_tests.py`.
- [ ] Commit.

---

## Chapter 2 — One label band, computed once

`MusicalScaleComponent` and `TuningComponent` are stacked inside `TuningPanelComponent` and are meant
to read as one column. Their label/control splits are 8 px apart, and they compute them by different
mechanisms — so they could only ever have agreed by coincidence:

```
Tuning:        leftColumn = int(198 × 0.6) − 5 = 113
               descriptor = int(113 × 0.5)     =  56   → split at x = 57
MusicalScale:  labelWidth (authored)           =  48   → split at x = 49
```

**56 is the number, and the direction is forced.** `TuningComponent.cpp` records that
`descriptorRatio` was *reduced* to 0.5 because the value field had to fit `"-100 ct"`, with
`"Semitone"` the longest descriptor that still clears its narrower box. So 56 is already near its
floor; moving the tuning unit down to 48 risks clipping `Semitone`, and `drawText` clips with an
ellipsis rather than shrinking.

D4 settled that **`MusicalScaleComponent` adopts the ratio arithmetic**. One sub-decision follows and
is taken here rather than asked: the arithmetic is **extracted as a pure static shared by both**,
not copied into a second `.cpp`. `RemapInsert.cpp` states this codebase's rule for exactly this
situation — *"Two copies that merely ought to agree is the shape of bug this codebase keeps a single
implementation of shared arithmetic to avoid"* — and a pure static is also sweepable across widths,
the way `slotBoundsIn()` is.

### Interface

`TuningComponent` gains a public static, and its three local `constexpr`s become private class
constants so the function can reach them:

```cpp
/**
    The width of the descriptor column for a pitch unit `contentWidth` pixels wide.

    Public and static because the SCALE unit stacked above this one has to land on the same split --
    the two are drawn as one column and an 8px disagreement between them reads as a misalignment
    rather than as two units. Extracting it is what makes them provably identical at every width
    instead of identical at 200.

    The direction of the dependency is deliberate: the scale unit reads this, not the other way
    round. The tuning unit's split is the constrained one -- its value field has to fit "-100 ct"
    and its descriptor has to fit "Semitone", where the scale unit's descriptors are short words
    with room to spare.

    Pure, so it can be swept across every width the units might be given rather than sampled at the
    one width they happen to share today.

    @param contentWidth the unit's content band width -- its bounds minus its padding, not its
                        bounds.
*/
[[nodiscard]] static int labelBandWidth(int contentWidth) noexcept;

private:
/**
    How this unit divides horizontally, and the gap between the halves.

    Class constants rather than function-local ones as of 2026-09-06, because labelBandWidth() has
    to reach them and a second unit now depends on the answer. They stay OUT of config: a ratio says
    how this unit divides, which is structure, where the box model owns how far things sit apart.

    middleGap is separation ON TOP of ordinary widget spacing -- the columns' innermost children each
    contribute a margin as well.
*/
static constexpr float middleRatio     = 0.6f;
static constexpr int   middleGap       = 10;
static constexpr float descriptorRatio = 0.5f;
```

```cpp
int TuningComponent::labelBandWidth(const int contentWidth) noexcept
{
    // Written in exactly the order resized() applies it, including both int truncations, because the
    // scale unit above has to land on the same pixel and not merely on the same real number.
    const int leftColumnWidth = (int) ((float) contentWidth * middleRatio) - (middleGap / 2);

    return (int) ((float) juce::jmax(0, leftColumnWidth) * descriptorRatio);
}
```

`MusicalScaleComponent::resized()`'s `takeControlBand` reads it:

```cpp
const auto takeControlBand = [content](juce::Rectangle<int>& row, TextLabelStaticComponent& label)
{
    // TuningComponent's, not this unit's own: the two are stacked and drawn as one column, so the
    // split is the pitch stack's rather than either unit's. Never wider than the row itself -- a
    // band wider than the unit's own content would leave the control a negative width, which reads
    // as a missing control rather than as a cramped one.
    const int band = TuningComponent::labelBandWidth(content.getWidth());

    label.setBounds(row.removeFromLeft(juce::jmin(row.getWidth(), band)));
};
```

`MusicalScaleConfig` loses `labelWidth`: the field, the getter, the constructor parameter and its
`@param` line. Its registration drops the `48`.

### Steps

- [ ] **Test first**, in `src/Tests/UnitTests/TuningPanelComponentTests.cpp` — the suite that owns the
      pair, rather than either unit's own:
    - [ ] `both units split at the same x, swept across widths` — for content widths 40 to 400,
          `TuningComponent`'s descriptor width and `MusicalScaleComponent`'s label width are equal.
          This fails today at every width and is the finding itself.
    - [ ] `the band is never wider than the content` — no negative control width anywhere in the
          sweep, including degenerate widths.
    - [ ] `the band is 56 at the units' shared 200px width` — stated as a literal, so the number is
          pinned rather than derived from the function under test.
    - [ ] `the tuning unit's own layout is unchanged` — its descriptor and value bounds at 200 px
          match what they were before this chapter. The refactor must not move the unit that was
          already correct.
- [ ] Watch them fail.
- [ ] Move the three constants into `TuningComponent`, add `labelBandWidth()`, and rewrite
      `layoutLeftColumn()` to call it so there is one implementation rather than two.
- [ ] Change `MusicalScaleComponent::resized()` to call it; remove `labelWidth` from
      `MusicalScaleConfig`, its registration and its `ConfigFactoryTests` round-trip case.
- [ ] Run `python scripts/run_unit_tests.py`.
- [ ] Commit.

---

## Chapter 3 — The harmonic editor shows what the count truncates

`HarmonicEditor` builds all 512 sliders as real components and knows nothing about the harmonic
count. D5 settled a **scrim**: `paintOverChildren()` washes everything past the count, so the bars
stay editable underneath — harmonics 200–300 can be shaped before the count is raised to hear them —
and the scroll range does not change, so lowering the count does not yank the view.

**The editor does not gain a `ParameterRegistry`.** Its class doc records as a deliberate 2026-08-28
outcome that *"It takes no ParameterRegistry … which is the whole point of the migration rather than
an incidental tidy-up."* Settled is settled. It gains `setHarmonicCount(int)` and
`OvertoneComponent` — which already holds the registry — drives it.

**`OvertoneComponent` polls rather than subscribing.** There is no `addParameterListener` anywhere in
`src/`; the established idiom for "learn that a value changed" is a `juce::Timer`
(`DomainStateWatcher`, both measured views). It is also the safe one here: an APVTS listener fires
from wherever `setValueNotifyingHost` was called, which for a host automation lane is the audio
thread — the exact hazard the 2026-08-28 migration removed from this component. Polling on the
message thread needs no marshalling and no `SafePointer`.

### Interface

`HarmonicEditor`:

```cpp
/**
    Sets how many harmonics the engine will actually sound, so the rest can be shown as truncated.

    A pushed value rather than a read one, and that is the point: this component holds NO
    ParameterRegistry -- both its arrays became domain state in 2026-08-28 and it has had no host
    parameter since, which is the whole point of that migration rather than an incidental tidy-up.
    Its owner holds the registry and pushes the number in.

    Repaints only when the value actually changes, so a poller may call this at any rate.

    Out-of-range values are clamped to 1 .. Constants::harmonicAmount rather than rejected: the
    count arrives from a host parameter and a preset from another build is not obliged to respect
    this build's range.

    @param count how many harmonics survive the chain, 1-based.
*/
void setHarmonicCount(int count);

/** How many harmonics are currently shown as sounding. Constants::harmonicAmount until told. */
[[nodiscard]] int getHarmonicCount() const noexcept { return harmonicCount; }

/**
    Washes the bars above the harmonic count, over the sliders rather than behind them.

    paintOverChildren() because the bars are real child components: a wash drawn in paint() would be
    covered by every one of them. The bars stay INTERACTIVE underneath -- the scrim says "these are
    not sounding", not "these are not yours" -- so a spectrum can be shaped above the count and then
    heard by raising it.
*/
void paintOverChildren(juce::Graphics& g) override;

/**
    The band the scrim covers, in this component's own coordinates.

    Empty when every harmonic sounds. Exposed so the geometry can be asserted without rendering, and
    so a test can check the boundary lands on a bar edge rather than through the middle of one.
*/
[[nodiscard]] juce::Rectangle<int> getScrimBounds() const;

private:
int harmonicCount = Constants::harmonicAmount;
```

`HarmonicEditorConfig` gains two fields:

```cpp
/** Palette role the truncation wash is drawn in. */
[[nodiscard]] ConfigKeys::StateColorType getScrimKey() const { return scrimKey; }

/**
    How opaque the wash is, 0..1.

    Separate from the colour so the strength is retunable without a palette edit -- the scrim has to
    read as "not sounding" while leaving the bars underneath legible enough to drag, and that balance
    is a feel judgment made by looking at it.
*/
[[nodiscard]] float getScrimOpacity() const { return scrimOpacity; }
```

`OvertoneComponent` gains a private `juce::Timer`:

```cpp
/**
    Polls the harmonic count and pushes it into the editor.

    Polling rather than an APVTS listener, for two reasons that point the same way. Nothing in src/
    subscribes to APVTS -- the established idiom for "learn that a value changed" is a juce::Timer,
    as DomainStateWatcher and both measured views do. And an APVTS listener fires from wherever
    setValueNotifyingHost was called, which for a host automation lane is the AUDIO thread; that is
    the exact hazard the 2026-08-28 domain-state migration removed from the harmonic editor, and
    reintroducing it to move one integer would be a poor trade.
*/
void timerCallback() override;
```

Its destructor must `stopTimer()` — a running `juce::Timer` calling into a destroyed object is the
failure the measured views' destructors already guard, and their comments say so.

### Steps

- [ ] **Test first**, in `src/Tests/UnitTests/HarmonicEditorParameterSpaceTests.cpp` or a new
      `HarmonicEditorCountTests.cpp`:
    - [ ] `the scrim is empty at the full count` — `getScrimBounds()` is empty when the count is
          `Constants::harmonicAmount`. The default state must draw nothing.
    - [ ] `the scrim covers exactly the bars above the count` — its left edge is the first truncated
          bar's left edge, and it extends to the content's right edge. Assert against the bar's own
          bounds, not against a recomputed formula.
    - [ ] `the boundary lands on a bar edge` — swept across counts 1..512 and across zoom levels, the
          scrim's left edge never falls inside a bar. A wash cutting a bar in half is the visible
          symptom of a half-right derivation.
    - [ ] `the bars underneath stay interactive` — a truncated bar's slider still reports itself
          enabled and still accepts a value. This is the property that distinguishes the scrim from
          the rejected disabled-state option, so it is pinned.
    - [ ] `an out-of-range count is clamped` — 0 and 100000 both land in range.
    - [ ] `setting the same count does not repaint` — the poller calls it continuously.
- [ ] Watch them fail.
- [ ] Add the config fields, the scrim colour key and the factory registration.
- [ ] Implement `setHarmonicCount()`, `getScrimBounds()` and `paintOverChildren()`.
- [ ] Add the timer to `OvertoneComponent`, reading
      `registry.getRawParameterPointer(ParameterConfigs::basicsCountID)` once at construction and
      pushing on change. Stop it in the destructor.
- [ ] Update `HarmonicEditor`'s class doc: it gains a count it is told about, and the "takes no
      ParameterRegistry" paragraph gains a sentence saying that is still true and how the count
      arrives instead — a reader who sees a count will otherwise assume the note is stale.
- [ ] Run the unit suite.
- [ ] Commit.

---

## Chapter 4 — Baselines and documentation

- [ ] Run `python scripts/run_screenshot_tests.py --details`. Expect movement in every entry carrying
      a changed label — the locked slot, the scale unit, the output section, the insert slots, the
      static-label entry — plus the scale unit's own layout, plus the generator composition and the
      editor compositions from plan 5.
- [ ] Approve by eye. Check specifically that the scale unit's labels and the tuning unit's now share
      one vertical edge; that is the finding and it is the one thing a diff cannot judge for you.
- [ ] Add a screenshot entry for the harmonic editor at a **reduced count**, so the scrim has a
      baseline. The existing editor entries render at the full count, where the scrim draws nothing.
- [ ] Update the mirrored docs for `MusicalScaleComponent`, `TuningComponent`, `HarmonicEditor` and
      `OvertoneComponent`. Capture the rejected options: for D4, one constant in `ConfigFactory` and
      a re-tuned `labelWidth`; for D5, hiding the bars and adding a dim state to
      `BoxSliderVerticalComponent`.
- [ ] Add a `docs/lessons.md` entry: two components that must line up cannot each own their own
      arithmetic for the shared edge — they agreed at one width and were 8 px apart everywhere else,
      and nothing reported it because each unit's own layout suite was correct about itself.
- [ ] `python scripts/check_doc_links.py` and `python scripts/check_comments.py`; both 0.
- [ ] Commit.

---

## Conventions that apply

- **`docs/conventions.md` → Code comments**, three surfaces — and this plan *writes* a new convention
  section, which is the other half of the same rule.
- **One implementation of shared arithmetic** (`RemapInsert.cpp`'s stated rule).
- **Pure statics, swept not sampled** (2026-09-05 lesson).
- **Assert strings as literals**, not through case predicates.
- **A `juce::Timer` must not outlive what it calls into** — stop it in the destructor, as both
  measured views' destructors already do and say.
- **Renaming a string means grepping for it everywhere**, comments and docs included.

---

## Known issues

*(Append anything found while implementing.)*
