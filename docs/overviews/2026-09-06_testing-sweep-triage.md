# Testing sweep triage — 2026-09-06

**What this is.** The intermediary document between the developer's 2026-09-06 manual testing sweep
(recorded at the bottom of `TODO.txt`) and the implementation plans that will come out of it. It
does four things: it records each finding *verbatim*, it says what was **verified in the code**
behind it, it records the design decisions that were settled on top of that — each with the
alternative that lost and why — and it fixes the plan set and its order.

**Status:** §1 and §2 were written 2026-09-06 with eleven decisions left open. Those eleven were
settled in a grilling session the same day, and §3 onward is that session's outcome. **There are no
open questions left in this document**, which is what makes the eight plans in §4 writable.

**What this is not.** It is not an implementation plan and must never be mistaken for one — it lives
in `docs/overviews/` rather than `docs/plans/` precisely so the "most recently touched plan is
active" rule cannot pick it up. Read it *before* writing any plan in the set: it holds the verified
root causes, the settled decisions, and the reasoning that would otherwise have to be re-derived.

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

## 3. The settled decisions

Every one of D1–D11 was answered in a grilling session on 2026-09-06. Recorded below with the
**rejected alternative and why it lost**, because "we do A" is worth far less than "we do A because B
broke on C" — the second survives a future session proposing B again.

### D1 — Locked slot: unnamed, keeps its border

**Settled:** the header goes. The slot keeps its panel outline, gains a **fixed width of 200 px**
shared with the tuning column rather than authored twice, and `leftGutter` drops to **0** so it
starts flush at the strip's left edge. `slotBoundsIn()` changes contract: the locked slot takes its
fixed width off the left, and the five insert slots tile the remainder with gutters.

The freed 18 px band is where the flow's up-turn is drawn. It joins the empty band already sitting
at the bottom of `TuningPanelComponent` (whose two units are top-anchored at 60 px each inside a
flexible height) to form one open corridor above the phase controls.

**Constraint that cannot be designed around:** the strip paints inside its own bounds, and the
corridor's upper half belongs to `TuningPanelComponent`, a sibling. `getFlowBounds()` already
documents its top as the strip's top edge. So the arrow rises through the freed band and **stops at
the strip's top edge, pointing up**; it cannot continue into the tuning column without a third
component owning that paint.

**Rejected — dropping the border too:** it would read as a continuation of the tuning column, which
is cleaner as a column but stops the one permanently-present chain stage from looking like a chain
stage while five bordered boxes sit beside it.
**Rejected — keeping the name inside the face:** a static "Global" label spends the vertical band
that removing the header existed to free, so the corridor shrinks back to roughly what it is now.

### D2 — Picker anchors on the "+" square

**Settled:** the picker anchors on the small fixed-size square F2 creates, not on the whole slot.

**The cause of the complaint, precisely:** anchored on the slot, the anchor rectangle's width is a
floor on the column width and the list opens flush with the slot's top edge at the slot's width —
which *is* the geometry of a header expanding, because it is literally the same rectangle growing
downward. Anchoring on a ~25 px square drops the floor, so the list sizes to its own labels and pops
beside a small button.

**Verified, and it corrected an assumption:** `MenuListComponent::showFor()` documents the anchor
width as *"a **floor** on the column width, never the width itself"* and states that *"Anchoring a
menu on a small icon button is supported"* (`MenuListComponent.h` L130–L132). The 2026-09-03 bug
where every row rendered as `...` on a small anchor has been fixed. A small anchor is safe.

**Rejected — a floating chooser window:** unmistakably a chooser, and it reuses
`FloatingLayerComponent`, but it costs a window to dismiss for what is usually one click against a
list that will be short for a long time. Kept as the escalation if the re-anchor still reads wrong.
**Rejected — a centred list over the strip:** loses the visual tie to *which* slot is being filled,
which matters with five of them.

### D3 — Capitalisation: only conventionally-uppercase tokens

