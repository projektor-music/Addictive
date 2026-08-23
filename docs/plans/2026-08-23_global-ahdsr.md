# Global AHDSR — the protected anchor amplitude envelope

*Planning session 2026-08-23. Design settled in conversation against `docs/plugin-vision.md` §6.1 /
§7 / §4.5 (RD2) and `docs/conventions.md`.*

---

## Status

- **Last completed:** Chapter 8 (documentation), 2026-08-23. **Every chapter in this plan is now
  done.** The anchor AHDSR is on screen, editable, and audible; notes fade in over their attack and
  ring out over their release, and all three audio baselines were re-approved against inspected
  renders.
  **§9 is finished, and with it all of Phase 1.** The anchor AHDSR is on screen, docked, headerless
  and **silent by construction** — the `overtone_tests.json` null suite still renders bit-identical,
  which is the evidence for that rather than an assertion of it.
- **This plan is finished.** Every chapter and every step is closed, including the `plugin-vision.md`
  §6.1 amendment, which the developer settled on 2026-08-23.
- **Manual testing is done.** The developer confirmed 2026-08-23 that they have been testing as the
  work went in — the dock layout, the headerless card, both wheel gestures, the scrollbar and the
  envelope itself are all verified in the running plugin.
- **The Known issues below have been triaged** (2026-08-23). Two moved to `docs/deferred.md`, one was
  accepted as-is, one was fixed, and two more were written up in `deferred.md` as later work. The
  remainder are still inputs to whatever plan comes next.
- **The audio baselines now include an envelope**, so any future change to the envelope, the seam or
  the voice lifetime will show up in the null tests. That was not true before this chapter.
- **A gap worth knowing about:** no audio baseline covers the **release tail**, because the fixture
  format sends a note-on and never a note-off. The release is guarded only by unit tests.
- **One thing to do before Chapter 6, and it needs the developer:** the reworked editor layout has
  **never been looked at in a running plugin**. Every screenshot entry renders one component in
  isolation, so the dock, the rack and the headerless card have no editor-level baseline of any kind.
  Worth a look in the standalone build before building on top of it.
- **Open for the developer's confirmation, unchanged:** 5.4 uses Shift+wheel for panning, where
  `conventions.md` reserves Shift for modulation-related interactions. Recorded there as a *scoping*
  (the reservation covers Shift on a parameter control; Shift+wheel on a canvas is the OS-wide
  scroll gesture) rather than as an exception — but that reading is mine, and it is worth an explicit
  ruling before the modulation system fixes the reserved meaning for good.
- **Noted while doing 5.3:** the chapter found a **pre-existing layout bug** in
  `PluginEditor::resized()` — the tab panels and the modulator panel overlapped by 26 px and left a
  30 px dead strip along the bottom of the window, and the AHDSR card's bottom 2 px were being
  clipped. Nothing could have caught it, because the editor's own arithmetic is exercised by no test.
  Fixed, and `ModulatorDockLayoutTests` now guards it. Full write-up under Chapter 5.3's steps.
- **The shape of the plan in one line:** Chapters 1–5 build a fully interactive but **silent** AHDSR
  card → §8 approval gate → §9's Chapters 5.1–5.3 rework what the gate sent back → Chapters 6–7
  make it audible → Chapter 8 documents it.
- **Drift/blockers noticed against the current codebase:**
  - `OvertoneEngine` has **no envelope and no VCA at all** — its own class comment already names
    this as a known gap awaiting exactly this work. Chapter 7 changes voice *lifetime*, which is the
    riskiest part of the plan and now sits behind the approval gate.
  - **No rotary knob component exists** anywhere in `src/Graphics/Components/`. Chapter 3 creates
    the first one.
  - `src/Modulation/` does not exist. This plan creates it (see `docs/conventions.md` →
    "Section folders — flat per-tab `src/` layout": folders are created when their section is built).
  - **The card's layout is not settled and is not meant to be settled on paper.** Chapter 5 builds
    the graph-above-knob-row arrangement; the gate decides whether it survives. Treat its numbers as
    a starting point to react to, not as a specification to match.

---

## 1. Scope, and three decisions taken knowingly against standing rules

The deliverable is the **anchor AHDSR**: the always-present, per-voice, protected amplitude envelope
of §6.1/RD2. Five stages (Attack, Hold, Decay, Sustain, Release), rotary knobs per stage, and a
Serum-style directly-editable graph that edits both the stage boundaries **and the tension of each
curved stage**.

Three parts of the vision are already settled and are **not re-decided here**:

- **Five stages including Hold** — confirmed 2026-07-25. The load-bearing reason: because this
  envelope is *fixed in place and cannot be removed*, its limitations become the instrument's
  limitations, so it must be correspondingly flexible.
- **Per-voice in scope, "global" only in identity** — it *is* the per-voice VCA.
- **Rendered in the modulator panel's chrome colour**, not a modulator type-colour, as the §6.1
  visual protection cue for "fixed, not a deletable/reorderable card."

### Decision 1 — one plan, not a sequenced set (developer's call, 2026-08-23)

`CLAUDE.md` holds that one plan covers one deliberately-small implementation, and that work too big
for one plan is **split and sequenced, never widened**. This plan is wider than that rule wants: it
carries a reusable widget (the knob), a DSP class, an engine change and a card.

The developer chose a single document anyway, having been shown the trade. **The rule is honoured
structurally instead of by file count:** every chapter below is sized as one commit's worth of work
with its own verification step, which is what the small-plan rule exists to protect (reviewable
diffs). Do not implement two chapters in one pass.

### Decision 2 — a temporary direct VCA, against §6.1's explicit prohibition

`docs/plugin-vision.md` §6.1 says the anchor AHDSR flows through the same modulation-assignment data
model as every other modulator, with **no bespoke hardcoded-VCA code path** — and §21 gives the
reason: building it in the demo is what *dogfoods* the assignment system.

**That system does not exist**, and neither do either of the envelope's two specified targets (mixer
input, Generate-side; mixer output, Mix-side — §6.1). Chosen path: the envelope multiplies each
voice's output **directly inside `OvertoneEngine`** for now.

- **Why:** it is the only place amplitude can be applied today, and `OvertoneEngine.h` already
  declares the gap in its own class comment. The alternative — building a minimal modulation
  substrate first — was considered and rejected for this plan: it is a large amount of scope for a
  router that would have **no real target to point at**, so it would be designed against nothing.
- **What this costs, accepted knowingly:** this *is* the hardcoded path §6.1 forbids. It must be
  written as an obvious, documented seam — a single named multiplication point with a comment
  saying what replaces it — not woven through the voice code.
- **When it is repaid:** when the modulation router and the Output Mixer exist, the envelope becomes
  a modulation source targeting mixer output (the default clean VCA) and this seam is deleted.

**Chapter 8 raises a §6.1 amendment to the developer rather than editing `plugin-vision.md`
directly** — a locked decision now has a knowing temporary exception, and a future session must find
that recorded rather than discover the contradiction in the code.

### Decision 3 — the interface is built and approved before the audio path (developer's call, 2026-08-23)

The plan as first written ordered itself by dependency: curve model, parameters, DSP, engine, then
the UI last. The developer rejected that ordering on the day it was written. **The requirement is to
see what the interface looks like and how it feels before committing to wiring it into the plugin.**

Under the original order, approving the layout would have meant first completing the voice-lifetime
rework of Chapter 7 — the riskiest change in the plan — so any layout rethink would have arrived
*after* the expensive, hard-to-unpick work was already done. That is backwards for a card whose
value is almost entirely in its interaction.

**What changed:** Chapters are reordered into two phases with a hard gate between them (§8). Phase 1
produces a real, fully interactive card that is **silent by construction** — the parameters exist,
the knobs and handles write them, and no code anywhere reads them.

**Two sub-decisions inside this one, both settled 2026-08-23:**

- **Real JUCE components, not an out-of-plugin mockup.** Rejected: sketching the card in HTML or a
  design canvas first. It cannot show drag feel — which is the specific thing the developer wants to
  judge — and it produces numbers that then have to be reproduced in C++, so the iteration loop runs
  twice and the sketch is thrown away. Building the real components unwired iterates once and keeps
  everything.
