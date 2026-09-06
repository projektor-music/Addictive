# Testing sweep triage — 2026-09-06

**What this is.** The intermediary document between the developer's 2026-09-06 manual testing sweep
(recorded at the bottom of `TODO.txt`) and the implementation plans that will come out of it. It
does three things and only three: it records each finding *verbatim*, it says what was **verified in
the code** behind it, and it proposes how the findings group into plans.

**What this is not.** It is not an implementation plan and must never be mistaken for one — it lives
in `docs/overviews/` rather than `docs/plans/` precisely so the "most recently touched plan is
active" rule cannot pick it up. It contains open questions on purpose, which a plan may never do
(`CLAUDE.md` → "A plan must be implementable unattended"). Those questions are the agenda for the
grilling session that comes next; the plans are written *after* that session, not from this file
directly.

**Why an intermediary step at all.** Fourteen findings arrived in one prose block, spanning the
audio engine, the parameter tier, four component families and the editor's own layout arithmetic.
Cutting plans straight from prose would mean each plan re-deriving the same codebase facts, and it
would hide the fact that roughly half the findings carry a design decision the developer still has
to make. Separating "what is true" from "what must be decided" is the whole purpose of this pass.

---

## 1. The findings, verbatim

Quoted exactly as written, in the order given, numbered for reference. Numbering is this document's
addition; nothing else here is.

