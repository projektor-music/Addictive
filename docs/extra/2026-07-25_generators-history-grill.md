# Generators/ History & Evolution — Grill Transcript

_Live-streamed Q&A session, 2026-07-25. Chapter 2 of `docs/plans/2026-07-17_codebase-cleanup.md`
(`Document src/Generators/OvertoneGenerator/`, step (b)). Follows the mechanical reconstruction
(step (a), committed `425658c`)._

**Purpose.** Clear the `Generators/` reconstruction gap list — the *why* behind decisions that code + git +
the old repo record only as facts. This file is the raw record, written live as the session happens (the
lesson of the lost history-grill: capture live or lose it). It is an **input**; the distilled reasoning lands
in the `History & evolution` sections of the `docs/human-documentation/src/Generators/OvertoneGenerator/`
docs afterward, inlined so nothing depends on this file.

**Rule for this session:** nothing here is inferred. Every answer is the developer's own words or a faithful
paraphrase confirmed with him. Gaps he can't fill stay marked as gaps. Where I open a question with a
hypothesis, it is labelled as such and is there to be pushed against — a confirmed rejection is as valuable
as a confirmation, and neither becomes fact until he says so.

**Context: `Core/` is still paused.** The ChatGPT export had not landed as of 2026-07-25 (developer checked).
`Core/` step (c) stays blocked; this session runs the independent `Generators/` branch. If a question here
turns out to depend on those chats, mark it `[ENRICH FROM CHATGPT EXPORT]` rather than forcing it.

