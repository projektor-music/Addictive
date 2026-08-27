# The per-oscillator output module

> ✅ **FINISHED 2026-08-27.** This was plan 2 of a sequenced set of two, blocked on
> `docs/plans/2026-08-25_domain-state-layer.md` until that finished the same day. Both plans are now
> done, and both stay in `docs/plans/` for the developer's own review and manual archiving.

**Status: FINISHED 2026-08-27. All five chapters done.**

- **Last completed:** Chapter 5 — `plugin-vision.md` §22.8 marks the module built and records the
  deferred §5 ownership conflict, the glossary gains *anchor AHDSR default target*, `conventions.md`
  gains the summed-scalar rule with its expiry condition, two `lessons.md` entries, and O1/O2/P1 all
  closed in the design record.
- **What shipped, end to end:** `oscVolume` (−60..0 dB, floor is silence, no boost) applied to the
  summed output; `ParameterFormats` printing a decibel floor as `-inf`; a latched state on
  `ButtonTextComponent` with two new extension points on `BaseInteractiveComponent`;
  `OutputSectionComponent`/`OutputSectionConfig` with seventeen config keys; and mute and polarity
  bound to domain state in both directions. Three screenshot baselines, 11 new unit cases across four
  suites, null tests bit-identical throughout, pluginval clean at strictness 5.
- **What it deliberately did not do:** no pan (§5's stereo/mono architecture is still open, and the
  front-end is mono), no routing control or readout (§4.1 I12 keeps routing editable only in the
  Mixer tab), and no resolution of §5's lane-versus-generator ownership of the output component —
  deferred to V1 planning and flagged in the vision rather than settled here.

- **Previously completed:** Chapter 4 — the toggles bound to `osc_mute` and `osc_polarity` through
  `DomainStateRegistry::set()`, refreshed by two watches at divisor 4, and read by `OvertoneEngine`
  per block. Whole unit suite passes (4 new module cases, 2 new allocation cases), null tests
  bit-identical, screenshots pass with one new baseline, **pluginval clean at strictness 5**.
- **The registry's `resolve()` contract was wrong, and this chapter found it** (2026-08-27). It said
  *"Allocates -- a string lookup"*; the allocation guard was written to assert that and **failed**.
  Handed one of the `DomainStateConfigs` ID constants it allocates nothing: `juce::String` is
  reference-counted so binding the parameter copies nothing, and the map lookup allocates nothing
  either. What allocates is *building* an id — which is the actual shape of the 2026-08-19 harmonic
  bug the rule was inherited from. The contract is corrected in four places, and a unit test now
  holds the corrected version. **The rule itself is unchanged**: `resolve()` stays message-thread
  only and off the audio path, for its hash-and-compare cost rather than for a malloc.
  **Chapter 5 should carry this into `docs/lessons.md`** — it is exactly the "re-learned the hard
  way next session" kind of thing, and the wrong version was believed for two days.
- **`domainState` had to move above `overtoneEngine` in `PluginProcessor`.** Its own comment said its
  position in the declaration order carried no meaning, *because nothing held a reference to it at
  construction* — which the engine resolving handles in its constructor made false. Moved, and the
  comment now states the dependency the way `TempoSource`'s does.
- **The no-loop property comes from Chapter 2, not from anything here.** A click writes the registry,
  the write bumps a version, the watch fires and pushes the value back — which would be an echo
  except that `setToggleState()` on an unchanged value does nothing at all. That is why the refresh
  can run unconditionally without the module tracking whether it caused what it is reacting to, and
  it is why `setClickTogglesState()` was never needed.
- **The toggles are seeded from the registry before the watches are registered.** A watch never fires
  on registration, so without the seed a module rebuilt over engaged state opens showing both
  toggles off — and every editor reopen is that case. Asserted by its own test.
- **Booleans are read as `>= 0.5f` rather than `!= 0`**, in both the module and the engine. The
  entries are `Kind::Bool` over a 0..1 range and nothing stops a modulation source later landing one
  between; an invalid handle reads 0, which comes out as *off*, the benign answer.
- **Mute silences the output, not the voices.** The early return sits after the voice loop, so every
  envelope still advances and every finished voice still retires while muted — unmuting resumes what
  is actually playing rather than a frozen snapshot.
