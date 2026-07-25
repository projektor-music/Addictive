# Graphics History & Evolution — Grill Transcript

_Live-streamed Q&A session, 2026-07-23. Chapter 2.1(b) of `docs/plans/2026-07-17_codebase-cleanup.md`._

**Purpose.** Fill the gaps the mechanical reconstruction (2.1(a)) could not reach — the *why* behind design
reversals that git and the archived plans record only as facts. This file is the raw record, written as the
session happens (the direct lesson of a previous history-grill whose output was lost by not being captured
live). It is an **input**; the distilled reasoning lands in the `History & evolution` sections of the
`docs/human-documentation/src/Graphics/` docs afterward.

**Rule for this session:** nothing here is inferred. Every answer is the developer's own words or a faithful
paraphrase confirmed with him. Gaps he can't fill stay marked as gaps.

---

## Gap list driving this session (from 2.1(a))

1. **Why percentage-normalized layout was abandoned** for FlexBox + absolute pixels against 1300×700. _(top question)_
2. Why the 16-primitive component taxonomy (`Knob`/`Switch`/`Dot`/`Line`/shapes…) was dropped for the smaller function-first widget set — and which of those are still roadmap vs. abandoned.
3. Whether the slope↔normalized conversion contract from the 2025 issue doc was ever fully implemented, or only its preset half.
4. The `Components/` vs `Units/` vs `Configs/` split criterion (applied everywhere, stated nowhere).
5. Whether `PanelComponent`'s subclassing was a deliberate choice or an accident of history.
6. Whether `ConfigFactory`'s singleton+map shape was weighed against alternatives, or adopted because `ColorManager`/`FontManager` were already singletons.
7. Whether skin-format alpha is still wanted (the `Transparent`-non-importable decision was made "pending" it).
8. Residual: does any of the incomplete FFT code deserve recovering; why a *new* repo in June; the unexplained 2026-05-01 date.

---

## Session checkpoints

- **Checkpoint 1 (after Q7):** the entire 2.1(a) driving gap list is cleared. Q1 percentages/maintainability ·
  Q2 taxonomy · Q3 Components/Units origin · Q4 PanelComponent inheritance · Q5 ConfigFactory singleton (+
  the project-wide *go-&-fix-later, demo-is-the-checkpoint* meta-principle) · Q6 skin alpha · Q7 value-domain
  contract. Residual gap-8 items (FFT recovery, new-repo reason, May date) were resolved in the pre-grill
  message or remain the developer's own marked unknowns. Beyond this point the grill moves into per-widget
  *evolution* detail not on the original list.
- **Checkpoint 2 (after Q10):** emergent branches covered — Q8 slider interactions (absolute↔relative-to-saw
  slope; three reuse tiers), Q9 wrap-vs-custom (slider reasoned, buttons/menus AI-delegated & reversible),
  Q10 single-functionality granularity principle (unifies all the `X`→`XHorizontal`/`XVertical`,
  `Button`→`ButtonText`/`ButtonIcon` splits; answers the icon-button branch by implication). Natural synthesis
  point: the pre-identified high-value threads are exhausted and Q10 tied them together.
- **Checkpoint 3 (after Q12):** config system now covered in depth — Q5 (singleton + meta-principle), Q11
  (reactive→proactive origin; recompile-churn trigger; config↔manager-consolidation link; margins reactive),
  Q12 (the "deserves it" priority-stack filter). Plus developer-raised Core-bound threads captured for later
  (manager split→consolidate reversal; Cordic removal; ParameterConfigs/Constants centralization = Ch.4).
  The architecturally-central `src/Graphics/` threads are now well-covered; remaining value is in
  *specific-component* history the developer personally recalls (early-era fine-grained changes already
  declared accepted-lost).
- **Checkpoint 4 — GRILL COMPLETE (after Q13).** Final volunteered round captured: the slope-feature
  location arc (parent class → slider `LookAndFeel` → slider function → `HarmonicEditor`, the headline
  abandoned-attempts find), the Nov/Dec workflow context, `BaseComponent`-need-from-resizes confirmation, the
  `BaseInteractiveComponent`-should-reach-panels forward note, minimize-harder-than-close, and the
  repeated-open/close **untested-behavior** concern (Known-issue candidate). Developer signalled wrap.