**Settled, and this becomes a rule in `docs/conventions.md`:** every label is Title Case. All-caps
is reserved for tokens that are uppercase in the world outside the plugin — **note names** (C, F#),
**unit symbols** (Hz, dB, ms, ct) and **acronyms** (LFO, MIDI, AHDSR). No widget category is an
exception.

So: `Phase Random Count`, `Vol Phs Rat`, `Key Scale Lock`, `Coarse Freq`, `Volume Mute Invert`,
`Generate Mix Effect Assign`.

**Preserve when rewriting:** `HarmonicGlobalsComponent.cpp` L51–L55 justifies the *abbreviations*
(`RANDOM` over `RANDOMIZE`) on width grounds — `drawText` clips with an ellipsis rather than
shrinking, so a label that does not fit silently loses its end. That reasoning survives the case
change; the abbreviations may need to stay even as the capitalisation goes.

**Rejected — tab buttons stay all-caps as navigation chrome:** makes "is this navigation?" a
judgment call every time a button is added, and turns a token-level exception into a category-level
one.
**Rejected — tabs and toggles both stay all-caps:** three registers to keep straight, re-decided per
widget, and D6b's move of the target toggles into the header would have made "V P R" a fourth case.

### D4 — MusicalScale adopts the tuning unit's ratio arithmetic

**The measured delta, not the estimate.** Both units are 200 px wide with `EdgeConfig(1)` padding,
so both have 198 px of content:

```
Tuning:        leftColumn = int(198 × 0.6) − 5 = 113
               descriptor = int(113 × 0.5)     =  56   → split at x = 57
MusicalScale:  labelWidth (authored)           =  48   → split at x = 49
                                                        delta = 8 px
```

**Settled:** `MusicalScaleComponent` computes its label band the same way `TuningComponent` does,
rather than from an authored `labelWidth`. **56 px is the target and the direction is forced** —
`TuningComponent.cpp` records that `descriptorRatio` was *reduced* to 0.5 because the value field had
to fit `"-100 ct"`, with `"Semitone"` the longest descriptor that still clears its narrower box. So
56 is already near its floor, and moving the tuning unit down to 48 risks clipping `Semitone`.

**Sub-decision taken without asking, and why:** the arithmetic is extracted as a **pure static shared
by both**, not copied into a second `.cpp`. `RemapInsert.cpp` states the principle for this codebase
— *"Two copies that merely ought to agree is the shape of bug this codebase keeps a single
implementation of shared arithmetic to avoid"* — and a pure static is also sweepable across widths
the way `slotBoundsIn()` is (see the 2026-09-05 tiling lesson).

**Rejected — one constant in `ConfigFactory` feeding both configs:** provably identical and no
cross-config dependency, but it moves `TuningComponent`'s interior proportions into config,
reversing that file's "a ratio says how this unit DIVIDES, which is structure" note.
**Rejected — just setting `labelWidth` to 56:** aligned today by coincidence; change either unit's
padding, width or ratio and the delta returns with nothing to report it. That is how the 8 px got
there.

### D5 — Harmonic editor: a scrim over the truncated region

**Settled:** `paintOverChildren()` draws a translucent wash across everything past the harmonic
count. It lands on top of the sliders, needs no widget change and no new config state, the bars stay
editable underneath — so harmonics 200–300 can be shaped before the count is raised to hear them —
and the scroll range is unchanged, so lowering the count does not yank the view.

**Sub-decision taken without asking, and why:** the editor does **not** gain a `ParameterRegistry`.
Its class doc records as a deliberate 2026-08-28 outcome that *"It takes no ParameterRegistry … which
is the whole point of the migration rather than an incidental tidy-up"*, and settled is settled.
Instead it gains `setHarmonicCount(int)`, driven by `OvertoneComponent`, which already holds the
registry. That keeps the editor parameter-free and makes the behaviour directly assertable without
building a registry in the test.

**Rejected — hiding the bars so the bank narrows:** the most literal reading of "show what is
actually happening", but a harmonic cannot be edited until the count has been raised to include it,
and the view jumps whenever the count changes.
**Rejected — a real dim state on `BoxSliderVerticalComponent`:** visually the most correct, but it
adds a state plus config colours to a shared widget that every other user inherits — the exact
cross-cutting change the insert slot deliberately avoided on 2026-09-05 by painting instead.

### D6 — The preview face becomes THE insert face

**Settled:** one layout for every insert. `InsertDescription` gains a **preview painter** — a static
function taking a `Graphics`, a rectangle, the domain state and the block index — plus the state
entry IDs it depends on, so the slot knows what to watch and repaint. The remap is simply the first
effect to fill the band; an effect with no painter yet shows an **empty band, not a different
layout**.

The decisive evidence is finding 7's own wording: *"a visual indicator of what the insert is doing,
instead on having to rely purely on header title"* is a statement about **inserts**, not about the
remap. A filter, a phaser and a comb each want that band for the same reason.

The preview reads through `RemapCurve::readFrom(state, handle)` and `valueAt(position)`
(`RemapCurve.h` L94–L115) — the same pair `RemapInsert::apply()` already uses.

**Rejected — two layout modes chosen per effect:** every styling, spacing and screenshot decision
would be made twice and the two would drift; one of them dies unused.
**Rejected — a `RemapSlotComponent` subclass:** smallest change today and the worst at five effects.
The strip builds its five slots **once and never rebuilds them** — a reorder moves them across the
bar — so a per-occupant component type would break the invariant that makes reordering
automation-safe.

### D6b — Target toggles move into the header

**Settled:** three narrow glyph toggles sit between the title and the remove/pop-out buttons, in the
~90 px of free header width. An unsupported target becomes a dim glyph rather than today's dim
painted column.

**The budget that decided it.** At the reference generator width the strip's insert slots are
≈ 176 px wide, and the face below the 18 px header has 67 px to divide. A toggle row costs 14 of it:
in the header the preview gets **49 px**, in the face it gets **35 px**. With D9 applied, those
become roughly **75 px** and 61 px at the default window size, and **30 px** at the minimum — which
is exactly the 76 px slot the configs were authored against.

**Rejected — toggles above their depths at the bottom:** keeps the toggle/depth pairing intact,
which is what makes "off preserves the value" legible, but costs the preview 14 px it cannot spare
at the minimum window height.
**Rejected — folding the toggle into the depth field:** `TextLabelDraggableComponent` already spends
click on drag, double-click on typing and right-click on the parameter popup. There is no free
gesture left, so this needs one invented.

### D7 — Live phase: reseed, no smoothing

**Settled:** when the cooked phases have changed, a running harmonic's oscillator state is reseeded
from `note.phases[h]` rather than taking the click-free path. During a drag this happens at block
rate with a small delta each time, so it reads as a gritty sweep; a large jump does click, and that
is accepted.

**The machinery already exists, which is why this is small.** `note.phaseAccumulator[h]` is a
trig-free running record of each harmonic's phase, advanced at every retune
(`OvertoneEngine.cpp` L356–L364), and L409 already reconstructs a harmonic's state as
`2π·note.phases[h] + accumulator`. The change is *taking that existing branch* for a running
harmonic, not new DSP.

**Two sub-decisions taken without asking, and why:**
- **The reseed is gated on the cooked phases having changed**, not run on every retune.
  `retuneHarmonics()` is also what a *pitch* drag calls, and reseeding there would make tuning
  clicky — the exact regression the `wasActiveLastRetune` guard was written to prevent.
- **The randomization roll stays drawn once per note.** Re-rolling per block would scramble the
  voice continuously. But the note's raw random draw is stored so the *amount* knob rescales it
  live — a dead knob is not worth defending when liveness is the point of the decision.

**Rejected — a delta threshold:** introduces a tuned constant with no principled value, and inverts
the desired feel: a slow careful drag would do nothing while only fast drags respond.
**Rejected — slewing the phase across a block:** smears instead of clicking and is the least
surprising, but the recurrence runs on a per-harmonic fixed coefficient, so it needs a per-sample
detune ramp over up to 512 harmonics per voice — substantially more work and real DSP risk.

### D8 — Depth ranges: volume 0–100, phase and ratio 0–1000, all linear

**Settled:** `insertDepthMax` splits into three. Volume keeps **0–100 %**; phase and ratio go to
**0–1000 %**. No formula changes. Default stays **100 %** for all three (F9).

**Why volume keeps its ceiling.** `v·(1 + d(c−1))` with `c ≤ 1` can only attenuate, so depth above
100 % buys no boost — it drives volume *negative*, which is a polarity flip, below `c = 0.9`.

**Why phase was soft, and why raising it fixes that.** `wrap(p + d·c)` at 100 % depth means a curve
value of 1 is a **whole cycle, i.e. a no-op**, so only the middle of the axis does anything and the
maximum effect sits at `c = 0.5`. At 1000 % the offset reaches ten cycles and wraps repeatedly across
the axis.

**Why ratio's dropout is accepted rather than fixed.** `r·(1 + d(m−1))` with `m = 2^(2c−1) ∈ [0.5, 2]`
is a straight line through (depth 0, `r`) and (depth 100 %, `r·m`); extended past 100 % it crosses
zero, at `d = 1/(1−m)` — worst case **depth 200 %**. A negative frequency is silenced outright
(`isAudibleNow`, `OvertoneEngine.cpp` L385–L387; `frequencyOffsetAliasingEnabled` is a fixed `false`
in `ParameterConfigs.h` L548, so the fold-back is already off). The consequence is **asymmetric**:
upward, depth keeps going (1000 % at the curve's top gives `r·11`, ≈ 3.5 octaves, until Nyquist);
downward it never passes one octave, and more depth buys dropout instead of pitch.

The developer accepted this deliberately, in their own words: *"accept as technical limitation (and
with the negative reflection filter turned off, actually a cool creative trick)"*. So the ratio
target's curve reads as **spread upward, thin out downward**, and no depth setting reaches a
sub-octave detune.

**Rejected — exponential ratio depth** (`r·2^(d·(2c−1))`): symmetric ±10 octaves, never crosses
zero, and exact at *both* depth 0 and depth 100 % so today's sound would be unchanged at both ends.
It lost because it removes the downward dropout, which the developer wants to keep as an effect.
**Rejected — capping ratio below 200 %:** three different ceilings, one of them an arbitrary number
chosen only to dodge a zero-crossing.

### D9a — Dock to 270 by shrinking the AHDSR card

**The blocker that had to be surfaced:** the dock is already **296 of its 300 px**.
`layoutModulatorDock()` stacks header strip 20 + assign bar 28 + card offset 8 + AHDSR card 240.
JUCE clips children to their parent, so cutting the dock to 270 without changing its contents clips
**26 px off the bottom of the AHDSR card**.

**Settled:** the AHDSR card goes **420 × 240 → 420 × 214**, in both `AhdsrConfig` and `AhdsrPanel`.
`20 + 28 + 8 + 214 = 270`. The assign bar stays reserved. The card's 0.62 graph ratio means the graph
absorbs most of the 26 px, so its screenshot baseline needs re-approval by eye.

**Rejected — leaving the dock at 300 and funding the keyboard strip from the dead band:** nothing
inside the dock would change and the generator would still gain ~65 px net, but it does not deliver
the 10 % reduction that was asked for.
**Rejected — dropping the 28 px assign bar:** reaches 268 with the card intact, but that bar is
reserved precisely so that everything below it does not shift when the secondary modulation add-bar
arrives — removing it re-creates the shift it exists to prevent.
**Rejected — taking 270 literally and clipping the card:** ships a visibly broken component.

### D9b/c — The tab area becomes vertically scrollable

**Settled:** a vertical viewport is added, and **only the generate tab gets one**. The generator
fills the available height but never drops below **223 px**; below that the area scrolls. The dock
and the keyboard strip stay pinned outside the scrolled region.

This was scoped *in* by the developer against a recommendation to defer it — the triage proposed
raising `minHeight` to the generator's floor instead, and the developer chose the scroll system.
Recorded as an explicit override, not a drift.

**The 223 px floor is derived, not chosen.** `OscillatorHeader` is 20 px and `Panel_Padding` is
`EdgeConfig(3,0,0,0)`, so content is height − 23. The top row must hold the tuning stack's two fixed
60 px units and the strip must hold the **76 px slot** its own config comments are written against;
at the 3/5 split those meet exactly at 200 px of content — top row 120, strip 80.

For scale: at today's `minHeight` of 528 the tab area is 200 px, so the generator is `200 − 150` =
**50 px tall with 125 px of nothing beneath it**. That is the reported breakage in one line.

**Rejected — `minHeight` rising to 592 with no scrolling:** simple and honest, nothing ever draws
broken, and the number derives itself if the dock or row heights change — but the window could not
shrink as far as it does today.
**Rejected — keeping `minHeight` at 528 with no scrolling:** the generator's rows start overlapping
again below 223 px; a milder version of the bug being fixed, arriving at a smaller size but still
arriving.
**Rejected — a viewport per tab panel:** uniform, no tab special-cased, and exactly the shape the
8-slot future needs, but three of the four tabs are empty today. The developer chose the smaller
scope; the cost recorded is that the four tab panels stop being interchangeable, so whoever fills the
mix tab has to repeat the work.
**Rejected — one shared viewport holding all four panels:** least duplication, but one scroll
position shared across tabs, so scrolling the generate tab lands you scrolled in the mix tab.

**Two numbers decided without asking, both inside the developer's stated range or reasoning:**
- **Keyboard strip = 60 px** — one fifth of the dock's current 300, the smaller end of *"1/4th or
  even 1/5th"*. Reserved space for something unbuilt starts conservative; one constant grows it.
- **`minTabAreaHeight` stays 200**, so `minHeight` goes 528 → **559**. The rise is purely the 60 px
  reservation: the viewport now absorbs the generator's floor, so `minHeight` no longer has to.

At the default 700 the scheme gives the generator **331 px** against today's 221.

### D10 — `minimizeToBottom` on `PanelConfig`, honoured by the parent

**Settled:** the flag lives on `PanelConfig`, as `TODO.txt` names it. The freed height goes to the
tab area, so minimizing the dock gives the generator that space rather than leaving a hole.

**Sub-decision taken without asking, and why:** the flag is **read by the editor when laying out**,
not acted on by the panel writing its own Y. The panel-writes-Y form was presented and chosen, but
it does not work: `PluginEditor::resized()` calls `modulatorPanel->setBounds(modulatorArea)` on every
window resize, so the panel's own Y is overwritten and it jumps back. Two owners for one number. The
flag stays exactly where it was chosen to live; only the component that already owns the position
acts on it.

**Rejected — no flag at all, direction implied by `removeFromBottom`:** minimize-to-bottom falls out
for free from the parent's layout order, so the flag would solve a problem the layout already
solves. Rejected by the developer in favour of the explicit declaration.

### D11 — A scope tag on every declaration

**Settled:** every APVTS parameter and every domain-state entry states its scope where it is
declared, as a **required constructor argument** — so adding one without choosing a scope does not
compile. Both registries gain `resetScopeToDefault(scope)`. Extends to the eight oscillator slots by
adding enum values, and it is the same concept the local preset system will need for *saving*, not
just resetting.

**The split is unambiguous today:** everything belongs to the generator except `ampEnv*` (attack,
hold, decay, sustain, release and the three tensions), which is the dock's global AHDSR.

**Why not prefix-matching.** The ID space is three conventions deep — `octave`, `osc_scale_key`,
`osc1_chain_order` — so scoping by prefix needs a rename pass first, and APVTS IDs are the
persistence key for presets and host automation lanes. That is a now-or-never change, and hanging a
scoping system on it was declined.

**Rejected — each component declaring its own ID list:** no registry change at all, but the list
lives away from the declarations, so adding a parameter and forgetting to list it is silent — the
init button quietly stops resetting it.
**Rejected — deferring scoping and having every entry reset the whole plugin:** F14 would shrink to
a wiring change and F11 would ship with it, but the entry would have to be relabelled "Init all" to
avoid lying, and the concept is needed for local presets regardless.

---

## 4. The plan set

Eight plans, run in this order. The developer confirmed the ordering on the one point where it
matters: **the insert face is authored after the layout work**, so it is designed once against final
pixel numbers rather than authored at a 30 px preview band and re-tuned at 75 px.

| # | Plan | Findings | Settled by |
|---|---|---|---|
| 1 | Phase: wavecycle rotation, live reseed, depth ranges and defaults | F3, F8, F9 | D7, D8 |
| 2 | Locked slot and the strip's division | F1 | D1 |
| 3 | Empty slot square and picker re-anchor | F2 | D2 |
| 4 | `ViewportVerticalComponent` + `ScrollBarVerticalComponent` | — | D9c |
| 5 | Editor vertical layout: dock 270, AHDSR 214, keyboard strip, minimize flag | F10, F12, F13 | D9a, D9b, D10 |
| 6 | Insert face: preview band, header toggles, `InsertDescription` extension | F7 | D6, D6b |
| 7 | Presentation: capitalisation, label split, editor count scrim | F4, F5, F6 | D3, D4, D5 |
| 8 | Parameter scopes and init preset wiring | F14, F11 | D11 |

**This is a sequenced set**, so the 2026-08-19 exception to the 1–2 plan cap applies: all eight are
written up front, the active one says so in its Status, and **every other one opens with a ⛔ banner
naming the order and saying not to start it**. Without both, "the most recently touched plan is
active" picks the wrong one, because a set written in one session all carries the same date.

**Ordering rationale, so it is not re-derived:** the engine bug is first because it is the only
audible one. Plans 2–3 settle the strip's geometry. Plans 4–5 are the layout foundation and are what
fix the slot's real height. Plan 6 is then authored against final numbers. Plans 7–8 are independent
of all of it.

**Rejected ordering — the whole strip finished first (1, 2, 3, 6, 4, 5, 7, 8):** the lower bar would
be complete and reviewable in one run, but the face would be authored against a 30 px preview band
and re-tuned once Plan 5 more than doubles it.
**Rejected ordering — layout first (4, 5, 1, 2, 3, 6, 7, 8):** every later plan's screenshot
baselines would be captured at the final geometry and none re-approved twice, but the audible phase
bug would wait until third.

---

## 5. Cross-cutting obligations

Things that are not findings but that the plans above must carry, so no plan has to rediscover them.

- **Null baselines.** F3, F8 and F9 each change rendered output. Every baseline under
  `tests/audio/baselines/` will need re-approval, and that is a listening judgment the developer
  makes — a plan may not approve them on its own. All three are in Plan 1 deliberately, so that
  approval happens once rather than three times.
- **Screenshot baselines.** F1, F2, F4, F5, F6, F7, F10 and F12 all change pixels, and D9a's AHDSR
  card resize adds another. Per `CLAUDE.md`, a fresh "before" baseline
  (`python scripts/run_screenshot_tests.py --details`) must be captured at the start of each of those
  plans, not once at the start of the set.
- **A composition entry at the minimum window height.** The 2026-09-05 lesson is that a suite made
  entirely of single-component entries cannot see a composition. Plan 5 must add an entry at the new
  `minHeight`, which is the size the reported breakage appears at and which nothing currently
  renders.
- **Wrong comments to correct, not just code.** F3's fix invalidates the reasoning comment in
  `OvertoneEngine::noteOn()` (*"applied equally to every harmonic below"*) and the one in
  `cookHarmonicArrays()`, and it partially invalidates a `docs/lessons.md` entry that records the
  same wrong model. D7 changes what that same lessons entry says about pushed phases being inaudible
  by design. F9's fix invalidates the "zero by default" reasoning above `insertDepthDefault`. D1
  reverses a decision stated in `HarmonicGlobalsComponent`'s class doc. D4 partially reverses
  `TuningComponent.cpp`'s note about interior proportions staying local. D5 must NOT reverse
  `HarmonicEditor`'s "takes no ParameterRegistry" note — that decision stands. Correcting each is
  part of its own plan, in the same commit.
- **A new convention.** D3 produces a capitalisation rule for `docs/conventions.md`, which is where
  it must live so it binds future components rather than being re-litigated per label.
- **`docs/human-documentation/`.** F1, F2, F6, F7, F10 and F13 all change design *reasoning*, not
  just code, so each has a mirrored doc to update in the same session.
- **Interfaces must be complete before a plan is called finished.** Plans 4, 6 and 8 each create or
  extend a public interface — `ViewportVerticalComponent`, `InsertDescription`'s preview hook, and
  the scope tag on both registries. Per `CLAUDE.md`, each of those plans carries the **complete
  declaration**: every function with its full signature, every field with its type, and the internal
  data structure chosen with the reason it beat the alternative. That is what makes the plan after it
  writable against it.