- **A third screenshot entry was added**, `OutputSectionComponent_Engaged`, which closes the gap
  Chapter 3 flagged: it is the first and only baseline anywhere showing a latched
  `ButtonTextComponent`. Reachable only now, by writing the state before construction and letting the
  seed pick it up. The runner gained its own `DomainStateWatcher` and a `poseDomainStateDefaults()`
  helper, for the same reason `poseTuningDefaults()` exists — an entry that leaves state engaged
  would otherwise silently pose the entries that render after it.
- **Audio is unchanged and provably so.** Both entries default to false, so the null tests stay
  bit-identical (RMS diff 0.000000 on all cases) across this change.

- **Previously completed:** Chapter 3 — `OutputSectionComponent`/`OutputSectionConfig`, seventeen new config
  keys, the real palette for `OutputSectionPanel`, the placeholder swapped out of `OvertoneComponent`,
  two screenshot baselines and `OutputSectionComponentTests.cpp` (5 tests). Whole unit suite passes,
  screenshots pass, null tests bit-identical.
- **Next up:** Chapter 4 — binding the two toggles to `osc_mute` and `osc_polarity`.

- **The interior layout was decided in conversation; the plan specified the key set, not the
  arrangement** (2026-08-27). The developer chose the two toggles **side by side** beneath the knob,
  over stacking them full-width (more room for the knob, but a third toggle would not fit the row
  later) and over putting them above it (inverts the reading order every other block uses).
- **A draggable numeric readout was added, which the plan's key table did not list.** Without it the
  module shows no number at all, and Chapter 1's `-inf` floor would have been visible only in the
  right-click popup and the host's parameter list. Cost: `OutputTextLabelDraggable` plus its margin
  and three colour keys. Recorded rather than slipped in.
- **The knob's row height had to become an authored config field, and that was a correction.** The
  first draft sized the label, readout and toggle rows and gave the knob the leftover. Invisible in a
  short row; in the generator's tall band it pinned the knob to the top with the readout stranded
  above the toggles and a dead gap between. All four rows are now authored, the three level rows are
  one group centred in what the toggles leave, and `knobHeight` is the knob's 44px plus its 4px
  margins so the row is exactly the footprint it claims. **The module's own screenshot baseline is
  what caught it** — and only because it got one; nothing else in the plugin renders the generator
  row, so the appearance change this chapter makes would otherwise have gone unphotographed.
- **Two screenshot entries were added, which the plan did not ask for.** `OutputSectionComponent` and
  `OutputSectionComponent_Silent`; the second poses the level at its floor, so `-inf dB` is under
  test as a rendering rule rather than a value, and it doubles as the module's widest-value baseline.
- **Rule 9 was applied and came out the other way.** The module's knob and readout resolve to the same
  palette roles the envelope card's do, and they still get their own keys: rule 7 shares a colour key
  only between owners co-located **by design**, which a modulator card and an oscillator's output
  module are not. The two toggles DO share one key per role, because they are that case.
- **`getFixedWidth()`/`getFixedHeight()` are deliberately NOT overridden.** `PanelComponent` already
  forwards the `PanelConfig`'s values, which are the placeholder's unchanged 150/flexible. Overriding
  would create a second place the row's shape could be decided from — the mistake `TuningPanelComponent`
  made and had to undo. A unit test asserts the declaration rather than the override.
- **`OutputSectionPanel` stopped being Transparent.** It carries `Background_1` and a `Foreground_2`
  outline now, so the module reads as part of the generator's surface with its controls outlined on
  top rather than as an outline-only test rectangle.
- **Carried into Chapter 4:** the toggles latch and repaint but write nothing; the module holds a
  `DomainStateRegistry&` nothing reads; and there is no screenshot entry for a latched toggle, because
  the module vends no accessor to pose one and nothing else can set the state yet.

- **Previously completed:** Chapter 2 — the latched state on `ButtonTextComponent`, two new protected
  extension points on `BaseInteractiveComponent` (`clicked()` and a virtual `currentState()`), and
  `ButtonTextToggleTests.cpp` (8 tests). Whole unit suite passes; the screenshot suite is unchanged,
  which is the evidence that no existing button was affected.
- **Next up:** Chapter 3 — the module component itself.