**➡ NEXT STEP (a fresh session): transfer this working doc into the real docs.** This file is the
self-contained input; the raw chat is disposable. The transfer = write `History & evolution` sections into
the `docs/human-documentation/src/Graphics/` docs (plan steps 2(b)/(c)), graduate the flagged conventions
(Ctrl-fine; granularity rationale; control-shape-follows-data; go-&-fix-later methodology into
`plugin-vision.md`), and file the Known-issue candidates (repeated open/close testing gap; preset-serialization
drift; Cordic removal) into the plan's Known issues. Do it **all at once** when the Graphics history is
complete, per the developer's instruction — not piecemeal.

---

### Q13 — Final round (developer-volunteered specifics)

**The slope feature's *location* wandered across four homes — the headline "abandoned attempts + why the
successor won" find of the session.** Getting the slope functionality right in Nov/Dec was "a nightmare." The
interaction model is "very unique and relies on a lot of audio background knowledge to understand why both
input methods should work the way they do," and the assisting LLM "was not familiar with this part" and "had
a hard time nailing where in the codebase it should implement the slope feature." It was tried, in order:
1. **the parent class**,
2. **the sliders' `LookAndFeel`** (this is the 2025 `SlopedBoxSliderLookAndFeel` the old-repo issue doc
   post-mortems — ties his memory to the recovered evidence),
3. **the slider function itself**,
4. **`HarmonicEditor` owns it** ← current, and "feels correct because it is behavior local to that component
   and all the controls are captured in there."

So the final placement rule the History doc should state: **slope lives in `HarmonicEditor` because it is
behavior local to that component, with all its controls co-located there** — reached by elimination after
three worse homes, not chosen first. Enriches Q8 and the 2.1(a) slope arc with the *why-here* at the end.

**Workflow context for the Nov/Dec era (explains the chaos + the accepted-lost gaps):** the developer wrote
**most of the code himself** then, using web-based LLM interfaces "mostly for the theoretical questions." He
then shifted to having the LLM "generate whole functions… which in the beginning was not a success." This is
*why* early history is chaotic and poorly captured — the tooling/workflow itself was in flux.

**`BaseComponent`'s origin confirmed + sharpened:** "the actual need for the `BaseComponent` itself was
identified in the **design stage of the resizes implementation**," with the benefit that "it simplified the
implementation of shared functionality massively." Consistent with 2.1(a): the resize-driven cross-cutting
needs (uniform is-resizable query, default-size-from-config) are what forced a shared base — the base class
was *built* in the 2026-07-05 component-manager plan but its *need* was identified while designing resizes.

**Forward-looking design note (not history — flag it):** `BaseInteractiveComponent` as the home for
accessibility/keyboard identification is liked, but "**it might need to reach more broadly — it should likely
also include select panels for the navigation.**" So the accessibility base may need to cover *some panels*,
not only interactive leaf widgets. → Candidate design item for the keyboard-nav/accessibility work; record as
an open forward-consideration, not a settled fact.

**Minor history:** minimize & close "took a bit of time"; **close was easier than minimize**.

**⚠ Untested-behavior concern (Known-issue candidate, not history):** repeated **open/close of the same
"thing"** — where "thing" ranges from a component *type* down to something as granular as "the 3rd
`OvertoneGenerator` in a row with no other generators in between" — is **currently untested**. The developer
worries some earlier-implemented functionality "is not up to par," which is part of why this retroactive
design pass is useful. → Belongs in the plan's **Known issues / testing-gaps**, feeding a future test case.

**`PanelComponent` early history: accepted-lost.** "Definitely went through some stuff, but most of that
might be old history and poorly reconstructable, including from memory." → Do not attempt reconstruction;
mark lost-and-accepted like the rest of the Nov/Dec era.

---

## Session direction & handling (developer, after Q10)