- **Real APVTS parameters, not dummy state.** Rejected: a temporary non-parameter constructor for
  `KnobComponent` plus plain floats in the graph. `KnobComponent` is *designed* to bind a
  `juce::RangedAudioParameter&` (see Chapter 3's deliberate divergence from the box sliders) and all
  seven graph handles write parameters, so dummy state means writing the bindings twice and deleting
  the first set. Registering the parameters first costs nothing in audio terms — the whole point is
  that nothing consumes them until Chapter 7 — and it makes Phase 1's drag behaviour genuine rather
  than simulated.

**The layout arrangement was decided the same way.** The card's first draft put the graph on the
left with a horizontal row of five knobs beside it; the developer rejected it because it starves the
graph of width. Chapter 5 therefore builds **graph on top, knob row beneath**. The named alternative
— graph left with the five knobs stacked *vertically* on the right — is recorded there as the
fallback the gate reaches for if the first arrangement does not work. **Only one is built up front**;
building both speculatively was considered and rejected as wasted work when rewriting is cheap.

### Deliberately out of scope — the next plan's queue

Each of these was raised and consciously deferred on 2026-08-23:

- **Tempo-sync / note-length times.** Deferred *because it is not an AHDSR feature*. It arrives as a
  **plugin-wide typed-parameter-input system**: click any parameter and type a value — a time-based
  entry is used as written, a musical timing (`1/8`, `1/4T`) is converted. The AHDSR therefore ships
  with plain millisecond times and gains sync for free when that system lands. §22.6's "note-length
  input for timing" requirement is satisfied *there*, not here.
- **Velocity → amplitude depth.** `OvertoneEngine::noteOn()` discards velocity today; it still will
  after this plan.
- **Retrigger / legato mode**, and **loop mode** (A→D repeating).
- **The two-tier modulator panel** (§4.5 I2/I9 — compact grab bar + horizontally-scrolling wide-card
  strip). The card is placed directly into the existing `modulatorPanel` instead.
- **The modulation-assignment system** and everything downstream of it (armed-drag, the on-control
  arc §4.6, the I5 per-parameter popup).

---

## 2. Files to be touched

### Created

| File | Chapter | Phase |
|---|---|---|
| `src/Modulation/EnvelopeCurve.h` | 2 | 1 |
| `src/Tests/UnitTests/EnvelopeCurveTests.cpp` | 2 | 1 |
| `src/Graphics/Configs/Components/KnobConfig.h` | 3 | 1 |
| `src/Graphics/Components/InteractiveSlider/KnobComponent.h` / `.cpp` | 3 | 1 |
| `src/Modulation/Ahdsr/AhdsrGraphConfig.h` | 4 | 1 |
| `src/Modulation/Ahdsr/AhdsrGraphComponent.h` / `.cpp` | 4 | 1 |
| `src/Modulation/Ahdsr/AhdsrConfig.h` | 5 | 1 |
| `src/Modulation/Ahdsr/AhdsrComponent.h` / `.cpp` | 5 | 1 |
| `src/Modulation/Ahdsr/AhdsrEnvelope.h` / `.cpp` | 6 | 2 |
| `src/Tests/UnitTests/AhdsrEnvelopeTests.cpp` | 6 | 2 |
| `docs/human-documentation/src/Modulation/` — one doc per file above | 8 | — |
| `docs/human-documentation/src/Graphics/.../KnobComponent.md`, `KnobConfig.md` | 8 | — |

### Modified

| File | Why | Chapter | Phase |
|---|---|---|---|
| `src/Core/Parameters/ParameterConfigs.h` | The eight IDs, ranges, defaults | 1 | 1 |
| `src/Core/Parameters/ParameterRegistry.cpp` | Register them in `createParameterLayout()` | 1 | 1 |
| `src/Graphics/Configs/ConfigKeys.h` | New `KnobType`, `AhdsrGraphType`, `AhdsrType`, colour/edge/label keys | 3–5 | 1 |
| `src/Graphics/Configs/ConfigFactory.h` / `.cpp` | Three new maps + get/set pairs, and their population | 3–5 | 1 |
| `src/PluginEditor.h` / `.cpp` | Build the card, add it to `modulatorPanel`, lay it out | 5 | 1 |
| `src/Tests/ScreenshotTestRunner.cpp` | Register the three new component keys | 3–5 | 1 |
| `src/Tests/UnitTests/ConfigFactoryTests.cpp` | Round-trips 14 get/set pairs today; becomes 17 | 3–5 | 1 |
| `tests/screenshots/**` | Three new baseline folders | 3–5 | 1 |
| `src/Generate/Overtone/OvertoneEngine.h` / `.cpp` | Per-voice envelope, voice lifetime, the VCA seam | 7 | 2 |
| `src/Tests/UnitTests/OvertoneEngineVoiceTests.cpp` | Voice lifetime changed — see Chapter 7 | 7 | 2 |
| `tests/audio/baselines/*.wav` | **Every baseline changes** — see Chapter 7 | 7 | 2 |
| `docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md` | Its design reasoning changes | 7, 8 | 2 |
| `docs/structure.md`, `conventions.md`, `glossary.md`, `lessons.md` | Per "Documentation maintenance" | 8 | — |

### Added by §9's gate revisions (2026-08-23)

| File | Chapter | Why |
|---|---|---|
| `src/Modulation/Ahdsr/AhdsrGraphConfig.h` | 5.1, 5.2 | Plateau width; `defaultVisibleMs` in, `minStageWidth` out |
| `src/Modulation/Ahdsr/AhdsrGraphComponent.h` / `.cpp` | 5.2 | The two-mode system is deleted; one axis model remains |
| `src/Graphics/Components/Interactive/ButtonIconComponent.h` / `.cpp` | 5.2 | `setIcon()` removed — its only caller goes |
| `src/Tests/UnitTests/AhdsrGraphLayoutTests.cpp` | 5.2 | `fitWidths()`'s cases go; the fix gets its own |
| `src/Core/Util/Constants.h` | 5.3 | Panel height, assignment-strip height, maybe `minHeight` |
| `src/Graphics/Configs/ConfigKeys.h` | 5.3 | `ModulatorRackPanel` in, `AhdsrHeader` out |
| `src/Graphics/Configs/ConfigFactory.h` / `.cpp` | 5.1–5.3 | Every entry above |
| `src/PluginEditor.h` / `.cpp` | 5.3 | Fixed-height panel, three-zone dock layout |
| `tests/screenshots/**` | 5.1–5.3 | Graph, card and any panel baseline the changes move |

**No Phase column here, because there is no ambiguity: all of §9 is Phase 1.** Nothing in it reads a
parameter on the audio thread, so the null tests must stay bit-identical.

**Read the Phase column before starting anything.** Every Phase 1 row is safe to change without
touching a sample of audio; every Phase 2 row is behind the §8 gate.

**Not touched:** `res/Skins/Default.json`. `ColorManager::Type` is a fixed generic palette
(`Background_1`, `Foreground_2`, …) and the new `StateColorType` keys point at existing roles, so no
new palette entry is needed. If Phase 1 turns out to want a colour the palette cannot express, adding
a `ColorManager::Type` means three coordinated edits — see that enum's own comment.

---

# Phase 1 — The interface, built and approved before anything makes sound

Chapters 1–5 build the card you can look at, drag and judge. **Nothing in this phase changes a
single audio sample.** The eight parameters are registered but no code reads them; the knobs and
graph handles write real parameter values that no DSP consumes. At the end of it there is a working,
fully interactive AHDSR card in `modulatorPanel` that is silent by construction.

Phase 1 ends at the approval gate (§8), which is a real stop, not a formality.

## 3. Chapter 1 — Parameters

The eight values become **real APVTS parameters**, registered through `ParameterRegistry` with their
ranges and defaults living in `ParameterConfigs.h` — explicitly requested by the developer on
2026-08-23, and the same shape the tuning and harmonic parameters already use. This is what makes
them DAW-automatable and, later, modulatable; numbers baked into the component or the DSP would be
neither.

All eight qualify as *continuous and bounded*, which is the test `docs/conventions.md` →
"Two parameter tiers" applies: continuous+bounded → real APVTS param; discrete/structural →
modulatable-only domain state with no APVTS slot. Nothing here is discrete. (The deferred retrigger
mode *would* be domain state — noted for the next plan.)

**Naming.** IDs are flat and carry no section prefix — the convention `ParameterConfigs.h`'s own
header comment records, valid while there is one generator. The `ampEnv` prefix distinguishes the
**anchor** envelope from the generic AHDSR modulators of §22.6, which will be slot-numbered when
they arrive. This is deliberately *not* an attempt to settle §23's open "per-slot parameter naming
convention" — the anchor has no slot, so it sidesteps that question rather than answering it.

### The eight parameters

| ID | Type | Range | Default | Notes |
|---|---|---|---|---|
| `ampEnvAttack` | float | 0.1 – 16000 ms, skewed | 2 ms | |
| `ampEnvHold` | float | 0 – 16000 ms, skewed | 0 ms | min is 0: no hold is the common case |
| `ampEnvDecay` | float | 0.1 – 16000 ms, skewed | 500 ms | |
| `ampEnvSustain` | float | −60 – 0 dB | 0 dB | **dB**, per §22.6 — the generic modulator uses % |
| `ampEnvRelease` | float | 0.1 – 16000 ms, skewed | 50 ms | |
| `ampEnvAttackTension` | float | 0 – 1 | 0.5 | 0.5 = linear |
| `ampEnvDecayTension` | float | 0 – 1 | 0.5 | |
| `ampEnvReleaseTension` | float | 0 – 1 | 0.5 | |

**Why three tensions and not five:** Hold and Sustain are flat by definition. There is no curve to
bend, so there is no parameter.

**Why the times are skewed.** A linear 0.1 ms – 16 s range puts everything musically useful in the
first 3 % of the control. Build the range then call `setSkewForCentre()` so the centre of the
control lands on a musically ordinary value:

```cpp
inline juce::NormalisableRange<float> makeEnvelopeTimeRange(float minMs)
{
    juce::NormalisableRange<float> range(minMs, ParameterConfigs::ampEnvTimeMaxMs,
                                         ParameterConfigs::ampEnvTimeStepMs);
    range.setSkewForCentre(ParameterConfigs::ampEnvTimeCentreMs);   // 400.0f
    return range;
}
```

One shared factory rather than four hand-built ranges, for the same reason `createParameterLayout()`
already builds the harmonic volume and phase ranges once outside their loop.

**Where the factory lives, settled during implementation.** In `ParameterRegistry.cpp`, as a
file-local helper in an anonymous namespace — not in `ParameterConfigs.h`. That file's own header
states it vends separate min/max/step *numbers* and no range objects, precisely so the registry and
the UI can each read the same numbers without either owning the other's representation. Building a
`NormalisableRange` from them is the registry's job, exactly as it already was for the two harmonic
ranges.

**The three step values, settled during implementation 2026-08-23 (developer's call): display
precision.** Times `0.01` ms, sustain `0.01` dB, tensions `0.001` — the rule `coarsePitchStep`
already states, where a step matches the decimals its field prints, so the stored value and the shown
value cannot disagree. Two alternatives were put up and lost: effectively-continuous steps in the
harmonic parameters' `0.0000001f` style (snapping never observable, but the step/display relationship
is given up), and coarser `0.1`/`0.1`/`0.01` steps (a friendlier `getNumSteps()` count for hosts that
expose it as a keyboard increment, at the price of visible quantization in a field). Recorded in
`docs/conventions.md` as a general rule, since it will decide every future group's steps too.

**The constants carry a unit suffix (`Ms`, `Db`), which no other group in the file does.** This is the
first group that mixes units, and an unsuffixed `ampEnvSustainMin` reads as another time. Also
recorded as a convention, scoped to mixed-unit groups only — a suffix that is always present stops
carrying information.

**Why sustain is stored in dB rather than as a linear gain.** §22.6 states it directly, and the
reason is perceptual: a linear sustain control spends most of its travel in a region the ear barely
distinguishes. −60 dB is the floor and means silence — `juce::Decibels::decibelsToGain(db, −60.0f)`
returns exactly 0 at the floor, so no special case is needed. Conversion to linear gain happens
**once per block in the engine**, never per sample.

### Steps

- [x] Add the eight IDs, the shared time range constants (`ampEnvTimeMaxMs`, `ampEnvTimeStepMs`,
      `ampEnvTimeCentreMs`), the per-parameter minima and defaults, and the sustain dB floor to
      `ParameterConfigs.h`, each with its `/** */` contract.
- [x] Add a `ParameterConfigs::ampEnvParameterCount` constant alongside the existing
      `tuningParameterCount`, for anything that needs to snapshot the group.
- [x] Register all eight in `ParameterRegistry::createParameterLayout()`, after the tuning
      parameters, using the shared range factory.
- [x] Update `ParameterRegistry::createParameterLayout()`'s own doc comment — it currently
      enumerates exactly what it registers, and that sentence goes stale here.
- [x] Run `python scripts/run_unit_tests.py` — `PresetSerializerTests` round-trips a real processor
      and must still pass with eight more parameters in the tree.
- [x] Commit.

**Expected side effect, verify it:** the existing preset fixtures under `tests/presets/` were written
before these parameters existed. Loading one leaves the eight at their defaults, which is correct
JUCE behaviour and is fine. Confirm rather than assume — a fixture that *fails* to load is a
different problem.

---

## 4. Chapter 2 — The curve model

Every stage of the envelope is a curve from one level to another, and the user bends each curve by
dragging its midpoint. That bend has to be *one* function, because two things read it: the DSP that
produces the sound, and the painter that draws the graph. If they ever disagree, the graph lies about
what you are hearing — which is the single worst failure mode an envelope editor has. So the curve
is its own file, with no dependency on either side, and both call into it.

**The function.** For a stage phase `t ∈ [0,1]` and a shape value `s ∈ (0,1)`:

```
y(t, s) = t·(1 − s) / (s + t − 2·s·t)
```

Four properties earn it the job:

- **Endpoints are exact.** `y(0) = 0`, `y(1) = 1`, by construction rather than by floating-point
  luck. No stage can drift off its own start or end level.
- **`s = 0.5` is exactly linear**, and it is monotone for every `s` in range (the denominator is
  linear in `t` and positive at both ends, so it never crosses zero).
- **`y(0.5) = 1 − s`.** The curve's midpoint height *is* the parameter. Drag the mid-handle to
  height `h`, store `1 − h`. No solver, no iteration, no approximation — which is what makes
  drag-the-curve editing cheap and exact.
- **It is its own inverse in the second argument.** Solving `y = t(1−s)/(s + t − 2st)` for `s`
  gives `s = t(1−y)/(y + t − 2yt)` — *the same expression with `y` and `s` swapped*. So one function
  answers both "what height is this curve at phase t" and "what shape passes through (t, height)".

**Rejected: the exponential-recurrence envelope** (`level += (target − level) · coeff`, the classic
one-multiply-one-add analog-style shape). It is marginally cheaper per sample and it is what most
synths do. It was rejected because it has **no closed-form inverse** — given a dragged point you
must solve numerically for the coefficient — and its curve depends on sample rate through the
coefficient, so the painter would have to reproduce the DSP's rate-dependent state to draw the same
line. The rational bend costs one divide per sample and buys exact, rate-independent agreement
between what is drawn and what is heard.

**Cost:** one divide per sample per active voice. At 32 voices that is 32 divides per sample —
negligible beside the 512-harmonic recurrence already running per voice.

### Interface

```cpp
namespace EnvelopeCurve
{
    inline constexpr float linear   = 0.5f;   // the shape value that produces a straight line
    inline constexpr float minShape = 0.001f; // clamps; s must stay strictly inside (0,1)
    inline constexpr float maxShape = 0.999f;

    /** The curve's height at `phase`, for shape `shape`. Both clamped to their valid ranges. */
    [[nodiscard]] float apply(float phase, float shape);

    /**
        The shape whose curve passes through (`phase`, `height`).

        Identical arithmetic to apply() with the last two arguments swapped -- the map is its own
        inverse. Named separately because the call sites mean entirely different things.
    */
    [[nodiscard]] float shapeForPoint(float phase, float height);

    /** shapeForPoint(0.5f, height). The mid-handle drag, which is the only one the graph offers. */
    [[nodiscard]] float shapeForMidpointHeight(float height);
}
```

**Contract for the rest of the codebase:** a stage's shape is always a value in `(0, 1)` where `0.5`
is linear; nothing outside this file may assume what the curve between the endpoints looks like.

**Applying it to a stage that falls rather than rises.** The function always runs 0→1; each stage
maps that onto its own start and end level:

```
attack :  level = apply(phase, attackShape)                              // 0 -> 1
decay  :  level = 1 + (sustain - 1) * apply(phase, decayShape)           // 1 -> sustain
release:  level = releaseStartLevel * (1 - apply(phase, releaseShape))   // start -> 0
```

Consequence the graph must respect: for a falling stage, the mid-handle's on-screen height must be
converted back to a **normalised** 0..1 progression before `shapeForMidpointHeight()` sees it.

### Two corrections found while implementing (2026-08-23)

Both were found by building the thing rather than by re-reading the plan, and both mean the text
above is right about the *maths* and wrong about the *floating point*.

**The denominator is factored, not expanded.** The formula as stated does not have the exact
endpoints claimed for it. Transcribed literally into `float`, `y(1, s)` fails to equal exactly 1 for
**232 of 400 shapes** measured, because numerator and denominator are two independently rounded
expressions that merely ought to agree. The implementation shares a term between them instead:

```
rising = t * (1 - s)
y      = rising / (s * (1 - t) + rising)
```

Algebraically the same, since `s(1-t) + t(1-s)` expands to `s + t - 2st`; numerically not. At
`t = 1` the other denominator term is exactly zero, so the division is a value by itself; at
`t = 0` the numerator is a literal zero. Both survive any rounding mode and FMA contraction.
Measured against the same 400 shapes, this form is exact at both endpoints, exact for
`y(0.5, s) = 1 - s`, and bit-exact linear at `s = 0.5`. **Generalises past this file:** "exact by
construction" in floating point is a claim about the *arrangement* of the arithmetic, never about
the identity being computed.

**The involution step below specifies the direction that does not hold.** The map is its own inverse
both ways round in exact arithmetic, but in `float` only one direction is well conditioned:

- *point -> shape -> redraw*, which is what the graph does, round-trips to within **8e-06**;
- *shape -> height -> shape*, recovering an authored shape from its rendered height, is ill
  conditioned near phases 0 and 1 where height barely moves as shape does, and reaches **0.165**.

The suite therefore tests the first direction only, skipping points whose required shape falls
outside the clamp -- with a guard assertion, so a change that made most points unreachable cannot
pass by skipping everything. The header states the second direction as a caller warning.

**Also:** the suite's `juce::UnitTest` name is `EnvelopeCurve`, matching the codebase's
class-name-without-`Tests` convention, so its filter is `--filter EnvelopeCurve` rather than the
`EnvelopeCurveTests` written below.

### Conventions that apply

- `docs/conventions.md` → "Code comments": this is a header-only namespace, so every declaration
  carries the caller's contract in `/** */`; the *why this arithmetic* reasoning above goes in the
  mirrored `docs/human-documentation/` doc, not into the header.
- Header-only and inline, matching `ParameterConfigs.h`'s stated reason: no owner, no
  initialisation order to reason about.

### Steps

- [x] Create `src/Modulation/EnvelopeCurve.h` with the three functions and the three constants.
- [x] Write `src/Tests/UnitTests/EnvelopeCurveTests.cpp` covering:
  - [x] `apply(0, s) == 0` and `apply(1, s) == 1` exactly, across a sweep of `s`.
  - [x] `apply(t, 0.5f) == t` (linear) within float tolerance, across a sweep of `t`.
  - [x] Monotonicity: a rising sweep of `t` never produces a falling `y`, across a sweep of `s`.
  - [x] `apply(0.5f, s) == 1 - s`.
  - [x] The involution: `apply(t, apply(t, y)) == y` within tolerance.
  - [x] Clamping: out-of-range `shape` and `phase` arguments do not produce NaN or infinity.
- [x] Run `python scripts/run_unit_tests.py --filter EnvelopeCurveTests`.
- [x] Commit.

---

## 5. Chapter 3 — `KnobComponent`, the first rotary control

No rotary control exists anywhere in the plugin — `Graphics/Components/InteractiveSlider/` holds only
the two box sliders. This chapter builds one, and it is **reusable infrastructure, not an AHDSR
part**: every future modulator, effect and mixer strip will want it. It is written to that standard
and lives in the shared `Graphics/` tree, not in `Modulation/`.

**Family placement.** It derives `BaseInteractiveSliderComponent`, joining
`BoxSliderHorizontalComponent` and `BoxSliderVerticalComponent`. That base exists because JUCE
declares `Component` as a plain (non-virtual) base in `Slider`, so a Slider-derived widget cannot
also sit under `BaseComponent` — read that class's own header comment before touching this, the
reason is subtle and already written down.

**One deliberate divergence from its siblings: it binds a parameter directly.**
`BoxSliderVerticalComponent` fixes a 0..1 normalised range and leaves the owner to wire it to a
parameter. `KnobComponent` instead takes `juce::RangedAudioParameter&` in its constructor and owns
the normalised↔parameter conversion, the host gesture calls, and the listener that follows external
changes — the pattern `TextLabelDraggableComponent` already established.

- **Why diverge:** the box sliders predate that pattern. Five knobs on this card alone would each
  need hand-wiring both directions otherwise, and `HarmonicEditor`'s header already records what
  hand-wiring costs: a half-wired binding *appears to work* until the host or a preset moves the
  parameter.
- **Not a retrofit mandate.** Converting the box sliders to match is out of scope here; the divergence
  is recorded in `conventions.md` in Chapter 8 so a future reader finds a stated reason rather than
  an inconsistency.

### Config — `KnobConfig`

Mirrors `BoxSliderVerticalConfig`'s field set and getter style exactly (three `StateColorType` role
keys, outline width, `modulatable`, drag sensitivity, the two fixed-size optionals, the two edge
keys, and a defaulted `operator==` for the round-trip test), plus the rotary-specific fields:

| Field | Purpose |
|---|---|
| `startAngleRadians` / `endAngleRadians` | Where the arc begins and ends. Chosen in this chapter and judged at the §8 gate. |
| `arcThickness` | Stroke width of the value arc. |
| `bipolar` | Fill the arc from the centre rather than from the start. False for all five AHDSR knobs; present because bipolar controls are already specified for the mixer matrix (§6.2 M7). |

`modulatable` is carried for family consistency with `BoxSliderVerticalConfig`, which already has it.
Nothing reads it until the modulation system exists — say that at the field, so a reader does not
hunt for the consumer.

### Interaction — matching the existing controls exactly

- Vertical drag adjusts; `dragSensitivity` is pixels of travel for the full range.
- **Ctrl = finer control, read live** via `ModifierKeys::getCurrentModifiersRealtime()`, so it
  engages and disengages mid-gesture. `conventions.md` calls this out explicitly and names
  `BoxSliderHorizontalComponent` as the reference implementation — copy that, not the general idea.
- Double-click resets to the parameter default.
- The mouse is unbound during a drag, as `TextLabelDraggableComponent` does, so the pointer cannot
  run off a screen edge mid-gesture.
- A click that never moves is a no-op: no host gesture opened, no value change.

### `ConfigKeys` additions

`enum KnobType { AhdsrKnob }` — placed alphabetically between `HeaderType` and `MenuDropdownType`,
per that file's rule 1. Plus `AhdsrKnob_Background`, `AhdsrKnob_Outline`, `AhdsrKnob_ValueDisplay` in
`StateColorType` and `AhdsrKnob_Margin` in `EdgeType`, both alphabetically placed. Rule 3 gives the
naming: the config is the component name with "Config" for "Component", and so is its factory map.

### Settled and corrected while implementing (2026-08-23)

**The chapter's Ctrl instruction pointed at the wrong reference.** It says to copy
`BoxSliderHorizontalComponent`, "not the general idea", because `conventions.md` names it the
working reference implementation for reading modifiers live. **That attribution was inverted.** Both
box sliders read `e.mods` -- the event's own snapshot -- and it is `TextLabelDraggableComponent`
that reads live via `getCurrentModifiersRealtime()`. Its mirrored doc had recorded the truth since
2026-08-08; `conventions.md` was never reconciled with it. Copying the named reference literally
would have shipped the behaviour the convention forbids. `KnobComponent` reads live;
`conventions.md` is corrected; the box sliders are left alone as out of scope, and noted below.

**The inherited `juce::Slider` value is left inert, deliberately.** Deriving
`BaseInteractiveSliderComponent` means inheriting a value this widget must not use, because keeping
it in sync with the parameter would be two copies of one number -- the exact failure the parameter
binding exists to prevent. So `paint()` reads the parameter every time and `mouseDrag()` does not
chain to `juce::Slider::mouseDrag`, which is the only call that would move it. The rejected
alternative was deriving `BaseComponent` instead and avoiding the dead value entirely; family
placement won, since a rotary control belongs beside the other sliders, and the cost is documented
rather than hidden.