- **Three things Chapter 2 settled that the plan did not specify** (all decided 2026-08-27).
  **(a) Where the latch lives.** The flag and the public API are on `ButtonTextComponent` as the plan
  said, and `BaseInteractiveComponent::currentState()` became `virtual` so it can reach the paint.
  The developer chose that over putting the latch in the base (one implementation, no virtual, and a
  selected menu item may want it later — but four classes gain public API none of them uses) and over
  resolving the colour locally in `paint()` (smallest diff, but a second colour-resolution path,
  which is the duplication `resolveColor()` exists to remove).
  **(b) Who flips it.** The button flips itself through a new protected `clicked()` hook the base
  calls from `mouseUp` *before* `onClick`, and reports through `onToggle`. Chosen over making each
  owner flip it in its own `onClick` lambda (no new hook, but every call site repeats it and one that
  forgets ships a dead-looking button) and over a `juce::Button`-style `setClickTogglesState()`
  opt-in — deferred, not rejected, and reachable later without changing what exists.
  **(c) The state ordering is pressed > hover > latched.** So a latched button stops looking latched
  while the pointer is on it. Chosen over latched-beating-hover (keeps the state visible, but a
  latched button then looks inert to the mouse) and over adding a fourth `Latched` role to
  `StateColorConfig::State` — which removes the conflict rather than ranking it, but touches a shared
  enum every colour role is defined against and every skin would want a value for.
- **Why no existing button had to change, and how that is known.** `StateColorConfig` resolves a
  state absent from its map to `base` with no fallback chain, so a config that never declared
  `Select` paints identically latched or not — the feature is *inert* on every other button rather
  than opted out of. The full screenshot suite passing unchanged is the evidence, not the claim.
- **`setToggleState()` on the value it already holds does nothing** — no repaint, no callback. That
  is deliberate and Chapter 4 depends on it: a watcher-driven refresh can push the domain-state value
  in unconditionally without feeding the button's own writes back to it.
- **Known gap carried forward:** every click latches, with no way to turn it off. A control driven
  purely from outside would fight its own click handler. `setClickTogglesState()` is the known
  answer; decide in Chapter 4 whether it is needed there.

- **Previously completed:** Chapter 1 — `oscVolume` declared and registered, cached and applied in
  `OvertoneEngine`, the VCA seam's contract rewritten, and `ParameterFormats` taught to print a decibel
  floor as `-inf`. Whole unit suite passes; `tests/audio/overtone_tests.json` is bit-identical
  (RMS diff 0.000000 on every case), which is what proves the new multiply is inert at the 0 dB default.
- **Next up:** Chapter 2 — the latched toggle on `ButtonTextComponent`.
- **Drift/blockers:** none known.

- **The `-inf` readout was not in the plan and is now part of it** (decided 2026-08-27). "Silence, not a
  quiet value" is only true to a user if the field says so, and `-60.00 dB` says the opposite. The
  developer chose treating −60 dB as silence **unit-wide** — so `ampEnvSustain` gets it too, where its
  floor was already silent and had never admitted it — over threading each parameter's own floor through
  `format()`/`floatAttributes()` (widens every dB call site for a distinction no parameter needs) or
  deferring it (the audio is identical either way; the readout is the only thing that tells a user the
  fader reaches silence at all). −60 is restated in `ParameterFormats.cpp` rather than read from
  `ParameterConfigs`, because it is a fact about the decibel *scale* rather than about any one parameter;
  a `ParameterFormatsTests` case holds it to every dB parameter's declared floor.
- **It silently broke a screenshot baseline's premise, which is the part worth remembering.**
  `Ahdsr_WidestValues` posed sustain at its floor precisely because `-60.00` is a character wider than
  `0.00`. Once the floor prints `-inf` — four characters — that pose turned the widest-value baseline
  into a narrow one, still passing and guarding nothing. It now poses one step above the floor. Any
  future change to how a value *renders* has to be checked against every entry that posed an extreme.
- **`refreshOutputGain()` is a sibling of `refreshEnvelopeSettings()`, not a line inside it.** That
  function's subject is the envelope's eight parameters and its own doc comment says so; folding a ninth
  unrelated value in would have made its name a lie.
- **Drift fixed in passing:** `ParameterConfigs.md` described `ampEnvSustainID` as "Linear in dB, no
  skew" two lines below the entry documenting its skew centre. Corrected while adding `oscVolume`
  beside it.

**Where this came from.** `docs/plans/2026-08-25_overtone-generator-design.md`, decisions **O1** and **O2**
(Session 2), plus **D12** which made the two placeholder blocks the first implementation work. That file
holds the *why*, including rejected alternatives. This plan holds the *what*.

---

## The volume range — ANSWERED 2026-08-27