- **Keep everything in THIS working doc until the whole `src/Graphics/` history is finished** and detailed
  enough; then commit and write into the real `docs/human-documentation/` History sections **all at once**,
  not piecemeal — because later answers are expected to cross-reference and refine earlier ones ("more
  crossover between different thoughts… on why things work a certain way"). So: no partial graduation, no
  per-question commits; this file accumulates until 2.1(b) is called done.
- **Accepted-lost gaps (explicit):** the **November–December development was chaotic**, with wide changes
  spread across the codebase that the **loose pre-strict-commit era did not capture nicely**. Deeper
  individual component changes from then are "likely lost, and I am OK with that." → Do **not** spend effort
  trying to reconstruct fine-grained pre-2026-06 component evolution; mark it lost-and-accepted and move on.
  (Consistent with 2.1(a): git can't reach before 2026-06-26 anyway, and the old repo's early commits are
  coarse.)

**Cordic will be removed** for the demo release or the open-source cut. Grounded against current code:
`src/Core/Util/Cordic.*` is **dead code** — referenced only by its own `CordicTests.cpp`, unused by the audio
path (the recurrence relation superseded it, per 2.1(a)'s generator arc), and carrying a **known unfixed
`Cordic::cos()` sign bug** that has survived exactly because nothing consumes it. So removal is deleting the
last trace of the abandoned intermediate generator implementation. _(Core/Util topic — flagged for that pass
and for the Known-issues list; noted here because it was raised in this session.)_

**Thread menu the developer opened (for the rest of 2.1(b) and beyond):**
1. **Config parameter-assignment growth** — parameters/fields moved *into* the configs more and more as "what
   the main functionality of the plugin was" became clear. _(Graphics/Configs — native to this pass; grilled
   as Q11 below.)_
2. **Managers: split → re-consolidate reversal** — first expanded into multiple parts (clearer seams, each
   part easier to edit independently), now deliberately kept **mostly in one file** (file structure
   simplifies massively). A real two-way reversal with reasoning on both sides. _(Core/Managers — captured
   below so it isn't lost, but belongs to the `Core/` pass.)_
3. **Moving crucial parameter info into `ParameterConfigs.h`** and **essential global constants into
   `Constants.h`** — an ongoing centralization effort. _(Core — this is literally Chapter 4 of the active
   plan; flagged there, not grilled here.)_

**Captured-now (Core-bound, from thread #2), so the reasoning survives:** the managers were *first* split into
multiple parts because clearer **seams** made each part easier to edit in isolation; the *current* direction
reverses toward keeping them **mostly in one file** because it **simplifies the file structure massively**.
Both directions have an explicit rationale (seam-clarity vs. structural simplicity) — a clean
"abandoned-approach + why-successor-preferred" pair for the eventual `Core/Managers` History doc. The
2026-07-10 Manager/Importer merge (`GraphicsImporter` folding into `ColorManager`; `UserSettingsManager`
owning its own load/save) is the visible edge of this consolidation.

---

## Q&A

### Q1 — Why was percentage-normalized layout abandoned?

**Correction to the framing: the layout change was a *symptom*, not the root cause.** The realization that
something had to change came **earlier** than the resizes work. The real problem: a positioning system where
**each component implemented its own position *and* all its configuration logic inside itself** was
"massively unmaintainable." That is the root reason **both** the config system **and** the inheritance-based
component structure were created — pulling positioning/config *out* of the individual components.

On the layout mechanism specifically: percentages *could* have been kept. FlexBox won because **the resize
logic being implemented "would fit better with a flexbox over percentage-calculation-based
implementations"** — i.e. it was a fit judgment about the resize behavior, not that percentages were broken.

Intertwined with it, and requiring real decisions at that stage:
- **Fixed sizes for non-resizing items** — and "later even a *set* of values" (the per-axis
  `std::optional<int>` width/height the 2.1(a) `Configs/` pass already traced).
- **Window-size persistence across reloads.** If the user changed the default size, the layout has to be
  **computed at the default (reference) size first** — to find element positions — and **then upscaled to
  the actual size**. There was a **bug where the plugin opened at a non-default size** and the resize
  calculations went wrong. The developer is unsure whether persistence landed before/during/after the
  resizes implementation, and notes commit discipline was looser in this stretch, so **how well this is
  captured in git is itself uncertain** — a marked gap.

**Framing of the whole effort:** the will to do all of this came **almost immediately after picking the
project back up once the video was out**. Turning the half-year-old interface ideas into a real, flexible
interface system has *been* the start of this project's current phase, with a "very capable & flexible
interface system" as the eventual goal.

**Reconciliation against shipped code (not re-grilled — answerable from the repo).** The scaling mechanism
that actually shipped is a **discrete downscale-only step ladder**, fully documented in `conventions.md`'s
"Global (editor-wide) downscale step" entry: `GlobalScaleManager` (a Core singleton) computes
`min(editorW/1300, editorH/700)`, snaps it *down* to the nearest rung of
`Constants::componentScaleSteps = {0.5,…,1.0}`, and every fixed-axis component renders at that single step via
an `AffineTransform`. `UserSettingsManager` persists `editorWidth`/`editorHeight` (defaulting to the 1300×700
reference). So the developer's "compute at default size, then **upscale** to actual" recollection is a
**memory artifact** — the shipped design *downscales* from the reference and is deliberately downscale-only
(auto-upscale under an allotted-space rule is circular; a future user-facing zoom would be a separate opt-in
list). Recorded here as a divergence, not a design gap; correct me if the *history* differs from the
shipped mechanism. (This machinery is Core-side; its own design-reasoning belongs to the later `Core/` pass,
not this `Graphics/` one — noted so it isn't re-grilled then either.)

_Status: Q1 answered — percentages abandoned as part of a maintainability-driven refactor (config +
inheritance extraction pulling positioning/config out of components), FlexBox chosen as the better fit for
resize behavior; the persistence/scaling detail is already captured in `conventions.md`. The
non-default-startup-size bug is recorded as a real past event in the loose-commit era (git capture uncertain),
not pursued further._

### Q2 — Why the 16-primitive taxonomy was dropped

**It was never a *design* that got replaced — it was a naïve wishlist written before the code existed.** The
old repo's vault was "one of the very first things I wrote, most of it before I started coding." Despite past
JUCE exposure in university classes, the developer had "forgotten the actual requirements of what JUCE
components needed" and "had a very different vision for the plugin" at that point. So the 16-type list
(shape primitives + generic widgets + structure) reflects an *imagined* framework, not a real one.

**Codebase evidence settles the "built or just listed?" sub-question mechanically:** the old repo's
`Source/Graphics/` only ever contained real files for `Button`, `Panel`, `ColourManager`, `FontManager`,
`GraphicsImporter`, `BoxSlider` (+ its `LookAndFeel`s) and `HorizontalViewport`. **None** of the shape
primitives (`Dot`/`Line`/`Square`/`Rectangle`/`Triangle`/`Circle`/`Ellipse`) or `Knob`/`Switch`/`TabList`/
`Tab`/`Container`/`Window`/`Label` were ever built. So the taxonomy is an **abandoned plan, not abandoned
code** — the survivors (`Button`, `BoxSlider`, `Panel`, `Viewport`) are exactly the ones that had a real
consumer, and they were later renamed function-first and split by role (`Button` → `ButtonText`/
`ButtonIcon`) per the naming convention.

**Standing caveat the developer attached:** he expects to keep learning JUCE "basically the whole demo
period," is "prepared to hit a strong blocking point" that forces a redesign/refactor, and is "open to
further changes still" to the component architecture — while hoping to avoid them as the plugin's complexity
grows. So the current widget set is *settled-for-now*, not asserted as final.

**Q2b — `Knob`/`Switch` future: DEFERRED, not abandoned.** Both are expected "at some point… built as they
are needed," likely first for the **output component**. The governing principle is the real find here: **the
input-control type is chosen to match the underlying data and the mental model users already carry for it**,
not applied uniformly. His own examples: **harmonic volume → a slider**, because that's how people know
additive synths (Vital, Harmor); **oscillator output gain → a rotary knob with a draggable text label just
below**. Explicitly "not locked-in design choices," just his current mental model — but the *principle*
(control shape follows data + user expectation) is the durable part, and is a candidate to graduate into
`conventions.md`/`plugin-vision.md` once it's been applied a second time.

### Q3 — Origin of the `Components/` vs `Units/` split

**It emerged, and the original driver was folder scale — not the domain-wiring definition the current doc
leads with.** "It emerged pretty much immediately once we started on the `TuningComponent`. We then had
primitive & composite components in one folder; quickly it would be a 100+ file folder with just everything
if it kept going with that structure." So:
- **The original cut was primitive-vs-composite**, made to stop `Graphics/` becoming one giant flat folder —
  a pure organization decision, triggered the moment the first composite (`TuningComponent`) existed.
- **The sharper "a Unit is where generic widgets get bound to named audio parameters" criterion is a later
  rationalization** (the `Units/_module.md` text was written during the 2026-07-04 human-doc grill, well
  after the folder existed). It's a true description of what Units turned out to be, but it is *not* why the
  folder was created.
- **Confirmed this-repo invention:** the old repo's `Graphics/` was flat and had no `TuningComponent`; the
  split has no pre-history before 2026-06-27.

_History-doc framing: present the primitive/composite scale motive as the origin, and the domain-wiring
definition as an after-the-fact sharpening — not as the founding rationale._

### Q4 — Was `PanelComponent` subclassing deliberate?

**Original choice = inheritance because JUCE is inheritance-native; not a weighed comparison.** "I started
using inheritance because JUCE uses it naturally" — that same JUCE-idiom pull "may also have been one of the
reasons it was later re-adopted." So the 2025 decision had *a bit* of reasoning (follow the framework's
grain), but "I don't think it was a carefully weighed option against other options."

**The throughline (confirmed):**
1. **2025 — inheritance from day one**, because JUCE's own `Component` model is inheritance-based
   (`OvertoneComponent : public PanelComponent` exists at `0b13e01`, 2025-11-02, the moment the additive
   generator started — predates this repo).
2. **A short composition period** followed, which "at some point… was a bit of a mixed mess" (mixed
   inheritance/composition).
3. **Unification onto inheritance** once "the need for a unified design" arrived — inheritance was "the
   better option." This is the 2026-07-05 component-manager base-class hierarchy, where composition was
   formally proposed and rejected (the reversal 2.1(a)'s `Components/` section recovered).

So the 2026 rejection of composition wasn't a fresh idea shot down — it was the *resolution of a real
mixed-mess period*, landing back on the framework-native choice that had been the instinct all along.

### Q5 — Was `ConfigFactory`'s singleton+map weighed against alternatives? → a project-wide meta-principle

**Directly: no — pattern-matched, not weighed.** "I have so far not relied on any deep performance analysis
or carefully set-up design choices." The singleton was adopted because he likes the concept — "a thing that
lives somewhere that I can call & get information from," an **analogy for a runtime database** — and because
`ColorManager`/`FontManager` already had that shape. Not a set choice: "I don't think a singleton is a set
choice once we find issues with it," and he acknowledged the multi-instance/per-skin hazard raised in the
question as a real potential issue. Performance considerations "should at some point be made for sure."

**The meta-principle (the real deliverable of this question — applies far beyond `ConfigFactory`):**
> The developer works **vision-first, deep-technical-decisions-later** — self-described "a bit of a go & fix
> later guy," deliberately *not* producing a full technical design up front, and "slowly closing the gap
> between my vision for the plugin & the deep technical decisions that need to be made" as he develops. He is
> candidly unsure whether this is optimal. **The finished demo is the designated checkpoint** to evaluate
> which systems actually work and how much must be adapted — and this applies globally: "it might happen to
> the `ConfigFactory` being a singleton, or the… inheritance vs composition, or whatever else."

**Framing consequence for the History docs:** many current architectural choices (the singleton managers, the
inheritance model, the config system's shape) are **provisional-pending-demo, not asserted-final.** The docs
should record each with its *current* rationale but flag that the demo is an intended re-evaluation point —
matching how the developer actually holds them. Strong candidate to graduate into `plugin-vision.md` as a
stated development methodology, since it's the single fact that most explains *why* decisions look the way
they do across the whole codebase. See [[feedback-future-proof-over-locally-simplest]] — the two coexist: he
picks the extensible option *within* a decision, while holding the decision itself open to demo-time revision.

### Q6 — Is skin-format alpha coming? / is partial transparency foreseen?

**Not yet considered; deferred with a likely forcing function.** "I honestly have not yet thought about that
at all." In the moment it "seems like something we don't need." But he **foresees analyzers needing
semi-transparency** in the future, and thinks **user-controllable transparency could roll into that** work
when it happens — implementation to be decided on encounter. So:
- **Today's state is settled by omission, not by a permanence decision:** 6-hex RGB skins, `Transparent` a
  binary developer-only sentinel, no partial alpha anywhere.
- **The anticipated trigger is analyzers** (spectrum/wave displays that need to overlay semi-transparently),
  not skinning per se — the format change would come for *rendering* reasons, and user-skin alpha would be a
  passenger on it.
- Consistent with the Q5 meta-principle: an unmade decision awaiting the concrete need, not a closed door.

### Q7 — Was the 2025 four-layer value-domain contract fully implemented?

**Resolved largely from code — and the gap-list's own guess was backwards.** The 2025 issue doc
(`docs/extra/`, old-repo vault) laid out four layers: human-readable **presets**; normalized+sloped **slider
draw value**; 0..1 **APVTS**; a **separate readout element** for human-readable display. Current state:
- **Slider ↔ APVTS slope conversion: IMPLEMENTED, and exactly as the 2025 doc concluded.** `HarmonicEditor`
  de-slopes on the way to the parameter (`calculateInverseSlopedSliderValue` → `setValueNotifyingHost`) and
  slopes on the way back — and critically this lives in the **component's logic, not a `LookAndFeel` draw
  path.** That is the precise resolution the 2025 post-mortem reached ("untie it from drawing… implement the
  scaling in the processor part of this component instead of the editor"), and the reason the old
  `SlopedBoxSliderLookAndFeel` was deleted. **This is the clean Graphics-side history finding.**
- **Human-readable presets: NOT implemented.** `PresetSerializer` saves the **raw normalized APVTS**
  ValueTree/XML (its "readable" flavor is git-diffable *test fixtures*, not human-readable domain values). So
  the 2025 guarantee — *store domain values so a later range change doesn't break existing presets* — is
  **not in place**; presets today would break on a range change, the exact failure the 2025 reasoning set out
  to prevent.
- **Separate readout element: NOT built** (no consumer yet — there's no live human-readable readout in the UI).

**Answer: the 2025 human-readable contract was consciously SUPERSEDED — but not closed.** "At some point in
the development of the null-testing system, the call was made that presets likely should use the **standard
JUCE import path**, likely to make everything easier." So the switch from human-readable-domain-values to the
normalized-APVTS ValueTree dump was a **deliberate pragmatic simplification made during null-testing work**,
not drift/oversight. Whether to switch back to human-readable is explicitly open — "this is something the
demo should answer" (again the Q5 demo-checkpoint pattern).

**New goal surfaced:** he wants to **guarantee some form of basic preset compatibility between the different
(separable) plugins.** That ties to the module-separability theme (plugin-vision SEP), and is a *reason* the
question stays open — a shared preset format across the split-out plugins may push back toward a more
portable (possibly human-readable) representation than a raw per-instance APVTS dump. **This is Core /
plugin-vision territory, flagged for that pass, not resolved here.**

_History-doc framing: the 2025 four-layer contract is **half-shipped and half-superseded** — record the
slider↔APVTS slope half as *realized (and as the resolution of the 2025 LookAndFeel bug)*, and the
human-readable-preset half as *deliberately set aside during null-testing for the standard JUCE path, pending
demo-time re-evaluation, with cross-plugin preset compatibility as the live pressure that keeps it open*.
Not "superseded" full-stop, not "still governing" — precisely half-and-half._

### Q8 — The slider interaction-design decisions (Ctrl-fine, snap-at-0.5, slope-aware reset)

**Context that anchors all of it — what the slope slider actually does:** it renders the *same* harmonic
data **two ways and blends smoothly between them** — **absolute volume** at one extreme, **volume relative to
a standard saw-wave harmonic series** at the other. Every interaction below exists to make editing usable
across that blend. (This is the fullest statement yet of *why the slope control exists*; the 2025 recon only
had the mechanism, not the absolute↔relative-to-saw framing.)

The three behaviors sort into **three different architectural homes** — important for the base-class docs:
1. **Ctrl-drag = finer control → a plugin-wide interaction convention ("common language").** "Ctrl gives you
   finer control over something" — and notably **"in some cases might not even be a parameter"** (e.g. it
   could refine a zoom or a non-parameter gesture, not just a value). So this is *not* slider-specific; it's a
   project-wide input convention. **Candidate to graduate into `conventions.md`** and to live at a shared
   interactive-input layer rather than being re-implemented per widget.
2. **Snap-at-0.5, bypassable under fine control → a reusable slider behavior.** The snap "interacted strangely
   with finer control" in the region around the snap point, so fine mode bypasses it. The developer expects
   this to become a **more common pattern** — explicitly cites **panning with a bypassable 0.5 snap** as the
   next case — so it belongs as **reusable graphics-layer behavior** (a `BaseInteractiveSliderComponent`-level
   affordance), not a `HarmonicEditor` one-off. Confirms it stays in the Graphics folder.
3. **Slope-aware reset (reset target depends on *another* parameter) → special-case, uncertain reuse.** The
   double-click reset value depends on the current slope. The developer is unsure this generalizes — "not a
   very common pattern, but has to work here." So record it as **HarmonicEditor-specific for now**, not a
   promoted shared behavior, pending a second consumer.

_Base-class-doc consequence: when writing the `BaseInteractiveSliderComponent` History section (2(b)), note
that Ctrl-fine (plugin-wide) and 0.5-snap-bypass (slider-family) are the *reusable* interaction primitives,
while slope-aware reset is a Unit-level special case — three different reuse tiers from one feature commit._

### Q9 — Why wrap `juce::Slider` but build buttons/menus from bare `Component`?

**NOT a single principle — two different provenances, and the honest version matters more than a tidy rule.**
The elegant hypothesis ("wrap when the native's value is logic; build custom when its value is appearance")
was **half wrong** and the developer corrected it:
- **Sliders (wrap `juce::Slider`): a real, developer-owned reason.** "For sliders we needed indeed a lot of
  the boilerplate of a fully-functional slider already being in the JUCE base class." So wrapping was a
  deliberate reuse decision — this half of the hypothesis holds.
- **Buttons / `MenuItem` / `MenuDropdown` (bare `Component`): an AI decision the developer accepted on trust,
  not a reasoned rejection of `juce::Button`/`ComboBox`/`PopupMenu`.** "That was mostly an AI decision which I
  assumed was somewhat more informed than me, as it had access to the JUCE documentation & I have not read
  the parts of those specific components ever." He does **not** claim it's less work, and it is **explicitly
  reversible**: "if the need arises to later have them inherit from their actual component we can do that
  later still."

**Broader finding (flag for all the History docs):** some `src/Graphics/` decisions are **developer-reasoned**
(the slider wrap; the composition→inheritance reversal; the Components/Units split) and others are
**AI-suggested-and-accepted-on-trust** (the custom bare-`Component` buttons/menus). These carry **different
confidence and reversibility**, and the History sections should **not** dress the delegated ones in
invented principled rationales — record them as "chosen on the assistant's recommendation, not independently
re-derived; open to revisiting." This is itself the CLAUDE.md "never invent a why — mark it unknown" rule
showing up as a live distinction in the record.

### Q10 — `ViewportHorizontal` horizontal-only → the single-functionality granularity principle

**Immediate answer:** the viewport "was initially needed in only one direction, so that is how it was built."
Both-directions-at-once is expected to be rare — "maybe only an effects patcher." A vertical or 2D viewport
is *not* foreseen as a near-term need.

**The real find — a unifying principle stated explicitly for the first time:** "since we split buttons &
labels per main functionality, the same can be done for viewports and their directions… I guess it is to
guard having too many complex components that do many many things." So the project deliberately prefers
**many small single-main-function components over few complex multi-purpose ones**, and *directionality
counts as a functional axis to split on* (horizontal vs vertical viewport = two components, not one
configurable one).

**This retroactively unifies several earlier findings as one decision:**
- `Button` → `ButtonText` / `ButtonIcon`
- `TextLabel` → `TextLabelStatic` / `TextLabelDraggable`
- `BoxSlider` → `BoxSliderHorizontal` / `BoxSliderVertical`
- `Viewport` → `ViewportHorizontal` (and a future `ViewportVertical` rather than a 2-axis one)

…are all the **same granularity principle**, not four independent naming calls. **It also answers the
icon-button branch implicitly** — `ButtonIcon` is a separate component for exactly this reason, so that thread
needs no separate grilling.

**Graduation candidate:** `conventions.md` already carries the *primary-function-first naming* rule; this adds
its **deeper rationale** (avoid god-components; split on functional axes including direction). Worth enriching
the existing convention entry with this "why," since the naming rule is currently recorded as a naming rule,
not as the component-granularity philosophy it actually expresses.

### Q11 — Growth of the config surface: reactive → proactive, and *why* config exists at all

**The pressure shifted over the project's two phases — this is the sharper origin story for the whole config
system:**
- **Stage 1 (early, pre-AI): purely reactive.** Values were "hardcoded into place as they were needed." That
  **immediately flagged a future problem**: tweaking the interface meant **massive numbers of small code
  changes and many recompilations.** ← This is the concrete pain that motivated the config system, sharper
  than 2.1(a)'s "monolithic = unmaintainable": the specific cost was *edit-recompile churn*.
- **Stage 2 (current, AI-assisted): the realization + the shift.** The insight was that you can **extract
  configuration *from* functionality and push it to a separate part of the plugin** — which "then opened the
  door for it being **editable**." So config extraction solves *two* things at once: kills the recompile
  churn, **and** unlocks the day-two skin/live-tweak-export goal (edit style without touching code). The
  config design was chosen to make that editability achievable "quite easily," alongside future editing of
  the other managers.
- **Now: fully proactive.** "We now fully proactively implement new functionality that deserves it into the
  `ConfigFactory`." And if that shape hits limits, the alternatives floated in Q5 (DI, a `PluginEditor`-owned
  factory, …) are on the table as replacements — the go-&-fix-later posture again.

**Config-growth ↔ manager-consolidation are causally linked (not two unrelated reversals).** Making config
*editable* requires an **"input surface"** — the place in the plugin where edits are entered. Under the older
seam-split manager architecture, adding that surface "would maybe mean another file added" for it; so the
interface's growth toward editability actively **pushed toward the simpler, consolidated manager file
structure.** Interface pressure drove a Core-side structural decision — a genuine cross-module cause worth a
cross-reference between the two History docs. _(⚠ **terminology note for the final write-up: do NOT use the
phrase "functionality-spread-over-multiple-files"** — that's the developer's casual in-session label. Find a
cleaner term, e.g. "the seam-split manager architecture" or "the multi-file manager layout.")_

**Q11(b) — margins/padding (Chapter 4.4) is REACTIVE, not the proactive-skinnability principle.** It arose
from concrete display problems: **text not fitting in the `TuningComponent` drag-labels**, **general
interface clutter**, and **borders not being clearly defined.** So even in the now-proactive era, this
particular addition is a reaction to real rendering issues — frame it that way, not as "the config surface
proactively reaching the next property class."

_Boundary still governing (from `Units/_module.md`, confirmed consistent): skinnable surface (colors, fonts,
named sizes, outline geometry, and now spacing) → config; a component's internal layout-proportion math →
hardcoded local constant, deliberately not skinnable._

### Q12 — The "deserves it" criterion for proactive config extraction

**It is NOT "skinnable = in." The governing filter is a priority stack:**
1. **PRIMARY — developer live-tweak benefit.** The strongest dictate is design need, phrased as a literal
   test: **"Would future-me benefit from being able to set this aspect of a component in a live-tweaking
   setting?"** i.e. does exposing it speed up *his own* design iteration. This is the first question asked of
   any new property.
2. **SECONDARY — future-user benefit.** If users may benefit too, it can be added — but **bounded**:
   - **Positioning is excluded** — "user modification can quickly get out of hand" with position.
   - **Scale mostly excluded** — "maybe some scale stuff makes it in, but unlikely."
3. **PRAGMATIC/TECHNICAL filters that can veto even a "yes" above:**
   - **Keep the entry count as small as possible** — the shared config system is kept lean deliberately, and
     **final builds will get a de-duplication pass** once a final default design exists (dupe roles collapsed
     then).
   - **Structural/behavioral assignments stay recompilation-only** even when he'd *like* to tweak them — e.g.
     **keyboard-navigation assignments** and the **menu system** are not expected to become config entries;
     they'll be changed by recompiling. So "I'd like to edit it" is *not* sufficient — it must also fit the
     config model and earn its entry.

**Applied to the concrete example asked (corner-radius / glow / animation-duration / hit-test-padding):** the
distinguishing question is #1 — would live-tweaking it help him iterate on the *look/feel*? Visual style
(radius, glow) → yes; behavioral/structural (hit-test padding, and by analogy nav/menu assignments) → stays
hardcoded. Positioning → no regardless.

**Planning consequence he flagged:** identifying these proactively is meant to be helped by the **new
mid-term, per-stage planning** (the active plan extends `plugin-vision.md`; future sprints planned with this
lens, "maybe even a dedicated session" to sweep for config-worthy properties) — **but with a self-caveat that
pre-emptively adding config entries may itself be bad** (over-extraction has a cost). Ties back to the Q5
go-&-fix-later posture: proactive, but not recklessly so, with the demo as the correctness check.