**First-draft values, all for the gate to react to:** a 270-degree sweep from `1.2*pi` to `2.8*pi`
(JUCE's own rotary defaults, gap at the bottom so 0 and 1 do not read alike), 1px outline, 3px arc,
44px square, 4px margin, sensitivity 150, unipolar.

**Baseline verified rather than eyeballed.** The screenshot was checked against an independently
computed value before approval: attack's 2 ms default on the skewed range normalises to ~0.183, and
the rendered arc sweeps ~18% of the track.

### Steps

- [x] Create `src/Graphics/Configs/Components/KnobConfig.h`.
- [x] Add `KnobType` and the colour/edge keys to `ConfigKeys.h`, alphabetically placed, each with its
      trailing comment.
- [x] Add the map, getter and setter to `ConfigFactory.h` / `.cpp`, and populate `AhdsrKnob`.
- [x] Create `src/Graphics/Components/InteractiveSlider/KnobComponent.h` / `.cpp`.
- [x] Extend `ConfigFactoryTests` — it round-trips 14 get/set pairs today and must cover the new one.
- [x] Register a `KnobComponent` entry in `ScreenshotTestRunner.cpp` and capture its baseline.
- [x] Run `python scripts/run_unit_tests.py` and `python scripts/run_screenshot_tests.py --details`.
- [x] Run `python scripts/check_comments.py` — `src/` has been at 0 findings since 2026-07-26, so
      anything non-zero here is this chapter's regression.
- [x] Commit.

---

## 6. Chapter 4 — `AhdsrGraphComponent`, the editable graph

The graph is the reason this envelope is worth building rather than reusing a stock ADSR: it edits
the stage boundaries **and** the tension of each curved stage directly, which is the interaction the
developer named from Serum. It derives `BaseComponent` directly (no hover/press family behaviour
needed at the component level — the handles manage their own state), the same way `HarmonicEditor`
does.

### Two view modes, and what actually separates them

Settled 2026-08-23. The difference is **not** merely "fits or doesn't" — it is a trade between
truthful durations and reachable handles:

- **Absolute (the default).** One millisecond-per-pixel scale across the whole envelope, so relative
  durations are honest: a 2 ms attack really is drawn 250× narrower than a 500 ms decay. Cost,
  accepted: very short stages become hard to grab, which is precisely what the zoom is for.
- **Fit (toggled).** Each stage is drawn at its share of the total, with a minimum grab width so
  even a zero-length stage stays reachable. The whole envelope is always in view and every handle
  always grabbable; time is no longer comparable between stages.

**The sustain plateau is a fixed pixel width in both modes**, excluded from the time scale. Sustain
has no duration, so any attempt to give it one on a time axis would be a fiction. The axis is
therefore piecewise: a real millisecond axis on each side of a fixed-width gap. State this in the
component's header — a reader measuring the graph will otherwise think the axis is broken.

**Absolute-mode window behaviour:** the view auto-fits the envelope's total length until the user
zooms manually, after which their zoom is pinned. Wheel over the graph zooms about the cursor;
Ctrl = finer, per the plugin-wide modifier convention (which explicitly notes the refined target
need not be a parameter — a zoom qualifies).

**The mode toggle is a `ButtonIconComponent` and must NOT use the padlock glyph.** `conventions.md`
settles the padlock as a *state-preservation* tool — "preserve this state across a mutating
operation", one icon, one concept, randomize today and preset-load planned. Reusing it for
fit-to-view would give one symbol two unrelated meanings on the same interface. The developer
confirmed on 2026-08-23 that a different icon is correct; pick a frame/fit glyph from Phosphor when
building this chapter, and let the §8 gate rule on the choice.

### Handles

**Four node handles**, each writing the parameters directly:

| Handle | Horizontal drag | Vertical drag |
|---|---|---|
| Attack end (peak) | `ampEnvAttack` | locked |
| Hold end | `ampEnvHold` | locked |
| Decay end (the sustain corner) | `ampEnvDecay` | `ampEnvSustain` |
| Release end | `ampEnvRelease` | locked |

**Three tension handles** at the midpoint of the attack, decay and release segments, vertical drag
only, writing `ampEnv*Tension` through `EnvelopeCurve::shapeForMidpointHeight()`. For the two falling
stages the on-screen height must first be normalised into a 0..1 progression — see Chapter 2.

### The contract that matters most

**The painter calls `EnvelopeCurve::apply()` and nothing else.** It may not approximate the curve
with a Bézier, a polyline through sampled points of some other function, or a JUCE path convenience.
Sampling `apply()` at pixel resolution into a `juce::Path` is correct; reproducing its shape by other
means is not. This is the whole reason Chapter 2 exists as a separate file.

### Settled and found while implementing (2026-08-23)

**Fit-mode horizontal dragging is rate-based** (developer's call). The chapter settled the two modes
but not how a boundary drag behaves in fit mode, where the axis rescales the moment a duration
changes. Absolute mode stays positional -- the handle sits under the pointer. Fit mode converts drag
distance to a duration delta at the stage's own pixels-per-millisecond, measured from the drag's
start. Rejected: positional in both (the handle widens its own stage, which pushes it further from
the pointer, so it chases outward), and making fit view-only for boundaries (the mode a user reaches
for when a stage is too small to grab would be the one that will not let them grab it). A stage at
zero borrows the whole axis's scale, or its rate would be zero and the one stage fit mode exists for
could never be grown.

**Vertical is linear amplitude, not decibels.** The sustain parameter is dB because that is what a
knob should control; the graph converts to gain because a graph is a picture of what the signal does.
So -6 dB sits at half height. The cost, for the gate to judge: the sustain corner's drag is very
non-uniform in dB terms.

**The three per-stage level formulas are one expression**, not three cases:
`startLevel + (endLevel - startLevel) * apply(phase, shape)`. Substituting each stage's own levels
reproduces all three, sign flip included. Its inverse is the falling-stage normalisation the curve
model demands, and it needs a guard only where the two levels genuinely coincide -- a decay into a
0 dB sustain, or a release from silence.

**Fit mode floors first, then shares the remainder.** Allocating proportionally and then clamping
short stages up to the floor overflows the area by exactly what the clamping added. Flooring first
and distributing `available - 4 x floor` makes both guarantees hold at once.

**Painting clips to the border box, not the plotting area** -- found by looking at the first render.
A handle at full level or time zero is centred on the plotting area's edge, so clipping there slices
every one of them in half. That is what the padding band is for.

**Two findings that cost real time, both now in `lessons.md`:**

- **`run_screenshot_tests.py` only writes the `.new.png` when `--details` is passed.** Four rebuilds
  looked like they changed nothing, because the image being inspected was frozen from the first run
  while the code was already correct. What settled it was a `std::cout` probe printing the resolved
  colour at paint time and disagreeing with the decoded PNG -- two sources disagreeing *inside one
  process* is the signature of a stale artefact, not a stale build.
- **The screenshot harness shares one processor across every entry**, so parameter state leaks
  between them. The graph's entry poses a representative envelope (the defaults are degenerate as a
  baseline: sustain at 0 dB makes decay a flat line at full level, and hold is zero-length), so the
  `KnobComponent` entry now restates its own parameter rather than trusting the default.

**Small additive change to a shared component:** `ButtonIconComponent::setIcon()`, so the toggle can
show one glyph per mode. The fit toggle uses Phosphor `frame-corners` / `corners-out` and is
deliberately not the padlock, per the chapter. Codepoints were verified against the font's own cmap
and the upstream mapping rather than guessed -- a wrong one in that range renders a different icon
rather than failing.

**Testing, as the chapter asked:** `absoluteWidths()` and `fitWidths()` were made static and pure so
they could be tested without a mouse, and `AhdsrGraphLayoutTests` covers both plus their degenerate
cases. Hit-testing, the drag writes and the wheel zoom are **manually verified only** -- they need a
live pointer, and the harness captures idle state.

### Steps

- [x] Create `src/Modulation/Ahdsr/AhdsrGraphConfig.h` (co-located with its component, matching
      `HarmonicEditorConfig`'s precedent for a section-specific unit config).
- [x] Add `AhdsrGraphType` plus its colour and edge keys to `ConfigKeys.h`.
- [x] Add the map, getter and setter to `ConfigFactory.h` / `.cpp`, and populate.
- [x] Create `src/Modulation/Ahdsr/AhdsrGraphComponent.h` / `.cpp`: painting, hit-testing, the seven
      handles, both view modes, wheel zoom, and the fit toggle.
- [x] Bind every handle to its parameter with host gesture calls, and listen for external changes so
      knob moves and automation redraw the graph.
- [x] Extend `ConfigFactoryTests`.
- [x] Register an `AhdsrGraphComponent` screenshot entry and capture its baseline.
- [x] Run the unit and screenshot suites, and `check_comments.py`.
- [x] Commit.

**Deliberately not tested by screenshot:** drag behaviour. The screenshot harness captures idle
state only. Handle hit-testing and the parameter writes are worth a unit test if they can be driven
without a live mouse; if not, note it as manually-verified rather than pretending coverage.

---

## 7. Chapter 5 — `AhdsrComponent`, the card

Assembles the pieces into the anchor card and puts it on screen. It extends `PanelComponent` (it
wants a header strip with a title), and composes: one `AhdsrGraphComponent`, five `KnobComponent`s,
five `TextLabelStaticComponent` names, and five `TextLabelDraggableComponent` value readouts.

**Why knob *and* draggable label rather than a self-drawing knob** (settled 2026-08-23): the label
already owns number formatting, drag-to-adjust, double-click-reset and parameter listening. Pairing
reuses all of it instead of reimplementing formatting inside the knob, and it leaves the reader two
ways to set the value — drag the knob for feel, drag the number for precision. Cost, accepted: two
components per parameter, which must agree on the same `juce::RangedAudioParameter`.

Two label variants are needed, since the four times display as milliseconds and sustain displays as
decibels — `AhdsrTextLabelDraggable` and `AhdsrTextLabelDraggable_Sustain`, per `ConfigKeys.h`'s
rule 4 (an underscore marks a key for one specific parameter).

**The protection cue.** §6.1 requires the anchor card to render in the modulator panel's own
chrome colour, so it reads as part of the frame rather than as a removable card. Implement this by
**sharing** `ModulationPanel_OutlineMain` rather than by adding a card-specific outline key that
happens to hold the same colour. `ConfigKeys.h` rule 7 permits sharing a `StateColorType` only where
owners are permanently co-located by design and never expected to diverge — which is exactly what
this cue asserts. A separate key holding a matching colour would silently break the cue the first
time the panel's chrome was re-skinned.

### Layout — graph on top, knob row beneath

**This arrangement is a developer decision, not a default** (2026-08-23). The card's first draft put
the graph on the left with the five knob columns in a row beside it. That was rejected: a horizontal
knob row competing for the same width starves the graph, and the graph is the component the whole
card exists for. Stacking instead gives the graph the card's full width.

```
┌─ AHDSR ────────────────────────────────────────────┐
│  ╭──────────────────────────────────────────────╮  │
│  │                                              │  │
│  │                  graph                       │  │
│  │                                              │  │
│  ╰──────────────────────────────────────────────╯  │
│                                                    │
│    (o)      (o)      (o)      (o)      (o)         │
│  Attack    Hold    Decay   Sustain  Release        │
│   2 ms     0 ms   500 ms    0 dB     50 ms         │
└────────────────────────────────────────────────────┘
```

Each knob column is a `KnobComponent`, a `TextLabelStaticComponent` name and a
`TextLabelDraggableComponent` value readout — so the row is five identical vertical stacks.

**The named fallback, if the gate rejects this:** graph on the left, the five knobs stacked
**vertically** in a single column on the right. It keeps the card shorter, which suits a
`modulatorPanel` that is only ~266 px tall at the reference size. It is *not* built up front — see
Decision 3 for why building both speculatively was rejected.

**Sizes below are a starting point to react to at the §8 gate, not a specification.** The gate exists
precisely because these numbers cannot be settled on paper:

- The card sits inside `modulatorPanel`, which at the 1300×700 reference measures roughly
  **1300 × 266** (`Constants::headerHeight` 28, `Constants::modulatorDividerPercentage` 0.6 — see
  `PluginEditor::resized()`).
- A card of roughly **420 × 240** inside it, with the graph taking about 65 % of the card's height
  and the knob row the remainder.
- Height is the constraint that matters in this arrangement, not width — the panel is short, and a
  graph plus a knob row plus two text rows has to fit inside 266 px. If it does not, that is a gate
  finding, and the vertical-stack fallback is the answer.

Use `BaseComponent::layoutRow()` for the knob row and the equivalent column helper for the top-level
split, rather than manual `setBounds()` arithmetic — it is the single global-downscale application
point, and a component that lays itself out by hand silently opts out of `GlobalScaleManager`.

### Placement in the editor

`modulatorPanel` already exists in `PluginEditor` as an empty `PanelComponent`
(`ConfigKeys::ModulationPanel`), constructed, visible and laid out. The card becomes its first real
child. Per §1's out-of-scope list, this is a **direct placement, not the §4.5 two-tier strip** —
no compact bar, no horizontal scrolling.

### Settled and found while implementing (2026-08-23)

**The card fits, and the chapter was not sure it would.** This section estimated `modulatorPanel` at
roughly 266 px tall and flagged height as the constraint that might force the vertical-stack
fallback. Computed from the constants it is **278** (`700 x (1 - 0.6) - 2`), and the card's 240 px
below a 20 px header strip plus an 8 px gap ends at 268 -- so it fits with 10 px of slack. Tight, but
the fallback was not needed and is not built.

**The chrome cue shares five panel roles and three header roles**, not just the one outline key the
chapter named. Same argument, applied consistently: if the card is meant to look like the panel's own
frame, every role it draws with has to be the panel's, or a re-skin desynchronises the cue. Its
header also carries no close and no minimize button -- there is nothing here to close. Recorded as a
general convention, since any future fixed-in-place element needs the same treatment.

**`getContentTop()` is protected, so the editor cannot ask the panel where its content starts.** The
card is placed by resolving `ModulationHeader`'s height from `ConfigFactory` -- the documented
parent-needs-child's-style-as-layout-input route -- guarded on `hasHeader()`, since `getHeaderKey()`
dereferences an optional. Rejected: widening `getContentTop()` to public, which would have been a
one-word change to a shared base but a real API widening for one caller's convenience.

**The knob row is laid out as a `column`.** `layoutRow()` aligns a fixed-size child on the **cross**
axis only, so a `row` centres a knob vertically and leaves it pinned to the left of its slot -- five
knobs all hugging one side. `Direction::column` makes the horizontal axis the cross axis, which is
the one that needed centring. Non-obvious enough that the reason is written at the call site and in
`lessons.md`.

**Two placement constants were added to `Constants.h`** (`ahdsrCardOffsetX`/`OffsetY`) and are
explicitly placeholders: they position one card by hand, and the two-tier strip will eventually own
where cards sit.

**Known gap, deliberately not closed: the value readouts show no units.** They print `80.0` and
`-12.0` where this chapter's own sketch shows `80 ms` and `-12 dB`. `TextLabelDraggableConfig` has a
decimal-places field but no unit suffix, so adding one touches a shared config and every widget using
it. The tuning fields have the same shape today, where the name label carries the meaning -- which
reads fine for `Attack 80.0` and genuinely ambiguously for `Sustain -12.0`. A gate question.

### Steps

- [x] Create `src/Modulation/Ahdsr/AhdsrConfig.h`, holding child keys for the graph, the knobs and
      both label variants (configs hold child keys — this is what breaks the `ConfigFactory` cycle).
- [x] Add `AhdsrType`, its colour keys and its padding key to `ConfigKeys.h`; share
      `ModulationPanel_OutlineMain` for the chrome cue rather than adding a new outline key.
- [x] Add the map, getter and setter to `ConfigFactory.h` / `.cpp`, and populate.
- [x] Create `src/Modulation/Ahdsr/AhdsrComponent.h` / `.cpp`.
- [x] Build and place it in `PluginEditor`, as a child of `modulatorPanel`.
- [x] Extend `ConfigFactoryTests` (14 pairs → 17 across Chapters 5–7).
- [x] Register an `AhdsrComponent` screenshot entry and capture its baseline.
- [x] Run the unit and screenshot suites, and `check_comments.py`.
- [x] Commit.
- [x] **Proceed to the §8 approval gate — not to Chapter 6.** This is the end of Phase 1.
      *Run 2026-08-23; the verdict and the three reworks it produced are in §8 and §9.*

---

## 8. The approval gate — look and feel, before the audio path

**Stop here.** Phase 1 is finished and nothing has been committed to in the audio engine. This is
the point the whole restructure exists to create: the developer sees the real card, at the real
size, with real drag behaviour, before Chapters 6–7 touch `OvertoneEngine`.

**Why the gate is placed here and not earlier or later** (settled 2026-08-23): earlier — after the
knob or the graph alone — would ask for a verdict on a fragment, and the thing being judged is
whether the *card as a whole* reads correctly inside the modulator panel. Later — after the DSP —
is exactly the failure this restructure removes, because by then the riskiest change in the plan
(the voice-lifetime rework of Chapter 7) is already done and a layout rethink costs a rebase through
it.

### What is being judged

- **Proportions at the reference size.** The card at 1300×700, inside a `modulatorPanel` that is
  1300 × **278** (measured from the constants, not the 266 this section first estimated). Does
  the graph get enough room? Does the knob row read as one group?
- **Handle reachability.** Can all seven handles be grabbed comfortably in absolute mode, and does
  the fit toggle actually rescue the cases where they cannot? This is the question a screenshot
  cannot answer and the reason Phase 1 is interactive rather than static.
- **Drag feel.** Knob sensitivity, Ctrl-fine behaviour, whether dragging a tension handle feels
  proportionate to the curve it produces.
- **The protection cue.** Does rendering in `ModulationPanel_OutlineMain` actually read as "part of
  the frame, not a removable card", or does it just look unfinished?

### Steps

- [x] Run `python scripts/run_screenshot_tests.py --details` and confirm the three new baselines are
      current.
- [x] Build the standalone (`python scripts/launch_standalone_debug.py`) and hand it to the
      developer.
- [x] **Developer verdict, 2026-08-23: *rework a component*, layout approved.**
  - [x] The **graph-above-knob-row arrangement is approved** and the card's height is approved.
        The graph-left / knobs-stacked-vertically fallback is therefore **dead** — do not revisit it.
  - [x] Three component reworks came back, written up as §9. In the developer's framing: the sustain
        plateau is too narrow, the modulator panel should be a fixed-height dock with the global
        AHDSR headerless inside it, and the fit toggle should become a fit *action* over a
        zoom-by-default axis.
  - [ ] More interface tweaks are expected after §9 lands. The gate is therefore **not closed** —
        it reopens once the dock exists.
- [x] Record the verdict, and any layout numbers that changed — done here and in §9 rather than in
      Chapter 5, so the reasoning that produced the original design stays readable beside the
      reasoning that changed it.

---

## 9. Gate revisions — three reworks before Phase 2 (developer's findings, 2026-08-23)

The §8 gate was run and **the card passed in substance** — the arrangement, the graph and the knob
columns are what was wanted. Three things came back, and all three are recorded here as their own
chapters rather than as edits to Chapters 4 and 5, so the reasoning that produced the original
design stays readable next to the reasoning that changed it.

Two of them concern the same surface but are kept separate because the developer raised them
separately, and because 5.1 is a one-number change that can land on its own. **5.1 alone does not fix
the complaint that produced it** — see its own note.

Do these before Chapter 6. The audio path stays untouched throughout: every chapter here is Phase 1
work, so both null-test suites must still render bit-identical when they are done.

---

### Chapter 5.1 — The sustain plateau is too narrow

**The developer's words:** *"the sustain area is too small, I'd like to double its width at least,
because it is the most important part of the sound."*

That reasoning is the load-bearing part and is not a matter of taste: sustain is where a held note
actually lives, so the segment representing it should not be the smallest thing on the graph. Every
other stage is a transition; this one is the sound.

- **Change:** `AhdsrGraphConfig`'s `sustainPlateauWidth`, `40` → **`80`** at minimum. It is a single
  authored value in `ConfigFactory`'s `AhdsrGraph` entry; nothing computes from it.
- **Why a fixed pixel width is still right.** Sustain has no duration, so it cannot take a share of a
  time axis without inventing one. Widening the fixed block is the whole available lever, and that is
  by design rather than a limitation to work around.

**This does not on its own fix the second half of the complaint** — see 5.2. Doubling the plateau
makes it 80 px of a ~400 px graph, but as long as the time axis auto-fits, the four time stages still
stretch to fill everything left over no matter how short they are.

#### Steps

- [x] Change `sustainPlateauWidth` to `80` in `ConfigFactory`'s `AhdsrGraph` entry.
- [x] Re-approve the `AhdsrGraphComponent::AhdsrGraph` and `AhdsrComponent::Ahdsr` baselines.
- [x] Commit.

---

### Chapter 5.2 — Zoom by default, and the fit button becomes an action

**The developer's words, on the bug:** *"if I set attack, hold, decay and release very low, the
sustain still takes up just a little part of the graph, even though the other 4 stages are 0.1ms
each, they look like they take up the most amount of time in the graph."*

**The developer's words, on the fix:** *"I don't like the current lock mechanism, I think we should
change the default to zoom instead of fit, and use the currently created button as an action instead
of a toggle. This action will just set the zoom so the envelope fits the graph exactly."*

**These are the same problem, and that connection is why this chapter exists.** The graph currently
auto-fits: with no pinned zoom, `effectiveMsPerPixel()` derives a scale on every repaint that makes
the envelope exactly fill the width. So four 0.1 ms stages are *magnified* until they span the whole
time axis. The absolute mode that was supposed to make short stages look short does the opposite by
default, because auto-fit normalises absolute duration away entirely.

Making an authored zoom the default is what fixes it: at a fixed scale, 0.4 ms of total envelope
occupies a fraction of a pixel and the 80 px plateau dominates, which is the truthful picture. The
fit behaviour does not disappear — it stops being automatic and becomes something the user asks for.

**What this deletes.** The two-mode system goes entirely: `ViewMode`, `fitWidths()`, and
`AhdsrGraphConfig::minStageWidth`. Fit stops being a *mode* and becomes a *moment*. That is a real
simplification — one axis model instead of two, and with it the whole rate-vs-positional drag split
of Chapter 4, since there is no longer a mode whose axis rescales under the pointer. **Horizontal
dragging becomes positional everywhere.**

**What replaces the scale field.** `std::optional<float> msPerPixel` becomes a plain
`float visibleMs`, and the scale is derived as `visibleMs / timeWidthPx` wherever it is needed.

- **Why store a time span rather than a ms-per-pixel:** ms-per-pixel depends on the widget's width,
  so a stored one silently changes meaning when the card is resized. A visible time span does not.
  Same reasoning as `ampEnvTimeCentreMs` — state the musical fact, not its arithmetic consequence.
- **The default** is a new `AhdsrGraphConfig` field, `defaultVisibleMs`, suggested **`2000.0f`**. A
  first draft: long enough that an ordinary envelope does not fill the graph, short enough that one
  is not a sliver. Judge it in place.
- **Zooming** multiplies `visibleMs` by the step ratio instead of the old scale, and still anchors
  the time under the pointer.

**The fit action.** Sets `visibleMs` to the envelope's own total (`attack + hold + decay + release`,
floored at a small positive value so a zero-length envelope cannot divide by zero) and resets
`viewStartMs` to 0. One shot; nothing is toggled and nothing is remembered.

**Consequence to accept knowingly, and the reason the action matters.** At the default zoom, four
0.1 ms stages sit within a fraction of a pixel of each other, so their handles overlap and
`handleAt()`'s nearest-wins-ties-to-the-earlier rule will always return `AttackEnd`. The other three
become ungrabbable *until the fit action is pressed*, which rescales them apart. That is exactly the
job fit mode used to do continuously, now done on request — so the action is not a convenience, it is
what keeps a very short envelope editable at all.

**The button.** Stays a `ButtonIconComponent` with the Phosphor `frame-corners` glyph, permanently —
an action has one meaning, so there is no second glyph and no swap. Consequently
**`ButtonIconComponent::setIcon()` becomes unused and should be removed** in this chapter: it was
added on 2026-08-23 for the toggle this chapter deletes, and an unused public setter on a shared
component invites use that nothing exercises. Re-adding it later is three lines.

#### Steps

- [x] Add `defaultVisibleMs` to `AhdsrGraphConfig`; remove `minStageWidth`. Update its
      `ConfigFactory` entry and the `ConfigFactoryTests` round-trip, which names every field.
- [x] In `AhdsrGraphComponent`: delete `ViewMode`, `viewMode` and `fitWidths()`; replace
      `std::optional<float> msPerPixel` with `float visibleMs`.
- [x] Rewrite `effectiveMsPerPixel()` as `visibleMs / timeWidthPx`, and `mouseWheelMove()` to scale
      `visibleMs`.
- [x] Simplify `dragBoundaryHorizontally()` to the positional branch only, and delete
      `dragStartStageWidth` and the fit-mode rate reasoning with it.
- [x] Repoint the toggle's `onClick` to the fit action; drop the glyph swap.
- [x] Remove `ButtonIconComponent::setIcon()`.
- [x] Update `AhdsrGraphLayoutTests` — `fitWidths()`'s four cases go; add one asserting the fit
      action's span equals the envelope's total, and one asserting a 0.1 ms envelope at the default
      zoom really is drawn narrower than the plateau, since that is the bug this chapter fixes.
- [x] Re-approve both screenshot baselines.
- [x] Update `AhdsrGraphComponent.md`, `AhdsrGraphConfig.md`, `glossary.md`'s **fit mode** entry
      (which describes a mode that will no longer exist), and `structure.md`'s graph line.
- [x] Commit.

**Three things went beyond the steps as written, all settled during implementation:**

- **`dragStartTimes` was deleted too**, unlisted above. It existed only so a mid-drag rescale could
  not feed back into the drag, which is the rate-based branch's problem; with that branch gone it had
  no reader. Leaving it would have been an unused member with a comment describing behaviour that no
  longer exists.
- **`toggleButtonKey`/`toggleButtonSize` were renamed to `fitButtonKey`/`fitButtonSize`**, and
  `viewModeButton` to `fitButton` (developer's call when asked). A config field describing a control
  as something it is not is exactly the staleness that outlives whoever knows better. `ConfigKeys`'
  own `AhdsrGraphButtonIcon` was already generic and did not move.
- **Two pure statics were added rather than one method**: `msPerPixelFor(visibleMs, timeWidthPx)` and
  `fitVisibleMs(times)`. The plan's two new test cases both need to exercise logic that would
  otherwise live inside a live component, and the file's existing precedent — `absoluteWidths()` is
  static "precisely so a suite could exist" — says to make it testable rather than to test it
  through a mouse.

**`defaultVisibleMs` was confirmed at 2000 ms by eye**, per this chapter's "judge it in place". At
that span the posed baseline envelope (570 ms) fills roughly the left 43% of the graph. 1000 ms
(~68%) and 4000 ms (~31%) were put beside it; 2000 was kept.

---

### Chapter 5.3 — The modulator panel becomes a fixed-height dock

**The developer's words:** *"we have space below the card that is currently not used... make the
modulation panel have a fixed height, which it currently does not have, this means we will not have
to worry about resizing issues with the modulators later."*

The load-bearing reason is the second half: **a fixed-height modulator area removes a whole class of
future problem** rather than just tidying today's layout. Modulator cards are already fixed size, so
fixing the container too means the two never have to negotiate.

**Why the anchor AHDSR is shaped differently from every other modulator**, in the developer's own
framing: it is the only *global* one. Three consequences follow, and they are the chapter.

**1. It needs no header.** Every other modulator card will carry one; this one is fixed in place,
cannot be removed, reordered or closed, and is always in the same spot — so a title strip labels
something that cannot be confused with anything else. Remove the header from `AhdsrPanel` (its
`PanelConfig` header key becomes `std::nullopt`) and delete the now-unused `AhdsrHeader` `HeaderType`
key and its `ConfigFactory` entry.

- **Keep the card at 240 px.** The developer explicitly likes the current height. Dropping the header
  therefore gives that 20 px back to the graph and the knob row rather than shrinking the card.
- The chrome-colour protection cue of Chapter 5 **stays** — it is now carried by the panel body
  alone, which is if anything a stronger version of the same idea.

**2. It is docked, not placed.** It sits in the modulator panel's own brighter area
(`ModulationPanel_Background` is `Background_3`, `#2E3539` — already the brightest of the three
greys, so "the brighter grey area" is the panel itself).

**3. The rest of the panel is a darker rack for everything else.** To the right of the docked AHDSR,
a darker panel is where the other modulators will spawn. `Background_1` (`#1E2327`) is the
established content-panel grey and reads clearly darker than `Background_3`.

**The layout to build:**

```
+- modulatorPanel -- FIXED height, Background_3 -----------------------------+
|  assignment strip  (empty for now; header height + 5..10 px)               |
|  +--------------------+  +-----------------------------------------------+ |
|  |  anchor AHDSR      |  |  modulator rack -- Background_1, darker       | |
|  |  docked, no header |  |  where every other modulator spawns           | |
|  |  420 x 240         |  |  (empty placeholder for now)                  | |
|  +--------------------+  +-----------------------------------------------+ |
+----------------------------------------------------------------------------+
```

- **The assignment strip is laid out but left empty.** It is reserved for the secondary modulation
  add-bar. Height: the modulation header's current 20 px plus 5–10 px — author
  `Constants::modulatorAssignBarHeight = 28` and expect to revisit it when the bar is real.
- **The rack is laid out but left empty too** — a `PanelComponent` with a new `ModulatorRackPanel`
  key, filling the width to the right of the card. Nothing spawns into it yet.

**The fixed height, and what it costs.** `ModulationPanel`'s `PanelConfig` currently passes
`std::nullopt` for both axes. Give it a fixed height — **280 px**, which is what `700 × (1 − 0.6) − 2`
already resolves to at the 1300×700 reference, so nothing moves on day one.

- **`PluginEditor::resized()` has to change with it.** It currently derives *both* the tab panels and
  the modulator panel from `Constants::modulatorDividerPercentage`. Once the modulator panel is
  fixed, the tab panels take the remainder instead: `height − headerHeight − modulatorPanelHeight`.
  State the constant as `Constants::modulatorPanelHeight`, and **check whether
  `modulatorDividerPercentage` still has a caller** — if not, delete it rather than leaving a
  constant nobody honours.
- **The window can be resized shorter than the modulator panel.** `Constants::minHeight` must be at
  least `headerHeight + modulatorPanelHeight + a usable tab area`; verify it is, and raise it if not.
  This is the one way the fixed height can actually break something.

#### Steps

- [x] Add `Constants::modulatorPanelHeight` (**300**, not 280 — see below) and
      `Constants::modulatorAssignBarHeight` (28); check `minHeight` still leaves a usable tab area
      and raise it if not. **It did not** — `minHeight` is now derived, and rose 350 → 528.
- [x] Give `ModulationPanel`'s `PanelConfig` its fixed height (**not done, deliberately** — see
      below); rework `PluginEditor::resized()` to derive the tab panels from the remainder. Delete
      `modulatorDividerPercentage` if it has no remaining caller. **It had none; deleted.**
- [x] Add a `ModulatorRackPanel` `PanelType` with `Background_1` and its four other colour roles;
      build it in `PluginEditor` as a child of `modulatorPanel`.
- [x] Lay out the three zones inside `modulatorPanel`: assignment strip on top, docked card left,
      rack right. **Split into its own `layoutModulatorDock()` rather than inlined in `resized()`.**
- [x] Remove `AhdsrPanel`'s header; delete the `AhdsrHeader` key and its entry. Confirm the card
      still reports 240 px and the graph absorbs the freed space. **Both confirmed by the baseline;
      no code change was needed for the absorption, since `resized()` already starts from
      `getContentTop()` and a headerless `PanelConfig` makes that 0.**
- [x] Re-approve `AhdsrComponent::Ahdsr` and any panel baselines the colour or size changes move.
      **Only `Ahdsr` moved. A new `PanelComponent::ModulatorRackPanel` baseline was added.**
- [x] Run all three suites, including **the null tests** — none of this touches audio, so
      bit-identical is the expected result and anything else is a real finding. **Bit-identical.**
- [x] Update `structure.md`, `conventions.md` (the docked-global-modulator shape is a new rule),
      `AhdsrComponent.md`, `AhdsrConfig.md`, and `PluginEditor`'s own doc. **Also `Constants.md`,
      which held two now-wrong entries, and `lessons.md`.**
- [x] Commit.

#### What this chapter found, and what changed because of it

**`PluginEditor::resized()` was already wrong, and the plan's own arithmetic inherited the error.**
This chapter's text above claims the modulator panel is `700 × (1 − 0.6) − 2 ≈ 280` today, so a fixed
280 "moves nothing on day one". Both halves are false. The code multiplies `bounds.getHeight()` — the
editor height *after* the 28 px tab row and a 1 px trim, so **671** — making the real height **266**.
Worse, that same number is computed as a *height* and then used as the panel's absolute *Y* without
adding `headerHeight`, so at the reference size the tab panels occupied 28–430 and the modulator panel
404–670: a **26 px overlap** and a **30 px dead strip** along the bottom of the window. The card's
bottom 2 px were being clipped too (20 + 8 + 240 = 268 against a 266 px panel).

**Nothing could have caught any of it.** Every screenshot entry renders one component in isolation, so
`resized()`'s own region arithmetic is exercised by no test whatsoever. It was found by hand-checking
the numbers before starting, not by anything failing.

**Decisions taken because of it, both the developer's:**

- **Fix the Y as part of this chapter**, so the two regions tile the editor exactly rather than
  carrying the overlap forward into a fixed-height layout.
- **`modulatorPanelHeight` is 300, not 266 or 280.** The first answer given was 266 — on my arithmetic,
  which had left out `ModulationPanel`'s own 20 px header strip. Corrected, the dock's stack is
  20 + 28 + 8 + 240 = **296**, so 266 would have clipped the card by 25 px and 280 by 11. 300 fits it
  with 4 px spare and keeps the card at the 240 px the developer asked to preserve.

**`ModulationPanel`'s `PanelConfig` did *not* get a fixed height, against the step as written.** The
step and the chapter's prose conflict: they ask for the height to live *both* on the config and as
`Constants::modulatorPanelHeight`, which is two copies of one number. `Constants` owns it, because
`Constants::minHeight` is now derived from it at compile time and a config read from a runtime
singleton cannot feed a `constexpr`. A fixed height on the config would also have been **inert** —
`PluginEditor` positions this panel by hand rather than through `layoutRow()`.

**A new unit suite came out of this: `ModulatorDockLayoutTests`.** It asserts the arithmetic *between
the authored numbers* — the stack fits `modulatorPanelHeight`, the rack keeps a positive width at
`minWidth`, `minHeight` leaves `minTabAreaHeight`, the generator still has height there, and the dock
plus tab area tile the editor exactly at three sizes. All of it is decidable from constants and configs
alone, so it needs no component, processor or message thread. It was checked by temporarily setting
`modulatorPanelHeight` back to 266, which fails it with `dock stack 296px exceeds
modulatorPanelHeight 266px` — the guard bites rather than passing vacuously.

**Still unverified: the dock's appearance in a running plugin.** The screenshot harness renders
components in isolation, so the reworked editor layout has no baseline of any kind. It needs a look in
the standalone build or the host.

---

### Chapter 5.4 — Zoom anchoring, Shift+wheel pan, and a bigger fit button

Raised after 5.3 landed, while looking at the finished dock. Not one of the three reworks the gate
originally produced, but the same kind of thing, so it lives here rather than starting a new plan.

**The developer's words:** *"we need to fix the zooming logic, I would like to make it so that it
always zooms into the start of the graph, so the attack stage always stays visible, this will be the
default behavior if the attack stage is in view, because we will also allow the user to scroll the
graph holding shift. if they have scrolled the graph so the attack stage is not visible the scrolling
will instead work like it does now... then I want to make the "fit zoom" button to be 1.5 times
bigger, and we can move it a bit closer into the corner."*

**The load-bearing observation is which stage a pointer-anchored zoom destroys.** Attack is drawn
first, at the left edge, so zooming in with the cursor anywhere to its right pushes it off-screen —
and it is the stage a user is most often looking at while editing. A zoom that hides the thing being
worked on is the wrong default however correct its arithmetic. Chapter 5.2 introduced this by making
the pointer the only anchor; it is a consequence of that chapter rather than a pre-existing bug.

**The predicate was the one real decision, and it is `viewStartMs <= 0`.** "Some of the attack is on
screen" (`viewStartMs < attackMs`) reads closer to the words above and was rejected: honouring it
requires *moving* `viewStartMs` back to zero, so a zoom after a partial scroll would jump the view
sideways before zooming. The rule chosen instead is that **a zoom never moves the view unexpectedly**
— it either holds the origin or holds the pointer, decided only by where the view already is. A third
option, "the whole attack stage is visible", was rejected for the same reason plus one more: zooming
out far enough would silently flip you back into anchored mode.

**Shift+wheel is not a separate feature; the anchoring rule requires it.** Holding the origin is only
tolerable if there is a deliberate way to *leave* the origin. Step is a new
`AhdsrGraphConfig::panStepFraction` (0.1) of the visible span rather than a millisecond count, so one
notch moves the same visible distance at every zoom — the same argument that makes `zoomStepRatio` a
multiplier. Wheel-up scrolls toward earlier times; clamped at zero, unbounded above.

**Two things verified rather than assumed:**

- **Shift+wheel arrives as `deltaY`, not `deltaX`.** Checked in the pinned JUCE source
  (`juce_Windowing_windows.cpp`, `doMouseWheel()`): the Windows peer maps `WM_MOUSEWHEEL` to `deltaY`
  and only the separate `WM_MOUSEHWHEEL` to `deltaX`, so a shifted wheel on an ordinary mouse is
  still a vertical delta. Shift is a mode flag here, not an axis — reading `deltaX` would have built
  a control that silently does nothing on the platform this targets.
- **`conventions.md` reserves Shift for modulation-related interactions**, which this appears to
  break and does not. The reservation is scoped to Shift on a *parameter control*; Shift+wheel on a
  pannable surface is the OS-wide horizontal-scroll gesture. Recorded as a scoping rather than an
  exception, citing the Ctrl+click-vs-Ctrl+drag non-collision that section already carries. **Worth
  the developer's confirmation** when the modulation system is actually designed and the reserved
  meaning stops being TBD.

**The button:** 18 px → 27 px, and positioned against the border box rather than the plotting area,
so only its own 3 px margin holds it off the frame. The padding band exists to keep a handle at time
zero or full level from being clipped in half, and the button is not a handle.

#### Steps

- [x] Add `panStepFraction` to `AhdsrGraphConfig`; update its `ConfigFactory` entry (and
      `fitButtonSize` 18 → 27) and the `ConfigFactoryTests` round-trip, which names every field.
- [x] Branch `mouseWheelMove()` on a live Shift read: pan by `panStepFraction` of the visible span,
      clamped at zero.
- [x] Anchor the zoom at time zero when `viewStartMs <= 0`, and at the pointer otherwise.
- [x] Move the fit button to the border box's top-right corner.
- [x] Re-approve both screenshot baselines.
- [x] Update `AhdsrGraphComponent.md`, `AhdsrGraphConfig.md`, `conventions.md` (the Shift scoping),
      `glossary.md`, `structure.md` and `lessons.md`.
- [x] Commit.

**Not unit-tested, consistent with what the file already documents.** The wheel handler needs a live
pointer, so it joins hit-testing and the drag-to-parameter writes as manually verified only. The two
new behaviours are each a one-line predicate; extracting them into pure statics purely to test them
was judged over-engineering, unlike `msPerPixelFor()`/`fitVisibleMs()`, which carry real arithmetic.

**Still needs a look in a running plugin** — the same caveat as 5.3, and now with two gestures the
screenshot harness cannot exercise at all.

---

### Chapter 5.5 — A scrollbar for the graph's time axis

**The developer's words:** *"it seems there is exactly enough space between where the graph renders
and the space below it for a scroll bar, let's include that."*

They were right that the space is there, and measuring it changed how it gets used. The clear band
between the graph's outline and the knob tops is **4 px** — enough to draw a bar in, nowhere near
enough to grab one in, and a taller component placed there would have overlapped the knobs and
stolen presses from their top edge. What made it work is that the knob is a **fixed 44 px in a 58 px
slot**: taking a 10 px strip from the *column* area rather than the graph spends slack that was doing
nothing. `10 + 48 + 14 + 18` is exactly the 90 px below the graph. The graph kept its full plotting
height and the knobs moved down about 10 px. Lowering `graphHeightRatio` was the rejected
alternative — it would have cost the graph real height to solve a problem the knob row could pay for.

**Three decisions, all the developer's:**

- **The track's extent is the envelope's total, stretched to `viewStart + visibleMs` when the view
  has gone past it.** A fixed extent is a tidier bar but has to drag the view back inside itself
  when a stage is shortened, yanking the picture out from under someone zoomed in on the release
  tail. This way the view only ever moves when the user moves it. It also settles the "nothing
  bounds the pan" question left open by 5.4 — deliberately, in favour of leaving it unbounded.
- **The bar lives in the gap as a child of the card**, not inside the graph's frame. Costs a small
  published view API on the graph; keeps the plotting area intact.
- **Draggable with a grab band taller than the drawn bar**, the same drawn-vs-grabbable split
  `grabRadius` already makes for the graph's handles.

**Built as a general widget rather than an AHDSR-specific one**, per the standing preference for the
extensible option on a narrow-vs-growth-room fork. `ScrollBarHorizontalComponent` knows nothing about
envelopes: it is told `(start, visible, extent)` in whatever units the caller uses and reports back a
new start. **`juce::Viewport`'s own scrollbars genuinely cannot serve this** — they move a real child
inside a clipping window, and a zoomable graph has no child to move.

**The graph publishes its view; the card wires the two together, one direction each.**
`graph->onViewChanged` → `scrollBar->setView()`, and `scrollBar->onViewStartChanged` →
`graph->setViewStart()`. Both `setView()` and `setViewStart()` are deliberately **silent**, which is
simpler than a re-entrancy guard and checkable by reading two functions.

#### Steps

- [x] Add `ScrollBarHorizontalConfig` (new `ConfigFactory` family, twentieth) plus its `ConfigKeys`
      entries and two colour roles; add its `ConfigFactoryTests` round-trip.
- [x] Add `ScrollBarHorizontalComponent`, with `thumbFor()` extracted as a pure static.
- [x] Publish the graph's view: `ViewRange`, `getViewRange()`, `setViewStart()`, `onViewChanged`.
- [x] Add `scrollBarKey`/`scrollBarHeight` to `AhdsrConfig`; reserve the strip in
      `AhdsrComponent::resized()` and wire the two callbacks.
- [x] Add `ScrollBarHorizontalTests` and a posed screenshot entry; re-approve the card's baseline.
- [x] Write both mirrored docs, and update `AhdsrComponent.md`, `AhdsrGraphComponent.md`,
      `AhdsrConfig.md`, `glossary.md`, `structure.md`, `lessons.md`.
- [x] Commit.

**The screenshot entry is posed part-scrolled, for the same reason the graph's is.** At the card's
default view the window covers the whole extent, so the thumb fills the track and a regression in
either its width or its position would render identically to a correct one. The dedicated entry sets
a quarter-width thumb a fifth of the way along, which pins both.

**`thumbFor()` is static because of one specific bug.** A thumb's left edge can only travel
`track width − thumb width`, so scaling its position by the *track's* width overshoots the right edge
by exactly one thumb width. It looks almost right at small thumb widths, and a partly-scrolled
baseline does not necessarily show it — only scrolling fully to the end does, which is what the suite
asserts.

**Found while measuring, not fixed:** `AhdsrConfig`'s own `paddingKey` (`AhdsrCard_Padding`, 6 px all
round) is **never read**. `AhdsrComponent` does not override `getPaddingKey()`, so `PanelComponent`'s
forwarding wins and the card actually uses `Panel_Padding` — 3 px top, zero elsewhere. That is why the
graph runs edge-to-edge. Left alone because honouring the intended padding would move every child and
is a look change needing a decision, not a patch. Recorded in `AhdsrComponent.md` and `lessons.md`.