**The developer's answer: *"from -infinity (full silence) to 0dB"*.** So the proposal below stands as
written — **−60 dB to 0 dB, step 0.01, skew centre −6 dB, default 0 dB**, mirroring `ampEnvSustain`
exactly, since that shape is already authored and reasoned about in `ParameterConfigs.h`. The floor is
*silence*, not a quiet value: `juce::Decibels::decibelsToGain(db, -60.0f)` returns exactly 0 at −60, so
"−∞ dB" falls out of the ordinary conversion with no special case.

**No boost above 0 dB.** O2 makes this level the oscillator's **FM/PM modulation index** once the mixer
matrix exists, and an index capped at unity is a real limitation — that was the argument for a boost, and
it lost. It is speculative until the matrix is built, and raising a ceiling
later is cheap and breaks no preset, whereas shipping headroom nothing yet needs invites a user to
author patches against a behaviour that has not been designed. Revisit when the matrix lands, not before.

**Consequence to carry into Chapter 1:** the floor must *read* as −∞, not as "−60.00 dB". Anything less
makes a fader that reaches true silence look like one that merely gets quiet. See Chapter 1's step list.

---

## Why this plan exists

`OvertoneComponent` is a four-member row, and two of its four members are grey outline-only
`PanelComponent` placeholders standing in for real widgets. D12 made those two blocks the first
implementation work out of the design session. This plan makes one of them real.

**It is second, not first, and O2 is why.** The output module is the only one of the two blocks that
changes what the plugin sounds like, and `OvertoneEngine` already carries a hack pointing directly at it:
a deliberately conspicuous per-voice multiplication whose own comment says the envelope *"is supposed to
arrive through the modulation router, targeting mixer output."* O2 reverses that stated destination. The
module **is** the per-voice gain point, so the envelope is already in the right place — what was wrong was
the note saying it was in the wrong place.

---

## Files to be touched

**Created:**

| File | What |
|---|---|
| `src/Generate/Overtone/Units/OutputSectionComponent.h` / `.cpp` | The module: one volume knob, two toggles, their labels. |
| `src/Generate/Overtone/Units/OutputSectionConfig.h` | Its layout and style data, co-located with the component the way `HarmonicEditorConfig` is. |
| `src/Tests/UnitTests/OutputSectionComponentTests.cpp` | Layout maths and the domain-state binding. |
| `docs/human-documentation/src/Generate/Overtone/Units/OutputSectionComponent.md` | Mirrored design-reasoning doc. |
| `docs/human-documentation/src/Generate/Overtone/Units/OutputSectionConfig.md` | Mirrored design-reasoning doc. |

**Modified:**

| File | What |
|---|---|
| `src/Core/Parameters/ParameterConfigs.h` | The output volume parameter's id, range, step, skew and default. |
| `src/Core/Parameters/ParameterRegistry.cpp` | Register it in `createParameterLayout()`. |
| `src/Core/Parameters/DomainStateConfigs.h` | Nothing — `osc_mute` and `osc_polarity` are already declared by plan 1, Chapter 2. |
| `src/Generate/Overtone/OvertoneEngine.h` / `.cpp` | Read the three new values; apply them; rewrite the VCA seam's contract per O2. |
| `src/Generate/Overtone/OvertoneComponent.h` / `.cpp` | Replace `outputSectionPanel` with the real component. |
| `src/Graphics/Components/Interactive/ButtonTextComponent.h` / `.cpp` | Add a latched toggle state (see Chapter 2). |
| `src/Graphics/Configs/ConfigKeys.h` | New keys for the knob, the toggles and the labels. |
| `src/Graphics/Configs/ConfigFactory.cpp` | Register those keys' configs; give `OutputSectionPanel`'s five colour keys real values instead of Transparent. |
| `docs/structure.md`, `docs/conventions.md`, `docs/glossary.md`, `docs/lessons.md` | As the work makes them stale. |
| `docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md` | O2 supersedes its stated VCA destination. Required, not optional — the design doc names this file explicitly. |
| `docs/plans/2026-08-25_overtone-generator-design.md` | Tick O1/O2 as landed. |

---

## Chapter 1 — The volume parameter and the engine

**No dependency on plan 1.** Volume is an ordinary APVTS parameter, so this chapter could be pulled
forward if the layer is delayed. Everything from Chapter 3 onward cannot.

**Design pattern:** the established one for this engine — resolve the atomic once in the constructor, read
it through the cached pointer, never look a parameter up by name on the audio path. `OvertoneEngine`'s
class contract states that rule; this chapter must not be the thing that breaks it.