**Already answered elsewhere — deliberately NOT re-asked here:** the four generator implementations
(`std::sin` → CORDIC → Fourier/IFFT → recurrence) and the data-loss resolution of git's disagreeing commit
order (Graphics 2.1(a) boxed note); the slope feature's four homes and why `HarmonicEditor` won (Graphics
grill Q13); the slope interaction design — absolute↔relative-to-saw blend, Ctrl-fine, 0.5 snap, slope-aware
reset (Graphics grill Q8); the local→global scale-step reversal (five commit messages + four `lessons.md`
entries); and the five pitch-modulation bugs (`8cbc7dd`'s own message + five `lessons.md` entries).

---

## Gap list driving this session (from the step-(a) reconstruction)

1. **The `HarmonicEditor` extraction** (2026-06-25, gap period, no commit, no rationale) — what prompted
   splitting it out of `OvertoneComponent`, and why a `Units/` folder *inside the generator* rather than
   `Graphics/Units/`? (Third application of the unresolved `Components/`-vs-`Units/` criterion.)
2. **`harmonic_switches`** — what were the per-harmonic buttons for, and why dropped? Roadmap or abandoned?
3. **`SliderAttachment` → manual gesture/listener wiring** — deliberate consequence of the slope contract, or
   incidental? Is manual wiring now the convention for every parameter-bound control?
4. **The third array (`Frequency[X]`)** from the 2025 vault spec — dropped, deferred, or superseded by
   `frequencyOffset`? Gates how §22.8's harmonic-domain effects attach.
5. **Voice-model divergence from §7** — no ADSR/VCA, no release, velocity ignored, `noteOff()` kills every
   matching slot. Not-built-yet, or accepted interim?
6. **`PluginEditor`'s single hardcoded `testGenerator`** — when does the 8-lane model replace it, and is
   `OvertoneComponent` the lane or the swappable content? (Frames the whole `_module.md`.)
7. **`HarmonicEditor::Layout`** — 9 hardcoded values + `snapAmount` in a private struct rather than a config.
   Chapter 4.3 target, or deliberately component-local? (`harmonicTextScale = 0.561f` especially.)
8. **`maxNotes = 32`** hardcoded in `PluginProcessor.h`, not `Constants.h`, not user-selectable.
9. **256 → 512 `harmonicAmount`** — when/what prompted the bump (the *why 512* is already answered).
10. **`OvertoneComponent`'s vestigial `APVTS::Listener`** + the **public `registry` member** — deletable, or
    placeholders for intended work?
11. Anything predating the old repo's first commit (2025-10-26) is unreachable, as with Graphics and Core.

---

## Session checkpoints

- **Checkpoint 1 (after Q5): gaps 1–5 of 11 cleared; the two "why is it like this" branches are done.**
  Q1 (extraction = a *layout* decision, and the origin of the block/child contract) · Q2 (`harmonic_switches`
  = never-built intent, killed in-session, replaced by a right-click menu path) · Q3 (parameter attachment =
  no strategy; a **provisional implementation-only** rule with a named revisit condition) · Q4 (third array
  deferred, and the **demo remapper effect** is what forces it) · Q5 (envelope simply not built; instant
  cutoff known-temporary; **voicing may move to `Core/`**). Recurring meta-patterns re-confirmed a third
  time: *go-&-fix-later / demo-is-the-checkpoint*, now with its **exit condition** stated (Q5), and the
  Graphics-grill "deserves it" filter reappearing as an **interface-space** filter (Q2). Three items left the
  grill as **plan entries rather than doc content**: one unconfirmed bug, one locked-chapter drift, one
  forward architecture note. Remaining gaps are smaller and more mechanical (6–10).

- **Checkpoint 2 — GRILL COMPLETE (after Q9). All 11 driving gaps cleared.** Q6 (`OvertoneComponent` **is**
  the swappable content; lanes deferred to V1; parameter-ownership leans *against* §5's current wording) ·
  Q7 (`HarmonicEditor` config = confirmed oversight, invisible because the console/live-editing system
  doesn't exist yet) · Gap 8 (`maxNotes` — resolved from `plugin-vision.md` §7 without spending a question) ·
  Q8 (both extraction leftovers → Chapter 5) · Q9 (256→512 caused by **having to justify the number for the
  video**, correcting an existing 2.1(a) claim). Gap 11 was never a question (pre-2025-10-26 is unreachable,
  as with Graphics and Core).

  **Two of my own stated hypotheses were rejected by the answers** — recorded as such rather than quietly
  dropped, since a rejected hypothesis is evidence too: the envelope being *deferred because it belongs to
  the Modulation Panel* (Q5 — it is simply not built), and 512 having *always been the target* (Q9 — the
  target was 256, and it was wrong). One of my own factual claims was also corrected mid-session (Q4, the
  recurrence/frequency-array compatibility).

  **Emergent threads NOT pursued** (available if wanted, none blocking the write step): the `Generate/` lanes
  area's shape (Q6, explicitly deferred to V1 planning by the developer); which of the ten `Layout` values
  earn config fields (Q7 — belongs to Chapter 4, not here); and the AHDSR's own design, which the developer
  said "will probably require deeper analysis" and which is its own upcoming plan rather than history.

---

## ➡ NEXT STEP — transfer this working doc into the real docs (step (c))

This file is the self-contained input; the raw chat is disposable. Per the Graphics-grill precedent, do the
transfer **all at once**, not piecemeal:

1. **Write the `docs/human-documentation/src/Generators/OvertoneGenerator/` mirror** — folder `_module.md`
   first, then `Units/`; full template incl. **History & evolution**, sourced from the step-(a)
   reconstruction + this file, **inlined** so nothing depends on `docs/extra/`. Frame the `_module.md` as
   *"the additive generator — one oscillator type among several"* (Q6), and describe today's fusion of
   lane-level and type-level concerns as **transitional**.
2. **Graduate the flagged conventions/vision items** — the list above, in one pass. Mind Q3's rule-category
   distinction: the manual-attachment rule must be labelled **provisional / implementation-only**, while
   "never ship half-wired bindings" is design-valued.
3. **Add a `_process.md` "Ordering of work (src/Generators/)" section.**
4. **Plan entries are already filed** (do not re-file): the unconfirmed `noteOff()` bug, the §7 ADSR/AHDSR +
   per-voice/global drift, and the `Core/` voicing note are in **Known issues**; the two `OvertoneComponent`
   leftovers are in **Chapter 5**; the 2.1(a) 64-harmonics claim is **corrected in place**.
5. **Still owed and not yet actioned** — Chapter 4.3's scope widening + config-coverage check, and Chapter
   6.1(b)'s re-scoping. Both are edits to *other chapters* of the active plan; left for whoever picks those
   chapters up, flagged here so they aren't lost.

## Graduation candidates (flagged live, written all at once at the end — Graphics-grill precedent)

- **`docs/conventions.md` — Unit placement rule.** `Graphics/` holds Units reusable across the plugin; a
  feature folder holds its own `Units/` for composites only that feature can use. _(Q1 — developer explicitly
  asked for this to be noted somewhere.)_
- **`docs/conventions.md` (or `_module.md`) — the block/child layout contract.** A container positions its
  **blocks**; each block positions its own children. Predates and motivates `layoutRow()`. _(Q1.)_
- **Altitude/bloat principle** — a file can be too macro to own a per-parameter detail like a value
  conversion; it belongs with the component implementing it. Adjacent to Graphics grill Q10. _(Q1.)_
- **`docs/conventions.md` — always-on controls must earn their space.** Functionality that doesn't justify a
  persistent control goes in a hidden/contextual affordance (right-click menu), not built persistently and
  not dropped. Interface-space analogue of Graphics grill Q12's "deserves it" filter. _(Q2.)_
- **`docs/plugin-vision.md` (Overtone section) — per-harmonic mute as a right-click menu item**, explicitly
  *not* an always-on per-harmonic toggle row, with the space-cost reasoning that killed the toggles. _(Q2.)_
- **`docs/conventions.md` — parameters are manually attached (PROVISIONAL, implementation-only).** Must be
  labelled as carrying **no design value**, with the revisit condition stated: return to JUCE attachments if
  a design can be found around them. _(Q3.)_
- **`docs/conventions.md` — never ship half-wired parameter bindings** (design-valued, unlike the above):
  both UI→param and param→UI directions are required from the start. _(Q3.)_
- **`docs/glossary.md` — a term for the provisional-implementation-rule vs. designed-convention split**, so
  future entries can declare which kind they are. _(Q3 — my proposal, needs his sign-off.)_
- **`docs/plugin-vision.md` §5/§22.8 + §21 (Demo Scope) — the remapper effect.** Demo ships exactly one
  Overtone-generator effect as proof of concept: a remapper editing volume, phase **and frequency** — which is
  what forces the third array into existence. Also update §22.8's harmonic-domain-effects framing to name the
  three-array data model as its target. _(Q4.)_
- **Known issues / future plan input — the frequency-array cost analysis** (Nyquist-cull early-break loss;
  5-value poll → dirty-flag push; +512 doubles/voice). Belongs wherever the remapper gets planned. _(Q4.)_
- **`docs/plugin-vision.md` §5 — parameter-ownership reconciliation (OPEN, decide at V1 planning).** §5 says
  the *lane* owns the carried-over components; the developer leans to the *generator* owning them with
  per-parameter carry-over rules, motivated by **moving an oscillator between lanes** — a capability §5 does
  not currently describe. Record as a current lean + named decision point, **not** a settled model. _(Q6.)_
- **Chapter 5.1 input — the future `Generate/` folder needs a lanes area**, sibling to the per-oscillator-type
  folders, owning swapping/moving and the drop-in panel. _(Q6.)_
- **Chapter 4.3 — widen the audit scope** from `src/Graphics/Components/` + `src/Graphics/Units/` to **all
  `BaseComponent` subclasses regardless of folder**, and add a **config-coverage-per-component** check (not
  just hardcoded-values-within-known-configs). Add `HarmonicEditorConfig` as a named candidate. _(Q7.)_
- **Chapter 6.1(b) — re-scope the fix.** Do not implement "lower `maxZoom` to ~32" as written; the developer
  has disowned `harmonicTextScale` as the mechanism and wants a better text-sizing-under-zoom system. _(Q7.)_
- **`docs/lessons.md` — missing configs have no symptom until the console/live-editing system exists**, so
  config coverage must be verified structurally rather than discovered through use. _(Q7.)_

---

## Q&A

### Q1 — The `HarmonicEditor` extraction: what prompted it, and why `Units/` inside the generator?

**ANSWERED. The trigger was building `TuningComponent` — and the real content of the decision is a layout
principle, not a file-organization one.** While implementing `TuningComponent` the developer realized the
positioning system "would be much easier if [`OvertoneComponent`] only had to take care of the positioning &
sizing of the **blocks** that make up the oscillator, instead of directly handling the actual sliders & other
elements all in one block." The resulting contract: **each block is positioned by `OvertoneComponent`, and
each block positions its own children.** `HarmonicEditor` exists because it is one of those blocks — the
extraction is what *made* it one.

_(This is the same recursive layout contract `layoutRow()` later formalized, arrived at ~two weeks before
`layoutRow()` existed. Worth stating in the docs as the origin of the pattern, not just of the file.)_

**Placement: the reusability rule is CONFIRMED, and the developer asked for it to be written down.** It lives
in `OvertoneGenerator/` "because I expect to only ever use this interface component there." On the proposed
rule — *`Graphics/` holds what is reusable across the plugin; a feature folder holds its own `Units/` for
composites only it can use* — his words: **"The rule you established is right & should be noted somewhere."**
→ **Flagged for graduation into `docs/conventions.md`** (see the graduation list below). This also sharpens
the still-open `Components/`-vs-`Units/` criterion by supplying the *placement* half: reusability decides
**where** a Unit lives, independently of whatever decides **what counts as** a Unit.

**Third thread, volunteered: this is where the slope feature's fourth and final home came from — and *why*
that home is right.** `HarmonicEditor` "being born naturally lead to a place to handle the slope setting
correctly & fully, since everything needed to calculate the slope related stuff can be found within it."
Before that, the slope calculation was **part of the `OvertoneComponent` file**, "which looking back is too
macro of a file to handle details like conversions of individual parameters." The stated rule: put that
functionality **in just the component implementing the slope calculation**, "partially to avoid one file
becoming immensely bloated."

Two consequences for the write-up:
- **It reconciles Graphics grill Q13's first home with a concrete file.** Q13 recorded the arc as *parent
  class → slider `LookAndFeel` → slider function → `HarmonicEditor`*; "the parent class" is now identifiable
  as **`OvertoneComponent`** — corroborated independently by the old repo, where
  `calculateSlopedSliderValue`/`calculateInverseSlopedSliderValue` are private members of `OvertoneComponent`
  right through `ae7b21c`. _(Mapping proposed by me, supported by both his answer and the code — worth a
  one-word confirmation at the next natural pause rather than a question of its own.)_
- **The four-home arc's ending gains a causal link it didn't have.** Q13 gave the *why-here* ("behavior local
  to that component, all the controls co-located"). Q1 gives the *how-it-got-there*: the home didn't come
  first and attract the feature — **the extraction created the home, and the feature moved into it.**

**General principle surfaced (adjacent to Graphics grill Q10's single-functionality granularity):** a file
can be at **too macro an altitude** to own a detail like a per-parameter conversion; the detail belongs with
the component that implements it, partly as bloat control. → Also a graduation candidate.

---

### Q2 — `harmonic_switches`: what the per-harmonic buttons were for, and why they died

**Codebase evidence established mechanically before asking (so the question could be the right one):**
`harmonic_switches` was **declared and never once referenced** — grepped across every old-repo commit from
`58de49f` (2025-11-09) through `ae7b21c`, zero hits in the `.cpp`. Never constructed, laid out, or wired. So
it was a **recorded intention that was never built**, not an implementation that was removed.

**ANSWERED — intent confirmed, and the developer settled its fate in-session.**

- **What they were:** per-harmonic **mute toggles**.
- **The benefit they would have given**, stated precisely: mute a harmonic **without losing its current
  volume setting** — so you can toggle and listen quickly "without having to remember the old volume
  setting." _(This is the one thing the existing volume slider genuinely cannot do; zeroing it destroys the
  value.)_
- **Why killed: the space cost isn't worth it.** "Having a toggle button for each takes away too much space
  for the benefits it adds."
- **Original placement confirmed:** the plan was to **share space with the harmonic label** — "but also
  there, the interaction patterns are strange."
- **When decided:** as a **direct result of implementing the interface part later known as `HarmonicEditor`** —
  "it was decided to not implement it before switching to the harmonicEditor." So the kill lands *inside* the
  same Q1 work that produced the extraction, slightly ahead of it. Ties the two together on one timeline.
- **Status now: KILLED**, in favor of a cleaner interface. **Named replacement path if the functionality is
  ever wanted: a right-click menu action on `HarmonicEditor`** — "a slightly more hidden version of this…
  rather than an always-on interface component."

**Principle surfaced — the interface-space analogue of Graphics grill Q12's "deserves it" filter.** An
always-on interface element must **earn its permanent screen space**; functionality whose value doesn't
justify a persistent control belongs in a **hidden/contextual affordance** (here, a right-click menu) rather
than being either built persistently or dropped entirely. → Graduation candidate, and it gives the
per-harmonic mute a concrete home rather than letting it die with the declaration.

---

### Q3 — `SliderAttachment` → manual gesture wiring: deliberate, or drift?

**Codebase evidence established before asking:** **zero `Attachment` usages anywhere in `src/`** — no
`SliderAttachment`, `ButtonAttachment`, or `ComboBoxAttachment`. Both `HarmonicEditor` (harmonic
volume/phase) and `TextLabelDraggableComponent` (the tuning fields) drive parameters by hand via
`beginChangeGesture()` → `setValueNotifyingHost()` → `endChangeGesture()`. `docs/conventions.md` says nothing
about parameter binding. So it is a **universal, consistent, entirely undocumented pattern**.

**ANSWERED — and the answer is deliberately partial, which is the finding.**

- **There has been NO deliberate strategy behind parameter attachment.** Stated plainly. The pattern is not a
  designed decision that got un-documented; it was never designed.
- **The slope constraint is real and confirmed** — harmonic volume sliders "would need a hand written
  attachment style and could not rely on the juce attachments." That much is forced. It did **not**
  generalize outward by intent; the rest is drift.
- **The developer will not call it a plugin design rule.** His stated hesitation: manual wiring may mean
  "writing a whole lot more code than relying on the juce attachments." It is **"a pattern of the current
  development stage."**
- **He is actively in favor of returning to JUCE attachments** "in the future if a design can be found around
  those." So the revisit condition is named, not vague.
- **Interim decision, with an explicit epistemic status:** maintain the rule that **all parameters are
  manually attached** — for uniformity, since "a somewhat unified system is a good idea" — but **"we do not
  consider this rule to have any design value, just implementation."** Willing to change the moment design
  asks for it.

> **This introduces a rule *category* the docs don't currently distinguish, and it should be preserved
> verbatim rather than flattened.** A **provisional implementation-uniformity rule** (follow it so the
> codebase stays consistent; it carries no architectural claim and is expected to be revisited) is a
> different object from a **designed convention** (follow it because the design depends on it). Writing this
> into `conventions.md` without that label would misrepresent it as settled architecture — precisely the
> failure mode `CLAUDE.md`'s "a confidently wrong why is worse than an explicit gap" warns about. It is also
> a clean instance of the project-wide *go-&-fix-later / provisional-pending-demo* posture already recorded
> from the Graphics and Core grills.

**The durable, design-valued principle that came out of it (his own, volunteered):** **never ship half-wired
implementations — both directions must be thought about from the start.** Unlike the attachment rule, this
one *is* design. He noted the active plan already has a chapter addressing the existing case (Chapter 6.6,
the tuning fields' missing parameter→UI refresh), but **"later elements don't have to go through this
process"** — i.e. 6.6 is a retrofit for what already shipped half-wired, and new controls are expected to be
built both-directions from the start rather than needing their own retrofit later.

---

### Q4 — The missing third array (`Frequency[X]`): dropped, deferred, or superseded?

**ANSWERED: deferred, and now given a concrete delivery vehicle.**

- **Current engine is deliberately harmonic-only.** "There is no individual frequency control yet and we just
  rely on harmonic multiples." `frequencyOffset` (added later, `8cbc7dd`) "allow[s] you to move away from
  that a bit, **but not to the extent I have in mind for the plugin**." So the offset is explicitly a partial
  stand-in, not the intended endpoint — it does not supersede the third array.
- **The array is needed, and the demo is where it starts.** The developer's plan: the demo ships **one**
  Overtone-generator effect as a proof of concept — a **remapper** — and it "will allow us to edit all 3
  volume, phase & frequency, meaning we will need the frequency array at some point as well."
- So the 2025 vault's three-array model is **intact as intent**; only its third array is unbuilt, and the
  remapper effect is what will force it. This also grounds `plugin-vision.md` §5/§22.8's harmonic-domain
  effects chain in a specific first deliverable rather than a general aspiration.

> **⚠ Correction to my own framing in the question — recorded because the developer is planning optimization
> work on top of it.** I claimed a per-harmonic frequency array "breaks the recurrence relation's cheap
> retune path" because "every partial would need its own coefficient recomputation on any change, rather than
> sharing the fundamental's." **That part is wrong.** The recurrence is *already* fully per-harmonic — each
> harmonic owns its `recurrenceCoefficients[h]`, `lastSample[h]`, `secondLastSample[h]`, and
> `retuneHarmonics()` already recomputes a `std::cos()` and an amplitude/phase recovery **per harmonic, in a
> loop**. Independent per-harmonic frequencies add **no new per-harmonic cost there**. The developer's
> conclusion (a frequency array will need other optimizations) still holds, but the actual pressure points
> are different and narrower:
> - **`computeActiveHarmonicCount()` loses its early `break`.** It currently exploits monotonicity in `h` —
>   its own comment says "still monotonic in h — a constant additive offset doesn't change that" — so it stops
>   at the first above-Nyquist harmonic. With arbitrary per-harmonic frequencies that ordering is gone and
>   all 512 must be tested. This is the one real algorithmic loss.
> - **Change detection stops being cheap.** `tuningParametersChanged()` compares **5 floats** to decide
>   whether to retune anything at all — the mechanism that makes `SampleAccurate` mode affordable. Against
>   512 independently editable frequencies, "did anything change" is a 512-wide comparison unless the editing
>   surface pushes a dirty flag instead of the engine polling for it.
> - **Memory:** +512 `double` per voice per array (×32 voices), on top of the eight arrays `ActiveNote`
>   already carries.
> - **Not a cost:** the phase-accumulator advance loop at the top of `retuneHarmonics()` already runs over
>   **all** `harmonicAmount` harmonics regardless of activity, so it is unaffected.
>
> _Net: the recurrence relation is compatible with a per-harmonic frequency array. What needs redesign is the
> **Nyquist-culling** and **change-detection** strategy around it — a dirty-flag push from the editing
> surface being the obvious candidate to replace the 5-value poll._

---

### Q5 — The voice model vs. plugin-vision §7 (no VCA/ADSR, no release, velocity ignored)

**ANSWERED — deferred by method, not overlooked. Plus one forward-looking architectural note and one new
unconfirmed bug.**

**The meta-answer first, because it governs the whole folder's docs.** "Since we are still in the demo phase
I am indeed taking it in steps, rather than implementing a final design from day 1 **as I believe I don't
know what that is going to look like at this stage.**" This is the *go-&-fix-later / demo-is-the-checkpoint*
posture already recorded from the Graphics and Core grills — but here he stated its **intended exit
condition**, which is new: he hopes "the current efforts in updating documentation with reasoning as well as
a more clear mapping of the plugin vision will help with this in the future… I hope that I can get to a final
design faster the more I provide the AI with information about the reasoning behind certain choices." He
allows that "we might need to do more upfront design work still."

> **Worth stating plainly in the docs:** this documentation pass is not archival. Its stated purpose is to
> **shorten the path to a final design** by making the accumulated reasoning available to future sessions.
> That reframes Chapter 2 from "write down what we did" to "build the input that lets the provisional
> decisions be settled."

**On the envelope specifically:**
- **The envelope is simply not built yet**, and **the instant cutoff is a known temporary issue** — not an
  oversight. _(My hypothesis in the question — that the envelope was deferred **because** it belongs to the
  not-yet-existing Modulation Panel — was **not** confirmed; he gave a simpler answer. Recording his, not
  mine.)_
- **A global AHDSR — five stages, not four — is scheduled to be implemented very soon**, and "will probably
  require deeper analysis on this aspect of the plugin."

> **⚠ Two discrepancies against `plugin-vision.md` §7, which is marked LOCKED — flagged, not resolved.**
> §7 currently says *"the per-voice VCA is the **protected anchor ADSR**… always-present amp envelope is
> **per-voice-scoped**."* His answer says **AHDSR (5-stage)** and **"global."** So: (a) **ADSR vs AHDSR** —
> a stage-count mismatch in a locked chapter, about to be implemented; (b) **"per-voice" vs "global"** — most
> likely a wording difference (a plugin-wide *standard envelope module* that is instantiated per voice, vs.
> one shared envelope instance), but the two readings have very different implications and the doc should not
> guess. → **Needs a one-line clarification before the AHDSR work starts**, since implementing against a
> locked-but-wrong spec is exactly the drift this pass exists to catch.

**Forward-looking architecture (his own, volunteered — high value):** **the voicing system may later belong
in `Core/` as a separated system, rather than each oscillator doing voice handling itself.** Today
`OvertoneEngine` owns its own pool, allocation, and stealing. If voice handling moves to `Core/`, that is a
significant future extraction and it fits Core's own stated identity from the Core grill Q1 (a bag of
independent general systems any plugin could use). → **Relevant to three docs at once**: this folder's
History/Open-questions, `Core/`'s eventual `_module.md`, and `plugin-vision.md` §7.

**The `noteOff()` multi-slot kill — NEW, UNCONFIRMED.** The developer thought the active plan already
carried a bug about "notes not being deleted once they stop playing." **Checked: it does not.** That
description matches `e2cb1cb`'s commit message ("`activeNotes` grew unboundedly via `push_back`… never
shrunk on note-off"), which is **already fixed**. The issue below is different and still open. He has not
confirmed it — "I don't know what you mean exactly with 'multi-slot kill' so I would have to investigate
later" — so it is filed as **unconfirmed**, appended to the plan's Known issues.

_Precise statement for his later investigation:_ `noteOff()` loops **every** slot and clears `isActive` on
**all** whose `midiNote` matches, while `allocateNote()` never checks whether that pitch is already
sounding. So if the same MIDI note occupies two slots — reachable when a second note-on for a pitch arrives
before its note-off (fast repeats, overlapping/sustained MIDI), and much more reachable **once a release
phase exists**, where a still-ringing released voice can share a pitch with a freshly struck one — a
**single note-off silences both**. Today's instant cutoff keeps the window narrow; the incoming AHDSR
widens it considerably, which is why it is worth resolving alongside that work rather than after it.

---

### Q6 — Is `OvertoneComponent` the lane or the swappable content?

**ANSWERED for the component question; the *parameter-ownership* half got a different answer than
`plugin-vision.md` §5 currently implies, and the developer flagged his own uncertainty on it.**

- **Demo scope: a single fixed-architecture oscillator. The lane system is deferred to V1.**
- **Current evaluation:** "`overtoneGenerator` & thus the UI part in `overtoneComponent` **are the
  oscillator, the swappable content within the lane**." → **My recommendation (1) is confirmed.** The
  folder's `_module.md` should be written as **"the additive generator — one oscillator type among
  several,"** not "the oscillator panel," and today's fusion of lane-level and type-level concerns should be
  described as **transitional**.
- **A dedicated lanes area is expected inside the future `Generate/` folder**, handling "all this swapping &
  moving around, as well as later implementing the panel oscillator components are dropped into." So the
  Chapter 5.1 `Generate/` reorganization should expect a lanes sibling alongside `Overtone/`, not just
  per-oscillator-type folders.

**The divergence — parameter ownership.** He wants the carried-over parameters to **stay inside the
generators themselves**, *not* belong to the underlying lane: "I was hoping that we could still maintain the
parameters which carried over values within the generator themselfs without having these parameters belong
to the underlying lane." Stated motivation: **it should make moving an oscillator from one lane to another a
lot easier.** Under that model, the mechanism becomes "**define behavior for each parameter of the
oscillator and how they carry over between swaps**" — per-parameter carry-over rules, rather than
lane-owned shared components.

> **⚠ Needs reconciling with `plugin-vision.md` §5 — flagged, not resolved.** §5 currently reads: *"Every
> oscillator **lane** carries components that are common to every type, so they persist unchanged across a
> type switch… the **lane is the stable compartment; the generator is swappable content**."* The
> user-visible outcome is the same either way (tuning survives a type switch), but the **ownership** is
> inverted — §5 puts the shared components on the lane; he wants them on the generator with carry-over
> rules. Two further consequences worth surfacing when this is settled: **(a)** §5 does not currently
> describe **moving an oscillator between lanes** at all — that is a new capability implied by his model,
> and it is the actual reason he prefers it; **(b)** if oscillators are portable between lanes *carrying
> their parameters*, then "the lane is the stable compartment" is weakened as a framing — the portable unit
> becomes the oscillator.

**His own stated uncertainty, recorded as-is:** "This is the split I am visualizing but **IDK if this is a
correct separation of responsabilities**. I guess **once the demo is done & V1 is being planned, we will
make a better judgement here.**" → So this is explicitly **provisional-pending-V1-planning**, not a
decision. The docs must present it as a *current lean with a named decision point*, not as the model.

---

### Q7 — `HarmonicEditor` has no config at all; the `Layout` struct and `harmonicTextScale`

**Codebase evidence established before asking:** `HarmonicEditor` is the **only Unit in the codebase with no
config** — zero hits for it in `src/Graphics/Configs/`, and its constructor takes no `ConfigKeys::`
argument, unlike `TuningComponent(ConfigKeys::TuningType, …)` and
`PresetBrowserComponent(ConfigKeys::PresetType)`. It holds ten authored values in a private `Layout` struct
instead. Separately, **Chapter 4.3's audit scope is `src/Graphics/Components/` and `src/Graphics/Units/`** —
it does not look in `src/Generators/`, so it would miss this.

**ANSWERED — confirmed oversight, with a genuinely important explanation of *why nobody noticed*.**

- **"Indeed this is an oversight, and we should have a config for the harmonicEditor as well."**
- **Why it stayed invisible — the insight of this question.** "Currently the whole **console system** is not
  implemented yet which means the same is true for any **live UI tweaking**, so it being missing was never
  revealed to be an issue." → A missing config has **no symptom** until live editing exists. The config
  system's practical payoff is gated on the Command/console window (`plugin-vision.md` §14), so *any*
  missing config is currently silent.

  > **Generalization worth acting on: `HarmonicEditor` is unlikely to be the only one.** If missing configs
  > produce no observable symptom today, then coverage cannot be validated by use — it has to be checked
  > structurally. Chapter 4.3 should therefore audit **config coverage per component**, not only hardcoded
  > values inside components it already knows have configs.

- **The geography framing is confirmed and adopted:** *"'It got skipped by geography, not by decision.' I
  also like that description & we should prevent chapter 4 from not catching it again."* → **Actionable:
  widen Chapter 4.3's scope** from two `Graphics/` folders to all `BaseComponent` subclasses regardless of
  folder.
- **The `Layout` struct's origin: "most definitely a leftover from the earliest efforts to extract key
  parameters of the component."** So it is a *proto-config* — the same extraction instinct that later became
  the config system, applied before it existed.
- **But not all ten values should graduate.** "This does not mean all 10 are ready to be placed in the config
  directly, some of these params might stay as hard coded values **not to be edited via the live UI editing
  system later**." → The criterion for config-worthiness is **"should this be live-editable?"**, decided
  per-value. _(Third appearance of the Graphics-grill Q12 "deserves it" filter: configs → interface space
  (Q2) → now individual config fields.)_ My own split suggestion — style values in, interaction values like
  `snapAmount` and the zoom range out — was not explicitly ruled on; treat it as an unconfirmed proposal for
  the Chapter 4 pass, not a decision.

**`harmonicTextScale = 0.561f` — origin recovered, and it is explicitly temporary.** It was "an attempt at a
**first fix** to the text size changing when the harmonicEditor zooms in or out." **"I'm not happy with it
now, so it is temporary & a better system should be implemented."**

> **⚠ Chapter 6.1(b) needs its fix re-scoped.** He correctly recalled that the plan already carries a related
> bug report — it is **6.1(b) "Text bleeds into the phase-slider row at high zoom,"** which names
> `harmonicTextScale (0.561f)` directly. But **6.1(b)'s prescribed fix is "lower `maxZoom` from 40"** — a
> band-aid that narrows the zoom range to hide the symptom, explicitly taken from the developer's own
> earlier suggestion. His position has since moved: the scale factor itself is the temporary thing and **"a
> better system should be implemented"** for text sizing under zoom. → 6.1(b) should be updated so it is not
> implemented as written; shrinking `maxZoom` would trade away zoom range to preserve a mechanism he has now
> disowned.

---

### Gap 8 (`maxNotes`) — RESOLVED without a question; the vision doc already answers it

`maxNotes = 32` currently lives in `PluginProcessor.h:65` and is passed to
`OvertoneEngine::prepareToPlay(…, maxNotes)`. `plugin-vision.md` §7 (LOCKED) already states: *"The **32
ceiling is a `Constants.h` value** (§16) and a purely CPU/practical bound — unlike lanes/slots, voice count
does **not** feed the DAW parameter budget… so it is freely tunable, not a param-model constraint."*

So this is **not an open design question — it is drift against an already-locked decision**, on two counts:
(a) the constant is in the wrong file; (b) §7 also requires it to be **user-selectable 1–32 with a default
of 8**, whereas today 32 is both the ceiling *and* the fixed pool size, with no user parameter. → Recorded
as a **Chapter 4 centralization item** plus a §7-conformance gap; no grill time spent. _(Related, already
filed from Q5: the AHDSR/ADSR + per-voice/global wording drift in the same §7.)_

---

### Q8 — The two `OvertoneComponent` leftovers from the extraction

**ANSWERED — both confirmed as leftovers, both routed by the developer into Chapter 5.**

- **(a) The dead `AudioProcessorValueTreeState::Listener`** — declared with an empty `parameterChanged`
  override and **never registered anywhere** (`addParameterListener` appears only in `HarmonicEditor.cpp`).
  Verdict: **"clearly remove, leftover code from old implementation."** It dates from the old repo, where
  the harmonic sliders lived in `OvertoneComponent` and genuinely needed to hear parameter changes; the
  2026-06-25 extraction took the sliders *and* the registration, leaving the inheritance orphaned.
- **(b) The public `registry` member** — verdict: **oversight**, make it private. And a forward rule stated
  explicitly: **"if future access is needed that should be provided through a get method, not by having the
  field public."** So a later lane system or preset/randomization enumeration gets a `getRegistry()`
  accessor, not a reverted public field.
- **Routing (his call):** "both fixes are small enough that we can put them as part of the general codebase
  cleanup chapter of the currently active plan." → **Written into Chapter 5 as three checkboxes** (the two
  fixes + a build/screenshot verify), with the evidence inlined so the chapter stands alone.

_Both items are the last visible residue of the Q1 extraction — worth stating in the History section as such,
since together they are the clearest evidence of how the split actually happened (the behavior moved, the
scaffolding didn't)._

---

### Q9 — `harmonicAmount` 256 → 512: when, and was it reasoned?

**ANSWERED — and it inverts my hypothesis. The bump was caused by *having to publicly justify the number*.**

- **256 was based on a mistaken belief.** "Originally I was mistaken in believing 256 harmonics would cover
  the whole audible range when played at a lower octave. **I was mistaken.**" So the original figure was not
  a placeholder or a scaffold — it was a **wrong technical assumption**, held from 2025-11 through the whole
  old-repo era.
- **The error surfaced while researching the video** — "in researching the video I for the **first time** had
  to justify the choice. That is where the **Harmor reference** came to be & **that is also the moment I
  realized I needed to double it**." So the Harmor precedent is not the *origin* of 512; it is the reference
  he found **while checking a number he had never had to defend**, and the doubling followed.
- **My hypothesis was wrong** and is recorded as such: I proposed that 512 had always been the target and the
  gap-period rewrite simply typed the target in. Not so — the target *was* 256, and it changed because
  explaining it exposed the error.
- **Timeline fit:** video research → filmed early April → posted 2026-06-30. The bump therefore lands in the
  gap period around video prep, consistent with 256 surviving to the last compiling old-repo commit
  (`f3a3369`, 2026-01-21) and 512 being in place by `d01275f` (2026-06-26).
- **Status: LOCKED.** "This is a locked decision at this point, as it **matches another plugin's convention,
  so people will be familiar already with this range**. It should also cover most use cases nicely." →
  Two stated grounds: user familiarity (the §1 "adopt the common language" principle) and practical coverage.

> **⚠ Corrects an existing claim in the plan's Graphics 2.1(a) findings.** That section currently reads: *"The
> generator was scoped at **64 harmonics with 512 as the target**."* That is a misreading of the video.
> **64 harmonics was only ever implemented *for the video*** — "I never actually tested like this during the
> actual development." So 64 is a presentation artifact, not a development scope, and it was never a step on
> the way to 512. The 2.1(a) line is corrected in place.

> **Meta-principle, and the strongest evidence yet for why this whole documentation pass exists.** A
> long-held technical assumption survived ~8 months of development untouched, and was corrected **the first
> time it had to be explained to someone else**. This is the same mechanism the Graphics grill found (writing
> docs across a subsystem surfaced the inheritance-vs-composition inconsistency, `lessons.md` 2026-07-04) and
> it converges with the developer's stated purpose for this work in Q5 — documentation as a way to *reach* a
> correct design faster, not merely to record one. → Graduation candidate for `docs/lessons.md`.