---

### Deliberately still open after these three

The developer expects to return with more interface tweaks once the dock exists. These were raised at
the gate and are **not** scheduled by the chapters above:

- **The value readouts show no units** (`80.0`, not `80 ms`) — needs a unit field on
  `TextLabelDraggableConfig`, which is shared with the tuning fields.
- **`KnobComponent` ignores the mouse wheel**, where the box sliders do not.
- **[FIXED at the parameter level, 2026-08-23.]** The sustain range is now skewed so half the control
  lands on -6 dB — half the perceived volume — instead of -30 dB. Measured, -2..-4 dB went from 3.3%
  of the control's travel to 16.5%, while -30..-40 dB went from 16.7% to 1.0%, which inverts the
  backwards distribution the developer identified. Costs precision below about -25 dB, knowingly. This
  does **not** close the graph-drag half of the issue below, which is about the graph's *vertical axis*
  being linear amplitude rather than about the parameter's range.
- **The sustain corner's vertical drag is non-uniform in dB**, a consequence of the
  linear-amplitude vertical axis.

---

# Phase 2 — The audio path

Only now does the envelope become audible. Chapter 6 is a self-contained, unit-tested state machine;
Chapter 7 is the riskiest change in the plan and the one to slow down on.

## 10. Chapter 6 — `AhdsrEnvelope`, the DSP