**Where the three values apply, and why it is not all per-voice.** The envelope is per-voice because its
*stage* is per-voice, and it stays exactly where it is. Volume, mute and polarity are per-oscillator
scalars, so applying them to the summed output after the voice loop is **mathematically identical** to
applying them inside it — `Σ(noteOut_i × env_i) × volume` equals `Σ(noteOut_i × env_i × volume)` — and
costs one multiply per sample instead of one per voice per sample.

**This equivalence has an expiry date, and it is worth writing down now.** It holds only while volume is a
static scalar. Once the router exists and the anchor envelope actually *targets* volume per O2, the
modulated volume becomes per-voice and the multiplication must move back inside the loop. Record that as a
`//` comment at the site, not just here.

### The parameter

```cpp
// ParameterConfigs.h -- proposed; confirm the range question above first.

/**
    The oscillator's output level, in decibels.

    Decibels rather than a linear gain for the same reason ampEnvSustain is: a linear control spends most
    of its travel across a region the ear barely separates. The floor doubles as silence with no special
    case -- juce::Decibels::decibelsToGain(db, -60.0f) returns exactly 0 at -60.

    O2 makes this the oscillator's FM/PM modulation index once the mixer matrix exists, so a change here
    scales every modulation index this oscillator drives, not just how loud it is.
*/
inline juce::String oscVolumeID = "oscVolume";
inline float oscVolumeMinDb     = -60.0f;
inline float oscVolumeMaxDb     = 0.0f;
inline float oscVolumeStepDb    = 0.01f;
inline float oscVolumeCentreDb  = -6.0f;
inline float oscVolumeDefaultDb = 0.0f;
```

### The seam, rewritten

The code barely changes; its **contract** does. O2's *"the hack is deleted rather than relocated"* means
the temporariness is deleted — the multiplication was never in the wrong place, only described as being
there provisionally.

```cpp
        // ==== THE PER-VOICE GAIN POINT ====
        // The anchor amplitude envelope applies here, per voice, because this IS the oscillator's
        // output stage (O2) -- not as a stand-in for somewhere else. An earlier note here said the
        // envelope was "supposed to arrive through the modulation router, targeting mixer output";
        // that destination was reversed by O2, and the gain stays per-voice where it already lived.
        //
        // What is still provisional is the WIRING, not the position: the envelope is hardwired rather
        // than reaching this point through a router connection. That is the only part left to replace.
        const float envelopeGain = note.envelope.nextSample(envelopeSettings);
        output += noteOut * (double) envelopeGain;
        // ==== END PER-VOICE GAIN POINT ====
```

and, after the voice loop:

```cpp
    // Applied to the sum rather than per voice: all three are per-oscillator scalars, so the result is
    // identical and this costs one multiply per sample instead of one per voice per sample.
    //
    // That equivalence expires. Once the router lets the anchor envelope actually target volume (O2),
    // the modulated volume becomes per-voice and this multiply has to move back inside the loop above.
    if (outputMuteIsOn())
        return 0.0;

    return output * outputVolumeGain * (outputPolarityIsInverted() ? -1.0 : 1.0);
```

### Steps

- [x] Add `oscVolume`'s constants to `ParameterConfigs.h` with a full `/** */` block. Range answered
      2026-08-27: −60 dB to 0 dB, no boost, floor is true silence.
- [x] Re-pose `Ahdsr_WidestValues`' sustain one step above the floor — added 2026-08-27, because the
      `-inf` change turned the widest-value baseline into a narrow one without failing anything.
- [x] Make the floor **display** as −∞ rather than as `-60.00 dB`, so a fader that reaches real silence
      does not read as one that merely gets quiet. Check what `ParameterFormats`' dB unit does today
      before adding anything — if it has no such case, that is a change to the shared unit, which affects
      `ampEnvSustain` too and needs saying out loud rather than slipping in.
- [x] Register it in `ParameterRegistry::createParameterLayout()`, with `setSkewForCentre(oscVolumeCentreDb)`,
      its display name and its dB unit. Update `createParameterLayout()`'s own doc comment, which currently
      enumerates exactly what it registers.
- [x] Cache its atomic in `OvertoneEngine`'s constructor beside the existing tuning and envelope pointers.
- [x] Convert dB to a linear gain **once per block** in `refreshEnvelopeSettings()` or a sibling — never per
      sample, matching how `ampEnvSustain` is already handled.
- [x] Apply the gain after the voice loop in `readSample()`, and rewrite the seam comment as above.
- [x] Update `OvertoneEngine`'s class-level `/** */`: the paragraph beginning *"The VCA is temporary and
      deliberately conspicuous"* is now wrong and must be replaced, not merely trimmed.