1. > Global slot doesn't need a header, it should be positioned more left so that we can draw the arrow on top in the space between the tuning component and the global phase controls, we can make use of the fixed size system that the tuning and scale components also use to make sure their width stays identical.
2. > The + squares are too big, and they change shape when resized, I would like to give them a fixed size too (1/3rd of what they have now) and position them in the center of an invisible box. I immagine a box we have now being used for positioning the fix size box in the center 1/3rd of it both horizontally and vertically. This also means the current menu system (which is hard to understand because currently it looks like a header opening up instead of a selection memu) is not good enough.
3. > phase and randomization seem to only apply to the first harmonic? they should apply to the wavecycle.
4. > Some labels seem to be all caps, remove and add design rule to avoid these, Capitalized Like This Is OK and some words will be all caps, but that should be the exception, like the key selection options for example (C, C#, Etc) but the label next to it should be Key, not KEY
5. > We should allign the split between the labels and controls of the MusicalScaleComponent to the split between the octave label and control, currently there is like a 5px (ESTIMATE DON'T TAKE LITERALLY) difference.
6. > I like the addition of the count, I believe the harmonicEditor already implements all it's rendering based on a single harmonicsCount variable, it would make sense to update the component live as the user changes harmonics count, to show what is actually happening.
7. > I really like your design for the strip, the dragging functions well and the arrows lighting up is a nice visual touch. The remap module within it needs a redesign to to reflect this visual feedback style, currently there are only the parameters & toggles visible, what I want to do is make the toggles part of the header (explore this as an option, don't assume this will be the final design) and I want the depth to be all the way at the bottom, that way we can make a graph of the curve that reflects the curve in the remap editor (no ability to edit, just for show) we then use that graphic as the place to click to open the editor itself, this means we have a visual indicator of what the insert is doing, instead on having to rely purely on header title.
8. > phase remap currently only updates on note retrigger, can we make it change during a single note too like the other 2 parameters? Second both phase and ratio effects are rather soft, I propose allowing the remap depth for those 2 parameters to reach 1000 % maybe even more.
9. > by default the 5 depth parameters should be set to 100% not 0%, so the user can instantly edit the curve and hear what is happening. all 3 toggles should also be turned on (they will hear the remap is affecting all 3 and can turn off what they need to rather than having to engage with the idea of an effect making 0 changes to the sound upon load)
10. > when scaling the plugin, the height between the bottom of the overtoneGenerator and the top of the modulation panel is fixed in pixel amount, while that is exactly the kind of dead space that should be first to shrink. Rethink this positioning quirk so at low height values the oscilator is not cramped vertically (currently this leads to overlapped controls and crucisl controlls fully missing when the plugin has little height to work with). Overall the positioning system will later adapt to a vertically scrollable setup, once we transition to a system where oscilators can be allocated to one of the 8 slots dymanically, but for the demo I would like to feature a better positioning system than we have now.
11. > we should add to the main meny a "reset to default interface size" button which sets the width and height back to the default.
12. > modulation panel can be made 10% less tall, gain some space for the future keyboard strip for which we can already reserve some space in the UI instead of having the modulation panel at the very bottom (piano strip will likely be 1/4th or even 1/5th the height of the modulation panel hieght now).
13. > modulation panel minimizes to the top, should minimize to the bottom.
14. > modulation tab and overtoneGenerator have an init preset option in their menu, which I like, but they don't actually work.

---

## 2. Verification pass

Every claim below was read out of the current tree on 2026-09-06, not inferred from a doc or a
neighbouring name (`CLAUDE.md` → "Every claim a plan makes about existing code must be verified
against that code"). File and symbol are named so each is checkable in one step.

### F1 — Locked slot: header, position, width

- `HarmonicGlobalsComponent` derives `PanelComponent` and its config names a header
  (`ConfigFactory.cpp`, `HarmonicGlobalsPanel`). Its own class doc states the header is deliberate:
  *"it carries a header with its name and NO close or pop-out button"*. So removing it reverses a
  written decision from the lower-bar plan set — **the finding is a reversal, and the reversal is the
  developer's to make** (it is being made here).
- The locked slot's width is **not its own**: `EffectsStripComponent::slotBoundsIn()` divides the
  strip's content band into six equal slots after `leftGutter` and five `gutterWidth`s
  (`EffectsStripComponent.h`, the `slotBoundsIn` contract). Both slot classes document "fixed on
  neither axis, and that is a contract the strip depends on". Giving the locked slot a fixed width
  therefore changes the strip's division rule, not just one config value.
- The "fixed size system that tuning and scale use" is `getFixedWidth()` / `getFixedHeight()` on
  `BaseComponent`, resolved from config. `TuningConfig` and `MusicalScaleConfig` are both registered
  at **200 × 60** (`ConfigFactory.cpp` ≈ L1346–L1354).
- The gutter that would carry the up-turn arrow is `EffectsStripConfig`'s `leftGutter`, currently
  **24 px**, with `gutterWidth` **22 px** (`ConfigFactory.cpp` ≈ L1221).

**Nature:** layout change plus one reversal of a documented decision. **Carries an open decision:**
yes (see D1).

### F2 — The "+" dummy and the picker

- The "+ square" the developer is describing is **the whole empty slot**: `InsertSlotComponent`
  paints its `PanelComponent` background and outline across its full bounds, then draws a small plus
  centred in `getLocalBounds()` (`InsertSlotComponent::paintDummy`, ≈ L335). The plus itself is
  `dummyPlusSize` = **12 px** (`ConfigFactory.cpp` ≈ L1238) — small already. What changes shape on a
  resize is the *slot rectangle*, because the strip divides the bar's width six ways and hands over
  the full band height.
- So "give them a fixed size too … position them in the center of an invisible box" means: the empty
  slot's **drawn** square becomes fixed-size and centred inside the slot's (still flexible)
  rectangle, which becomes an invisible positioning box. That is a paint-and-hit-test change, not a
  layout change — consistent with the existing "empty is PAINTED, not built" decision, which stays.
- The picker is a `MenuListComponent` anchored on the whole slot (`InsertSlotComponent::openPicker`,
  ≈ L208), styled from `config.getPickerKey()`. The developer's complaint — *"it looks like a header
  opening up instead of a selection menu"* — is about that anchoring and styling, and no replacement
  shape has been specified.

**Nature:** paint/hit-test change (settled) plus a UI redesign (unspecified). **Carries an open
decision:** yes (see D2).

### F3 — Phase and randomization apply per-harmonic, not per-wavecycle

**This is a real bug, and its wrong reasoning is written into two comments.**

- `OvertoneEngine::cookHarmonicArrays()` ends with
  `arrays.phases[h] = wrappedPhaseCycles(arrays.phases[h] + phaseOffsetCycles)`
  (`OvertoneEngine.cpp` ≈ L558) — the **same** cycle offset added to every harmonic.
- `OvertoneEngine::noteOn()` and `applyCookedArraysToActiveNotes()` do the same with the
  randomization roll: `note.phases[h] = wrappedPhaseCycles(cookedPhases[h] + note.phaseRoll)`
  (≈ L879 and ≈ L697).
- Adding a constant Δ cycles to every harmonic's phase does **not** rotate the waveform. Rotating a
  wavecycle by Δ advances harmonic *h* by `Δ × ratio[h]` — the fundamental by Δ, the second partial
  by 2Δ, and so on. A constant offset instead rotates only the fundamental by the full amount and
  progressively less of a cycle for each partial above it, which is exactly what the developer heard
  as *"only apply to the first harmonic"*.
- `noteOn()` carries the wrong claim explicitly: *"One draw per NOTE, applied equally to every
  harmonic below. Per-harmonic draws would scramble the spectrum rather than rotate the waveform"*.
  Applying it equally is what fails to rotate the waveform; the correct form is per-harmonic and
  **derived** (scaled by the ratio), which is a third thing the comment does not distinguish from a
  random per-harmonic draw.
- The scaling must use the **cooked ratio**, not `h + 1`: the remap insert can write non-integer
  ratios, and the locked slot runs *after* the inserts, so `arrays.ratios[h]` is the live value at
  that point.

**Nature:** engine bug; the fix is small, the blast radius is every recorded null baseline.
**Carries an open decision:** no — but it does carry a documentation obligation, since two comments
assert the wrong model and a `docs/lessons.md` entry repeats it.

### F4 — All-caps labels

Every current instance, found by grepping literal all-caps strings under `src/` (tests excluded):

| File | Strings |
|---|---|
| `Generate/Overtone/Units/HarmonicGlobalsComponent.cpp` | `PHASE`, `RANDOM`, `COUNT` |
| `Generate/Overtone/Units/InsertSlotComponent.cpp` | `VOL`, `PHS`, `RAT` |
| `Graphics/Units/MusicalScaleComponent.cpp` | `KEY`, `SCALE`, `LOCK`, `COARSE`, `FREQ` |
| `Graphics/Units/OutputSectionComponent.cpp` | `VOLUME`, `MUTE`, `INVERT` |
| `PluginEditor.cpp` | `GENERATE`, `MIX`, `EFFECT`, `ASSIGN` |

Note `HarmonicGlobalsComponent.cpp` L51–L55 carries a comment justifying the *abbreviations*
(`RANDOM` over `RANDOMIZE`) on width grounds — `drawText` clips with an ellipsis rather than
shrinking. That reasoning survives the case change and must be preserved when the strings are
rewritten; the abbreviations may need to stay even as the capitalisation goes.

**Nature:** mechanical string change plus a new entry in `docs/conventions.md`. **Carries an open
decision:** a small one (see D3 — which of these are the legitimate exceptions).

### F5 — MusicalScale / Tuning label split misalignment

Confirmed, and the two units compute the split by **different mechanisms**, so they can only ever
agree by coincidence:

- `TuningComponent::layoutLeftColumn()` uses ratios: the left column is
  `contentWidth × 0.6 − 5`, and the descriptor takes `0.5` of that.
- `MusicalScaleComponent::resized()` uses an authored pixel width: `config.getLabelWidth()` = **48**
  (`ConfigFactory.cpp` ≈ L1346).

At the shared fixed width of 200 those land roughly 5–7 px apart, matching the developer's estimate.
A fix that merely re-tunes the 48 would drift again the moment either unit's padding changes; the
durable fix is one derived number rather than two authored ones.

**Nature:** layout fix, with a choice of mechanism. **Carries an open decision:** yes (see D4).

### F6 — Harmonic editor should follow the harmonic count live

- `HarmonicEditor` has **no reference to `ParameterRegistry` at all** — grepping
  `basicsCount|ParameterRegistry` in `HarmonicEditor.cpp` returns zero hits. It is built from
  `(ConfigKeys::HarmonicEditor, domainState, watcher)` (`OvertoneComponent.cpp` ≈ L32).
- The count is an **APVTS** parameter (`ParameterConfigs::basicsCountID`), not domain state, so the
  editor cannot reach it through the watcher it already has. Making the editor count-aware is
  therefore a **constructor signature change plus a new refresh path**, not a one-line read.
- The developer's premise — *"the harmonicEditor already implements all its rendering based on a
  single harmonicsCount variable"* — needs checking against the file before a plan asserts it; the
  editor renders `Constants::harmonicAmount` bars today.

**Nature:** small feature. **Carries an open decision:** yes (see D5 — what "shows what is actually
happening" looks like: fewer bars, or the same bars with the truncated ones dimmed).

### F7 — Remap insert's compact face needs a redesign

- Today the face is three equal columns, each a toggle over a draggable depth
  (`InsertSlotComponent::rebuildFace`, `columnAt`). The header carries the title, the remove button
  and the pop-out button.
- The proposal is: toggles move **into the header**, depth moves to the **bottom**, and the freed
  middle becomes a **non-interactive preview of the remap curve** that doubles as the click target
  for the expanded editor.
- The data needed for the preview already exists and is cheap: `RemapCurve::readFrom(state, handle)`
  plus `valueAt(position)` (`RemapCurve.h` ≈ L94–L115), the same pair `RemapInsert::apply()` uses.
  The slot would need a watch on `DomainStateConfigs::insertCurveID(block)` to repaint.
- The complication a plan must solve: the face is **generic** (`InsertSlotComponent` serves every
  effect) while the preview is **effect-specific**. `InsertDescription` currently carries `name`,
  `targets`, `hasExpandedEditor` and `parameterNames` — nothing that would let an effect supply its
  own preview.
- The developer explicitly flagged this as exploratory: *"explore this as an option, don't assume
  this will be the final design"*.

**Nature:** component redesign with an architectural sub-question. **Carries an open decision:** yes,
the largest one (see D6).

### F8 — Phase does not update during a sounding note; depth range too small

**Root cause found, and it is already documented as intentional under a different framing.**

- `retuneHarmonics()` reads `note.phases[h]` in exactly one branch — `!wasActiveLastRetune`, i.e.
  when a harmonic becomes audible having been silent (`OvertoneEngine.cpp` ≈ L409). For a harmonic
  that is **already running**, the code deliberately rebuilds only `secondLastSample` for the new
  angle and leaves `lastSample` alone *"so the output never jumps"*.
- So `applyCookedArraysToActiveNotes()` does push new phases into sounding voices (≈ L697) and they
  have **no audible effect**. `docs/lessons.md` records this from the chain session: *"pushing a new
  phase into a voice that is ALREADY SOUNDING is inaudible by design … that is exactly what stops a
  retune clicking."* Volume is audible on the next sample and ratio is rebuilt into the recurrence
  coefficients, which is why the other two targets behave as the developer expects.
- Making phase live therefore means **deliberately introducing the discontinuity that branch exists
  to avoid**. That is a real trade, not an oversight, and it needs a decision.
- The depth range: `ParameterConfigs::insertDepthMin/Max/Step/Default` = `0 / 100 / 0.1 / 0`
  (`ParameterConfigs.h` ≈ L486–L489). One range is shared by all three targets, so "1000 % for phase
  and ratio" splits one constant into two or three.

**Nature:** engine change with an audible trade, plus a parameter-range change. **Carries an open
decision:** yes (see D7, D8).

### F9 — Defaults: depth 100 %, toggles on

- Depth default is **0** (`ParameterConfigs::insertDepthDefault`), and the comment above it states
  the reasoning being reversed: *"Zero by default, so a freshly placed effect is inert until its
  depth is raised … and it is what keeps every existing null-test baseline valid once the engine
  starts walking the chain."* Changing it invalidates that second claim — the baselines must be
  re-approved.
- The toggles **already default to on**: `chainTargetEnableID` is declared with the `alwaysTrue`
  generator (`DomainStateConfigs.h` ≈ L683, generator at ≈ L634). So the second half of the finding
  may already be satisfied, and what the developer saw needs re-checking against the running plugin
  before anything is changed. If they genuinely read as off, the bug is in
  `InsertSlotComponent::refreshTogglesFromState()` or in the toggle widget, not in the default.

**Nature:** one constant change (with a baseline re-approval) plus one thing to re-verify rather than
change. **Carries an open decision:** no.

### F10 — Vertical layout: fixed dead space, cramped generator

Confirmed arithmetic in `AddictiveAudioProcessorEditor::resized()`:

- The dock takes a **fixed** `Constants::modulatorPanelHeight` = **300** off the bottom, and the
  comment states that as the point: *"a resize can only ever move the boundary between the tab area
  and the tab row, never shrink the dock."*
- The generator is then sized as `generatePanel height − Constants::generatorHeightReduction`, with
  `generatorHeightReduction` = **150** and `generatorOffsetY` = **25** (`Constants.h` ≈ L99–L102).
  So the empty band below the generator is a **constant ~125 px** at every window height — it does
  not shrink, and it is the first thing the developer wants to give up.
- `Constants::minHeight` is derived as `headerHeight + modulatorPanelHeight + minTabAreaHeight`, so
  the minimum window height is already pinned to the dock's fixed height.
- Inside the generator, the top row takes `(height / topRowDenominator) × topRowNumerator` (a 3/5
  split) and the strip takes the remainder whole (`OvertoneComponent::resized()`). At small heights
  that remainder goes to nothing, which is the "controls fully missing" half of the report —
  `PanelComponent` hides any child that ends up above its content top, silently.
- The developer states the long-term direction (a vertically scrollable, 8-slot oscillator area) and
  scopes this explicitly: *"for the demo I would like to feature a better positioning system than we
  have now"* — i.e. improve, do not build the scroll system.

**Nature:** the largest layout change in the sweep. **Carries an open decision:** yes (see D9).

### F11 — "Reset to default interface size"

- The "main menu" is the hamburger on the main header's `PresetBrowserComponent`, whose node list is
  currently exactly one entry (`PresetBrowserComponent.cpp` ≈ L105):
  `{ "Init preset", initPresetId }`.
- The default size is `Constants::width` × `Constants::height` = **1300 × 700**; the editor clamps a
  restored size to `min/maxWidth`, `min/maxHeight` on construction (`PluginEditor.cpp` ≈ L105–L112).
- The menu is a `MenuListComponent` owned by the browser, and the browser exposes its actions as
  `std::function` members (`onInitPreset`) wired by the editor. A second action follows the same
  shape.

**Nature:** small, fully specified. **Carries an open decision:** no.

### F12 — Modulation panel 10 % shorter, reserve the keyboard strip

- `modulatorPanelHeight` 300 → **270** is the "10 % less tall" half, and it directly relaxes
  `minHeight`, since that is derived from it.
- The keyboard strip is *"1/4th or even 1/5th the height of the modulation panel height now"* — i.e.
  60–75 px against the current 300. Reserving it means a second constant taken off the bottom, the
  same way `modulatorAssignBarHeight` (28) is already reserved inside the dock and *"then
  discarded"*.
- This finding and F10 both rewrite the same function's arithmetic, so they belong in one plan.

**Nature:** constant changes inside F10's rework. **Carries an open decision:** yes, one number (see
D9).

### F13 — Minimize direction

- `PanelComponent::minimize()` calls `setSize(getWidth(), getContentTop())`
  (`PanelComponent.cpp` ≈ L151–L171). `setSize` keeps the top-left corner, so the panel's **top edge
  stays put and its bottom edge rises** — the header ends up at the top of where the panel was.
- For a dock pinned to the bottom of the editor the developer wants the opposite: the **bottom edge**
  stays and the top edge drops.
- The panel's position is owned by its parent (`PluginEditor::resized()` →
  `modulatorPanel->setBounds(modulatorArea)`), so a panel that moves its own Y would be a second
  owner of that number unless the parent's arithmetic learns about the minimized state.
- `TODO.txt` already names the intended shape: *"minimizeToBottom on panelComponent (true for
  modulationPanel)"* — a config flag, consistent with how every other panel behaviour is expressed.

**Nature:** small behaviour change with an ownership wrinkle. **Carries an open decision:** yes, a
narrow one (see D10).

### F14 — Init preset does nothing on sub-panel headers

- `HeaderComponent` optionally owns a `PresetBrowserComponent` when its config declares one
  (`HeaderComponent.cpp` ≈ L34–L37), and that browser builds the same "Init preset" menu entry.
- `onInitPreset` is wired in **exactly one place** in the whole tree: `PluginEditor.cpp` L68, for the
  main header's browser. `HeaderComponent` neither exposes nor forwards the callback, so every
  header-hosted browser's menu entry is dead by construction.
- The correct behaviour is not simply "wire it to `resetToDefaultState()`": that resets the *whole
  plugin*. `TODO.txt` states the intended model — *"the presets should be local to the component it
  is working on, like the OvertoneComponent … Presets contain values for all relevant children
  parameters & components."* A scoped init needs a way to say which parameters and domain-state
  entries belong to a component, and nothing in the parameter tier expresses that today.

**Nature:** dead wiring on the surface; a missing scoping concept underneath. **Carries an open
decision:** yes (see D11).

---

## 3. Proposed plan split

Grouped by **what has to be true at once**, not by where the findings appeared in the sweep. Sizes
follow `CLAUDE.md`'s "implementations are deliberately small" rule; the ordering below is a proposal
for the grilling session to confirm, not a fixed sequence.

### Plan 1 — Harmonic phase: wavecycle rotation, live updates, deeper range
**Findings:** F3, F8, and the depth-default half of F9.
**Why together:** all four touch `OvertoneEngine`'s phase path and all four move recorded null
baselines. Splitting them would mean re-approving the audio baselines two or three times over, and
each approval is a judgment call the developer has to make by ear.
**Blocked on:** D7, D8.
**Testing:** the strongest candidate in the set for tests-first — `wrappedPhaseCycles`,
`phaseRollCycles` and the proposed rotation rule are all pure statics, and the null suite covers the
rendered result. A wavecycle rotation has a check no per-harmonic offset passes: rotating by Δ and
rendering must equal the un-rotated render delayed by Δ of a cycle.

### Plan 2 — The strip's empty state and its picker
**Findings:** F2.
**Why alone:** the fixed-size dummy is settled and small; the picker redesign is not specified at
all. If D2 produces a large answer this becomes two plans, which is the right outcome rather than
one wide one.
**Blocked on:** D2.

### Plan 3 — The locked slot and the strip's division
**Findings:** F1.
**Why alone:** it changes `slotBoundsIn()`'s contract, which the strip's layout suite pins across a
width sweep. That suite is the reason this is worth isolating — the change is small and the
verification is not.
**Blocked on:** D1.

### Plan 4 — The remap insert's compact face
**Findings:** F7.
**Why alone:** the biggest single-component redesign in the sweep, and it may require extending
`InsertDescription` — a change every future effect inherits.
**Blocked on:** D6.

### Plan 5 — Editor vertical layout and the dock
**Findings:** F10, F12, F13.
**Why together:** all three rewrite the same arithmetic in `AddictiveAudioProcessorEditor::resized()`
and in `Constants`. Doing them separately means writing that function three times.
**Blocked on:** D9, D10.
**Testing:** the composition screenshot entry added on 2026-09-05 is the existing surface; this plan
should add entries at the **minimum** window height, which is the size the reported breakage appears
at and which nothing currently renders.

### Plan 6 — Presentation pass: capitalisation and label/control alignment
**Findings:** F4, F5, and the "count follows live" half of F6.
**Why together:** three small, independent, low-risk changes across the same component families,
each verifiable by a screenshot baseline. Grouping them keeps five near-trivial plans from
accumulating against the 1–2 plan cap.
**Blocked on:** D3, D4, D5 — all small.
**Note:** F5's fix must not be a re-tuned magic number; see D4.

### Plan 7 — Scoped init preset
**Findings:** F14, F11.
**Why together:** both add an action to a menu that already exists, and both run through
`PresetBrowserComponent`'s callback surface. F11 is trivial and fully specified; F14 is not, and
pairing them means the trivial one ships even if the scoping question sends F14 back to design.
**Blocked on:** D11.

**Against the plan cap.** Seven plans exceed the 1–2 active limit, so these would be written and run
as a **sequenced set** under the 2026-08-19 exception: every plan but the active one opens with a ⛔
banner naming the order, and the active one says so in its Status. Alternatively the developer picks
a subset for now and the rest wait — that is their call, not this document's.

---

## 4. Open decisions — the grilling agenda

These are why this document exists rather than a plan. **None of them may be carried into a plan
unanswered.** Each states what is being asked, what the codebase constrains, and — where there is
one — the option this triage would lean toward, so the session can be a confirmation rather than an
open-ended design exercise.

**D1 — The locked slot's width and where its name goes.**
Removing the header removes the only place the slot is named. Does it get a static label inside the
face, does it go unnamed, or does the name move somewhere else entirely? And a fixed width means
`slotBoundsIn()` stops dividing six ways evenly — does the locked slot take a fixed 200 px (matching
tuning and scale) with the five insert slots dividing the remainder, or a different fixed number?
Also: "positioned more left" — does the strip's `leftGutter` (24 px) go to zero for this slot so the
arrow's up-turn happens over it rather than beside it?

**D2 — What replaces the picker.**
The current shape reads as *"a header opening up"* because a `MenuListComponent` anchored on the slot
drops from the slot's top edge with the slot's own width. What should a selection menu look like
here — a centred modal list, a wider list anchored on the strip rather than the slot, a grid of
effect names? This is a look question, so it is one to answer by describing rather than by measuring.

**D3 — Which all-caps strings are the legitimate exception.**
The rule is *"Capitalized Like This Is OK and some words will be all caps, but that should be the
exception"*. The developer named key names (C, C#) as an exception. Of the strings in F4's table: the
tab buttons (`GENERATE`/`MIX`/`EFFECT`/`ASSIGN`), the insert-slot target abbreviations
(`VOL`/`PHS`/`RAT`), and the toggle labels (`MUTE`/`INVERT`/`COARSE`/`FREQ`) are each arguably an
exception and arguably not. Settling them one by one here is cheaper than settling them again per
component later, and the resulting rule goes into `docs/conventions.md`.

**D4 — How the two units come to share one split.**
Three mechanisms: (a) `MusicalScaleComponent` adopts Tuning's ratio arithmetic; (b) `TuningComponent`
adopts an authored pixel label width and both read the same constant; (c) a shared value is derived
once and both read it. Option (b) is the one that makes the two *provably* identical rather than
identical at 200 px — and both units already declare the same 200 × 60 fixed size, so an authored
pixel width is well defined for both. Leaning (b), but it changes Tuning's documented reasoning about
the cent field's width, which was authored against the ratio.

**D5 — What "shows what is actually happening" means in the harmonic editor.**
Two readings: the editor draws **only** `count` bars, widening them to fill; or it draws all 512 and
**dims** the ones above the count. The second shows the truncation as truncation and keeps a drawn
spectrum visible when the count is lowered and raised again; the first is a bigger visual change and
a clearer one at small counts. Also needed: the editor has no `ParameterRegistry` today, so this
decision fixes a constructor signature that several call sites and a screenshot entry depend on.

**D6 — Does the compact face stay generic?**
The proposed remap face (toggles in the header, curve preview in the middle, depth at the bottom) is
a *different layout*, not a restyle of the current one. Either `InsertSlotComponent` grows a second
layout mode selected by the occupying effect, or `InsertDescription` gains a way for an effect to
supply its own preview painter, or the remap gets its own slot subclass. The third is the smallest
change now and the worst one at five effects; the second is the shape the rest of the insert system
already uses (an effect declares facts, the generic face reads them). Leaning the second — but it
needs the developer's read, since it is the decision every future harmonic effect inherits.
Sub-question: does *every* effect eventually get a preview graphic in that middle band, or is a
preview specifically a remap thing?

**D7 — Live phase, and the click that comes with it.**
Making a phase change audible mid-note means reseeding a running harmonic's recurrence state from
`note.phases[h]`, which is a discontinuity — the exact thing the `wasActiveLastRetune` branch was
written to prevent, and the thing `docs/lessons.md` records as intentional. Options: (a) accept the
click, because a user dragging a phase curve expects to hear it move; (b) reseed only when the phase
delta exceeds a threshold; (c) crossfade over a few milliseconds. (a) is simplest and most
responsive; (c) is the most work and the least surprising. This also decides whether the *global*
phase and randomize controls become live in the same way, or only the remap's phase target.

**D8 — The new depth range, per target.**
"1000 % maybe even more" applies to phase and ratio. Does volume keep 0–100, or share the new range?
What is the top — 1000, or higher? And does the default (F9's 100 %) stay at 100 for all three once
the ranges differ? Note the range is currently **one** shared constant, so this splits it; and a
phase depth above 100 % means `remappedPhase`'s lerp extrapolates past the curve value, which is
well defined (it wraps) but should be stated deliberately rather than discovered.

**D9 — The vertical layout scheme.**
The concrete asks are settled — dead space shrinks first, dock 10 % shorter, keyboard strip reserved.
The scheme is not. Roughly: what is the priority order when height runs out (dead space first, then
what?), does the dock become flexible with a floor or stay fixed at its new 270, how many pixels does
the keyboard strip reserve (60–75 was the stated range), and what is the generator's own minimum
height below which the window should simply refuse to shrink? The last one matters most: `minHeight`
is currently derived from the dock alone, which is why the generator is what breaks.

**D10 — Where minimize-to-bottom is decided.**
A `minimizeToBottom` flag on `PanelConfig` is the shape `TODO.txt` already names. The wrinkle is
ownership: the panel's Y belongs to the parent's `resized()`, so either the panel adjusts its own Y
on minimize and the parent must not fight it on the next pass, or the parent asks the panel for its
current minimized height. The second keeps one owner for the number and is the smaller change to
reason about. Confirm which.

**D11 — What a component-scoped "Init preset" resets.**
Wiring the callback is trivial; deciding what it *does* is not. `resetToDefaultState()` resets the
whole plugin. A scoped reset needs to know which APVTS parameters and which domain-state entries
belong to the OvertoneComponent or to the modulation panel — and no such grouping exists in the
parameter tier today. Options: (a) an explicit ID-prefix convention (`osc1_…` already looks like
one); (b) each component declares its own list; (c) defer the scoping and have the sub-menu entries
reset the whole plugin for now, clearly labelled. If (c), F14 shrinks to a wiring change and the
scoping becomes a `docs/deferred.md` entry rather than a plan.

---

## 5. Cross-cutting obligations

Things that are not findings but that the plans above must carry, so no plan has to rediscover them.

- **Null baselines.** F3, F8 and F9 each change rendered output. Every baseline under
  `tests/audio/baselines/` will need re-approval, and that is a listening judgment the developer
  makes — a plan may not approve them on its own.
- **Screenshot baselines.** F1, F2, F4, F5, F6, F7, F10 and F12 all change pixels. Per `CLAUDE.md`, a
  fresh "before" baseline (`python scripts/run_screenshot_tests.py --details`) must be captured at
  the start of each of those plans, not once at the start of the set.
- **Wrong comments to correct, not just code.** F3's fix invalidates the reasoning comment in
  `OvertoneEngine::noteOn()` and the one in `cookHarmonicArrays()`, and it partially invalidates a
  `docs/lessons.md` entry. F9's fix invalidates the "zero by default" reasoning above
  `insertDepthDefault`. F1 reverses a decision stated in `HarmonicGlobalsComponent`'s class doc and
  in `docs/human-documentation/`. Correcting each is part of its own plan, in the same commit.
- **A new convention.** F4 produces a capitalisation rule for `docs/conventions.md`, which is where
  it must live so it binds future components rather than being re-litigated per label.
- **`docs/human-documentation/`.** F1, F2, F6, F7, F10 and F13 all change design *reasoning*, not
  just code, so each has a mirrored doc to update in the same session.