A plain per-voice state machine with no knowledge of parameters, the registry, or JUCE beyond basic
types. It is deliberately ignorant: the engine hands it a settings struct and asks for the next
sample. That keeps it unit-testable without a processor, and it is what will let the same class
serve the generic AHDSR modulators of §22.6 later without being unpicked from the amp path.

**Determinism is a hard requirement, not a nicety.** §21 requires the anchor AHDSR to be
deterministic so modulated renders reproduce under null-testing. Nothing here may read a clock, a
random source, or any global state; the same inputs must always produce the same sample sequence.

### Interface

```cpp
class AhdsrEnvelope
{
public:
    enum class Stage { Idle, Attack, Hold, Decay, Sustain, Release };

    /**
        One block's worth of envelope settings, resolved from parameters by the caller.

        Passed per call rather than stored so a parameter change is picked up without a setter,
        and so this class holds no parameter state that could go stale. Times are milliseconds,
        sustainGain is a LINEAR 0..1 gain (the dB conversion belongs to the caller), and the three
        shapes are EnvelopeCurve values.
    */
    struct Settings
    {
        float attackMs = 2.0f;
        float holdMs = 0.0f;
        float decayMs = 500.0f;
        float sustainGain = 1.0f;
        float releaseMs = 50.0f;
        float attackShape = EnvelopeCurve::linear;
        float decayShape = EnvelopeCurve::linear;
        float releaseShape = EnvelopeCurve::linear;
    };

    void prepare(double sampleRate);
    void reset();                                  // straight to Idle at level 0, no release
    void noteOn();                                 // restarts at Attack from level 0
    void noteOff();                                // enters Release from the CURRENT level
    float nextSample(const Settings& settings);    // advances one sample, returns a 0..1 gain

    [[nodiscard]] bool  isActive() const;          // false only in Idle
    [[nodiscard]] Stage getStage() const;
    [[nodiscard]] float getLevel() const;          // a peek; does NOT advance
private:
    // ...
};
```