- [x] Update `docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md` in the same commit — its
      stated VCA destination is superseded by O2. **Do not delete the old reasoning; relocate it**, per
      `CLAUDE.md`'s rule that reasoning may never leave a header without landing somewhere.
- [x] Extend `src/Tests/UnitTests/OvertoneEngineVoiceTests.cpp`: volume at 0 dB is unity; volume at −60 dB
      is exactly silent; the gain scales the sum linearly across voices.
- [x] Run `python scripts/run_unit_tests.py --filter OvertoneEngine` and
      `python scripts/run_null_tests.py --details` — this chapter changes rendered audio, so a null-test
      baseline will need re-approving. Confirm the diff is the intended one **before** `--approve`.
- [x] Run `python scripts/check_comments.py --details`.
- [x] Commit, scoped to this chapter.

---

## Chapter 2 — A latched toggle button

Mute and polarity are on/off controls, and the plugin has no on/off widget. `ButtonTextComponent` derives
`BaseInteractiveComponent` and exposes `onClick` with no latched state; `grep` finds no toggle, selected or
latched flag on it or on `ButtonIconComponent`.

**The half that already exists.** `StateColorConfig` carries a `Select` role alongside `base` and `Hover`,
and documents that an unset state *"silently falls back to base"* with no fallback chain. So a latched
button needs no new colour machinery and no change to any existing button's config — every current
`ButtonTextComponent` simply keeps resolving `Select` to `base`, exactly as it does today.

**Design pattern:** extend the existing widget rather than add a sibling. The alternative — a
`ButtonToggleComponent` — would duplicate `ButtonTextComponent`'s paint and hit-testing to add one boolean,
and `docs/lessons.md` already records what that duplication costs in the
`BaseInteractiveComponent`/`BaseInteractiveSliderComponent` split, which exists only because JUCE forced it.

**Contract once done:** a `ButtonTextComponent` can be told it is latched, paints its `Select` colours when
it is, and reports its state. Buttons that never call the setter behave exactly as before.

### Steps

- [x] Add `setToggleState(bool, juce::NotificationType)` and `[[nodiscard]] bool getToggleState() const` to
      `ButtonTextComponent`, plus an `onToggle` callback for the click-to-flip path.
- [x] Make `paint()` resolve the `Select` colour role when latched. Change nothing about the unlatched path.
- [x] Add a unit test to `src/Tests/UnitTests/` proving a never-toggled button is pixel-identical to today's
      and that a latched one resolves `Select`.
- [x] Run `python scripts/run_screenshot_tests.py --details` — this touches a widget used by the header's
      close/minimize buttons and the tab bar, so it is exactly the kind of change the baselines exist for.
      **Capture a fresh "before" baseline first** if the current one does not look current.
- [x] Run `python scripts/run_unit_tests.py`.
- [x] Update `docs/human-documentation/src/Graphics/Components/Interactive/ButtonTextComponent.md`.
- [x] Commit, scoped to this chapter.

---

## Chapter 3 — The module component

> Depends on plan 1 for `DomainStateRegistry`.

The placeholder being replaced is `outputSectionPanel`, a fixed-width `PanelComponent` built from
`ConfigKeys::OutputSectionPanel`. That key and its five `StateColorType` siblings already exist and are
currently Transparent, described in `ConfigKeys.h` as an *"outline-only test placeholder"* — so this chapter
gives existing keys real values rather than inventing a parallel set.

**Keep the placeholder's structural role.** `OvertoneComponent`'s own doc explains why the four-member row
matters: *"a four-member row with a mix of fixed and flexible children is what exercises layoutRow()'s hard
cases, and it has already caught two layout bugs that a two-member row could not have surfaced."* The real
component must therefore keep declaring a **fixed width and a flexible height**, exactly as the placeholder
does, or that coverage is silently lost.

**Design pattern:** a config-driven Unit component co-located with its config, the same shape
`HarmonicEditor`/`HarmonicEditorConfig` and `TuningComponent`/`TuningConfig` already use. Per
`ConfigKeys.h` rule 3, the config is the component name with `Config` for `Component`.

**Contract once done:** the module renders volume, mute and polarity, and lays itself out inside whatever
bounds the row gives it. It owns no engine access and no routing control — O1 excludes routing explicitly,
because §4.1 I12 keeps routing editable only in the Mixer tab and a second editor of one state is the thing
the vision avoids.

**Deliberately excluded, per O1:** **pan** (§5's stereo/mono architecture is still OPEN and the oscillator
front-end is mono) and **any routing control or readout**.

### New config keys

Following `ConfigKeys.h`'s rules 2–4 and 8 — grouped with their family, alphabetical within it, `<Owner><Family>_<Role>`:

| Enum | Key |
|---|---|
| `ButtonTextType` | `OutputToggleButton` |
| `KnobType` | `OutputKnob` |
| `TextLabelStaticType` | `OutputTextLabelStatic` |
| `EdgeType` | `OutputKnob_Margin`, `OutputToggleButton_Margin`, `OutputTextLabelStatic_Margin`, `OutputSectionComponent_Padding` |
| `StateColorType` | `OutputKnob_Background`, `OutputKnob_Outline`, `OutputKnob_ValueDisplay`, `OutputToggleButton_Background`, `OutputToggleButton_Outline`, `OutputToggleButton_Text`, `OutputTextLabelStatic_Text` |

Apply rule 9 before adding these: check the actual colour values first. If the toggle's three roles turn out
identical to an existing family's, share the key rather than duplicating it — and if they differ, keep them
separate even where they match today.

### Steps

- [x] Create `OutputSectionConfig.h` in `src/Generate/Overtone/Units/`, holding the child keys (panel, knob,
      two toggles, labels), the fixed width, and the interior split. State in its `/** */` why it is
      co-located rather than living in `Graphics/Configs/Components/` — it configures a section-specific Unit,
      not a reusable widget.
- [x] Add the keys above to `ConfigKeys.h` with their one-line comments, in their alphabetical positions.
- [x] Register their configs in `ConfigFactory.cpp`, and replace `OutputSectionPanel`'s five Transparent
      colour values with real ones.
- [x] Create `OutputSectionComponent.h`/`.cpp` deriving `PanelComponent`, taking
      `(ConfigKeys::OutputSectionType key, ParameterRegistry& registry, DomainStateRegistry& domainState)`.
      Reach `PanelComponent`'s config through `getPanelKey()`, matching how `OvertoneComponent` takes one key
      rather than two.
- [x] Build the volume `KnobComponent` bound to `oscVolume`, and two `ButtonTextComponent` toggles.
- [x] Override the fixed-width / flexible-height declaration so `layoutRow()` still sees the same shape the
      placeholder presented.
- [x] Replace `outputSectionPanel` in `OvertoneComponent` with the real component, leaving the
      `layoutRow({...})` call's member order unchanged. Update `OvertoneComponent`'s member doc, which
      currently describes two throwaway placeholders and will then describe one.
- [x] Add `src/Tests/UnitTests/OutputSectionComponentTests.cpp` covering the interior layout and the fixed
      width, following `TuningPanelComponentTests.cpp`'s shape.
- [x] Run `python scripts/run_unit_tests.py` and `python scripts/run_screenshot_tests.py --details`. The
      generator row's appearance changes by design, so approve the new baseline **after** confirming the diff
      is what was intended.
- [x] Update `docs/structure.md` and write both mirrored `docs/human-documentation/` docs.
- [x] Run `python scripts/check_comments.py --details` and `python scripts/check_doc_links.py`.
- [x] Commit, scoped to this chapter.

---

## Chapter 4 — Mute and polarity on domain state

> Depends on plan 1 for `DomainStateRegistry` **and** `DomainStateWatcher`.

This is the chapter P1 blocked, and the reason the layer got built first. Under the glossary's tier rule,
mute and polarity are booleans and therefore modulatable-only domain state with no APVTS slot — *"booleans
need threshold/gate semantics when modulated"*. The entries were already declared by plan 1, Chapter 2, so
this chapter is purely binding.

**Why the watcher is needed and a listener is not.** Loading a preset with mute engaged must light the
button up. Under DS5 domain state has no push notification by design, so the module registers a watch and
refreshes from it. A mute button is not a scope: register it at a **rate divisor of 4** (~15 Hz), not 1.

**Contract once done:** clicking a toggle writes through `DomainStateRegistry::set()` and is heard on the
next block; loading a preset moves the toggle within one poll interval; no other write path to those two
values exists anywhere.

### Steps

- [x] Resolve `osc_mute` and `osc_polarity` **once** in `OutputSectionComponent`'s constructor and keep the
      handles. Never resolve by string afterwards.