**Why `Settings` is passed rather than stored.** The parameters are global (one amp envelope for the
whole plugin) while the envelope instances are per-voice. Storing them would mean 32 copies of the
same eight numbers kept in sync. The engine instead builds **one `Settings` per block** and passes
the same const reference to every voice — eight atomic loads per block, not eight per voice per
sample.

### Behaviour that must be right

- **Release starts from the current level, always.** Releasing during attack, hold or decay must not
  jump the output. `noteOff()` captures `releaseStartLevel = level` and the release stage scales the
  curve from there.
- **A change of stage time mid-stage retimes smoothly.** Stage position is a phase in `[0,1]` with a
  per-sample increment of `1 / (ms · sampleRate / 1000)`; if the time parameter moves, the increment
  moves and the phase continues from where it is. No discontinuity.
- **A zero-length stage is skipped, not divided by.** `holdMs` can legitimately be 0. Guard the
  increment: a stage whose sample count is ≤ 0 completes immediately.
- **`isActive()` is false only in `Idle`** — this is what the engine uses to free a voice, so it must
  not return false during release.
- **Allocation-free.** Every path is called from the audio thread. This is asserted, not assumed —
  the test below uses the existing `AllocationCounter`.

### Conventions that apply

- `docs/conventions.md` → "Code comments" → six contract dimensions: this header must state
  **threading/RT** (audio-thread, allocation-free), **call-order** (`prepare()` before anything
  else), and **units** (ms, linear gain, `EnvelopeCurve` shapes). Do not fill in dimensions that do
  not apply.
- `nextSample()` is a mutating call, not a peek — say so at the declaration, the way
  `OvertoneEngine::readSample()` already does.

### Steps

- [x] Create `src/Modulation/Ahdsr/AhdsrEnvelope.h` / `.cpp`.
- [x] Write `src/Tests/UnitTests/AhdsrEnvelopeTests.cpp` covering:
  - [x] Stage sequence: `noteOn()` → Attack → Hold → Decay → Sustain, holding at Sustain
        indefinitely without a note-off.
  - [x] The level reaches exactly 1.0 at the end of attack, and exactly `sustainGain` at the end of
        decay.
  - [x] Stage durations match the requested milliseconds at 44100 Hz and at 96000 Hz, within one
        sample.
  - [x] `holdMs == 0` skips Hold with no discontinuity and no NaN. **Amended — see below: it costs
        exactly one sample rather than none, and the test pins that number.**
  - [x] `noteOff()` mid-attack begins release from the current level, not from 1.0.
  - [x] `isActive()` stays true throughout release and goes false exactly at Idle.
  - [x] Determinism: two instances given identical inputs produce byte-identical output.
  - [x] `nextSample()` allocates nothing, via `AllocationCounter`.
  - [x] *(added)* Every stage at zero length still reaches Sustain without spinning or a NaN.
  - [x] *(added)* `reset()` returns to Idle at zero immediately, with no release.