- [x] Wire each toggle's `onToggle` to `DomainStateRegistry::set()`. Do not write storage any other way —
      DS9's single-choke-point invariant is what keeps undo a later one-function change.
- [x] Register both handles with the `DomainStateWatcher` at divisor 4, refreshing the toggles' visual state.
      Call `unwatchAll(this)` in the destructor.
- [x] Resolve the same two handles once in `OvertoneEngine`'s constructor and read them in `readSample()`,
      filling in the `outputMuteIsOn()` / `outputPolarityIsInverted()` placeholders from Chapter 1.
- [x] Extend `src/Tests/UnitTests/OvertoneEngineAllocationTests.cpp` to prove the domain-state reads
      allocate nothing on the audio path.
- [x] Extend the module's tests: a toggle click writes the entry; an entry written externally moves the
      toggle after a driven `timerCallback()`.
- [x] Run `python scripts/run_unit_tests.py`, `python scripts/run_null_tests.py --details` (mute changes
      rendered audio) and `python scripts/run_screenshot_tests.py --details`.
- [x] Run `python scripts/run_pluginval.py` — this is the first plan to put non-APVTS state into the saved
      preset, so a strictness-5 state round-trip check is worth the time here specifically.
- [x] Commit, scoped to this chapter.

---

## Chapter 5 — Documentation and closing the design decisions

- [x] `docs/plugin-vision.md` §22.8 — the output module is real; note that it is **generator-owned for the
      demo** and that §5's "Output / routing component" conflict is **deferred, not resolved**. The design
      doc is explicit that this stays an open ownership question until V1 planning.
- [x] `docs/glossary.md` — add **anchor AHDSR default target** if it is not already there, recording that the
      anchor envelope defaults to the oscillator's output volume rather than the mixer bus, and that this
      makes it envelope the FM/PM modulation index too.
- [x] `docs/conventions.md` — record that a per-oscillator scalar may be applied to the summed output rather
      than per voice **only while it is unmodulated**, with the expiry condition stated.
- [x] `docs/lessons.md` via `python scripts/manage_lessons.py` — the O2 reversal itself: a comment can be
      correct about the code and wrong about the design, and the VCA seam was the case that proved it.
- [x] `docs/plans/2026-08-25_overtone-generator-design.md` — tick O1 and O2, and note that P1 is fully
      discharged.
- [x] Run `python scripts/check_doc_links.py` and `python scripts/check_comments.py --details`.
- [x] Commit, scoped to this chapter.

---

## Known issues

*The first input to whatever plan comes next.*

- **The envelope is hardwired to the per-voice gain point rather than routed to it.** O2 settled that
  the position is correct and permanent; the wiring is still a direct call rather than a router
  connection. That is the only part of the old "temporary VCA" framing that survives.
- **Nothing can modulate the output level, and the code that applies it assumes nothing ever will.**
  The multiply is on the summed output, which is exact only while the level is one scalar for every
  voice. The comment at the site says so and `conventions.md` now states the rule, but nothing
  enforces it — a modulation source wired to the level without moving the multiply inside the loop
  would apply one voice's value to all of them.
- **A partially-modulated boolean has no defined appearance.** Both the engine and the module read
  mute and polarity as `>= 0.5f`. A value held at 0.4 silences nothing and shows the button
  unlatched, which is coherent — but a continuously-modulated mute would make the button flicker at
  the poll rate rather than showing what it is. Nobody has decided what it should look like.
- **`ParameterEditable` is still hard-typed to `juce::RangedAudioParameter*`.** The level knob and its
  readout can be right-clicked; the two toggles cannot, because domain state has no parameter to hand
  the popup. DS13 put that refactor with the plan that moves the harmonic arrays off the APVTS.
- **A third toggle would not fit the module's bottom row.** The side-by-side arrangement was chosen
  knowing this; the reserved-slot controls §22.8 anticipates would need a second row or a rethink.
- **The four row heights and the toggle palette are first drafts.** Nothing has judged them in place —
  they were chosen to make an 11px label legible and to give the knob its exact footprint, not by any
  interface-approval pass.
- **`OutputSectionComponent` holds a `ParameterRegistry&` nothing reads after construction.** Same
  shape, and same smell, as `OvertoneComponent`'s.
- **The module is per-oscillator in name only.** One oscillator, one `oscVolume`, one pair of
  domain-state entries, and flat unnamespaced IDs — §16's eight-slot pre-allocation needs
  section-namespaced IDs that do not exist yet, so a second generator lane would collide immediately.