- [x] Run `python scripts/run_unit_tests.py --filter AhdsrEnvelope`. (The plan's `--filter
      AhdsrEnvelopeTests` does not match: the flag takes the `juce::UnitTest` **name**,
      `AhdsrEnvelope`, not the class name.)
- [x] Commit.

#### The one real decision, and its rejected alternative

**"A zero-length stage is skipped" turned out to be under-specified**, and the two readings differ
audibly at the boundaries. Either:

- **(a) a transition emits the stage's exact end level** — 1.0 ending attack, `sustainGain` ending
  decay — which costs a zero-length stage exactly **one sample** and puts every later stage one
  sample late; or
- **(b) transitions loop inside one `nextSample()` call**, so a zero-length stage costs nothing and
  the timing is exact — but the boundary level is then **never emitted at all**, and attack never
  outputs exactly 1.0.

**Chose (a).** "Hold costs one sample" is a better property to live with than "attack never reaches
1.0", and it stays inside the one-sample tolerance the stage timings are specified to. The sample is
emitted at 1.0, the level Hold both begins and ends on, so it is continuous with the samples either
side of it. This is stated as a contract on `nextSample()` rather than left as an implementation
detail, because a caller counting samples would otherwise be surprised by it. `holdMs == 0` is the
**registered default**, so this is an ordinary path and not an edge case.

**`phaseIncrement()` returns a value greater than 1 for a stage shorter than one sample.** That is
what completes a zero-length stage on its first call, with no special-case branch at any use site
and no divide by zero. Static and pure so the zero and sub-sample cases are directly exercisable.

**Both guards were checked for bite, not just for green.** Breaking `noteOff()` to release from 1.0
instead of the current level fails with `release jumped up: 0.999546 from 0.249883` — the exact
defect the case exists for.

**Nothing is wired to the audio path yet, which is Chapter 6's whole point.** Both null suites still
render bit-identical, and that is the evidence the seam was not opened early rather than an
assertion of it.

---

## 11. Chapter 7 — Engine hookup, and the voice-lifetime change

**This is the riskiest chapter in the plan** and the one to slow down on. It does two things: it adds
the VCA seam, and it changes what it means for a voice to be finished.

### The seam

One `AhdsrEnvelope` per `ActiveNote`. `readSample()` multiplies each voice's harmonic sum by that
voice's envelope value. Keep it to **one named, commented multiplication point** — Decision 2 above
is a knowing, temporary violation of §6.1, so it must be trivially findable and trivially deletable
when the modulation router arrives. Do not thread envelope reads through the harmonic loop.

`Settings` is built **once per `processBlock()`** from the eight cached atomics (resolved by name in
the constructor, exactly as the tuning and harmonic pointers already are — no per-sample name
lookups reach the audio thread), including the single dB→gain conversion for sustain.

### The lifetime change

Today `OvertoneEngine::noteOff()` sets `isActive = false` and the voice stops instantly, mid-cycle.
With a release stage that is wrong: note-off must *begin* the release, and the slot only becomes
reusable once the envelope reaches `Idle`.

`ActiveNote` gains one field beside `isActive`:

- **`isActive`** — the slot is sounding, *including while releasing*. Cleared when the envelope
  reaches Idle.
- **`isHeld`** (new) — the note has not received its note-off yet.

The three call sites change accordingly:

- `noteOff(noteNumber)` matches on `isActive && isHeld && midiNote == noteNumber`, takes the
  oldest-triggered match, clears `isHeld` and calls `envelope.noteOff()`. It no longer clears
  `isActive`.
- `readSample()` clears `isActive` on any voice whose envelope has reached Idle.
- `allocateNote()` still prefers the first `!isActive` slot, then steals the oldest-triggered — but
  "oldest-triggered" should now prefer a **releasing** voice over a **held** one before falling back,
  since stealing a note the user is still holding is the more audible failure.

**This invalidates a recorded lesson.** `docs/lessons.md` (2026-08-19) states the rule "always match
on `isActive && midiNote`, never `midiNote` alone". After this chapter the correct rule is
`isActive && isHeld && midiNote`, because a released-but-still-ringing voice now satisfies
`isActive` and must not answer a second note-off. **Update that entry in this chapter's commit** —
a lesson that has quietly become wrong is worse than no lesson, since it is trusted.

The same lesson's other half still holds and gets *more* load-bearing: `noteOff()` does not reset
`midiNote`, deliberately, because the envelope needs it. That was written in anticipation of exactly
this work.

### Verification — every audio baseline changes

Every render now has an amplitude envelope applied where previously there was none, so **all
existing WAV baselines under `tests/audio/baselines/` will differ**. That is the expected outcome,
not a regression — but it also means the null tests cannot catch a mistake in this chapter, because
they have nothing correct to compare against.

So the order matters:

1. Run the null tests and **confirm they fail**, on every case. A case that still passes means the
   envelope is not reaching the output at all.
2. Inspect the new renders before approving — check that a note now fades in over ~2 ms and out over
   ~50 ms rather than starting and stopping abruptly.
3. Only then re-approve the baselines with `--approve`.

Approving first and listening later would bake a bug into the baseline permanently.

### Steps

- [x] Add the eight parameter atomics to `OvertoneEngine`'s cached-pointer set, resolved by name in
      the constructor alongside the tuning and harmonic pointers.
- [x] Add an `AhdsrEnvelope` member to `ActiveNote`, and the `isHeld` flag.
- [x] Build one `Settings` per `processBlock()`, including the dB→gain conversion.
- [x] Apply the envelope at a single named point in `readSample()`; comment it as the temporary VCA
      seam, naming what replaces it (the modulation router targeting mixer output).
- [x] Rework `noteOn()` / `noteOff()` / `allocateNote()` for the new lifetime, including the
      prefer-releasing-over-held stealing order.
- [x] Update `OvertoneEngine.h`'s class comment: the "Deliberately not handled: there is no envelope
      and no VCA" paragraph is now false, and the `midiNote` field comment needs the `isHeld` rule.
- [x] Update `OvertoneEngineVoiceTests` — it currently asserts that `noteOff()` releases exactly one
      voice by observing voice count. Voice count no longer drops at note-off; it drops when the
      release completes. The test must be re-expressed, not deleted.
- [x] Run `python scripts/run_unit_tests.py` — `OvertoneEngineAllocationTests` must still hold
      `noteOn()` to zero heap allocations with an envelope in every voice. **It does**, unchanged.
- [x] Run `python scripts/run_null_tests.py --details`, confirm failure on every case, inspect the
      renders, then re-approve.
- [x] Update `docs/lessons.md`'s voice-matching entry, and add one for the lifetime change.
- [x] Update `docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md`.
- [x] Commit.

#### What the renders actually showed

All three null cases failed, as required — and the diff was confined to **window #0** in every one of
them, which is exactly right rather than suspicious: the fixtures send a note-on and never a
note-off, the sustain default is 0 dB (gain 1.0), and decay from 1.0 to 1.0 is flat. So the only
change is the 2 ms attack ramp at the very start.

Inspected numerically rather than by eye, comparing the new render against the old baseline:

| sample | old / new ratio | expected |
|---|---|---|
| 22 | 0.2608 | 0.25 |
| 44 | 0.5102 | 0.50 |
| 66 | 0.7596 | 0.75 |
| 88 | **1.0000** | 1.0 |
| 200+ | 1.0000 | 1.0 |

A linear fade-in reaching exactly 1.0 at sample 88 — 2 ms × 44.1 samples/ms = 88.2 — and
bit-identical thereafter. Linear is correct: the default tension is 0.5. Only then were the three
baselines approved.

#### Two things beyond the steps

**A fifth voice test was added: "voice stealing takes a releasing voice before a held one".** The
stealing-order change is a real behaviour change that nothing else guards, and voice-stealing bugs
surface in playing but never in a null test. Made tractable by sizing the pool through
`prepareToPlay(rate, block, 2)` rather than playing 32 notes: with two slots, a third note must
steal and the choice is forced. The engine is then compared against a reference that never had the
released voice at all, so the two agree **exactly** if and only if the releasing slot was taken.
Verified to bite — forcing oldest-first fails with *"Stealing took the held voice instead of the
releasing one"*.

**`prepare()` has to be re-called after every `ActiveNote` reset.** Assigning a default `ActiveNote`
over a slot default-constructs its envelope too, which resets the sample rate to `AhdsrEnvelope`'s
own 44100 assumption. Missing this in `prepareToPlay()`, `clear()` or `noteOn()` would render every
stage at the wrong length by exactly the ratio between the two rates — subtle enough to pass for a
design choice rather than read as a bug.

**Self-inflicted regression caught by the tooling:** this chapter's first pass took
`check_comments.py` from 0 to 4. Three were banned doc-path citations (naming `plugin-vision.md` and
"this chapter" inside code comments), and one was an orphaned `/** */` — an insertion landed between
the `TuningParameterPointers` block comment and the struct it documented, silently re-attaching that
comment to a different function. Both fixed; back to 0.

#### Known gap this chapter creates

**No audio baseline covers the release tail.** The null fixtures send a note-on and never a note-off,
so the release — the most complex part of the new behaviour — is guarded only by the unit tests.
Closing it needs the fixture format to gain a note-off, which is a change to the test harness rather
than to this plan.

---

## 12. Chapter 8 — Documentation

Per `CLAUDE.md`, docs are updated *during* implementation, in the same commit as the change that made
them stale — so most of this chapter is a checklist of what each earlier chapter already owes, plus
the items that only make sense once the whole thing exists.

### Steps

- [x] `docs/structure.md` — add `src/Modulation/` and everything under it, `KnobComponent`,
      `KnobConfig`, and the two new unit-test files, each with its annotation. **Already done by the
      chapters that created each file. Audited: two lines had gone stale and were corrected** — the
      `AhdsrEnvelope` line still said "NOT yet wired to the audio path", falsified by Chapter 7, and
      the `AhdsrComponent` line predated both the scrollbar and the header removal.
- [x] `docs/human-documentation/src/Modulation/` — create the mirrored tree and one doc per new
      file, per `_process.md`'s current template. The curve-model doc carries the rejected
      exponential-recurrence alternative and *why it lost*; the `AhdsrEnvelope` doc carries the
      settings-passed-not-stored reasoning. **Both verified present. One real gap found and
      filled:** the folder had no `_module.md`, where every other top-level source folder has one.
- [x] `docs/human-documentation/src/Graphics/.../KnobComponent.md` and `KnobConfig.md` — including
      the stated reason for the parameter-binding divergence from the box sliders. **Verified.**
- [x] Run `python scripts/check_doc_links.py` — the new mirrored folder adds a tree depth, and its
      up-links and sibling links must resolve. **0 findings across 99 docs.**
- [x] `docs/conventions.md` — add:
  - [x] The **typed-parameter-input system** (planned): click a parameter and type a value; a
        time-based entry is used as written, a musical timing is converted. Record *why* it is
        plugin-wide rather than an envelope feature, since that is the reason the AHDSR ships
        without tempo-sync.
  - [x] The **fit toggle is not the padlock** — one icon, one concept; the padlock stays reserved
        for state preservation.
  - [x] The **parameter-bound widget pattern** (`TextLabelDraggableComponent`, now `KnobComponent`)
        and its divergence from the box sliders, so the inconsistency reads as a decision.
- [x] `docs/glossary.md` — add **tension**, **anchor AHDSR**, ~~**fit mode**~~ (the mode was
      deleted; **fit action** and **visible span** replaced it), and **VCA seam**. **The first four
      were already there; VCA seam was genuinely missing and has been added.**
- [x] `docs/lessons.md` — the voice-lifetime change and the corrected note-matching rule (owed by
      Chapter 7), and the curve function's self-inverse property. **The first two travelled with
      Chapter 7; the self-inverse property was genuinely missing and has been added.**
- [x] **Raise a `docs/plugin-vision.md` §6.1 amendment with the developer** — do not edit it
      unprompted. §6.1 currently states there is no bespoke hardcoded-VCA code path; that is now
      knowingly untrue for a bounded period, and a future session must find the exception recorded
      beside the rule rather than discover the contradiction in the code. **Raised and settled
      2026-08-23: the developer chose a dated exception appended beside the rule, leaving the
      rule's own wording untouched.** Rewriting the rule to permit a temporary path was rejected —
      it was written deliberately strong to force dogfooding, and weakening it to match the code
      would lose that. The exception states the why, what contains it (a single commented call
      site, so removal is a deletion not a refactor), and when it closes.
- [x] Commit the documentation that did not travel with its own chapter.

#### What the audit actually found

Most of this chapter was already true, which is the intended outcome of updating docs in the same
commit as the change. Four things were not, and only an audit would have surfaced them:

1. **`src/Modulation/_module.md` did not exist.** Every other top-level source folder has one, and
   this folder needs it more than most: it is the only one that deliberately mixes DSP and graphics,
   and the reason (one curve function, two consumers, no second implementation) lives nowhere else.
2. **`structure.md`'s `AhdsrEnvelope` line still said "NOT yet wired to the audio path".** True when
   Chapter 6 wrote it, false the moment Chapter 7 landed — the exact failure mode of a doc that is
   accurate when written and never revisited.
3. **`structure.md`'s `AhdsrComponent` line** predated the scrollbar and the header removal.
4. **`glossary.md` had no VCA seam entry, and `lessons.md` had no self-inverse entry.** Both were
   listed here and both had been genuinely missed.

**The unit-test files have no per-file docs, and that is correct rather than a gap** —
`_process.md` rule 3 exempts `UnitTests/*.cpp` and asks instead that a suite be linked from the doc
of the component it specifies, which each of the new ones is.

---

## Known issues

*Appended during implementation. Anything found that is out of scope for the current chapter goes
here rather than into a new file, and becomes an input to the next plan.*

- **[MOVED to `docs/deferred.md`, 2026-08-23]** **The graph's time axis can be scrolled infinitely far
  to the right** (raised by the developer, 2026-08-23, and explicitly deferred: *"not enough of a bug to tackle now, but might be something we
  fix later down the line"*). `viewStartMs` is clamped at zero but has no upper bound, so Shift+wheel
  keeps going into empty axis forever, and the scrollbar's track grows to follow it — the thumb
  shrinks toward nothing rather than stopping. The fit action is the only way back.
  - **This was recorded as *deliberate* when the scrollbar landed, and that framing is now
    withdrawn.** The reasoning behind it still holds — a hard stop at the envelope's total would
    fight a user zoomed in on the release tail, and it is why `extentMs` stretches instead — but
    "we chose not to bound it" and "we have not decided how to bound it" are different claims, and
    the second is the true one. Left unbounded for now, not settled.
  - Whatever fixes it has to answer the same question that shaped `extentMs`: a bound that moves
    when a stage duration changes will drag the view with it. A limit expressed as *how much empty
    axis may follow the envelope* (rather than an absolute end) is the shape most likely to work,
    since it does not move when the envelope shortens under a scrolled-away view.
- **[MOVED to `docs/deferred.md`, 2026-08-23]** **The envelope's value readouts show no units**
  (`80.0`, not `80 ms`). `TextLabelDraggableConfig`
  has no unit-suffix field, so closing this means widening a shared config and every widget that
  uses it — the tuning fields included, which have the same gap today. Ambiguous enough for sustain
  that it is worth a decision either way.
- **`Constants::ahdsrCardOffsetX`/`OffsetY` position one card by hand.** They are placeholders until
  the two-tier modulator strip owns card placement, at which point they become the strip's padding.
- **`run_screenshot_tests.py` leaves a stale `.new.png` unless `--details` is passed.** The run still
  reports NEW or FAIL, but does not rewrite the render — so the image a developer inspects before
  approving can be from an earlier build. This is a trap in the tool the whole approval workflow
  rests on, and it cost the longest detour of Chapter 4. Worth either always writing the render or
  deleting a stale one at the start of a run.
- **The screenshot harness shares one processor across every entry.** Parameter state set by one
  entry is inherited by every later one, so an entry whose render depends on a parameter has to pose
  that value itself. Two entries now do; nothing enforces it, and the failure is silent and
  order-dependent.
- **Absolute-mode panning has no gesture of its own.** `viewStartMs` moves only as a side effect of
  zooming about the pointer, so once zoomed in there is no way to pan without zooming.
- **Nothing constrains a stage boundary against its neighbours** — each handle writes its own
  parameter clamped only to that parameter's range.
- **[ACCEPTED, 2026-08-23 — the developer is fine with this for now.]** **`KnobComponent` does not
  respond to the mouse wheel.** `juce::Slider`'s inherited wheel handling
  moves its own value, which nothing in the knob reads, so scrolling one is silently a no-op. The box
  sliders *do* respond, because their inherited value is real. Outside this chapter's stated
  interaction list (drag, Ctrl, double-click, click-is-a-no-op), so not fixed here -- but it is an
  inconsistency a user will meet, and the gate is a reasonable place to decide it.
- **Both box sliders read Ctrl from `e.mods` rather than live**, against `conventions.md`'s rule.
  Found while implementing Chapter 3 (see its notes). The convention entry is now corrected; the code
  is not. Bringing them into line is a small, self-contained job with no dependency on this plan.
- **The parameter-bound widget pattern is now duplicated across two inheritance branches.**
  `TextLabelDraggableComponent` and `KnobComponent` each hand-implement listener registration, the
  lazy gesture, the live Ctrl read and the mouse unbinding. A third instance is the point at which it
  should become shared code -- and it would have to be a mixin, not a base, since the two branches are
  exactly the diamond `BaseInteractiveSliderComponent` exists to work around.
- **The aliasing null-test case cannot pass unattended, and is not a regression.** Case #0 of
  `tests/audio/overtone_aliasing_tests.json` fails on a clean tree: its own name says it requires
  `frequencyOffsetAliasingEnabled` hand-flipped to `true`, and that switch is `false` in source, so
  the run renders the silenced-harmonic path against a fold-back baseline. Confirmed 2026-08-23 while
  verifying Chapter 1. Harmless but noisy — every future chapter's verification has to remember it,
  and a real regression in that file would be invisible behind it. Worth either gating the case on
  the switch or documenting it in the test-case JSON itself; out of scope here.

---

## Next plan's queue

Carried from §1's out-of-scope list, in rough dependency order:

1. **The typed-parameter-input system** — click a parameter, type a value, time-or-musical-timing
   accepted. Unblocks tempo-sync for the AHDSR and for everything after it.
2. **Velocity → amplitude depth**, plus **retrigger/legato mode** (domain state, not an APVTS
   param) and optionally **loop mode**.
3. **The two-tier modulator panel** (§4.5 I2/I9) — the compact grab bar and the wide-card strip,
   once there is a second modulator to justify them.
4. **The modulation-assignment system** — at which point Decision 2's VCA seam is deleted and the
   envelope becomes a real modulation source.
