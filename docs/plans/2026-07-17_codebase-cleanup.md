# Codebase Cleanup — Implementation Plan

## Context

This plan follows directly on `docs/plans/2026-07-13_overtone-pitch-modulation-implementation.md`, which
is now functionally complete and awaiting the developer's own manual review/archival. That plan's own
"Known issues" section flagged one item as genuinely cleanup-shaped rather than perf/UX-shaped (parameter
properties hardcoded outside `ParameterConfigs.h`) — that seeded Chapter 4 below. The rest of this plan's
scope was dictated directly by the developer in a follow-up session, once "many more specifics" (promised
when this plan was first created) were actually given. Six chapters, in an order chosen for dependency
reasons explained per-chapter below (root docs first, since several later chapters — Human Documentation
especially — lean on `conventions.md`/`glossary.md`/`structure.md` being current; the developer's own
stated order is preserved as the *content*, just resequenced):

1. Root `docs/` coherency pass (structure/conventions/glossary/plugin-vision).
2. Human Documentation: close out `src/Graphics/`, then write the rest of `src/`.
3. Code comment conventions (Doxygen blocks *and* single-line `//` comments), including making comments
   standalone (no plan/doc refs) — needs a grilling session first to settle the actual convention,
   explicitly covering `Core/` and `OvertoneEngine`, not just Graphics/Config classes.
4. Constants & config centralization (the original carried-over item, broadened).
5. General codebase cleanup (leftover, still intentionally under-scoped).
6. Interface changes (placeholder — developer will dictate specifics later).

This is a new, separate plan, not a continuation of the pitch-modulation one (which stays untouched in
`docs/plans/` per its own lifecycle rules until the developer archives it manually).

## Status

> # ✅✅ THIS PLAN IS FINISHED — closed 2026-08-09.
>
> # ▶ It is NOT the active plan any more. Do not resume it, and do not add to it.
> # ▶ It stays in `docs/plans/` awaiting the developer's own manual review and archival.
> # ▶ Read it for two things only: the **Known issues** list at the bottom (the first input to whatever
> #   plan comes next), and §6.5 (the written-up diagnosis behind its own dedicated plan).
>
> **All seven chapters implemented, every checkbox resolved, and the four manual checks the automated
> suites structurally cannot perform were run by the developer on the closing day.** Three passed; the
> fourth found one real bug and it was fixed the same day. Final verification: **32/32 screenshots
> 0.00%**, unit suite fully green, `check_comments.py` 0 across 106 files.
>
> ## What closed it, 2026-08-09
>
> **1. §6.5's placement — ruled: it gets its own dedicated plan.** Direction was already chosen (fork
> JUCE's VST3 wrapper so `SampleAccurate` is genuinely sample-accurate under host automation); the open
> question was *where the work lives*, and the answer is **not here** — Chapter 6 is UI bugs found in
> manual testing, and this touches the audio path and a vendored third-party module. **§6.5's section
> stays in this file as the diagnosis; it is a reference, not a work item.** Two things went with it:
> - **The `lessons.md` entry is written** — deliberately *before* the fork, because the finding justifies
>   the fork and has to survive whether or not the fork ever ships.
> - **The empirical confirmation moved with it and must go first there.** ⚠ Its diagnostic
>   `analyze_pitch_steps.py` **no longer exists** — it lived in a cleared session scratchpad. Budget for
>   rewriting it into `scripts/`, not for finding it.
>
> **2. The four manual checks — run, with one failure worth keeping.** 6.1 (max-zoom label overflow) ✅,
> 6.6 (host automation follows) ✅, 6.7 (scroll-drag border) ✅, and **6.3 ❌ → fixed**: the header's
> close/minimize outline flared `Color_1` blue on hover where the preset browser's does not change.
> `HeaderButton_Outline`'s hover is now `Foreground_3` and all three ramps mirror the browser
> value-for-value.
> - **This is the lesson the plan ends on.** 6.3 had been *reasoned* safe on 2026-08-08 — "the outlines
>   were already close" — from reading two hex ramps side by side. `Foreground_2`/`Foreground_3` differ by
>   three units per channel while `Color_1` is bright blue, so the divergence was never small; it was just
>   invisible in the one state anything automated can render. **A colour decision defended on paper is not
>   verified until it is seen**, and a screenshot suite that renders idle state only cannot see a hover.
>
> ## ▶ The two things to carry forward
> - **Known issues (bottom of this file)** — the first input to the next plan. **The most useful entry is
>   the menu scroll lag**: reported, reproducible, *not fixed*, and filed with a correction attached —
>   this plan's earlier "virtualization is the wrong fix" measured the cost of *opening* a menu, not
>   *scrolling* one, so **virtualization is plausible again**. Measure the scroll path specifically, and
>   rule out buffering/opacity/over-repaint first.
> - **§6.5's dedicated plan**, not yet written. With it plus one successor, the 1–2 plan cap is full.
>
> ## ⚠ The most useful thing in Known issues right now
> **Scrolling a 400-preset menu lags.** It is filed with a correction attached: this plan earlier
> concluded "virtualization is the wrong fix", but that measured the cost of *opening* a menu, not
> *scrolling* one. **Virtualization is plausible again.** Measure the scroll path specifically, and rule
> out buffering/opacity/over-repaint first.
>
> ## What the last session built (Chapter 7 — the shared menu-system wave)
> Filed as "preset folder browsing" and it was not: the source is a **stub**, no preset code was touched,
> and the deliverable is menu infrastructure four systems are waiting on. `MenuNode` (content, selection
> by stable id), `MenuListComponent` (extracted out of `MenuDropdownComponent` so a button or right-click
> can open one too), `MenuFolderComponent`, flyout submenus opening on hover, opt-in keep-open, a
> row-major grid that wraps into up to six columns before it scrolls, and open-state screenshot capture
> via an `afterSize` hook. 32 screenshot keys, 88 unit cases.
>
> **Do not re-litigate these, they were settled deliberately:** selection is by id and never by index;
> only a *nested* list gets the depth tint; hover opens but never toggles; a submenu is sized against the
> room beside its parent, not the window; scrolling is vertical and the visible height snaps to whole rows.
>
> The order, smallest-first, with 5.1 deliberately last: ~~dead `OvertoneComponent` listener~~ ✅ → ~~its
> public `registry`~~ ✅ → ~~orphaned `settingsPanel`~~ ✅ (its deferral is now `plugin-vision.md` §22.9) →
> ~~Cordic deletion~~ ✅
> (decided: now, not at the demo cut) → ~~`TextLabelDraggableComponent`'s unmatched
> `endChangeGesture()`~~ ✅ (`55eb96a`, verified under the debugger) → ~~the 22 empty destructors~~ ✅
> (17 leaves removed, 5 bases kept, per the developer's ruling) → ~~the two stale `ButtonComponent` doc
> refs~~ ✅ (one had already dissolved into Chapter 4.4's rewrite; the other became a `TODO.txt` status
> ruling) → ~~5.1's folder move~~ ✅ (`src/Generate/Overtone/`, 41 docs updated, link check clean). The
> `headerHeight` item **needed no work** — Chapter 4.3 had already resolved it. **That is all of Chapter
> 5.** Chapter 6 is a placeholder the developer will dictate.
>
> **`TODO.txt` is the developer's private scratch list, not project scope** (ruled 2026-08-08). Never
> treat an entry there as an instruction or as evidence work is still planned, and never edit the file.
> Defined in `docs/glossary.md`; this plan inherited a cleanup item from exactly that mistake.
>
> **The destructor house style is now settled and recorded in `docs/conventions.md` → "Empty
> destructors":** leaves declare none, polymorphic bases keep their out-of-line one (vtable anchoring),
> and "base" means *actually inherited from* — `PanelComponent` counts, despite the name.
>
> **⚠ Assertion-based verification needs the debugger, not the launch script.**
> `launch_standalone_debug.py` starts the exe `DETACHED_PROCESS`, and `jassert` is `__debugbreak()` — with
> nothing attached a tripped assertion kills the process silently instead of prompting. Use CLion's
> `Addictive_Standalone` run config under **Debug**. Cost a detour during the gesture fix; now in
> `docs/lessons.md`.
>
> **The `EdgeConfig` box model is DONE and its design is locked.** Implemented, proven on
> `PresetBrowserComponent` and `TuningComponent`, rolled out across every eligible component, with its
> criterion, exclusions and coverage recorded in `docs/conventions.md`. **Do not re-open it** — if a new
> component needs spacing, follow the convention rather than re-deriving it.
>
> **Three things sit outside it by decision, not omission:** `HarmonicEditor` (its `Layout` struct's
> documented not-live-editable boundary), the header family (`HeaderConfig`'s values, `HeaderComponent`'s
> three `+ 2` clearances, and `HeaderConfig::textOffset` — all reserved for the developer), and the
> slider/viewport families (structurally unable to derive `BaseComponent`).
>
> **⚠ The one genuinely unfinished thing this chapter uncovered is in Known issues, not here:**
> `BaseInteractiveSliderComponent`/`BaseViewportComponent` re-declare **none** of `BaseComponent`'s
> contract, so no slider or viewport can carry a margin — and that family is also still a version behind
> on the fixed-size contract, using its own `isResizable()` pure virtual. Worth scoping deliberately.
>
> **What the two proofs established, so it does not get re-litigated:** authored gaps are always even
> (a sum of two margins); an outer inset is padding + one margin; `fillAll()` is banned on anything
> with a margin; `drawRect` does not bleed but `drawRoundedRectangle` does; and with `textHeight`
> capped by the content box, a vertical margin pixel comes straight out of a font size while a
> horizontal one does not.
>
> *(Every per-decision detail — the developer's rulings on gap values, the closed "authored edge means
> the real per-side inset" question, the margins-add rule, the `drawRect` bleed correction — now lives on
> its own checkbox below, or in `docs/conventions.md` where it binds future work. This Status is
> deliberately short again; it grew to forty lines while 4.4 was in flight and that content is not
> needed to pick the plan up now.)*
>
> **⚠ Tooling trap, still worth knowing:** `run_screenshot_tests.py` only writes `*.new.png` when
> `--details` is passed. Without it the percentages are current but the images are stale. Always pass
> it before inspecting a render, and prefer a throwaway `juce::UnitTest` that logs real bounds over
> inferring layout from pixels.
>
> **The `EdgeConfig` design itself** — CSS naming, the four arities, the horizontal-then-vertical 2-arg
> divergence, the keyed-like-`StateColorConfig` shape, and the six rejected alternatives — was settled in
> a grilling session on 2026-07-26 and is written up in §4.4 below and in `docs/conventions.md`. It has
> not changed since, and every step of the build validated it rather than revising it.
>
> **✅ 6.2 was folded into 4.4 and is fixed.** `TextLabelDraggableComponent`'s font came from a flat
> `textHeight` derived from neither width nor height, so it rendered outside its own box. `textHeight` is
> now a maximum capped by the content box, applied across all six configs carrying it. The clipping is
> gone by construction rather than by tuning — the font is derived from the box, so it cannot outgrow it
> at any size, which is why the starved variant fixed itself too.
>
> ### ✅ 4.3's last two items closed 2026-07-26
> **`OvertoneConfig` exists**, holding the panel key as a **child key** so `OvertoneComponent` still takes
> one key rather than two — the child-key pattern pointed at a *base class* rather than at composed
> children, which is the same mechanism as `TuningConfig`'s four keys in the opposite direction. Its first
> field is the row split the coverage audit found orphaned. **`PluginEditor` gets no config** ("not for
> now"); its chrome stays in `Constants.h` as the stated exception, and it remains the one component the
> awarding rule cannot resolve — the blocker is that it is a `juce::AudioProcessorEditor` rather than a
> `BaseComponent`, not whether it deserves one. Revisit when the live-editing system is designed.
>
> ### ✅ Everything else in 4.3 is closed — audit, rulings, and eight commits
> The audit is under §4.3 "Extraction audit result": every `paint()`/`resized()`/layout method across
> `Graphics/`, `Generators/` and the root plugin files, read against what each component's config actually
> offers. All seven 2026-07-17 candidates still existed (line numbers all shifted — Chapter 3 moved them),
> and **three findings were added that list missed.**
>
> **The audit's main result was that the candidates did not all belong to 4.3**, and the checkbox was
> written as if they did. Executed as:
>
> | group | what | outcome |
> |---|---|---|
> | **A** | one concept, many configs | `textHeight` → 4 configs; `outlineWidth` → 4 configs; the ⭑Ctrl fine-drag ratio → `Constants.h`. **One pass per concept, never file-by-file** |
> | **A1b** | `HeaderConfig`'s inverse problem | `textHeight` → **`textHeightRatio`**, a fraction of the header's own height |
> | **B** | one config, component-local | `ViewportHorizontalConfig::scrollAmount`, `PresetBrowserConfig::gap`. **B2 dropped** (Tuning ratios stay), **B4 dropped** (header bars) |
> | **C** | nothing to move it into | `PluginEditor`'s four literals → `Constants.h` |
> | **D** | correctly hardcoded | no action; re-confirmed `TuningPanelComponent` still has no hardcoded values |
>
> Every one verified at **26/26 screenshots 0.00%** — each was a relocation with no intended visual
> change, so any diff would have been a bug in the move.
>
> ### ▶ The three rules this section produced, all binding from here on
> 1. **A shared concept is standardized in one pass across every config it touches, never one file at a
>    time** — fixing them individually is what produces the divergence the convention exists to prevent.
>    Same name, same type, same getter shape.
> 2. **When a component's font is derived from a dimension its config already owns, the authored value is
>    the *fraction*, not the pixel count** — and it takes a **different name**, because same-name-same-
>    semantics cuts both ways.
> 3. **A disowned design does not get centralized, it gets replaced.** Extracting values out of a
>    mechanism you intend to rewrite spends effort preserving it *and* promotes those values into a config
>    that advertises them as tuneable. This is why `HeaderComponent`'s bar drawing was dropped, and it is
>    the same call as `harmonicTextScale`.
>
> ### ✅ `HarmonicEditorConfig` exists and the six values have moved
> The class lives at **`src/Generators/OvertoneGenerator/Units/HarmonicEditorConfig.h`** — *not* in
> `Graphics/Configs/Units/` with the other two Unit configs. `ConfigKeys::HarmonicEditorType` was added,
> `ConfigFactory` gained its fifteenth family, and `HarmonicEditor`'s constructor now takes a key like
> every other Unit. Verified: **26/26 screenshots at 0.00%**, `check_comments.py` 0 across 98 files,
> `unittest` clean apart from the known-red `Cordic` suite.
>
> **✅ Its one manual check was done** — the slope slider's double-click reset, verified by the developer
> 2026-07-26 ("Slope resets correctly on double click"). *This Status previously still listed it as owed;
> corrected 2026-08-09 — the checkbox at §4.3 had been ticked all along.*
>
> ### Decisions taken while executing, all four put to the developer first
> The plan had left these open; they are now settled and binding on what comes next:
>
> 1. **A plugin-specific component's config lives next to the component, not in `Graphics/Configs/`.**
>    `Graphics/` is a *reusable* library, so generator-specific data stays out of it. Costs one
>    `Generators/`-rooted `#include` in `ConfigFactory.h`, marked in place. **Keys are the exception —
>    every key still goes in `ConfigKeys.h`.** Now in `docs/conventions.md`. **This applies directly to
>    `OvertoneComponent`'s config when it is written.**
> 2. **The two checkboxes were one commit** — a config class with no fields has nothing to hold.
> 3. **The five geometry values stay in `Layout` and remain unruled** — `controlBarHeight`, `controlGap`,
>    `contentPadding`, `labelHeight`, `textWidthThreshold`. The 2026-07-17 pass *proposed* them as config
>    material but nothing ever decided it. Only `harmonicTextScale` is deliberately excluded (disowned).
> 4. **The two `static` slope helpers gained a `float snapAmount` parameter** rather than becoming
>    non-static members. Staying static keeps them pure, which is what lets the listener lambda call them.
>
> ### ⚠ The binding convention this section produced — read it before writing any config
> The coverage audit found a third state (`OvertoneComponent` and `TuningPanelComponent` *pass* a "does it
> resolve a config?" check while having nowhere to put their own interior values, since both inherit
> `PanelComponent`'s shared `PanelConfig`). The developer's ruling rejected the framing entirely:
>
> **A config is awarded, not automatic — only components that actually require live editing get one.**
> Now in `docs/conventions.md` → "Component and config architecture". `TuningPanelComponent` gets **no**
> config (structural util panel); `OvertoneComponent` gets **its own**. A component without a config puts
> its values in named constants **in its own header** — not bare literals, and not `Constants.h`.
>
> This is why the plugin will not end up with a live-editing surface full of parameters nobody edits, and
> it applies to every component written from here on, not just this chapter's.
>
> ### From 4.2, still relevant to the rest of 4.3:
>
> - **`Constants.h` now has a stated admission criterion** — widget-level tuning values belong on a
>   component's config; that file is for facts that are the same everywhere. 4.3 is the other side of
>   that same line, so apply it in the opposite direction.
> - **The editor-chrome constants are a stated exception, not a precedent.** They sit in `Constants.h`
>   only because `PluginEditor` resolves no config. **`PluginEditor` is therefore a config-coverage gap
>   of exactly the `HarmonicEditor` kind** — 4.3's coverage checkbox should catch it.
> - **Count readers, don't just judge placement.** `Constants::draggableTextLabelSensitivity` had zero
>   readers because it had already migrated to a config and nobody deleted the original. 4.3 will move
>   more values into configs and can leave the same residue.
> - **`PanelComponentTests`' duplicate of the private `PanelComponent::lowerOffset` was deferred to
>   4.3**, since the fix is an accessor on `PanelComponent`.
>
> ### Nothing in 4.1 or 4.2 is outstanding.
>
> All four of 4.1's checkboxes are ticked. Seven constants (`coarsePitchStep`,
> `harmonicVolumeMin`/`Max`/`Step`, `harmonicPhaseMin`/`Max`/`Step`) are in `ParameterConfigs.h`,
> `ParameterRegistry.cpp` reads them, and both mirrored docs were updated in the same pass. Verified
> green three ways: null tests 3/3 bit-identical, screenshots 26/26 at 0.00%, `check_comments.py` at 0.
>
> **The naming convention 4.1 settled is now binding on everything after it** — it lives in
> `docs/conventions.md` → "General engineering conventions", not only in this plan. `<name><Property>`,
> ordered `ID, Min, Max, Step, Default`, and its corollary that a value the algorithm or the framework
> fixes gets **prose, not a constant**. That corollary has already been applied four times (the four
> `AudioParameterInt` steps, slope's `0..1`, zoom's integer step, the snap target `0.5f`) and is the
> single most reusable thing to carry into 4.2 and 4.3.
>
> **Start 4.2 from the table further down this Status block** ("What Chapter 3 handed directly to
> Chapter 4") — those sites are already located, so 4.2 does not need to rediscover them. Note that
> `PluginProcessor::maxNotes = 32` is drift against a locked vision decision that says it belongs in
> `Constants.h`, and `PanelComponentTests` duplicates `PanelComponent::lowerOffset` as a bare literal
> `3` because the field is private with no accessor.
>
> ### ✅ 4.3's "Zoom, slope & snap controls" is fully executed — nothing outstanding but the manual check
> All six fields are in `HarmonicEditorConfig` and all three prose-only values are documented in its class
> doc. The one thing worth carrying forward is *why* that section had to be re-ruled: its first pass
> guessed that the *geometry* values were config material while the *interaction* values "may belong with
> the component", and the ruling reversed it completely. **The plausible split — "behaviour stays,
> appearance moves" — is the one to distrust.** What actually decides it is whether a user would ever want
> to edit the value live, which is the same filter the awarding rule below applies to whole components.
>
> ### ✅ Chapter 3 is complete and needs nothing further
> `scripts/check_comments.py` reports **0 findings across all 97 files.**
> Chapter 3's five checkboxes are all ticked. The comment convention is settled in
> `docs/conventions.md` → "Code comments", enforced mechanically by `scripts/check_comments.py`, and
> every file in `src/` now satisfies both it and the judgment half in `CLAUDE.md`.
>
> ```
> python scripts/check_comments.py       # expect: TOTAL 0 (97 files, src/), exit 0
> ```
> **That is now a gate, not a survey.** A non-zero result means something regressed — treat it as a
> failure, not as work still outstanding.
>
> ### ▶ What Chapter 3 handed directly to Chapter 4 — start 4.3 from this list
> Reading `src/` line by line to write contracts turned up every uncentralized value in it. These are
> already located, so 4.3's audit does **not** need to rediscover them, and each site now carries a
> comment saying why the literal is there:
>
> | site | value | why it is hardcoded |
> |---|---|---|
> | `ButtonTextComponent::paint` | `14.0f` | `ButtonTextConfig` has `getFont()` but **no text-height field** |
> | `ButtonIconComponent::paint` | `14.0f` | same — `ButtonIconConfig` has no height field |
> | `MenuDropdownComponent::paint` | `14.0f` | same — so a dropdown's trigger and its own rows can disagree in size, since `MenuItemConfig` **does** have `getTextHeight()` |
> | `TextLabelDraggableComponent::paint` | `18.0f` | same — `TextLabelDraggableConfig` has no height field |
> | `ViewportHorizontalComponent::mouseWheelMove` | `150.0f` | `ViewportHorizontalConfig` carries **no styling at all**, only a fixed size |
> | `TuningComponent::resized` + both column helpers | `0.6f`, gaps of `3`/`10`, ratio `0.6f` | interior proportions are local constants, so not live-editable |
> | `PresetBrowserComponent::resized` | `gap = 2` | local constant |
> | `HarmonicEditor::Layout` | ten values | **the whole struct is the missing `HarmonicEditorConfig`** — already 4.3's named candidate. Do **not** extract `harmonicTextScale`; it is disowned |
>
> **4.3's audit is scoped to `Graphics/` and would miss `HarmonicEditor` again** — it sits under
> `Generators/OvertoneGenerator/Units/`. Widen the scope or name the file explicitly.
>
> Also for 4.2: `PluginProcessor::maxNotes = 32` is drift against a locked vision decision that says it
> belongs in `Constants.h`, and `PanelComponentTests` duplicates `PanelComponent::lowerOffset` as a bare
> literal `3` because the field is private with no accessor.
>
> ### The five folders, all done 2026-07-26 (286 findings → 0, in seven commits)
>
> | # | folder | was | notes |
> |---|---|---|---|
> | 1 | `src/Core/` | 42 | `GlobalScaleManager.h`'s four stale `effectiveScaleStep()` refs closed |
> | 2 | `src/Generators/` | 39 | `OvertoneEngine` included. **2 bugs found** |
> | 3 | `src/Graphics/` | 145 | three commits (Configs / Components / Units). **2 bugs found** |
> | 4 | `src/Tests/` | 53 | **1 bug found** |
> | 5 | `src/` root | 7 | `PluginEditor.cpp`'s stale `resized()` comment reworded, not deleted |
>
> Every folder was verified with `run_screenshot_tests.py` before committing — comment-only edits
> still have to compile, and 26 baselines at 0.00% is the cheapest proof. Each folder was then
> re-checked one check at a time, not just in aggregate.
>
> ### ⚠ Four real defects came out of this chapter, plus three gaps. **Read Known issues before Chapter 4.**
> Writing a contract means verifying it, and that is what found them — "allocates nothing" and "these two
> images are the same size" both turned out to be false.
>
> **Defects, none fixed (each is a behaviour change, not a comment):**
> 1. `OvertoneEngine::noteOn()` allocates on the audio thread, ~1024 times per note-on.
> 2. `retuneHarmonics()`'s amplitude recovery is wrong for negative-frequency harmonics — latent, gated
>    on `frequencyOffsetAliasingEnabled` being on.
> 3. `TextLabelDraggableComponent` calls `endChangeGesture()` unmatched on any plain click, which
>    **asserts in Debug**. Reachable by a single click on a tuning field, and a one-line fix.
> 4. `ScreenshotTestRunner::buildDiffOverlay()` reads out of bounds when render and baseline differ in
>    size — reachable via `--details` after editing an entry's dimensions.
>
> **Gaps rather than bugs:** four configs lack a text-height field (4 hardcoded font sizes, Chapter 4
> territory); `PanelComponentTests` hardcodes a private constant.
>
> **Two things *were* fixed:** `AddictiveAudioProcessorEditor::initialize()`, declared but never defined or
> called, was deleted rather than given an invented contract; and `coarsePitch`'s unit was answered by the
> developer 2026-07-26 and recorded — **semitones**, the same unit and range as `semitone`, float "for the
> ability of smooth pitch slides". The pair is therefore not redundant: the difference is continuity, not
> scale. **Chapter 3 is now waiting on nothing.** (One question remains open overall, but it belongs to
> Chapter 2 — see the bottom of this block.)
>
> ### What the script cannot see — three blind spots found the hard way
> These are why "the script says 0" was never sufficient, and they matter for any future pass:
> - **`no-block-method` accepts a `//` run as coverage.** `preceding_block()` returns `line-prose`,
>   which is only *reported* for classes (via `missing-asterisk`), never for methods. Four such
>   methods existed in `src/Core/` alone and appeared in none of its 42 findings.
> - **Nothing checks namespace-scope declarations.** The tracker only descends into classes, so `//`
>   or `/*` prose above a namespace, a namespace-scope constant, or a free function is invisible.
>   `ConfigKeys.h`'s entire naming-convention block was a `/*` nobody's IDE ever showed.
> - **Nothing checks file-header banners.** Ten files were missing the mandated Projucer banner —
>   `PresetSerializer.cpp`, `PluginEntry.cpp`, and every file in `src/Tests/UnitTests/`.
>
> ### Two convention points settled during the work
> - **`conventions.md` gained the data-member rule** it turned out not to have: public members get
>   `/** */` (they are surface), private members get `//` (no caller, so it is implementation
>   reasoning), decided by the rewrite test. Private *methods* keep `/** */`. Both forms had been in
>   use within a single file.
> - **The trailing-comment carve-out is enumerators only, and that boundary bit in `src/Tests/`.**
>   Both runners annotated their POD struct fields in an aligned trailing column — the nearest
>   possible neighbour to an enum's lookup-table shape. All 18 moved above their fields. If the
>   carve-out is ever revisited, a POD field list is the case that argues for widening it.
>
> ### One trap worth naming: `// NOLINT` does not survive being moved
> Six trailing `// NOLINT(...)` comments had to become `// NOLINTNEXTLINE(...)`. A bare `// NOLINT`
> on its own line does **not** apply to the following line, so moving them mechanically would have
> silently disabled six clang-tidy suppressions with nothing to surface it.
>
> ### ❓ What is actually still open — narrower than it has been described
> Earlier Status text called this "`PluginEntry.md`'s split rationale", which overstated it. The rationale
> *is* recorded and was confirmed by the developer 2026-07-25 — it is the model for the future per-section
> plugins, which is why it must stay separate, minimal and excludable. `PluginEntry.cpp` now carries that
> reasoning in a `/** */` block, closing an explicit Chapter 3 item that `PluginEntry.md`'s own Open
> questions had raised and that the folder-5 pass initially missed.
>
> **The one thing genuinely unanswered is narrower:** was the split *necessary* or merely tidy — would
> `Addictive_Tests` actually have failed to link with `createPluginFilter()` at the bottom of
> `PluginProcessor.cpp`, or would it just have carried a dead symbol? `8296f45`'s message frames it as
> enabling core reuse, not as fixing a break. **Nothing depends on the answer**; the comment and the doc both
> state the mechanism and the consequence, and assert nothing about necessity. A one-line answer would let
> the doc state the motive with confidence.
>
> **Also open, and this one is a real decision:** `CordicTests` is red and nothing runs it — see "The one
> thing that needs a decision from the developer" further down. Chapter 3 documented the suite as known-red
> rather than resolving it, because the resolution is a choice about `Cordic` itself, not about a comment.
>
> ### ⚠ Three rules that outlived Chapter 3 — they apply to Chapter 4 unchanged
> - **A green script is not evidence the work is good.** `check_comments.py` cannot tell whether a block
>   states the real contract, only that a block exists. Chapter 4's equivalent: a value living in a config
>   is not evidence it *belongs* there. Extraction for its own sake is the same defect as filler comments.
> - **Never invent a rationale.** Do not write a units claim, a threading claim, or a "this is configurable
>   because…" because it seems plausible. Read the code, read the mirrored doc, or ask. Chapter 3 left
>   `coarsePitch`'s unit blank for exactly this reason and the developer answered it in one line — that is
>   the cheaper path than a confident guess that gets trusted.
> - **Verify a sample of any script's findings against the source before trusting its totals.** This is how
>   every real problem in Chapter 3 was found. If you change `check_comments.py`, re-run its 15-case
>   `method_name()` table first (checkbox 3 lists the five parsing traps that were invisible in the counts).
>
> <details>
> <summary><b>📦 Chapter 3 archive — the five per-folder records (click to expand)</b><br>
> Kept for the reasoning, not because anything is outstanding. Nothing below needs action.</summary>
>
> ### ✅ Folder 1 record — `src/Core/`, 42 → 0 (2026-07-26)
> Ten files touched. Verified with `run_screenshot_tests.py`: 26 baselines, all 0.00%.
>
> - **Six empty `/* */` stubs became real class/namespace blocks** — `ColorManager`, `FontManager`,
>   `ParameterConfigs`, `ParameterRegistry`, `Constants`, `Cordic`. All six sit on the *most* documented
>   things in the folder; the mirrored docs carried the contract nearly verbatim, exactly as predicted.
> - **Nothing needed inventing.** Every contract came from the code or the mirrored doc. Two claims were
>   checked against the pinned JUCE source rather than assumed: `getRawParameterValue()` really does return
>   `nullptr` for an unregistered ID (so `getParameterValue()` really is UB there, since it dereferences),
>   and `juce::Colour`'s default constructor is `PixelARGB{0,0,0,0}` — **fully transparent, not black**.
> - **That second one corrected `ColorManager.md`**, which claimed "opaque black". It changes the severity
>   of the `get()`-inserts-on-miss hazard: a missing palette default draws *nothing*, not something wrong.
> - **`ColorManager`'s enum warning was pointing at the wrong function.** The trailing `//` said the
>   colour-name map lives in `loadFromString()`; it is one level down, in `applyGraphicsObject()`. Now a
>   `/** */` block on `enum Type` naming both places that have to agree with it.
> - **`Cordic`'s known-broken `cos()` is now stated at the declaration**, alongside the file's dead-code
>   status. It had been documented only in `Cordic.md` — a caller reading the header saw nothing.
> - **Deliberately not asserted:** no "audio-thread only" claims beyond what the code proves. The Managers
>   got "not synchronized" (verifiable: unlocked mutation) rather than a thread name. `coarsePitch`'s units
>   were left unstated because nothing in reach confirms them — flagged below rather than guessed.
>
> ### ✅ Folder 2 record — `src/Generators/`, 39 → 0 (2026-07-26)
> All eight files. Verified with `run_screenshot_tests.py`: 26 baselines, all 0.00%.
>
> - **`OvertoneEngine` is done, and it was the file the mirrored-doc prediction held best for.** A 22KB doc
>   against a 2.5KB header meant almost nothing needed inventing: the recurrence's performance argument, the
>   three retune branches, the phase accumulator's purpose, the fixed pool, and the missing envelope all came
>   straight across. The header now states RT safety, call order, ownership and units explicitly.
> - **⚠ Two real bugs came out of reading it closely enough to write the contracts** — both filed in Known
>   issues, neither fixed here (out of scope for a comment pass): `noteOn()` allocating on the audio thread
>   1024 times per note-on via `juce::String` parameter IDs, and `retuneHarmonics()`'s positive-root sine
>   recovery being wrong for negative-frequency harmonics when `frequencyOffsetAliasingEnabled` is on.
>   **This is the argument for the pass itself:** writing "allocates nothing" required checking, and the
>   check failed.
> - **`ActiveNote` is the case the convention was settled on**, and it earned it — the header now explains
>   why `phaseAccumulator` exists separately from the live oscillator state, which is the single least
>   self-evident thing in the project and was previously only in the mirrored doc.
> - **Three trailing `// NOLINT(...)` comments became `// NOLINTNEXTLINE(...)`** rather than being suppressed
>   with `check-comments-ignore`. A bare `// NOLINT` on its own line does not apply to the following line, so
>   the mechanical move would have silently disabled three clang-tidy suppressions.
> - **One contract-shaped comment was in the wrong file**: `.cpp`'s "generates a fully mono signal, should be
>   mapped to all channels" sat above the `processBlock` *definition*. It survives any rewrite, so it moved
>   to the declaration and the `.cpp` copy is gone.
> - **`HarmonicEditor`'s floating comment about *not* overriding `getFixedWidth()`/`getFixedHeight()`** was
>   orphaned in `public:` with no declaration under it. Both it and `TuningPanelComponent`'s equivalent are
>   now in the class block as an explicit "do not add these" — the second one names the compounding-scale
>   failure that adding them caused before.
>
> ### ✅ Folder 3 record — `src/Graphics/`, 145 → 0 (2026-07-26)
> **Split into three commits** rather than one — Configs, Components, Units — because 145 findings across
> 30 files is more diff than is reviewable in one go, and each sub-group compiles independently. Each was
> verified with `run_screenshot_tests.py` before committing: 26 baselines, all 0.00%.
>
> - **The `@param` reversal went as predicted: all 14 were deletions.** 13 class-block copies were
>   byte-identical to their constructor's. **`MenuItemConfig` was the exception the rule exists for** — the
>   class copy carried a `fixedHeight`-vs-`rowHeight` disambiguation the constructor copy lacked, and the
>   constructor's is the one CLion shows while you type the arguments. Merged before deleting.
> - **`ConfigFactory`'s 30 accessors got one shared contract in the class block, not 30 copies.** Repeating
>   a genuinely uniform contract 30 times is the filler this chapter warns against. What that block says was
>   read off the `.cpp`: getters are `map::at()` so a missing key **throws** with no default, and setters are
>   `insert_or_assign` so **a held config reference is not a snapshot** — it sees the new value.
> - **Contracts that existed nowhere before**, all read off the code: `PanelComponent::close()` **may
>   `delete this`** (undocumented, and the single most dangerous thing in the folder);
>   `currentState()` tests pressed before hovered *specifically* so dragging off a control keeps its Select
>   colour; and `HeaderComponent::drawHeaderBarsFloating()` sets no colour of its own, so it silently draws
>   in whatever `paint()` last set — unlike its non-floating sibling, which sets the accent colour.
> - **⚠ Two bugs found, filed in Known issues, not fixed here:** the `endChangeGesture()`-without-begin
>   assert on any plain click of a tuning field, and the four configs missing a text-height field that force
>   four hardcoded font sizes.
> - **`conventions.md` gained the rule this pass needed and did not have** — which comment form a *data
>   member* takes (public → `/** */`, private → `//`, decided by the rewrite test, private methods
>   unaffected). Both forms were in use within a single file, and no check covers members at all.
> - **Three `// NOLINT(...)` → `// NOLINTNEXTLINE(...)`** here too, same trap as folder 2.
> - **Deleted, not rewritten:** the Projucer template comment in `TextLabelDraggableComponent::resized()`
>   explaining where to put child bounds, in a body with no children.
>
> ### ✅ Folder 4 record — `src/Tests/`, 53 → 0 (2026-07-26)
> All fifteen files. Verified with `run_screenshot_tests.py`: 26 baselines, all 0.00%.
>
> - **Every unit-test suite now states what it covers *and what it does not*** — the "deliberately not
>   handled" dimension is the one that actually applies to a `Tests/` file, and none of the ten suites had
>   a block at all. `CordicTests` says outright that it is **known red**, which is the honest thing for a
>   suite nothing runs.
> - **⚠ One real bug, filed in Known issues:** `buildDiffOverlay()` reads out of bounds when the render
>   and baseline differ in size — and the path there runs *through* the guard that was supposed to make
>   size mismatches safe. Writing the "REQUIRES both images to be the same size" contract is what exposed
>   it, since the next question is who guarantees that, and the answer was nobody.
> - **The trailing-comment carve-out's boundary bit here.** Both runners annotate their `Result`/`TestCase`
>   POD fields in an aligned trailing column — the nearest possible neighbour to an enum's lookup-table
>   shape, and the convention's carve-out is explicitly enumerators only. All 18 moved above their fields.
>   Worth knowing if the carve-out is ever revisited: a POD field list is the case that argues for widening
>   it, and the aligned columns did read well.
> - **Nine `.cpp` files were missing the mandated Projucer banner** — every `UnitTests/` file plus
>   `Main.cpp`. No check covers that, and the whole folder had drifted together.
> - **I got a contract wrong and caught it against the code**: I first wrote that a screenshot key with no
>   baseline exits 0 "while having verified nothing". It does not — `Main.cpp` counts `New` toward its
>   failure total, deliberately, so an unapproved baseline cannot pass. Both CLI blocks now say so. The
>   enum's own "neither pass nor fail" wording is still right at the *runner* level; the two layers
>   genuinely differ, which is why the claim was so easy to get wrong.
>
> **One item still needs the developer's answer** — `PluginEntry.md`'s split rationale; see Known issues.
> It does not block any of the above.
>
> </details>
>
> ### The 2026-07-26 human-documentation readability pass — what it changed
> A final pass over all 66 docs for wording, formatting and accuracy. **The dominant defect was not wrong
> facts but docs narrating their own revision history** — "this order was corrected 2026-07-26", "an
> earlier version of this doc said X", struck-through open questions followed by "**Resolved**:". All of
> it is gone; the docs now record the historical timeline rather than the history of its discovery, and
> the general lesson moved to `docs/lessons.md` where it belongs. Also fixed:
> - **Template order violated in 5 docs** — `Open questions` sat *before* `History & evolution` in the four
>   `Components/Interactive/` docs (History had been appended rather than inserted when §2.1 retrofitted it).
>   **All 65 docs now match `_process.md`'s section order exactly.**
> - **`Graphics/Components/_module.md` had no History chapter at all** — the only doc missing one. Written
>   from facts already in the tree; **flagged in Known issues for your sanity-check**, since it is the one
>   section assembled by relocation rather than sourced from you.
> - **A mis-targeted link**: `FontManager`'s `Main` font alias linked to `src/Tests/Main.md`, the test
>   runner. **Link tree re-verified: 1606 targets, 0 broken, 0 case mismatches, 0 spaces, 0 bad prefixes.**
> - **A sentence garbled by the automated link pass** in `Configs/_module.md` ("The `docs/conventions.md`
>   of Chapter 4.4 is…"), where a path-shaped label had replaced a noun phrase.
> - **`_process.md` de-logged.** Its "Root & mirroring" section had become a progress log of counts that
>   went stale on the next commit — including a **"still owed"** claim that `Configs/`/`Units/` docs lacked
>   History sections when every one of them has had one for days. Replaced with durable coverage/precedent
>   statements; the ChatGPT-mining method it carried moved to "How reasoning gets sourced".
> - **Eight stale counts corrected** against the code (see Known issues) — plus one genuine mechanism error
>   in `PluginEntry.md`, **which needs a one-line answer from you** (Known issues).
>
> ### A second pass followed, focused purely on how the docs read
> - **Walls of text: 21 → 2.** Single paragraphs and bullets of 1100–1700 characters were split at existing
>   sentence boundaries, turned into lists where they carried an inline enumeration, or given sub-headings.
>   Nothing was cut. The two remaining are a blockquote and a bullet with a nested list — both already fine.
> - **Reference sections: every list of 14+ members is now grouped by role**, 23 ungrouped → 0.
>   `scripts/new_file.md` already did this and was the model.
> - **Long-form duplication removed** where two sections argued the same point at length: `ConfigKeys.md`
>   stated the `StateColorType` co-location rule twice at ~1500 chars each, and
>   `BaseInteractiveSliderComponent.md` retold `HarmonicEditor.md`'s "four homes" slope story in full.
> - **Sub-headings added to the four longest unbroken sections**, which ran 5500–6000 characters of
>   continuous prose (`Graphics/_module.md`, `Configs/_module.md`, `BaseComponent.md`).
>
> ### What §2.2(a) — the correction pass — actually found (2026-07-26)
> **Eight errors across six docs, all fixed.** Full detail lives under the §2.2(a) checkbox; the headlines:
> - **Two cross-doc contradictions**, the class the pass existed for: `OvertoneEngine.md` dated the engine's
>   first commit seven weeks late (`8c99041` instead of `0b13e01`, which committed empty stubs), and
>   `Core/_module.md` credited `ParameterRegistry` with definitions that live in `ParameterConfigs.h`.
> - **Three *stale* warnings** — docs still flagging the §7 ADSR-vs-AHDSR drift that was resolved
>   2026-07-25. **Accurate when written, wrong once the thing they pointed at moved.** Watch for this class
>   specifically in any future pass.
> - **Verification that scaled:** all **51 commit hashes** cited in the tree resolve against the two repos
>   and all hash/date pairs match except the FFT/IFFT pair (actually 2026-01, not December).
> - **⚠ That last one grew into the pass's biggest finding.** Challenged by the developer, cross-checked
>   against the **ChatGPT export**, and the result overturned the generator's whole narrative order: it is
>   `std::sin` → CORDIC → **recurrence relation** → **Fourier/IFFT (abandoned, January 2026)**, not
>   `… → Fourier/IFFT → recurrence`. The docs had reconciled git against recollection by **inventing an
>   unsourced mechanism** ("data loss") which then hardened into fact in two docs. Three docs corrected.
>   Data loss remains true of the old repo's broken *ending*, never of the *ordering*. His end-of-December
>   memory was accurate — it belongs to the CORDIC + recurrence burst, not the FFT half.
> - **Leftover-marker grep is clean** — no `[ENRICH…]`, no `**Unknown**`. Both parked gaps really are closed.
> - **Link tree re-verified after the edits: 1603 targets, 0 problems** (the only two hits are `_process.md`
>   prose *describing* the `](target)` syntax in inline code, not links).
>
> ### ✅ Cordic removal is now actually scheduled (2026-07-26)
> It had **no checkbox anywhere** — only a Known-issues note saying "do it in Chapter 4/5," which no chapter
> ever picked up. Now filed in **Chapter 5** alongside the other dead-code deletions. Its precondition
> (capture the reasoning first) is satisfied by `Cordic.md`. **Open: the timing** — the grill said "for the
> demo / open-source cut," but the red-test finding below is an argument for now.
>
> ### ⚠ The one thing that needs a decision from the developer
> **`CordicTests` is almost certainly RED and has been all along** — filed in full at the end of this plan.
> Two docs claimed the suite didn't catch the known `Cordic::cos()` sign bug; it does (it sweeps all four
> quadrants at a `0.001` tolerance). **Nothing runs it** — unit tests are the one testing system with no
> wrapper script. Derived by reading the code, **not by executing it**. Choose: delete `Cordic` (already
> wanted), fix the sign, or accept a known-red test until deletion.
>
> ---
>
> <details>
> <summary>Chapter 2 completion record (2026-07-25) — the folder work and the link passes</summary>
>
> **Every folder has human documentation:**
> `src/Graphics/` · `src/Core/` · `src/Generators/` · `src/Tests/` · `scripts/` · the root plugin files.
> **66 docs, 696 link targets, 0 broken** (outside `_process.md`'s own 4 illustrative placeholders — that
> count is the expected clean result, not a failure).
>
> ### ⚠ THE DOC ROOT WAS RENAMED 2026-07-25: `docs/human documentation/` → **`docs/human-documentation/`**
> Every link in the tree is now a **project-root-relative path** (`docs/…`, `src/…`) — never `../`, never
> `/…`. **This is the convention now**; `docs/conventions.md` → "Markdown links in docs" and
> `_process.md` → "Linking" are the sources of truth. Cause and full reasoning: §2.2(c1).
>
> **Read this tree in Obsidian.** The repo root doubles as the vault root, so root-relative = vault-relative.
> **CLion's markdown preview resolves neither link form** — this was tested after the conversion and
> corrected in §2.2(c1); an earlier claim that CLion wanted root-relative paths was wrong. Accepted cost:
> `## Source files` links are least useful in Obsidian, which can't usefully open a `.h`/`.cpp`.
>
> ### What is left in Chapter 2 — **§2.2's ENTIRE LINK PASS (c) IS DONE.** Two passes remain.
> - **(c1) Link targets — ✅ DONE 2026-07-25.** 691 targets rewritten across 65 files, 434 labels
>   normalized, doc root renamed.
> - **(c3) Trailing `## Source files` chapter — ✅ DONE 2026-07-25.** 56 docs migrated, Related half
>   populated across 63.
> - **(c2) Missing links — ✅ DONE 2026-07-25.** 310 inline links added, first-mention-per-doc.
> - **Tree now: 1592 link targets, 0 problems.** Up from 693. The sweep is idempotent.
>
> - **(b) ChatGPT-export triage — ✅ DONE 2026-07-25**, the day it landed. **Both `[ENRICH FROM CHATGPT
>   EXPORT]` gaps are CLOSED** and the markers removed from `Core/_module.md` and
>   `Core/Managers/_module.md`. 427 conversations → 47 plugin-relevant → ~6 real design history. Raw
>   export **gitignored** (`docs/extra/chatgpt/`). Details in §2.2(b).
>
> - **(a) Correction pass — ✅ DONE 2026-07-26.** Eight errors across six docs. Summary at the top of this
>   block, full detail under the §2.2(a) checkbox.
>
> ### ✅ No open questions from the export triage — all answered 2026-07-25
> **`Frequency[]`** was dropped to test pure saw setups and because nothing in the current algorithm used
> it — **deferred, not rejected**, with a live carried-forward requirement that **the plugin still opens on
> a saw wave by default**.
>
> ### ✅ Fresh input the correction pass (a) had to account for — it did, and this is where the errors were
> A second triage pass — prompted by the developer catching the first one dismissing debugging threads by
> title — recovered **three architectural findings that changed four docs after they were already
> written**: the **2025-12-25 abandonment of the per-sample additive model** (the project's largest
> reversal, now in `OvertoneEngine.md`), the **2025-12-25 origin of `ParameterConfigs.h`** (now in
> `ParameterConfigs.md`, and the ancestor of Chapter 4.1), and the **2025-10-26 wrap-or-rebuild-JUCE
> decision** (now in `Graphics/_module.md`, sharpening the `lessons.md` inheritance-vs-composition item).
> **(a) started with those four docs as instructed, and the instruction paid off** — `OvertoneEngine.md`
> alone carried four of the eight errors. `ParameterConfigs.md` and `Graphics/_module.md` verified clean.
>
> </details>
>
> ### Owed to other chapters — already written into them, listed here so they are not lost
> - ~~**Chapter 3**~~ — **✅ DONE 2026-07-26.** The staleness checkbox was widened to cover single-line `//`
>   comments, and both known instances are closed: `GlobalScaleManager.h` (×4, rewritten contract-only) and
>   `PluginEditor.cpp` (×1, reworded — the ordering requirement is real, only the named function was gone).
>   The widened sweep also caught three the list did not know about: `ColorManager`'s enum warning naming the
>   wrong function, `ColorManager.md`'s "opaque black" claim, and a Projucer template comment in
>   `TextLabelDraggableComponent::resized()`.
> - **Chapter 4.3** — scope now widened past `src/Graphics/`, plus a **config-coverage-per-component** check.
>   `HarmonicEditor` has **no config at all** and therefore **no screenshot coverage** either; missing configs
>   currently have *no symptom* because the console/live-editing system doesn't exist.
> - **Chapter 5** — five cleanups, all now confirmed: `OvertoneComponent`'s dead `APVTS::Listener` and public
>   `registry`; the decorative `headerHeight`; **delete** `PluginEditor`'s orphaned `settingsPanel`; and
>   **record the settings-panel deferral in `plugin-vision.md`** so deleting the member doesn't lose the idea.
> - **Chapter 6.1(b)** — **do not implement as written.** "Lower `maxZoom` to ~32" would trade zoom range to
>   preserve `harmonicTextScale`, which the developer has disowned; a better text-sizing system is wanted.
>
> ### ✅ No blocking decisions remain — all findings were answered 2026-07-25
> - **§7 AHDSR — SETTLED and the LOCKED chapter is updated.** Five stages including Hold, everywhere.
>   Reasoning recorded at §6.1/RD2: hold is a common need, and a *fixed-in-place* envelope must be
>   correspondingly flexible. The separate "per-voice vs global" half of that flag **was Claude's error** —
>   §6.1 already distinguished identity ("global" = the one anchor card) from scope ("per-voice"), and now
>   says so explicitly.
> - **`settingsPanel` — ANSWERED.** Not abandoned, not groundwork: the *feature* is gated on a
>   settings/menu-action/constants/resources **inventory that doesn't exist yet**, which will decide both the
>   structure and whether a panel is warranted at all. Member deleted in Chapter 5, reasoning preserved in
>   `plugin-vision.md`.
> - **`PluginEntry.cpp` — CONFIRMED** as the model for the future §17 section plugins, which is exactly why
>   it must stay a separate, minimal, excludable file.
> - *Still open but not blocking:* whether the `src/Tests/` catalogue's design-derived/bug-derived
>   classification of existing tests should be annotated per test (Claude's inference from "I agree with the
>   separation," not an explicit instruction).
>
> ### Two conventions settled this session, not yet graduated into `conventions.md`
> Both are in `docs/extra/2026-07-25_tests-handling-grill.md`'s graduation list, along with the Generators
> grill's list in `docs/extra/2026-07-25_generators-history-grill.md`:
> - **Design-derived tests lead; bug-derived tests complement.** TDD is **opt-in, gated on "can the design be
>   specified in advance?"** — not a global default. Screenshot tests stay regression-shaped *by nature*.
> - **Parameters are manually attached** — but explicitly as a **provisional, implementation-only** rule with
>   **no design value** and a named revisit condition. Distinct from the design-valued **"never ship
>   half-wired bindings."** Preserve that distinction; flattening it would misrepresent it as settled
>   architecture.
>
> Everything below this block is accreted session history, kept for the record. **You do not need to read it.**

<details>
<summary>Earlier status entries (2026-07-17 → 2026-07-25) — historical record</summary>

> **▶ START HERE (2026-07-24).** **Chapter 1 is COMPLETE.** **Chapter 2 — Human Documentation is UNDERWAY.**
> **The ENTIRE `src/Graphics/` history is DONE** (all component/base/Configs/Units/`_module` docs; 313 links, 0
> broken). **`Core/` is now UNDERWAY, reconstruct→grill→write like Graphics:** **(a) mechanical reconstruction
> DONE 2026-07-24** — findings + an explicit gap list are recorded in the plan under the `Document src/Core/`
> checkbox (sourced from code + this-repo git log + the re-cloned old repo incl. its Obsidian vault + the three
> captured Core threads; no invented "why"). **(b) grill DONE for the memory-answerable gaps
> 2026-07-24** — streamed into `docs/extra/2026-07-24_core-history-grill.md` (6 Qs; digest under the `(b)`
> sub-step). **⏳ PAUSED HERE by the developer 2026-07-24, waiting for a source.** The developer is exporting his
> full early-dev **ChatGPT web-UI history** (expected in `docs/extra/` in ~a few days, may slip) — it should
> answer the two parked `[ENRICH FROM CHATGPT EXPORT]` items (root singleton "why"; how binding the modular-engine
> ChatGPT architecture was), which sit right at the origin of Core's design. **DECIDED: do NOT write (c) yet —
> wait for the export, then finish (b)'s ENRICH items and write (c) once**, rather than writing now and reopening
> the docs in days. **To resume once the transcripts land:** (1) read `docs/extra/2026-07-24_core-history-grill.md`
> (the grill digest) + the Core reconstruction findings under the `Document src/Core/` checkbox; (2) mine the new
> ChatGPT export for the two ENRICH items; (3) write (c) — the `docs/human-documentation/src/Core/` mirror
> (subsystem `_module.md`s first, each file full template incl. History, inlined so nothing depends on
> `docs/extra/`) + a `_process.md` "Ordering of work (src/Core/)" section. Old-repo clone (pre-repo Core source +
> Obsidian vault) is re-clonable from `https://github.com/projektor-music/Addictive.git`. After Core: `Generate/`,
> `Tests/`, root plugin files. Everything below this line is accreted
> session history kept for the record — you do **not** need to read it to resume. (Chapters 3–6 remain untouched.
> Note: Chapter 2's paths still say `Generators/OvertoneGenerator/`; the `src/Generate/Overtone/` rename is
> Chapter 5.1's job and hasn't happened, so Chapter 2 works against the current tree.)

> **▶ UPDATE 2026-07-25 — `Generators/` (a) DONE while `Core/` stays paused.** The ChatGPT export had **not**
> landed in `docs/extra/` as of this session, so `Core/` (c) is still correctly blocked. Rather than idle, the
> developer chose to run the **`src/Generators/OvertoneGenerator/` mechanical reconstruction out of folder
> order** — it depends on nothing `Core/` is waiting for. **DONE:** findings + an explicit gap list are
> recorded under the `Document src/Generators/OvertoneGenerator/` checkbox (sourced from code + this-repo
> `git log -p` + the old repo incl. its Obsidian vault + `lessons.md` + the generator threads already
> recovered in the Graphics 2.1(a) findings; no invented "why"). Headline recoveries: the engine's
> implementation arc gained hard mechanical detail (**`ScopedTimer` was born in the same commit as the
> recurrence relation** — this also bears on `Core/`'s own open `ScopedTimer` question); `HarmonicEditor` had
> **no file of its own** until a gap-period extraction on 2026-06-25 with no commit and no recorded rationale,
> losing `harmonic_switches`, the `SliderAttachment` bindings, and two `LookAndFeel`s along the way;
> `TuningPanelComponent`'s five-commit arc **ending in a full reversal** (local starvation scaling removed
> entirely after compounding transforms rendered at ~0.2× instead of the 0.5× floor); and the 2025 vault spec
> named **three** internal arrays (`Volume`/`Phase`/`Frequency`) where the engine has two. **NEXT (either
> order, they're independent):** `Generators/` **(b) grill** against that gap list (11 items — needs no
> export), or `Core/` **(c)** the moment the ChatGPT export lands. Everything in the paragraph above about
> `Core/` still holds unchanged.
>
> **▶ UPDATE 2026-07-25 (same day, later) — `Generators/` (b) grill DONE. All 11 gaps cleared.** Export still
> not landed (developer re-checked), so `Core/` (c) remains blocked and untouched. The grill transcript is
> `docs/extra/2026-07-25_generators-history-grill.md` — read it, not this summary, before writing (c). **The
> `Generators/` branch is now ready to write:** only step **(c)** remains (the
> `docs/human-documentation/src/Generators/OvertoneGenerator/` mirror + a `_process.md` ordering section);
> the transcript's closing "NEXT STEP" section is the transfer checklist. **Frame the `_module.md` as "the
> additive generator — one oscillator type among several," with today's lane/type fusion described as
> transitional** (grill Q6). **Already filed elsewhere, do not re-file:** three new **Known issues** (an
> unconfirmed `noteOff()` double-silence bug; a §7 ADSR-vs-AHDSR + per-voice-vs-global drift in a LOCKED
> chapter, to resolve *before* the imminent AHDSR work; and voicing possibly moving to `Core/`), two new
> **Chapter 5** checkboxes (the dead `APVTS::Listener`, the public `registry`), and an **in-place correction**
> to the Graphics 2.1(a) 64-harmonics claim. **Still owed, not actioned:** Chapter 4.3 needs its scope
> widened beyond `Graphics/` plus a config-coverage check (`HarmonicEditor` has no config at all), and
> Chapter 6.1(b)'s "lower `maxZoom`" fix should not be implemented as written — the developer has disowned
> `harmonicTextScale` as the mechanism. **So the two branches now stand as:** `Generators/` → write (c);
> `Core/` → still waiting on the export.
>
> **▶ UPDATE 2026-07-25 (end of session) — BOTH (c) STEPS DONE. `Core/` and `Generators/` are written.**
> The developer's call: **write everything we know now, correct in a later pass**, rather than keep waiting
> on the ChatGPT export (which had still not landed). That **reversed** the 2026-07-24 hold on `Core/` (c).
> Committed: **`b65bfaf`** (Core/, 12 docs) and **`6245b6a`** (Generators/, 5 docs + `_process.md`).
> Link check over the whole tree: **55 docs, 554 targets, 0 broken** outside `_process.md`'s own
> illustrative placeholders. **`_process.md`'s Source-link template was also fixed** — it showed five `../`
> where a doc at that depth needs six, which is precisely the geography error §2.2(c1) exists to sweep up;
> it now tells readers to recount per doc.
>
> **▶ WHAT'S NEXT.** Chapter 2's remaining folder work is **`src/Tests/`** — and its first step is a
> *decision*, not writing: whether the per-file template applies to individual `*Tests.cpp` `UnitTest`
> subclasses (likely low-value) versus only the runners/harness (likely high-value). **Ask, don't default to
> "document everything identically."** After that, the **root plugin files** (`PluginEditor`, `PluginEntry`,
> `PluginProcessor`). Then §2.2's three late passes — (a) correction, (b) the export-triage grill, (c) the
> two-part link pass — all of which are deliberately end-of-chapter.
>
> **▶ OWED ELSEWHERE, NOT ACTIONED** (edits to *other* chapters, flagged so they aren't lost): **Chapter
> 4.3** must widen its scope beyond `src/Graphics/` and add a **config-coverage-per-component** check —
> `HarmonicEditor` has no config at all, and missing configs currently have *no symptom* because the
> console/live-editing system doesn't exist. **Chapter 6.1(b)** must be re-scoped: do **not** implement
> "lower `maxZoom` to ~32," since the developer has disowned `harmonicTextScale` as the mechanism.
> **Chapter 5** already carries the two `OvertoneComponent` cleanups. **Known issues** already carries the
> unconfirmed `noteOff()` double-silence bug and the §7 ADSR-vs-AHDSR drift — **settle that drift before the
> AHDSR work starts.**

Expanded from a two-chapter skeleton into six chapters, then Chapter 6 was fully grounded: the developer
reported six concrete UI bugs, and root causes were traced for all of them (parallel codebase exploration,
2026-07-17) — see 6.1–6.4, each with exact file:line references and a proposed fix. One item (6.4(b),
preset folder/subfolder test data) turned out to depend on real unbuilt functionality (no folder scanning,
no nested-menu UI, no list virtualization) rather than being pure data-authoring — flagged explicitly for
the developer to decide whether it stays in this plan or splits out. Chapter 4.3 also got an initial
candidate list for the graphics config-extraction audit (7 groups of hardcoded values found). A sixth
bug (6.5) was reported and root-caused the same session: `SampleAccurate` pitch retuning is capped at
host-block granularity, traced conclusively to JUCE's own VST3 wrapper (not this plugin's code) —
awaiting the developer's decision on accept-vs-bypass before any checkbox there can be worked. A seventh
(6.6, small and self-contained by contrast) was found and root-caused right after: the tuning fields never
refresh from external parameter changes (host automation, undo, a future preset load) because nothing
calls `repaint()` outside their own drag handlers — `TextLabelDraggableComponent` itself already reads
the live value fresh every paint. An eighth pair (6.7) surfaced two `HarmonicEditor` outline bugs, which
prompted the developer to propose a standardized margin/padding config concept — scoped as new Chapter
4.4, confirmed to genuinely help 6.7 and (if sequenced first) 6.2, but explicitly **not** a fix for 6.1
(that's a width-allocation problem, not a spacing one) — flagged honestly rather than overclaimed. On a
re-read of the whole plan, the developer also flagged that Chapter 3 needs a grilling session ahead of
its coverage-standard work, for the same reason as 4.4: "which classes need a doc comment and what goes
in it" is a codebase-wide convention decision, not something to default-guess file-by-file — Chapter 3 now
splits its mechanical standalone-comment cleanup from that grilling-gated decision. On a follow-up note,
the developer widened Chapter 3's grilling scope further: it should also settle single-line `//` comment
conventions (not just Doxygen block coverage), and explicitly include `src/Core/` and `OvertoneEngine` as
named priorities rather than leaving "which non-Config classes" abstract. Nothing implemented
yet in any other chapter. **Chapter 1 is now underway** — three of six checkboxes fully done: (1)
`structure.md` drift check (`src/`/`res/` matched exactly, three drifted entries fixed), (2)
`conventions.md` read + rule spot-check (all code-bound rules hold; one stale `ButtonComponent` example
flagged for the Chapter 5 rename, not fixed), and (3) `glossary.md` coherency check (all terms match code,
no edits needed). The fourth checkbox (`plugin-vision.md`) is **partway**: the end-to-end read is done
(two coherency-drift items found, to fix in the graduate-check checkbox), and the developer chose to grill
the **Effects Patcher (§6.3)** for expansion. That grilling is now **COMPLETE — all 22 structural branches
LOCKED and recorded verbatim under the `plugin-vision.md` checkbox in Chapter 1** (topology, cables/nodes,
engine, param binding, keyboard model, mute/solo tier, serialization scope + whole-patch preset + canvas
layout, flat add-effect menu, the Visualizer/Analyzer terminology split, canvas modulation assignment, and
the effects-chain-is-one-global-summed-output voice model). The **Visualizer** and **Analyzer** terms were
also added to `docs/glossary.md` this session. **§6.3 writeup DONE (2026-07-18):** all 22 branches folded
into `plugin-vision.md §6.3` (now marked LOCKED, stale "nodes"/"analyzer" wording reconciled), with branch
22's mixdown-stage point threaded into §2 and §6.2. **The `plugin-vision.md` checkbox is deliberately still
UNticked** — the developer opted to run *all* remaining grilling candidates in one big vision-upgrade sweep
before closing Chapter 1's `plugin-vision.md` checkbox (so future codebase work can lean on richer, settled
design principles). Still owed before ticking: the two coherency-drift items (§1 stale plan ref, §16
part-shipped priority stack) and the graduate-check checkbox. **Randomization (§7) grilling: core LOCKED
(R1–R7, 2026-07-18)** — framework, preset-menu trigger, locks, reach, per-param+override intelligence,
global composition+signal-flow validation, undo. R8 (per-component mode enumeration) deferred until those
components exist; the §7 writeup is batched for the end of the sweep. **Global key/scale (§17) grilling: core LOCKED (S1–S5,
2026-07-18)** — distributed-ownership + broadcast-action model, global preset-menu home, domain-state data
model, interval-list scale content (12-TET v1), and the orthogonal key/scale/mode + dual-labeled-modes user
pattern. **Mixer Matrix (§2/§4.2/§6.2) grilling: CORE LOCKED (M1–M7, 2026-07-18)** — Sytrus-style combined
source×(osc-mod + output) 8×16 matrix; FM/PM/AM/RM mode set with descriptor/manual disambiguation;
feedback/self-mod via topological order + z⁻¹ on cycle edges; bipolar cells (depths automatable, modes
domain-state); 8 output buses via a single constant with auto-updating UI; compact bipolar-knob cells with
hierarchical inward/outward keyboard nav. **Two NEW cross-cutting principles surfaced: (M3) ship
generator/mixer/effects as separable plugins (sections self-contained where cheap); (M6) presets are not
retroactively version-compatible — block loading newer-version presets, presets carry a version stamp (→
§8). Also flagged: an "inward/outward" keyboard-nav pattern recurring across patcher + mixer.** **Manual system grilling:
core LOCKED (MAN1–MAN15, 2026-07-18)** — single-source/two-presentation content model; hierarchical
component-tree entries; global Beginner/Advanced/Expert setting driving both surfaces; exclusive content
bands + monotonic coverage (constants Expert-only) as a new conventions rule; in-plugin Markdown canonical
+ generated PDF (settles the PDF-vs-md OPEN item); L3 = mathematical/constants-level reasoning; no always-on
inline descriptor (FM/PM prose → L1); machine-global expertise default + optional transient per-preset
override with a component-relative "current preset alters: [from→to]" notification; manual mode = single
GLOBAL toggle (revises the per-header convention — reconcile conventions.md §204-207 / TODO.txt / future-arch
snapshot); one .md per component keyed by config/param anchors, accessed via the preset menu, with embedded
screenshots; phased human authoring (skeleton+notes during dev → harvest from preset-making → final after
sound-designer feedback) with a recommended automated coverage check; manual mode intercepts (read-only).
Full-manual search / localization / a11y tie-in flagged deferred. **Section separability (§15/§12/§8/§6,
NEW from Mixer M3) grilling: CORE LOCKED (SEP1–SEP8, 2026-07-18)** — prepare-don't-build framing; three
carvable plugins (generate/mix/effects) each carrying the shared modulation panel + Mod-Matrix tab;
standalone mixer accepts AM/RM-only identity (FM/PM the archetypal severable, compile-out cross-link);
compile-time section-manifest per target over one shared core lib; per-target param budget with
section-namespaced stable IDs; section-partitioned "ingest-what-you-understand" serialization (derived
plugin's global preset == main plugin's section preset); minimal severable cross-links with the formal
`Section` C++ interface deferred to section #2; flat per-tab `src/` folders (`Generate/` with per-osc-type
subfolders) done now in Chapter 5. **This was the LAST grilling candidate — the vision-upgrade grilling
phase is now COMPLETE; only the batched writeups remain before the `plugin-vision.md` checkbox can close.**
**New — Chapter 1 §1.2 added:** a `plugin-vision.md` "why" second pass (rationale/history
enrichment), prompted by the developer noticing §6.3 captured *what* but not *why*; the pending §7/§17
writeups should be written to that "why" standard from the start. **Post-grilling housekeeping done
2026-07-18 (this session):** (a) **`conventions.md` clash-check vs. SEP1–SEP8** — no hard clash (SEP isn't
binding on current code yet so it hasn't graduated into `conventions.md`); two forward-looking reconciliation
flags recorded under the SEP record (the CMake shared-core constraint on SEP4, and the config-folder-layout
reconciliation SEP8 will force). (b) **`TODO.txt` folded into `plugin-vision.md` as §19** (backlog/staging,
in terser style, version tags preserved, demo/V1 conflicts marked ⚠) — to be worked out toward a roadmap
doc. (c) **New Chapter 1 §1.1** — a `docs/overviews/` conflict pass (runs before the §1.2 why-pass, in a
fresh context). (d) **`glossary.md`** gained the separability terms (Section, carvable-vs-shared, section
manifest, severable cross-link, derived-vs-main plugin). (e) **Flag — the `ButtonComponent →
LabelButtonComponent` rename is CANCELLED** (`TODO.txt` now marks it "[scratch this]"; the buttons already
became `ButtonTextComponent`/`ButtonIconComponent`), so Chapter 5's rename item and the Chapter-1
`conventions.md` stale-`ButtonComponent`-example note should be dropped/rewritten, not acted on — see
Chapter 5. (f) **Comprehensive `conventions.md` + `glossary.md` pass across ALL grilled items done
2026-07-18** (developer pulled it forward out of the batch, before closing session / the §1.1 overview task):
`glossary.md` gained ~17 terms spanning every grilled area (Effect/Node/Cable/Utility-effect, authoritative
domain model, the automatable-vs-modulatable-only param tiers, inward/outward keyboard nav, preset
version-gating, Mixer Matrix + FM/PM/AM/RM, Randomize-vs-Vary + distribution hint + randomization lock,
Key/Scale/Mode + scale broadcast, manual mode + expertise levels + monotonic coverage) on top of the
already-added Visualizer/Analyzer/separability terms; `conventions.md` **reconciled** its stale "Manual &
preset system (planned)" block (single global manual toggle, no per-header manual/randomize buttons, menu-hosted
manual+randomize, three-tier expertise, monotonic coverage — **completes the MAN11/MAN12 conventions
reconciliation**), added a **keyboard-navigation** direction (inward/outward + auto-pan/zoom + auto-focus
popup) and the **Ctrl+click multi-select** note, and added a new **"Parameter, modulation & serialization
architecture (planned)"** section (param tiers, authoritative domain model, section-partitioned serialization
+ version-gating, constant-driven dynamic UI, global-undo-spans-domain-state). **So `conventions.md`/
`glossary.md` are now current for the whole sweep; only the `plugin-vision.md` section rewrites remain
batched.** **§1.1 `docs/overviews/` conflict pass DONE 2026-07-18** — all three overviews checked against the
post-sweep vision; conflicts/clarifications recorded as the §1.1 findings list (terminology reversal +
randomize/mixer/patcher/folder-tree drift in the future-architecture snapshot; AGPL-vs-GPL, A.11-vs-R7, and
§6.5-vs-branch-21 clarifications from the state-color appendix; the A4=440 tuning-reference flag from the perf
roadmap). None of the three overviews is a wholesale retire candidate. These findings feed the §1.2 pass and
the batched vision writeups.

**BATCHED WRITEUP SWEEP DONE 2026-07-18 (this session)** — the developer re-scoped: fold *everything* from
the completed grilling sessions into `plugin-vision.md` as one clean full sweep *before* starting the next
chapter (a whole-document overview/clarification pass, which is where the "grilling"/"why" work on the
still-**ungrilled** chapters happens). Folded in this session, all written to the §1.2 "why" standard
(rationale + user-interaction + rejected-alternatives where non-obvious):
- **§7 Randomization** rewritten from the OPEN stub → R1–R7 (with why).
- **§20 Global Scale System** — NEW section, S1–S5 (the old §17 "global key/scale" open row removed; the
  §17 "Effects patcher detailed design" open row also retired as resolved; A4=440 added as a still-open row).
- **§4.2 Mixer Matrix** rewritten → M1–M7; §2 signal-chain bullet + §6.2 Mixer Tab updated to 8×16 / FM-PM-AM-RM.
- **§21 Manual System** — NEW section, MAN1–MAN15 (incl. the MAN8 §4.2-descriptor reconciliation, the
  MAN11/12 no-per-header-manual-button note).
- **§22 Section Separability** — NEW section, SEP1–SEP8 (+ §12/§8/§7/§6/§2 touch-points; the B1 GPL-vs-AGPL
  license reconciliation flagged **⚠ for the developer's decision**, not silently changed).
- **§8 Serialization** — added preset version-gating (M6) + section-partitioned tree (SEP6).
- **§6.3 why-retrofit** — light "why" clauses added to the DAG-only and auto-gain-comp spots.
- **Coherency-drift fixes** — §1 stale plan-ref dropped (both the 07-08 and 07-13 plans are now in
  `docs_old/`; replaced with a reference to the shipped feature); §16 priority-stack marked part-shipped.
- **Glossary pointers** re-synced (scale §17→§20; version-gating "pending writeup" wording dropped).

Chosen numbering strategy: **existing §§1–19 were NOT renumbered** (the plan/glossary reference them by
number), so the three new locked systems append as §20/§21/§22 after the §19 backlog — ordering the
developer can adjust in the next-chapter review if wanted. **The `plugin-vision.md` checkbox is still
UNticked on purpose:** still owed before it closes = the **graduate-check** checkbox, the §1.2 "extend the
why-pass across the rest of the doc" step, and the developer's own **whole-document overview/clarification
pass (the next chapter)** — plus the developer wants to review this sweep first. The developer is still
manually testing and expects to find more UI bugs — new findings should extend Chapter 6 with additional
sub-sections rather than opening a new chapter.

**§1.2 why-pass CONTINUED 2026-07-21 (this session)** — the "extend across the rest of the doc" step is now
underway (it had been marked "deferred to the next chapter"; the developer opted to keep going). Two chapters
fully grilled and written to the why-standard, both now ✅ in the Index: **§18 Oversampling** (per-element-TYPE
Expert configurable constant via §14/§16; global `oversamplingFactor` is a placeholder; linear/additive
elements exempt; scope folds into the existing MAN9/MAN10 machine-global-default+transient-preset-override
standard; local per-element up/down with series-conversion+latency costs accepted; **new UX principle: latency
reported honestly** — accurate host PDC + null-test alignment, plus an Expert-tier latency-breakdown popup) and
**§19 Technical Constraints** (**license RESOLVED → AGPLv3**, §17/SEP7 ⚠ cleared; **format staging table** —
VST3 built now, **CLAP early/demo** via `clap-juce-extensions` since it's Windows-buildable, **AU** gated on
open-source contributions + Mac testers since it's macOS-only to build, AAX deferred; MIDI-learn/window-size
light why-clauses; serialization-boundary bullet reduced to a §12 pointer). Cross-refs threaded: CLAP into §2
Roadmap (demo) + §21 Demo Scope; AU/AAX into §2 post-V1. **Both §1.2 carried decisions now resolved** (license
= AGPLv3; numbering = reordered last session). **Verified** JUCE has no native CLAP support in the vendored
submodule (→ `clap-juce-extensions` wrapper is the real "how"). Still owed for the §1.2 checkbox: §4 Interface
(◑), §10 Accessibility, §2 Roadmap — the developer's chosen order was technical chapters → §10 → the rest.

**§4 INTERFACE GRILLING COMPLETE (2026-07-22, this session).** All 6 owed sub-sections grilled → **17
branches LOCKED (I1–I17)**, recorded in full under the §1.2 why-pass checkbox below. The pass settled the
§4.3-deferred plugin-wide modulation-assignment gesture (compact modulator bar + arm-then-drag-to-reach +
unified per-parameter popup), the §4.4 Mod Matrix as parameter-centric strips, the §4.1 OSC routing strip
(navigational-only for v1) + oscillator-count constant, the §4.2 Output Mixer binding + the dropped
mixer-strip filter, and revised §4.7 to an always-visible keyboard strip. Two NEW cross-cutting items
surfaced: **modulator type-color identity (I10)** and an **Onboarding system (I16)**.

**§2 ROADMAP GRILLING COMPLETE (2026-07-22, this session). 5 branches LOCKED (RD1–RD5)**, recorded in full
under the §1.2 why-pass checkbox below. The pass pulled a **minimal modulation slice into the Demo** (2
hardcoded modulators — a simplified demo-LFO with a reduced editor card + the protected global-ADSR amp
envelope — driven by the *real* assignment system, null-testable from the Demo), settled the amp envelope
(protected, per-voice, 2 per-voice targets, chrome-color protection cue, candidate Mixer-Matrix-divider
home), surfaced a **NEW cross-cutting principle** (RD3: cross-module modulation routing is
combined-plugin-only — the FM/PM-severable generalization), added an **explicit "build-early substrate"
category** to §2 (RD4), and split the Demo's modulation presentations from V1's Mod-Matrix tab (RD5). The
CLAP/AU format staging was found already-threaded/settled — nothing to grill. **This was the last owed §1.2
*grilling* input; only the batched writeups + one commit remain.**

**§4 + §2 WRITEUP DONE + §1.2 CHECKBOX CLOSED (2026-07-22, this session).** The §10 + §4 + §2 fold-in is
complete and committed as one commit (per the developer's "one commit for §10 + §4 + §2"): §4 Interface
rewritten from I1–I17 (header LOCKED tag, revised layout diagram, 4.1/4.2/4.3-note/4.4/4.5/4.6/4.7), §2
Roadmap rewritten from RD1–RD5 (build-early substrate track, Demo modulation slice, RD3 separability line),
and all in-doc propagations done (I13→§16; I10→§6.1; RD2→§6.1/§7; RD3→§17/§6; RD1/RD5→§21). Index §2 and §4
now ✅. The **§1.2 "extend the why-pass" checkbox is now ticked** — the whole vision-doc why-pass is done.

**CHAPTER 1 COMPLETE (2026-07-22, this session).** The graduate-check ran as a full reconciliation pass over
`conventions.md`, `glossary.md`, and the three `docs/overviews/` (developer authorized "resolve all
conflicts"): all stale post-reorder vision §-cross-refs corrected, I10 modulator type-color graduated into
`conventions.md` + `glossary.md`, the keyboard-nav block graduated to the locked §10, all three overviews
reconciled in place (top Reconciliation sections + the A4=440 correction), two stale vision §-refs in source
comments fixed (`NullTestRunner.h`, `BaseComponent.h`), and I16's `ApplicationProperties` dependency added to
§19. Also this session: the **"Grilled" status column was removed from the `plugin-vision.md` Index** (no
longer needed). Full detail under the ticked graduate-check checkbox below. **All Chapter 1 checkboxes are
now ticked.**

**CHAPTER 2 STARTED (2026-07-23, this session).** The first checkbox — "confirm `src/Graphics/` is still
actually complete" — did its job: **it is not.** `_process.md`'s "complete as of 2026-07-04" line went stale
within two days of being written, and the drift sat unnoticed for ~3 weeks. Four findings: (1) **four
undocumented base classes** (`BaseComponent`, `BaseInteractiveComponent`, `BaseInteractiveSliderComponent`,
`BaseViewportComponent`, added `5d5141a`/`3aabe4f` on 2026-07-05/06) that are now the folder's architectural
spine — all 13 components/units inherit from one; (2) **mirroring drift** — `efa8156` (2026-07-06) split
`Components/` into `General`/`Interactive`/`InteractiveSlider`/`Viewport` while the docs stayed flat;
(3) **22 broken `**Source**:` links**, fallout of (2), verified against the filesystem; (4) **8 of 11
component docs predate their source's last change** (docs 07-04, source 07-10) and only 4 docs in the folder
mention `BaseComponent` at all, so most still describe pre-migration standalone classes. The developer chose
a **full catch-up now** and to **restore the mirror immediately** rather than deferring to Chapter 5.1 —
Chapter 2's premise is that `src/Graphics/` is the finished reference model the `Core/`/`Generate/` docs get
written against. The checkbox was expanded into sub-steps (a)–(d).

**(a) DONE 2026-07-23** — 11 component docs `git mv`'d into their matching subfolders; every relative link
re-resolved tree-wide via an old→new path map (moved docs changed depth by one level, so up-links,
`_module.md` links, sibling cross-links, and the inbound links from `Configs/`/`Units/` all shifted); 24
stale backticked relative-path **labels** synced to their corrected targets; `_process.md`'s template example
path updated. Verified with a link-existence check over the whole `docs/human-documentation/` tree: **188
links checked, 0 genuinely broken** (the 2 remaining hits are `_process.md`'s illustrative template examples
inside a code fence, incl. the literal `../path.md` placeholder — not real links).

**CHAPTER 2.1 ADDED + STARTED (2026-07-23, this session).** The developer flagged that the human docs are
missing their most important chapter: a **historical timeline per file/system, with the reasoning for every
change** — each abandoned implementation and why its successor was preferred. A long (80+ question) grilling
session had reconstructed exactly this (mining a video transcript and the old `projektor-music/Addictive`
GitHub repo commit by commit) and **it was never written down**; a search this session confirmed it is
**unrecoverable** (absent from all 57 project transcripts; no History heading in any commit — it never
landed). Structural fixes applied so this can't recur: `_process.md`'s template now has a **required
"History & evolution" section**, and `CLAUDE.md` gained a **"Capturing reasoning"** section (a prompt
containing reasoning is a documentation event; always record the rejected alternative and why it lost; never
invent a "why" — mark it unknown and ask) plus an explicit *docs-are-updated-during-implementation* rule and
the `src/`-move-breaks-the-mirror rule. Sequencing decided: **2.1 runs before (b)/(c)**, so those docs are
written with History already sourced instead of being reopened. `docs_old/plans/` reading authorized.

**2.1(a) reconstruction UNDERWAY** — `src/Graphics/Components/` done (findings recorded under 2.1(a) above):
recovered the **composition-vs-base-class reversal** (composition was recommended, then rejected because
three cross-cutting needs each needed one home), the **JUCE-diamond constraint** forcing three sibling bases
rather than one, `BaseViewportComponent`'s unplanned mid-chapter addition and the resulting two-step
`General/`→`Viewport/` move, and why `StateColorConfig::getColor()` exists. Gap list for the grill recorded
alongside — notably everything predating 2026-06-26, which git cannot reach.

**2.1(a) COMPLETE for `src/Graphics/` (2026-07-23).** The `Configs/` and `Units/` reconstruction is now
recorded alongside the `Components/` one (three sections under 2.1(a) below), sourced from the three archived
plans named in the previous resume point plus `2026-07-06_resizes-implementation.md` §4.2 and this repo's git
log. Recovered, among others: the **pre-config state** that motivated the whole system (7 panels constructed
inline with 15+ args each, five identical but for header text) and the **rejected third shared-style layer**;
**why config fields are private non-`const`** (a `std::map::insert_or_assign` copy-assignability constraint,
not style); the **skin-reload model** that is the reason components hold `const XConfig&`; four abandoned
implementations with their reasons — per-type factory enums → `ConfigKeys`, by-value child configs → child
keys, the fixed base/hover/select triple → open `std::map<State,…>`, mouse-event colour caching → resolve in
`paint()`; the **`Transparent` sentinel over `std::optional`** decision plus its deliberate
`GraphicsImporter` exclusion; the **rejected "colour presence implies behavior"** idea; the **co-location
rule** for sharing a `StateColorType` key (which closes one of the `Components/` pass's own gaps); and the
`bool resizes` → per-axis `std::optional` reversal. Five new gaps added for the grill — notably the
**`Components/` vs `Units/` criterion** (applied everywhere, stated nowhere) and a **second lost grilling
input** (`hamburger.txt`, source of the 2026-07-02 session, absent from the tree and from every commit).

**2.1(a) COMPLETE — including the two sources this chapter assumed were lost (2026-07-23).** On the
developer's instruction both remaining sources were checked, and **both are intact**: the old GitHub repo
`projektor-music/Addictive` is public and was cloned (30 commits, 2025-10-26 → 2026-05-01 — the whole
pre-repo era, including an **Obsidian design vault** with the original architecture docs), and the video
transcript is at `docs/extra/transcript youtube pXiQL78bBjk.txt`. The chapter's premise needs correcting:
only the *grilling session* is unrecoverable, not the material it was built from. Recovered from them:
the **abandoned `BaseUIComponent` custom-graphics-library design** with percentage-normalized layout and a
16-primitive component taxonomy (the direct ancestor of today's `BaseComponent` + `layoutRow()` + absolute
pixels, and the **origin of the 1300×700 reference resolution** — closing that gap); the skin/"Appearance
object" goal being fixed since **day two** of the project; the **`LookAndFeel` slider design and the
five-week bug that killed it**, written up first-person in the old vault, which is why sliders self-paint
today; a **settled four-layer value-domain convention** (human-readable presets so range changes don't break
them; normalized+sloped for drawing; 0..1 at the APVTS; a separate readout element) that is worth
re-checking against current code; and the generator's **four implementations with their rejection reasons**
(`std::sin` ≈10M calls/sec → CORDIC, only 400%→300% CPU → Fourier/IFFT, rejected for incomprehensibility +
the windowing/block-boundary problem → the recurrence relation still in use). **One contradiction surfaced
and was deliberately left unresolved:** the transcript says the FFT route was rejected *before* the
recurrence one, but the old repo shows FFT (`daf07d8`) and IFFT (`f3a3369`) built *after* it, with
`renderBlockIFFT()` still present at that repo's `HEAD`. Also noted, not explained: the old repo ends on a
broken merge (unresolved conflict markers, `OvertoneEngine.cpp` deleted) two months before this repo began.

**2.1(b) GRILL COMPLETE (2026-07-23).** 13-question live-streamed session captured in
`docs/extra/2026-07-23_graphics-history-grill.md` — the whole 2.1(a) gap list cleared plus emergent
per-widget evolution and two cross-cutting meta-principles (see the ticked (b) checkbox for the digest). The
transcript is self-contained and is the input for writing the `History & evolution` sections.

**⚠ `docs/extra/` IS VOLATILE (developer, 2026-07-23).** Treat everything under `docs/extra/` 
as **transient scratch that may be deleted and kept out of any
public repo.** So when writing the History sections, the recovered reasoning must be **inlined into the human
docs so they stand alone** — do **not** leave a human doc pointing at `docs/extra/X` as its source of truth.
Once the History sections exist, the `extra/` files (including the grill transcript itself) become deletable.
Note: the video transcript and `SCRIPT.txt` were committed earlier today (`b675dfe`, `80b127a`) so they are
already in this repo's history — purging them from a future *public* repo needs either a fresh release repo or
a history rewrite, not just a working-tree delete; flagged for the developer to decide, not to action here.

**✅ HISTORY WRITE DONE (2026-07-23, this session).** Chapter 2 (b)/(c) are complete: the four base-class docs
and all 11 component docs now carry inlined **History & evolution** sections (sourced from
`docs/extra/2026-07-23_graphics-history-grill.md` + the 2.1(a) findings, inlined so no human doc points at the
volatile `docs/extra/` as its source of truth), with the interactive docs' Reference/Design corrected for the
Base migration and `Components/_module.md` reconciled. **Graduations done:** `conventions.md` gained the
granularity-principle rationale on naming rule 2 and the Ctrl-fine "need not be a parameter" nuance;
`plugin-vision.md` §1 gained the **vision-first / go-&-fix-later / demo-is-the-checkpoint** development
methodology and §4 gained the **control-shape-follows-data** input principle. **Known-issues filed** into this
plan's Known-issues section: repeated open/close testing gap, preset-serialization drift vs. the 2025
human-readable contract, and Cordic removal. Link-existence check: **265 links, 0 broken.** Per the developer's
instruction this is **one commit** — the grill transcript + all History writes + graduations + Known-issues
together, not piecemeal. The `docs/extra/` grill transcript + video transcript + `SCRIPT.txt` become deletable
once this lands (their content is now inlined); purging them from a future *public* repo is a separate
developer decision (they're already in this repo's history — see the volatility note above).

**⏸ RESUME POINT (2026-07-24).** The whole `src/Graphics/` history is complete and committed. **`Core/` (a)
mechanical reconstruction is DONE and committed** — findings + gap list under the `Document src/Core/` checkbox
above (reconstruct→grill→write, mirroring Graphics 2.1(a)→(b)→write). **Next: (b) grill the developer** to clear
the Core gap list (stream live into a `docs/extra/` working doc, as the Graphics grill was), then **(c) write**
the `docs/human-documentation/src/Core/` mirror — subsystem `_module.md`s first where warranted, each file with
the full template incl. History, inlined so nothing depends on `docs/extra/`; add a `_process.md` "Ordering of
work (src/Core/)" section. After Core: `Generate/`, `Tests/`, root plugin files. Old-repo clone is re-clonable
from `https://github.com/projektor-music/Addictive.git` (its Obsidian vault under `Docs/` is the key pre-repo
source — esp. the modular-PluginProcessor ChatGPT summary + the ADC21 CORDIC notes); the video transcript +
script are committed in `docs/extra/` (now fully inlined into the Graphics human docs, so deletable — a separate
developer decision for a future *public* repo).

<!-- Superseded resume note (kept for the record):
**⏸ RESUME POINT (2026-07-23).** **Next: write the History sections into the human docs — Chapter 2 (b)/(c) —
sourced from `docs/extra/2026-07-23_graphics-history-grill.md`** (read it first; it is the distilled record,
the chat that produced it is disposable — but per the volatility note above, inline its content into the human
docs rather than citing its path). Fold in, in the same pass: (b) the four base-class docs and (c) the
refresh of the eight stale ones, each now with its History section already sourced; graduate the flagged
items (`conventions.md`: Ctrl-fine interaction convention, the granularity-principle *rationale* on the
existing naming rule; `plugin-vision.md`: control-shape-follows-data, and the go-&-fix-later/
demo-is-the-checkpoint methodology); and file the Known-issue candidates into this plan (repeated open/close
testing gap; preset-serialization drift; Cordic removal). **Commit the grill transcript + all the History
writes together in one pass — the developer asked to hold everything until the whole `src/Graphics/` history
is done, not piecemeal.** Then (d) `_process.md`. After that: `Core/` (where the manager split→consolidate
reversal, ParameterConfigs/Constants centralization, and Cordic removal already have captured reasoning
waiting), `Generate/`, `Tests/`, root plugin files. Old-repo clone is re-clonable from
`https://github.com/projektor-music/Addictive.git`; the video transcript + script are committed in
`docs/extra/`.
-->

</details>

---

## Files to be touched

Several chapters here are audit/documentation passes across most of the codebase, so an exhaustive file
list isn't meaningful up front — see each chapter's own detail for what it's expected to touch. Known
concrete targets so far:

- `docs/structure.md`, `docs/conventions.md`, `docs/glossary.md`, `docs/plugin-vision.md` — Chapter 1.
- `docs/human-documentation/src/**` — Chapter 2, extending into `Core/`, `Generators/`, `Tests/`, and the
  root plugin files (`PluginEditor.*`, `PluginEntry.cpp`, `PluginProcessor.*`) not yet covered.
- `docs/human-documentation/_process.md` — Chapter 2, updating its "Root & mirroring" status line and
  "Ordering of work" section as each new folder is picked up.
- Doc comments (`/** */` and `//`) across `src/**` — Chapter 3. Confirmed touch points for the
  standalone-comment sub-item: `src/Tests/NullTestRunner.h`, `src/Tests/Main.cpp`,
  `src/Tests/ScreenshotTestRunner.h`, `src/Core/Util/Constants.h`,
  `src/Generators/OvertoneGenerator/TuningPanelComponent.h`, `src/Graphics/Components/BaseComponent.h`,
  `src/Graphics/Components/Interactive/TextLabelDraggableComponent.h`.
- `src/Core/Parameters/ParameterConfigs.h`, `src/Core/Parameters/ParameterRegistry.cpp`,
  `src/Core/Util/Constants.h` — Chapter 4.
- `src/Graphics/Components/**`, `src/Graphics/Units/**` (and their `Configs/` counterparts) — Chapter 4's
  config-extraction sub-item.
- `src/Generators/OvertoneGenerator/Units/HarmonicEditorConfig.h` (**new, created 2026-07-26**),
  `src/Generators/OvertoneGenerator/Units/HarmonicEditor.h/.cpp`,
  `src/Generators/OvertoneGenerator/OvertoneComponent.cpp`, `src/Graphics/Configs/ConfigKeys.h`,
  `src/Graphics/Configs/ConfigFactory.h/.cpp`, `src/Tests/UnitTests/ConfigFactoryTests.cpp` — Chapter 4.3.
  Note the new config's location: **next to its component, not in `src/Graphics/Configs/Units/`**. That
  is the same relocation Chapter 5.1 (SEP8) already anticipated for "the generator's section-specific
  config(s)", so 5.1 inherits one fewer file to move and one less decision to make.
- **Chapter 4.4 (`EdgeConfig`, scoped 2026-07-26)** — foundation: `src/Graphics/Configs/Shared/EdgeConfig.h`
  (**new**), `src/Graphics/Configs/ConfigKeys.h` (new `EdgeType` enum + its header rules),
  `src/Graphics/Configs/ConfigFactory.h/.cpp` (sixteenth family), `src/Graphics/Components/BaseComponent.h/.cpp`
  (the inset helper), `src/Tests/UnitTests/**` (new suite for `EdgeConfig` + the helper).
  Proof 1: `src/Graphics/Units/PresetBrowserComponent.cpp`, `src/Graphics/Configs/Units/PresetBrowserConfig.h`
  (drop `gap`), `src/Graphics/Configs/Components/ButtonIconConfig.h`, `.../MenuDropdownConfig.h`.
  Proof 2: `src/Graphics/Units/TuningComponent.h/.cpp`, `src/Graphics/Configs/Units/TuningConfig.h`,
  `src/Graphics/Components/Interactive/TextLabelDraggableComponent.h/.cpp`,
  `src/Graphics/Configs/Components/TextLabelDraggableConfig.h`, `.../TextLabelStaticConfig.h`.
  Then `docs/conventions.md`. **Rollout to the remaining components is deliberately not enumerated** —
  it is gated on both proofs passing. `HeaderConfig.h` is explicitly excluded pending the developer.
- `src/Generate/Overtone/Units/HarmonicEditor.h/.cpp` — Chapter 6.1 (path updated by 5.1).
- ~~Chapter 6.2~~ — **folded into Chapter 4.4** (2026-07-26): its `textHeight` fix is superseded by
  `textHeight`-as-a-max derived from the post-inset box, so its files are listed under 4.4's Proof 2
  above rather than separately here.
- `src/Graphics/Configs/ConfigFactory.cpp` (`HeaderButton_*` entries) — Chapter 6.3.
- `src/Graphics/Units/PresetBrowserComponent.cpp`, `src/Graphics/Components/Interactive/
  MenuDropdownComponent.cpp`, `src/Core/Serialization/PresetSerializer.h/.cpp`, `tests/presets/**` —
  Chapter 6.4.
- `lib/JUCE/modules/juce_audio_plugin_client/juce_audio_plugin_client_VST3.cpp` (vendored JUCE — read
  only, not modified unless option (b) is chosen) — Chapter 6.5.
- `src/Graphics/Components/Interactive/TextLabelDraggableComponent.h/.cpp` — Chapter 6.6.
- **Chapter 7 (shared menu-system wave, scoped 2026-08-08):** NEW
  `src/Graphics/Components/Interactive/MenuListComponent.h/.cpp` (extracted from
  `MenuDropdownComponent`) and `.../MenuFolderComponent.h/.cpp`, plus a `MenuNode` value type homed
  with the list. MODIFIED: `.../MenuDropdownComponent.h/.cpp` (loses `ListHolder`, gains the node
  contract), `.../MenuItemComponent.h/.cpp` (keep-open flag),
  `src/Graphics/Units/PresetBrowserComponent.cpp` (stub tree + id contract),
  `src/Graphics/Configs/ConfigKeys.h`/`ConfigFactory.cpp` (folder-row config),
  `src/Tests/ScreenshotTestRunner.cpp` (open-state entries), new geometry unit tests.
  **No preset/serialization files are touched at all** — the source is a stub.
- Chapter 5.1 (section-folder convention, SEP8): rename `src/Generators/OvertoneGenerator/` →
  `src/Generate/Overtone/` (+ all files' `#include` paths referencing it); relocate the generator's
  section-specific config(s) out of `src/Graphics/Configs/` into `src/Generate/`; new folders `src/Mix/`,
  `src/Effects/`, `src/Modulation/`; `docs/structure.md`, `docs/conventions.md`, `docs/glossary.md`, and
  Chapter 2's path references updated. Remaining Chapter 5 files (naming drift, dead code, `TODO.txt`
  leftovers) still TBD.

---

## Chapter 1 — Root `docs/` coherency pass

`docs/structure.md`, `docs/conventions.md`, `docs/glossary.md`, and `docs/plugin-vision.md` are the
project's actual persistent memory per `CLAUDE.md` — everything downstream (Chapter 2's Human
Documentation especially, whose own process doc lists these four as required reading before every
grilling session) depends on them being accurate. Doing this chapter first means Chapter 2 isn't grilled
against stale ground truth. `plugin-vision.md` is explicitly called out by the developer as possibly
needing expansion in places, via another grilling session, not just a read-through — the other three are
more of a drift/coherency check.

- [x] `docs/structure.md`: diff the documented tree against the actual current `src/`/`scripts/`/`docs/`
  layout; fix anything that's moved, been added, or been removed since the doc was last touched.
  *(Done 2026-07-17: `src/`/`res/` matched exactly. Added the three drifted entries — root `TODO.txt` +
  `skills-lock.json`, `scripts/check_warnings.py`, and `docs/conventions.md` + `docs/glossary.md`.)*
- [x] `docs/conventions.md`: read end-to-end; spot-check a sample of its more specific rules (e.g. the
  `ConfigKeys.h`/`ConfigFactory.cpp` alphabetical-ordering rules, the Doxygen documentation-style rule for
  configs) against the current code to confirm they still hold, not just that the prose reads sensibly.
  *(Done 2026-07-17: all spot-checked rules hold against code — `ConfigKeys.h` enums alphabetical + no
  blank lines in the `StateColorType` body; `ConfigFactory.cpp` maps alphabetical with the documented
  `menuItem`-before-`menuDropdown` exception and blank-line-separated `stateColorConfigs` groups; the
  two-spot `@param` Doxygen rule verified on `TextLabelDraggableConfig`/`TuningConfig`. **One stale nit
  flagged, not fixed**: line 142 uses `ButtonComponent` as a content-vs-style example, but no such class
  exists (it's `ButtonTextComponent`/`ButtonIconComponent`). **Update 2026-07-18:** the once-intended
  `ButtonComponent → LabelButtonComponent` rename is now **cancelled** (`TODO.txt` "[scratch this]"), so this
  example should simply be rewritten to a real current class — folded into Chapter 5's cleanup checkbox.)*
- [x] `docs/glossary.md`: same coherency check — confirm every existing term still matches current usage,
  and that recently-added terms (e.g. the pitch-modulation plan's five: `activeHarmonicCount`,
  `PitchUpdateStrategy`, read-cost/apply-cost, etc.) are properly integrated rather than just appended.
  *(Done 2026-07-17: all terms match code. Pitch-mod five verified against `ParameterConfigs.h`
  (`PitchUpdateStrategy { SampleAccurate, Periodic }`, `pitchRetunePeriodSamples = 64`) and
  `OvertoneEngine.h` (`activeHarmonicCount`, `phaseAccumulator`, `lastSample`/`secondLastSample`,
  `retuneHarmonics`, `readSample`, `frequencyOffsetAliasingEnabled`) — all present with the described
  names/shapes, integrated as a thematic DSP cluster (not loosely appended). Older graphics terms
  re-confirmed during the `conventions.md` check. No edits needed.)*
- [x] `docs/plugin-vision.md`: read end-to-end. Identify sections thin or uncertain enough to warrant a
  dedicated grilling session for more detail — candidates already visible from other docs: the Effects
  Patcher (explicitly marked **OPEN**), Mixer Matrix exact dimensions ("settled by testing"), and whichever
  oscillator-engine sections the developer flags as most in need of depth. Run the grilling session(s) for
  whichever sections the developer confirms are worth expanding.
  - *Read done 2026-07-17. Coherency drift found (to fix in the graduate-check checkbox below, since
    editing `plugin-vision.md` there is already in scope): (1) `§1` line 16 points at
    `docs/plans/2026-07-08_overtone-engine-performance-and-pitch-modulation.md`, now in `docs_old/plans/`
    and superseded by the `2026-07-13` implementation plan — doubly stale; (2) `§16` priority stack is
    part-shipped (P2 serialization, P3 null testing, P5 resizes all landed; P1 logging + P4 constants
    remain). Grilling candidates presented; developer chose the **Effects Patcher (§6.3)** first.*
  - **Future grilling candidates for `plugin-vision.md`** (the menu subsequent sessions pick from — this
    checkbox's "run the grilling session(s) the developer confirms" clause covers running any of these;
    Effects Patcher is the one currently in progress below):
    - **Effects Patcher (§6.3 / §2)** — canvas-with-cables node/zoom design. *In progress (below).*
    - **Randomization (§7)** — per-component randomize mode lists, parameter locks, and the "nudge
      distance" bound; §7 explicitly asks for its own full design pass.
    - **Global key/scale concept (§17)** — a named-but-undesigned shared source of truth two future
      consumers already need (keyboard out-of-scale dimming §6.7; Random Pitcher scale-lock, `TODO.txt`).
    - **Mixer Matrix mode set / dimensions (§2, lesser)** — exact dimensions are "settled by testing," but
      the FM/AM/RM/blend-mode set and the per-cell mode+depth UI could be grilled.
    - **Section separability (§15/§12/§8/§6, NEW from Mixer M3)** — generate/mix/effects as standalone
      plugins. *Grilled last (SEP1–SEP8, below); the final candidate of the sweep.*
    - **Manual system (§6/§7-adjacent, `TODO.txt`) — NEW, developer's seed idea (2026-07-17):** three
      expertise levels for the manual (idea originated for the *non-interactive* manual, but may apply to
      both the interactive manual-mode tooltips and the non-interactive manual):
      - *Level 1 — general:* ~3 sentences on what an effect does; each parameter explained with traditional
        use cases.
      - *Level 2 — advanced:* unorthodox use cases; parameters in greater detail; interesting interplay
        between setting combinations; suggested modulation setups to try.
      - *Level 3 — deep/expert:* references the actual code to explain an effect's inner workings and their
        implications; what each parameter achieves in the code; references the **constants system** to
        describe the deep internals alterable through it, the implications of each on the resulting sound,
        and their sound-design implications.
      - *Timing:* late-stage feature — after all presets are made and feedback from that process is in.
  - **Effects Patcher (§6.3) grilling — IN PROGRESS (started 2026-07-17, paused for the night). 14
    structural branches LOCKED below; 4 smaller branches + the actual write-into-`§6.3` remain for the
    next session.** Terminology settled this session: **Effect** = the device (box); **Node** = a single
    input/output attachment point on an effect's edge (what a cable connects to); nodes carry built-in
    per-cable functionality. (§6.3's own "Audio In/Out nodes" wording means Audio In/Out *effects*;
    "utility nodes" Split/Merge/Gain are *utility effects* — reconcile when writing §6.3.)
    - **1. Topology:** DAG only for v1; user-drawn feedback/cycles deferred post-v1.
    - **2. Channel model:** cables/nodes stereo by default; mono via deferred **Split/Merge utility
      effects**; every node carries a channel-format tag (v1 always `Stereo`), connection-validity checks it.
    - **3. Audio In/Out:** one **Audio In effect per output bus** (count driven by the bus constant, not
      hardcoded), single stereo **Audio Out**; future multi-out mode (Kontakt-style) deferred post-v1.
    - **4. Multi-connection:** output nodes fan out to many inputs; input nodes **auto-sum** multiple cables.
    - **5. Per-cable gain — two-point:** an **output volume** (source-node side) + an **input gain**
      (dest-node side), both per-cable; edited via the node popup (below). Total cable gain = product.
    - **6. Auto gain-compensation:** **equal-power (−3 dB/doubling)** applied at the input node, **default
      off**, **fixed at cable-creation** (not live-toggleable per connection); recomputed across the set of
      compensated cables at a node; uncompensated cables pass at unity.
    - **7. Effect face vs. expand:** face = `PanelComponent`/`HeaderComponent`, nodes on left(in)/right(out),
      **fixed-size** compact face (per-effect curated key params + small analyzer); a **header pop-out
      button** opens the full UI in a **floating window** (reuses the planned `floating` system). One
      effect, two presentations.
    - **8. Canvas nav:** drag-background pan; **scroll = zoom-to-cursor** (~25–200%) + zoom-to-fit/reset;
      new effect spawns at click-point (right-click menu) or centered+focused (`+`/keyboard); free
      placement + optional grid snap + optional "auto-tidy" (topological L→R, never automatic).
    - **9. Editing ops:** copy/paste/cut/delete on standard shortcuts; **Ctrl+click toggles** multi-select;
      marquee deferred → should be **Alt-drag** (conventions.md: Alt = alternate tool; Shift is reserved
      for modulation).
    - **10. Keyboard model (modal):** *effect-select mode* — arrows jump between effects spatially;
      *node-select mode* (dedicated shortcut) cycles a node's in/out points, and the **same shortcut arms a
      node as cable source** → returns to effect-select with an armed indicator → selecting a **target
      effect auto-attaches if exactly one valid node**, else one more node-select round on the target.
      Valid = format match + no cycle. Invalid target → **non-blocking auto-fading text popup** beside it
      (e.g. "no feedback loops allowed unfortunately"). Dedicated keyboard buttons for open-floating-window,
      add-effect, start-cable (`+` stays as a mouse alt). Selection **auto-pans/zooms** the canvas to keep
      the target visible (this is what satisfies §6.3's "keyboard-targetable regardless of zoom").
    - **11. Node popup (the one unified surface, mouse-hover *or* node-select):** per cable → **volume
      rotary + mute + solo + delete icon**. Sits on the node's side (inputs left / outputs right); keyboard
      enters via the arrow toward it, exits via the opposite arrow.
    - **12. Port topology:** each effect **declares its own in/out nodes by functionality**; most are
      1-in/1-out; **v1 compressor sidechain input** = the multi-input proof-of-concept; users never
      add/remove nodes.
    - **13. Bypass/mute/solo:** **Bypass = per effect** (declared primary in→out); effects with no clean
      pass-through instead expose a **dedicated bypass output node** emitting the pure input *iff* bypass is
      on (splitter → stereo bypass out; future 8→4 mixer → bypass out). **Mute = per cable** (silences it).
      **Solo = per cable, single-click globally exclusive** (≤1 soloed cable patch-wide; new solo clears
      old). Visual: greyed muted/silenced cables, highlighted soloed cable.
    - **14. Engine (verified against vendored `juce_AudioProcessorGraph.h/.cpp`):** build on
      **`juce::AudioProcessorGraph`, wrapped behind our own interface** — it gives per-channel routing,
      **auto-summing**, and **automatic latency compensation** (`DelayChannelOp`/`totalLatency`), forwarded
      to the host. It carries **no** gain/mute/solo, so each cable gets a **zero-latency per-cable gain
      node** whose scalar = `outputVol × inputVol × (muted?0) × (solo?…)`. **Our own domain model is
      authoritative; the graph is a derived render target reconciled from it** — all UI/keyboard queries
      (topological Tab order, valid-target/cycle checks, popups) run on our model; serialization saves our
      model.
    - **15. §12 param binding:** each **param-bearing effect claims 1 of 64** pre-allocated slots (frozen
      naming); **utility effects are slot-free**; **64 = simultaneous param-bearing-effect cap** (accepted).
      Two tiers: **DAW-automatable** (APVTS, the §12 budget) vs **internal modulatable-only** domain state.
    - **16. Final points (2026-07-17, refines §12 binding):** **max 8 cables per node** (bounds the gain
      count). Because of that cap, **per-cable input & output gains are BOTH modulatable and automatable**
      (bounded → pre-allocatable) — supersedes the earlier "cable gains are modulatable-only." **Bypass
      stays modulatable-but-NOT-automatable** (no param allocated; macros give indirect automation later; a
      boolean target needs a threshold/gate semantic when modulated). *Consequences to carry forward:* this
      materially grows the pre-allocated param count → feeds §12's "verify DAW param-count limits" OPEN
      item; and the future modulation router (§4) must be able to target **internal domain state**
      (bypass/mute/solo), not only APVTS params. *Mute/solo automatable-or-not: not settled — decide next
      session.*
    - **17. Mute/solo tier (settles the branch-16 loose end):** **mute and solo both follow bypass —
      modulatable-but-NOT-automatable, no APVTS slot.** All three booleans (bypass/mute/solo) are internal
      domain state, modulatable-only, with indirect automation via macros later; only the continuous
      per-cable gains get the dual automatable+modulatable tier. Rationale: booleans need threshold/gate
      semantics when modulated (same as bypass); per-cable mute+solo across ≤8 cables/node would balloon
      the param budget for rarely-automated controls; solo's global-exclusivity invariant fights automation
      (two lanes writing solo=on). The §4 modulation router already must reach internal domain state for
      bypass, so this adds no new plumbing. *Creative note the developer flagged:* **modulating solo is
      genuinely useful** — because solo is globally exclusive, a modulator hitting it becomes a fast "send
      the whole signal into just this one effect" gesture, exactly the kind of thing modulation (not
      automation) suits.
    - **18. Serialization scope (three layers, one tree):** the patch has three state layers —
      **automatable params** (the 64 slots: effect params + per-cable in/out gains, naturally APVTS),
      **internal domain state** (topology, cables + their mute/solo/compensation/bypass, slot→effect
      mapping — not APVTS), and **canvas layout** (node positions, pan/zoom — not APVTS). **All serialize
      into a single tree:** the 64 slots via APVTS's normal parameter path, and a sibling `<EffectsPatch>`
      child `ValueTree` under `apvts.state` (JUCE exposes it as a public, freely-extensible `ValueTree`)
      holding the non-APVTS layers. **The existing `PresetSerializer::savePacked/loadPacked` extends for
      free** — it already walks the entire state tree, so a richer tree just works; no second serializer, no
      separate file. On load: reconstruct the authoritative domain model from `<EffectsPatch>`, then
      reconcile the `AudioProcessorGraph` from it (branch 14's "graph is a derived render target").
      - **(a) Whole-patch preset scope EXISTS:** a **tab-level "effects preset"** that replaces the entire
        effects system at once — three-level nesting **global ⊃ whole-patch ⊃ per-effect**. Obeys §7 scope
        rule: saves effects + their params + cables + layout, but **NOT modulation assignments** (relational,
        global-only) or mixer routing; on load, modulation targeting those effects is dropped/reset (like an
        oscillator preset loading "without broken references"). **Slot remapping** is the one real cost — a
        saved patch references specific slots of the 64, so the domain model must re-allocate free slots on
        load rather than assuming absolute slot numbers (solvable since the model is authoritative).
      - **(b) Canvas layout, context-split:** **node positions** always saved (part of the patch document —
        branch 8's grid-snap/auto-tidy all assume positions persist). **Pan/zoom viewport** saved but applied
        by context: **global preset / host session reload → restore exact viewport** (workspace continuity);
        **whole-patch effects preset loaded into a live session → ignore saved viewport, zoom-to-fit the
        loaded rack** (branch 8's zoom-to-fit) — imposing a preset-author's zoom on a live session is
        disorienting. **Per-effect presets carry NO position** (position is a property of placement in the
        patch, not state the effect owns — §7).
    - **19. Add-effect menu — flat for v1 (developer overrode the categorized recommendation, a
      deliberate YAGNI call):** v1 ships a **flat list** of the 7 effects + utility effects, **no
      categories, no search**. **Categories + search arrive together later** when the library grows (§2's
      "much larger library long-term"). Forward-compat: the flat v1 menu is still built on the **existing
      `MenuDropdownComponent` family**, so adding categories/search later is an *extension* (drop in the
      not-yet-built `MenuFolderComponent` + a search field, shared with 6.4(b)'s preset-folder menu), not a
      bespoke-menu rewrite. Audio In/Out are **not** in this menu (auto-present/anchored, branch 3).
      **Keyboard flow (mostly pinned by branches 8+10):** dedicated add-effect shortcut opens the flat menu
      (canvas-center for keyboard), focus on first item; **Up/Down** navigate, **Enter** places
      (centered+focused, branch 8), **Esc** cancels. Right-click opens the *same* menu at the cursor,
      differing only in spawn location (click-point, branch 8). When search lands later, keyboard focus will
      shift to the search field (type-to-filter as primary path).
    - **20. On-face visualizer — standardized frame, bespoke content, ALWAYS present (and a terminology
      split, glossary-worthy):** two distinct concepts were disambiguated: **Visualizer** = a purely
      **parameter-driven** (no audio input) diagram of an effect's inner workings, on every effect's compact
      face (EQ curve, compressor transfer diagram, distortion ±remap graph, filter response); **Analyzer** =
      a dedicated **audio-consuming** effect placed on the canvas (spectrum, oscilloscope, goniometer, LUFS).
      Both added to `docs/glossary.md` this session. Model: **standardized visualizer *surface*** (fixed
      footprint/frame on the face, config-driven like every component) with **bespoke *content* per effect**
      via a base class (e.g. `EffectVisualizerComponent : BaseComponent`, mirroring how `HarmonicEditor`
      already does rich custom `paint()` on the `BaseComponent` foundation). **The visualizer is
      unconditional** — where no legible param-diagram exists (developer's example: chorus, whose honest
      representation would be a shifting comb-filter notch response or an LFO/voice-offset view, but which is
      genuinely hard to read), the window instead shows a **static image**; it is never empty and never falls
      back to extra param controls. **Analyzer/utility face-layout variant — OPEN (developer leaning yes, not
      sold):** utility effects (splitters) and analyzer effects likely drop the "key parameters" section
      entirely and render their content (the analyzer) **as large as possible**, i.e. a different face layout
      from the standard header+key-params+visualizer effect face (branch 7) — decide when building. Analyzer
      effects are likely **slot-free** (branch 15 utility class — they tap/pass-through, don't alter signal)
      and **post-v1** (v1's seven are all processors).
    - **21. Canvas modulation assignment — inherits §6.5 wholesale (assignment *method* left open
      plugin-wide):** the effects tab acts like the rest of the app — any modulatable target (compact-face
      key param, expanded-window param, per-cable in/out gain, the bypass/mute/solo booleans) is a §6.5
      modulation target; the patcher invents no bespoke assignment paradigm. Display inherits §6.6 (one arc
      per control, global mod focus). **The assignment *gesture itself* — drag-and-drop (drag a modulator
      card onto the target) vs. click-source-then-click-target — is OPEN and plugin-wide**, deferred to the
      dedicated modulation-system design pass, NOT settled here. The two canvas-specific interaction wrinkles
      proposed (low-zoom drop → auto-zoom/focus the effect then pick a param, reusing branch 10's
      auto-pan/zoom; a drag pins a transient node/cable popup open so its gain/mute/solo become droppable)
      are **contingent on that drag-vs-click decision** and get revisited there.
    - **22. Effects-chain instancing = ONE global chain on the summed signal, NOT per-voice (fundamental
      voice-model decision, emerged from the branch-21 discussion):** unlike the oscillator tab (per-voice),
      the **effects unit is a single shared instance processing the summed mix**, so its modulation is
      **per-note/shared** — overlapping notes pass through one effects chain with one set of modulation
      states. **Accepted compromise** (developer): avoids instantiating a whole effects chain per voice.
      **Concrete accepted consequence:** a newly-triggered note's attack-driven modulation (e.g. boosting
      distortion drive) also colors a previous note's still-sounding tail (its delay tail gets distorted).
      **The effects unit is the plugin's final output stage** — it behaves like master/output effects AND
      performs the mixdown: summing the mixer's many bus outputs (branch 3: one Audio In effect per output
      bus) through the graph down to the single stereo DAW output (branch 3's single Audio Out; branch 14's
      `AudioProcessorGraph`). Reconciles/confirms branches 3 + 14.
    - **ALL structural branches now LOCKED (1–22 + the Effect/Node/Visualizer/Analyzer terminology).** The
      grilling is complete. **Remaining work for the `plugin-vision.md` checkbox:** fold every locked
      decision into `§6.3`, rewriting it toward LOCKED — reconciling the stale §6.3 wording flagged along the
      way (its "Audio In/Out *nodes*" = Audio In/Out *effects*; "utility *nodes*" Split/Merge/Gain = utility
      *effects*; its "small effect-specific visual analyzer" = the **Visualizer**, distinct from the new
      audio-consuming **Analyzer** effect) — then tick the checkbox. Also fold in branch 22's "effects unit
      is the summed-output/mixdown stage" where it touches §2's signal chain and §6.2's mixer, not only §6.3.
    - *§6.3 writeup DONE 2026-07-18 — all 22 branches folded into `plugin-vision.md §6.3` (now LOCKED), with
      the mixdown-stage point threaded into §2 and §6.2. Checkbox intentionally still unticked (see Status).*
  - **Randomization (§7) grilling — IN PROGRESS (started 2026-07-18).** Grilling the **randomize feature**
    (the header randomize control, TODO.txt line 13) — NOT the "random" modulators (random gater/signals/
    pitcher, TODO.txt lines 48–51), which are separate modulation *sources*. Branches locked so far:
    - **R1. Shared framework, per-component extension (LOCKED):** randomization is base functionality in a
      shared framework (mirrors `BaseComponent` + per-component specialization / the "shared widget shape"
      convention), NOT bespoke per component. **Two universal base modes** every randomizable component gets
      free — (1) **randomize parameters** (sample the component's own params, respecting locks; reach/nudge
      TBD), (2) **load random preset** (from the component's own browser) — exactly §7's two candidate
      primitives. **Component-specific modes layer on top** (declared per component type; e.g. the global
      modulator header's "reassign modulators / keep modulators / randomize both / load random presets for
      all" from §7). One `Randomizer`-style seam: a component declares *what modes it offers* + *how each
      mutates its own owned state*. Every mode operates **only on what the component owns** (§7 scope rule —
      a component randomize never touches modulation *assignments*, which are relational/global; only the
      modulator-header's own modes may, since it owns them). Locks are a cross-cutting concern shared by
      every "randomize parameters" mode.
    - **R2. Triggered from the preset browser menu button, NOT a standalone button (LOCKED — revises
      TODO.txt line 13):** randomization folds into `PresetBrowserComponent`'s existing `menuButton` menu
      (currently an unbuilt `onMenu` hook), in a **"Randomization" subfolder**. Rationale: it's
      preset-adjacent (load-random-preset is a preset op; randomize-params yields a fresh unsaved state like
      a load does), it's mode-based so it needs a menu anyway, and it declutters the header (drops a button).
      **Fast-repeat gesture (the "smash randomize repeatedly" use-case) solved by a dedicated pattern:**
      clicking a randomization mode **does NOT close the menu** — so you can re-click it rapidly. **Requires a
      new per-item capability on `MenuItemComponent`: an opt-in "don't close on select" flag.** The subfolder
      also makes randomization another consumer of the not-yet-built nested-menu component
      (`MenuFolderComponent`), same as Effects-Patcher branch 19 and finding 6.4(b).
    - **R3. Locks — per-component (default) + per-parameter (override), always-visible clickable padlocks
      (LOCKED — revised my "lock mode" recommendation away):**
      - **Granularity:** locks are **primarily per-sub-component** (e.g. `TuningComponent`, `HarmonicEditor`,
        and the planned `OutputComponent`/`ScaleComponent`), with the boolean **owned by the parent**
        (`OvertoneComponent` owns its sub-components' locks). **Per-parameter overrides** exist for specific
        cases: purely-visual/non-sound params (developer's examples: zoom, slope) that would be strange to
        randomize, and future single-param needs (e.g. a filter effect locking its filter *type*).
      - **Nature:** a **simple enable/disable toggle**, pure domain state — **no automation, no modulation,
        no MIDI CC, no other future interaction-system integration**; the only interactions are mouse +
        keyboard navigation. Stored in non-APVTS domain state, saved with preset/session (non-automatable).
      - **Interaction — NO "lock mode":** padlock icons are **always visible**, **directly clickable**, and
        **targets of the keyboard-navigation system** (§14). Always-visible specifically signals
        keyboard-reachability (you can Tab to a padlock, so it must show it's there).
      - **Visual:** padlock marker — **grey (a `Foreground_*` color) when unlocked, `Color_1` when locked.**
      - **Layout/keyboard implication:** every sub-component (and each individually-locked param) reserves
        space for an always-visible padlock that participates in keyboard nav — flag for the eventual UI work.
      - *Assumed, confirm later:* purely-visual params (zoom/slope) likely **default to locked**.
    - **R4. Reach — two modes (Randomize / Vary), Vary amount via submenu (LOCKED, v1-simplified):**
      - **Randomize** = each unlocked param drawn fresh from its full range ("surprise me"). **Vary** = each
        unlocked param nudged a **bounded distance from its current value** ("explore around this").
      - **v1:** **Vary** is a **submenu of discrete preset amounts** (e.g. a few % values, `Constants.h`-
        backed); clicking one uses R2's "don't close on select" so you can re-fire rapidly.
      - **Later (deferred):** Vary's submenu hosts an **embedded slider child component (0–100%)** for
        continuous amount. **NEW menu-system technical requirement recorded:** menu items able to **host
        arbitrary child components** (a slider inside a menu item) — a third menu capability on top of R2's
        "don't close on select" flag and the `MenuFolderComponent` nesting.
    - **R5. Randomization intelligence — per-param distribution hints (default) + per-component `randomize()`
      override (context/multi-param), NO central engine (LOCKED):**
      - **Default draw:** each param carries a **distribution hint** declared alongside its range (Chapter
        4.1's `ParameterConfigs.h` parameter-property pattern): **uniform** (linear default),
        **logarithmic/skewed** (freq/time — ties to 4.1's skew-factor note), **discrete/choice** (enums),
        **scale-snapped** (pitch, **gated on §17's global key/scale** — until then, uniform-in-bounded-
        semitones or default-locked).
      - **Multi-param / context-aware intelligence lives in a per-component `randomize()` override** — this
        IS R1's "how each mode mutates its own owned state" seam (a virtual method, cheap to add now, defaults
        to the independent per-param draw). Correlated logic is **imperative code per component**, added only
        where needed, incrementally, no framework retrofit ("uniform is just the default body of the hook").
      - **v1 overrides:** the **filter effect** (one of the v1 seven; filter *type* drawn first → **type-
        conditioned** frequency distribution: high-pass draws lower, low-pass draws mid/high) and
        **scale-snap** where a scale component is active (gated on §17).
      - **Accepted trade:** multi-param intelligence is imperative per-component code, **not**
        skin-editable/user-tweakable data; a declarative conditional-distribution DSL is rejected for v1 as a
        large system for speculative benefit.
    - **R6. Global/whole-plugin randomization — composition + a global signal-flow validation/repair pass
      (LOCKED):**
      - The **global header preset browser gets the same randomization menu** (R2, uniform). Whole-plugin
        randomize = **composition**: iterate every lane/effect/modulator and invoke *its own* `randomize()`,
        respecting all locks. Per-component locks (R3) also apply at **lane/effect/modulator granularity**,
        with that lock **owned by the global/plugin container** (R3's parent-owns-the-lock).
      - **Global-only relational modes** (§7's modulator-header vocab, understood as global-scope-owned per
        the §7 scope rule): randomize/shuffle modulation **assignments**, randomize **mixer routing**,
        "reassign modulators / keep modulators," etc. — can only live at global scope (relational).
      - The **global scope is itself an R1 "component"**: owns relational state + declares modes, some
        delegating down to children's `randomize()`, others acting on relational state directly.
      - **Randomization is a TREE of calls/rules** (global → component → sub-component → param) with **rules
        attachable at each level**. The **global level runs a context-aware validation/repair pass** after
        composing children (developer's key addition to combat chaos). Distinction: **sonic** chaos (sounds
        weird) is **accepted** (the point of randomize); **structural/signal-flow invalidity** is **caught +
        repaired**. Checks (developer's list): every effects-patcher path reaches an actual output (no
        dead-end routing to Audio Out); all oscillators route to the mixer; all mixer outputs are used in the
        patcher; no single element fully silences the chain (gain-at-0 / mute / bypass killing the only
        path). Reuses branch-14's authoritative-domain-model connectivity/cycle-check capability; repair
        re-routes / un-silences as needed. A full "musically-valid" validator is explicitly NOT built —
        validation is connectivity/signal-flow level only.
    - **R7. Undo & determinism (LOCKED):**
      - Every randomize invocation = **one atomic undo step** (roll → single Ctrl-Z → prior state → roll
        again; each R2 "don't close on select" repeat click is its own step, so you walk back through dice
        rolls one at a time).
      - The undo transaction **spans both APVTS params AND non-APVTS domain state** in one boundary (global
        randomize touches routing/assignments; component `randomize()` overrides may touch owned domain
        state) — one transaction coordinating APVTS's `UndoManager` with domain-state changes, else undo
        half-reverts and desyncs the authoritative model from the graph. **Broader than randomize:** *any*
        domain-state-touching op needs this same coordination — flag for when undo architecture is designed.
      - **No user-facing seed/determinism** (fresh each roll; inject a seed at the internal RNG boundary only
        if test reproducibility ever needs it).
      - **Interface (developer add):** a **single global undo/redo button pair** in the global header, next
        to the global preset browser — confirms a **plugin-wide single undo stack** (not per-component),
        driving the same history randomize uses.
    - **Randomization core LOCKED (R1–R7).** Still owed: **R8 — per-component mode enumeration** (the actual
      mode list per component type), deferred until those components exist since most (effects, modulators)
      aren't built yet — §7 already holds the candidate lists (esp. the modulator header). And the **§7
      writeup** (fold R1–R7 into `plugin-vision.md §7`, like §6.3 got folded) is **pending**, batched with
      the other vision writeups at the end of this grilling sweep, not done per-candidate.
  - **Global key/scale (§17) grilling — IN PROGRESS (started 2026-07-18).** Rewrites §17's "global key/scale
    concept" open item. Branches locked so far:
    - **S1. Distributed ownership + a global broadcast ACTION + a shared-base family (LOCKED — revised the
      "single global observed-state" model away):**
      - **No continuous global scale *state*.** Each **scale-related component owns its own user-facing
        settings** (key, scale, mode, + whatever else it needs).
      - Scale components form a **family sharing a base parameter set** (at minimum **key, scale, mode**), with
        **component-specific params layered on top** (e.g. arp quantization's semitone/octave offset) — the
        same shared-base + extension shape used across the plugin (`BaseComponent`/config family, R1's
        randomization framework).
      - **"Global scale" = a one-shot broadcast action, NOT observed state:** a global menu option **sets all
        active scale-related components** to a selected combination of the **shared base params** at once;
        component-specific params are **not** touched by the broadcast.
      - The action can set **all or a subset** of the shared base params (broadcast just key, or key+scale+
        mode together).
      - After broadcasting, each component stays **independently editable** — emulates a global scale while
        allowing per-component divergence (the intended usage pattern).
      - **Consequence of action-not-state (accepted):** a scale component added *after* a broadcast does not
        auto-inherit it (no state to inherit) — the user re-broadcasts.
      - **Family members so far:** per-oscillator scale/key-lock (the reserved `TuningPanel` bottom-half slot,
        `TuningPanelComponent.h:25` / `ConfigKeys.h:105`), keyboard out-of-scale highlighting (§6.7), future
        arp quantization; plus consumers like the scale-repeater effect and Random Pitcher (TODO.txt).
    - **S2. Broadcast action — global preset-browser menu, single all-family action, per-param submenus + a
      "Set all" popup (LOCKED):**
      - **Home:** the **global header preset browser's menu** (where global randomization lives, R2/R6), as a
        "Broadcast Scale" submenu. No persistent global-scale widget (action-not-state, S1).
      - **Single global action across the whole family — NO per-component-type targeting.** The broadcast hits
        **all** active scale components; the rare "only the oscillator tuning components, not arp/keyboard"
        case gets no special targeting UI — it's handled by editing those components individually (S1's
        independent editability). Not worth the complexity.
      - **Per-param broadcasts (key / scale / mode):** simple **submenu selections** (pick a value → it
        broadcasts). Built on `MenuFolderComponent`; R2's "don't close on select" worth enabling so you can
        broadcast key→scale→mode in one menu visit.
      - **"Set all":** does NOT resolve directly in the menu — **opens a popup** with key+scale+mode selectors
        together, with **automatic keyboard focus** (when keyboard nav is enabled). Another instance of the
        recurring auto-focused-popup UI pattern (cf. the effects-patcher auto-fading popup, modulation popups).
    - **S3. Data model — domain state, not automatable APVTS params (LOCKED, v1):**
      - Each scale component's key/scale/mode is **non-automatable domain state**, serialized in the preset's
        domain-state ValueTree (like effects-patch internal state and R3 randomization locks). Consistent with
        the plugin treating discrete/structural choices as domain state (locks) or modulatable-only
        (bypass/mute/solo, Effects-Patcher branches 16–17).
      - Keeps §12's pre-allocated budget (already tight per Effects-Patcher branch 16) for actual sound params.
      - The broadcast action (S2) + per-component edits both mutate domain state → covered by R7's "undo spans
        domain state."
      - **Future additive promotion (not a rearchitecture):** specific components may later expose specific
        scale params as automatable — developer's concrete case: the **arp** may need automatable scale params
        to follow a **user-established chord progression**. Scale-as-modulation-target is likewise a future
        option (treat like bypass — a modulatable-only candidate).
    - **S4. Scale content model — interval-list representation, 12-TET for v1, custom + microtonal deferred
      (LOCKED):**
      - Scales modeled as **interval lists (cents-based), NOT a hardcoded 12-TET table** — so custom scales
        and microtonality drop in later with no data-model change. The additive Overtone engine is well-suited
        to microtuning (synthesizes partials directly).
      - **v1: standard 12-TET scales only. Custom scales and microtonality both deferred to post-v1.** Future
        custom-scale loading should integrate the **standard tuning-file formats (Scala `.scl`/`.kbm`,** as
        Serum uses), not a bespoke format.
      - A consumer queries the model ("is pitch X in-scale? nearest in-scale degree?"); what it does with the
        answer (dim / quantize / tune) stays per-consumer.
    - **S5. User pattern for key/scale/mode — orthogonal axes with dual-labeled modes (LOCKED):**
      - **Key** = tonic pitch (C…B), *where*. **Scale** = parent **collection** (Diatonic default, Harmonic
        Minor, Melodic Minor, Major/Minor Pentatonic, Blues, Whole Tone, Chromatic), *which interval set*.
        **Mode** = **rotation** within the collection (which degree the tonic sits on), *which rotation*.
        Genuinely orthogonal/non-redundant: "C major" = C·Diatonic·Mode 1; "D Dorian" = D·Diatonic·Mode 2;
        "A minor" = A·Diatonic·Mode 6.
      - **Vocabulary bridge = dual-labeled Mode entries.** Diatonic Mode list reads: **Major (Ionian)** ·
        Dorian · Phrygian · Lydian · Mixolydian · **Minor (Aeolian)** · Locrian. Solves "user knows only one
        vocabulary": scale-thinkers pick "Major"/"Minor" from the Mode list (never needing "Ionian" or
        "Diatonic"); mode-thinkers pick "Dorian"/"Lydian" from the same list — one control, each reads the
        label they know.
      - **Scale is the "advanced" axis** — beginners leave it on Diatonic; changing it is the power-user move.
      - **Mode is a dependent list** repopulated by Scale: Diatonic 7 named modes; Harmonic/Melodic Minor 7
        (obscure → numbered degrees); Pentatonic 5; Whole Tone/Chromatic effectively 1 (Mode disabled).
      - **Broadcast edge (S2), resolved:** if a broadcast "mode" doesn't fit a component's current scale,
        **no change is applied** to that component's mode (developer's call — cleaner than clamping, which
        would silently pick something unrequested).
      - **Rejected alternative:** the industry-standard **flat single Scale list** with modes baked in
        (Serum/Ableton) — simpler, zero overlap, but discards the orthogonal 3-param structure and makes the
        S2 broadcast non-granular (couldn't broadcast "just the rotation").
    - **Scale/key core LOCKED (S1–S5).** The §17 writeup (fold into `plugin-vision.md`, rewriting the §17
      open item + adding a real section) is pending, batched with the other vision writeups.
  - **Mixer Matrix (§2/§4.2/§6.2) grilling — IN PROGRESS (started 2026-07-18).** Grounds §2's "settled by
    testing" matrix and §4.2's audio-rate modulation. Branches locked so far:
    - **M1. Matrix model = FL Sytrus-style combined source × (modulation-dests + output-dests) (LOCKED —
      superseded my "bus as ordered combining node" proposal):** referencing FL Studio's Sytrus, which the
      developer is modeling this on. **Rows = source oscillators.** **Columns split into two groups:**
      (1) **oscillator-modulation destinations** — a cell (src osc *i* → dest osc *j*) carries a **modulation
      amount/depth + a mode dropdown** (FM/AM/RM/…), i.e. osc→osc audio-rate modulation; (2) **output-bus
      destinations** — a cell (src osc *i* → bus *k*) carries just a **volume/level** (no mode dropdown), i.e.
      osc→bus routing/mixing. Resolves M1's tension: osc→osc modulation and osc→bus routing coexist as
      different column *groups* in one grid, not a forced single relationship. Matrix shape = 8 rows ×
      (8 osc-mod columns + M output columns).
    - **M2. osc→osc modulation modes = FM / PM / AM / RM (4, LOCKED):**
      - Four **distinct** modes — **FM (true/linear), PM (phase), AM, RM** — the developer wants BOTH true FM
        and PM as separate modes (not PM-labeled-as-FM). Modulator signal = the **source oscillator's own
        audio-rate output × cell depth** (one output feeds both output buses and modulation).
      - **Clarity resolution (LOCKED):** the "classic FM" producers know (DX7/Operator/Sytrus/FM8) is actually
        **PM**, so keep all 4 as **distinct clearly-labeled entries** (no hidden mode-within-mode) and
        disambiguate via a **concise inline descriptor + the manual system** (PM = "the classic 'FM' sound
        from most synths"; FM = "true/linear FM, through-zero, pitch-drifting character"). Order **PM adjacent
        to FM**. Developer flagged this as a prime **beginner-manual** entry — a concrete win for the
        three-tier manual system.
      - **Usage pattern:** **arrow keys cycle the mode** in a selected cell (keyboard-nav consistent).
      - **Future modes (extensible dropdown, NOT v1):** through-zero FM, hard sync, phase distortion,
        wavefolding blends, and — developer's new idea — **spectral & vocoding-based morphing** (a genuinely
        bigger DSP undertaking than the FM-family modes; conceptually a great fit for this matrix; deferred).
    - **M3. Section separability goal — generator / mixer / effects shippable as SEPARATE plugins (NEW
      cross-cutting vision principle, flagged 2026-07-18; NOT currently in the vision):** the developer hopes
      long-term to ship the three major sections as standalone plugins too, so each should be **somewhat
      self-contained** *if it doesn't complicate implementation too much* (a soft goal, not a hard
      requirement). **Not currently anywhere in `plugin-vision.md`** (§15 only says "VST3 only during active
      development") — needs capturing as a vision-level principle. **Mixer-specific:** cheap/worth-doing-now =
      design the matrix against an **abstract "audio source" input boundary** (consumes N inputs → M bus
      outputs, not hardwired to `OvertoneGenerator` internals) + **section-owned state/serialization**;
      **genuine coupling to accept** = **FM/PM modes intrinsically need an oscillator destination** (you PM an
      oscillator's phase accumulator, not arbitrary external audio), so a standalone mixer on external audio
      could only offer **AM/RM**, not FM/PM. **Broader decision deferred:** "three sections as separable
      plugins" (shared infrastructure, §12 param budgets per-section, per-section serialization) is
      architecture-wide and **warrants its own grilling** — added to the candidate list below, not resolved
      inside the mixer branch.
    - **M4. Feedback / self-mod / evaluation order = Sytrus/DX-style (LOCKED):** cycles and **self-modulation
      allowed** (feedback FM is essential — sawtooth-ish/noisy timbres). Resolved via **topological
      evaluation + a one-sample delay (z⁻¹) on cycle-forming edges**: each sample, oscillators evaluated in
      topological order; forward edges read the current sample's modulator, cycle-closing/self edges read the
      **previous** sample's stored output; **self-feedback uses a 2-sample average** (DX7 trick) to tame
      instability. Evaluation order **recomputed only on matrix topology change**, not per-sample. Developer
      is basing the whole component on Sytrus, so implementation follows Sytrus's proven approach.
      Implementation couplings flagged (not grilled — DSP build details): **FM/PM reach into the destination
      oscillator's synthesis** (phase-accumulator input) while **AM/RM are post-output multiplies**;
      additive-engine FM has a specific dense-spectrum interpretation (modulate fundamental phase → partials
      scale as n·(φ+m)) to prototype at engine-build.
    - **M5. Cell depth — bipolar (both groups); depths automatable, modes domain-state (LOCKED):** BOTH
      **osc-mod AND output-bus cells are bipolar** (developer's call — negative output level = polarity
      inversion / phase-cancellation, consistent with Sytrus). **Depths (osc-mod + output) = automatable +
      modulatable** (sweeping FM amount / crossfading routing is core sound design → real APVTS params). **The
      FM/PM/AM/RM mode dropdown = domain state, NOT automatable** (discrete structural choice; a live
      mode-flip is niche; halves the matrix slot count — consistent with scale mode S3, effect bypass, R3
      locks). Exact FM depth *scaling* (modulation-index mapping) = implementation/testing detail. **Budget
      note:** an 8 × (8 + M) matrix ≈ 96 depth params (at M=4) pre-allocated — a large block that, like the
      effects (branch 16), feeds §12's "verify DAW param-count limits" OPEN item; §12's audit must account for
      the mixer, not just effects.
    - **M6. Output-bus count = 8 for v1; single constant; dynamic constant-driven UI; preset version-gating
      (LOCKED):**
      - **M = 8 output buses for v1** (developer: skip the intermediary 4). Final matrix shape = **8 rows ×
        (8 osc-mod + 8 output) = 8×16**.
      - **Single `Constants.h` value** drives mixer output columns = Output Mixer strips (§6.2) = Effects
        Patcher Audio In effects (Effects branch 3) — one authoritative constant.
      - **Constant-driven dynamic UI (general principle, developer's requirement):** the matrix, output
        mixer, and patcher Audio-In interfaces must **rebuild automatically when the constant changes** (no
        hardcoded counts) — built now for future tweaking of these structural constants, not just buses.
      - **Preset version-gating (NEW cross-cutting serialization principle, flagged 2026-07-18 — broader than
        the mixer):** presets are **not retroactively compatible across versions.** A newer-version preset
        (e.g. a V2 preset built with more buses) loaded into an older version = undefined, so **loading
        presets from a newer version is simply blocked/disallowed**, not attempted. Implies presets carry a
        **version stamp** and load logic rejects newer-than-current. **Not currently in §8** — needs capturing
        there. (Developer explicitly accepts non-retroactive presets as the trade for freely tweaking these
        maximum constants across versions.)
    - **M7. Per-cell UI + density (LOCKED):**
      - Each cell = a **compact bipolar control** (center-zero rotary or `BoxSlider` drag — shared-widget-shape
        convention), with a **center detent at zero**.
      - **The knob dims at 0 % (osc-mod) / −∞ dB (output)** — zero-state dimming is a property of the knob
        itself (developer's refinement: not a separate minimal render, just the knob dimmed), so active
        routings pop out of the 128-cell grid.
      - **Osc-mod cells** carry a small **mode indicator** (FM/PM/AM/RM letter + color), changed via dropdown
        or arrow-cycling (M2). **Output cells** = bipolar level only, no mode.
      - **Group divider / distinct tint** between the 8 osc-mod columns and the 8 output columns (different
        meaning; one group has modes).
      - **Keyboard: hierarchical inward/outward navigation** — select a cell (outer level), then move *inward*
        to adjust amount or mode via arrows or by targeting the dropdown, and *outward* back to cell nav.
        Developer flags this **inward/outward mechanic as a recurring plugin-wide keyboard pattern** (same
        shape as effects-patcher node-select branch 10 + node-popup arrow enter/exit branch 11) — worth
        generalizing into a shared keyboard-nav convention when the keyboard system is designed
        (`conventions.md` / vision).
      - **Density fallback:** 8×16 = 128 cells is dense; if it doesn't fit the mixer tab at a legible cell
        size, host the matrix in a **scroll/zoom area** (patcher-style) rather than shrinking cells to
        illegibility — fit-to-tab is first preference.
    - **Mixer core fully grilled (M1–M7).** The §2/§4.2/§6.2 writeup (fold M1–M7 into `plugin-vision.md`) is
      pending, batched with the other vision writeups.
  - **Manual system (§6 header controls / §16-adjacent / `TODO.txt`) grilling — CORE LOCKED (MAN1–MAN15,
    2026-07-18).** Designs the three-tier manual (the developer's 2026-07-17 seed) together with the
    already-sketched two-manual-button mechanic (conventions.md §204-207, future-architecture snapshot).
    The manual spans two surfaces — an *interactive* manual-mode tooltip and a *non-interactive* full
    manual — plus an expertise-tier axis. Branches locked:
    - **MAN1. Single source, two presentations (LOCKED):** one authored per-target "manual entry" holds all
      tiers; the interactive tooltip renders the in-context target's entry, the full manual concatenates all
      entries. Tier is a property of the content, authored once. Matches the plugin's config→skin/command
      single-source pattern and the effects "one effect, two presentations" shape.
    - **MAN2. Hierarchical, component-tree-shaped (LOCKED):** each documentable component (anything owning a
      header) = a chapter with an **overview** entry; each parameter/control/sub-component = a **leaf** entry
      under it. Full manual = depth-first walk. Maps 1:1 to the live component tree, the manual-mode click
      target, and the `docs/human-documentation/` mirror.
    - **MAN3. Global expertise setting drives both surfaces (LOCKED):** a single machine-wide
      **Beginner / Advanced / Expert** preference (see MAN9) renders both the tooltip and the full manual at
      that level. Tooltip stays compact and carries an **escape link into the full manual** at the same spot.
      One control, no per-entry expand affordances.
    - **MAN4. Exclusive/replacement content bands (LOCKED — revised the recommended cumulative model):** each
      level renders **only its own** band of text, not a superset. Rationale: experts don't want to wade
      through basics they know; the Expert band is dense on its own (sound-design implications, example
      settings to try). Especially the tooltip stays limited to the selected level's content.
    - **MAN5. Monotonic coverage + content-driven highlighting (LOCKED — the explicit convention that
      resolves the "missing-tier" edge):** the **set of documented elements is non-decreasing with level.**
      L1 covers *every obvious/face-level parameter* (omits nothing obvious). Higher levels **add** coverage
      of things a beginner isn't shown — options hidden in dropdown menus, deeper settings — and the
      **constants-altering system is Expert (L3) exclusive.** In manual mode at a given level, **only elements
      with content authored for that level highlight/are clickable** ("anything not set at a level is ignored
      in the highlighting"). Because coverage is monotonic, an Expert never finds an obvious param uncovered
      and a Beginner never sees a constants control — so no per-entry *fallback* is needed; the coverage
      guarantee replaces it. **→ new `conventions.md` rule:** higher expertise levels must cover at least
      every element the levels below cover; constants are Expert-only. (Content per element still differs by
      level per MAN4 — an element covered at several levels shows different text at each.)
    - **MAN6. In-plugin Markdown canonical + a generated PDF (LOCKED — settles the PDF-vs-`.md` OPEN item):**
      content authored as `.md` under `res/manual/**` (canonical single source), rendered **in-plugin** (full
      manual viewer + per-section tooltips). A **full PDF is *generated* from the same `.md`** via **offline
      dev tooling** (a `scripts/` step, e.g. pandoc/md-to-pdf) — not separately maintained (preserves
      single-source), so the plugin binary carries **no runtime PDF dependency** (§15-friendly); the PDF ships
      as a static download. Consequence: the `.md` must stay clean/structured (headings, level sections, TOC)
      to generate a good PDF.
    - **MAN7. L3 = mathematical/algorithmic sound-formation reasoning (LOCKED):** the goal is to let experts
      **reason about how the sound is formed internally, almost mathematically.** Literal **C++** excerpts are
      welcome where they aid the explanation (developer not strict against them). Each internal **constant
      gets its own structured entry** — *limits* / *effect on inner functionality* / *resulting sound-design
      implication* (→ flag: when the configurable-constants system, §16 P4, is built, each constant should
      carry this doc metadata; L3 sources from/aligns with it). **Future repo-linking dimension:** L3 entries
      may link interface functionality to actual source sections, doubling as a **contributor-onboarding
      bridge** (interface ↔ code) against the public GPLv3 repo. Reinforces the §1 "full control &
      customization" identity — *seeing the code = deeper control over the sound.* Authored as a **sibling to**
      `docs/human-documentation/` (different audience — producer sonic-implications vs. dev design-rationale),
      cross-informing but not generated from it.
    - **MAN8. No always-on inline descriptor — the terse-most layer is L1 (LOCKED — dropped the "L0"
      concept):** the FM/PM-style disambiguation lives in the **L1 manual entry** (surfaced via manual mode),
      NOT a permanent inline gloss. Rationale: most intermediate/expert users already know these distinctions,
      so a separate always-on descriptor system is too much complexity for too little gain. The manual is the
      single home for all explanatory prose. **→ reconciliation flag:** the Mixer **M2** branch's "disambiguate
      via a concise inline descriptor + the manual system" must be reworded — the dropdown still shows the
      FM/PM/AM/RM *labels*, but the *explanatory prose* moves fully into L1; no separate descriptor.
    - **MAN9. Machine-global user default + optional per-preset override (LOCKED):** the expertise level is a
      **machine-global user preference persisting across sessions** (user-settings tier, same as skin choice —
      set once via a global settings menu). **Presets do NOT carry it by default.** A preset *maker* may
      **opt in** to bake a specific expertise setting into a particular preset (some presets are authored for a
      specific view). The expertise **selector control lives once, in the global header's menu button.**
    - **MAN10. Preset override = transient overlay + a component-relative notification (LOCKED):** a
      preset-carried expertise applies as a **transient overlay while that preset is loaded** — it **never
      mutates the machine-global default** (loading a preset without the setting, or re-init, snaps back).
      Communication: a **non-blocking, fade-out + click-to-dismiss** notification reading **"current preset
      alters:"** followed by a **list of affected settings, each as `from → to`** (height adapts to the list,
      fixed width). **Positioned component-relative** — just **below the selected-preset display of the
      relevant component's preset browser** (an OvertoneComponent preset with expert settings → notification
      under *that* component's preset browser; a global preset → under the global preset browser). **Re-renders
      while browsing presets.** *Generalizes:* the "current preset alters: [from → to]" pattern can report
      **any** preset-carried non-default meta-setting, not just expertise. **→ flag:** the planned bottom-right
      notification system (`TODO.txt`) now also needs a **component-anchored placement variant**, and the
      preset-browser component must host this notification slot.
    - **MAN11. Manual mode = a single GLOBAL toggle (LOCKED — revises the per-header convention):** one
      plugin-wide switch (global header) arms manual mode for the *entire* plugin; there is **no per-header
      manual-mode button.** **→ reconciliation flag: supersedes conventions.md §204-207, `TODO.txt`, and the
      future-architecture snapshot,** which all specified a per-header manual-mode button.
    - **MAN12. Both manual controls global — no per-header manual buttons at all (LOCKED):** the manual-mode
      toggle and the "open manual" access are both global; **headers carry no manual buttons.** Per-component
      "jump to my chapter" is served by the tooltip escape link (MAN3) and by the per-component preset menu
      (MAN13). **→ reconciliation flag:** the header component set loses both manual buttons
      (`ManualModeButtonComponent` / `ManualPdfButtonComponent` are no longer per-header). Headers now carry:
      preset browser, randomize (folded into the preset menu per R2), menu button.
    - **MAN13. One `.md` per component, UI-tree-organized; access via the preset menu; in-doc imagery
      (LOCKED):** `res/manual/**` mirrors the **UI component tree** (tabs → components → sub-components), *not*
      the `src/` layout (the manual's organizing principle is what the user sees). Each file = component
      **overview** + per-control blocks with **level-delimited subsections**, co-located and git-diffable.
      **Keyed by reusing existing stable identifiers** (a control's `ConfigKeys.h` key / APVTS param name) as
      the manual **anchor**, so a clicked live control resolves to `res/manual/<component>.md#<controlKey>` at
      the current level — no new naming system, and drift becomes detectable (unmatched key = missing entry;
      orphan anchor = stale entry). **Access:** "open manual" is an **entry in the preset-browser's menu
      button** (the R2 menu) — a **component's** menu opens **its** manual file (that chapter); the **global**
      header's menu opens the **full manual**. No dedicated manual button anywhere. **In-doc imagery:** files
      embed **small interface screenshots** to visually link prose ↔ UI. **→ flag:** the binary-resource
      pipeline currently auto-compiles only `.otf`/`.json` under `res/` — extend it to include image types
      (`.png`/etc.) for manual assets; the generated PDF (MAN6) carries these images.
    - **MAN14. Phased, human-driven authoring (LOCKED):** **during development** — author a **skeleton**
      (keyed stubs per MAN13) and **capture inner-workings notes** while the code is fresh (raw L3 material;
      synergizes with the `docs/human-documentation/` docs written in the same sessions, per MAN7's "siblings
      that cross-inform"). **Factory-preset phase** — sound designers build the factory presets; **harvest
      sound-design use-cases** from that process (even for the deepest parameters) into L1/L2 "settings to try"
      and use-case entries. **Final authoring** — polished manual written once **sound-designer feedback is
      in.** A deliberate, human-input-heavy process. **Supporting tooling (recommended, folds in):** the
      automated **manual-coverage check** — an agent-invokable sibling to the screenshot/null suites — uses
      MAN13's keying + MAN5's monotonic-coverage to flag missing/dead/coverage-violating entries as a *test
      failure*, keeping the *skeleton* honest through the long dev→final gap while all prose stays late-stage.
    - **MAN15. Manual mode intercepts — read-only exploration (LOCKED):** while armed, controls **don't change
      value**; a click (or keyboard-select via §14 nav) surfaces the **tooltip** instead. Safe exploration, no
      accidental edits, crisp line between *learning* and *operating*; exit manual mode (one global toggle) to
      experiment. The tooltip is a floating popup (the sketched `ManualTooltipPopupComponent`) near the
      control, carrying MAN3's escape-into-full-manual link.
    - **Manual-system core fully grilled (MAN1–MAN15).** The writeup (fold into `plugin-vision.md` — a real
      manual-system section plus the §6/§16 touch-points, and the reconciliation edits flagged in MAN8/MAN11/
      MAN12) is **pending, batched with the other vision writeups** at the end of the sweep.
    - **Deferred / flagged (left as choices at wrap-up, recorded here per developer request rather than grilled
      now):**
      - **Full-manual viewer *search*** — the in-plugin `.md` viewer is TOC-navigable for v1; **search is
        deferred to the same `MenuFolderComponent` + search-field wave** as the effects add-menu (Effects
        branch 19), preset folders (6.4(b)), and randomization subfolders (R2). Cross-linking between entries
        is a nice-to-have within that later pass.
      - **Localization / multi-language** — deferred post-v1. The per-component `.md` + stable-anchor keying
        (MAN13) makes it a **parallel-tree problem** (`res/manual/<lang>/…` mirroring the same anchors), with a
        **generated PDF per language** (MAN6); no data-model change needed to add it later.
      - **Accessibility / screen-reader tie-in** — left **separate** from the manual for now: JUCE's built-in
        accessibility API (§14) supplies short control labels/readback; the manual is richer opt-in prose. Not
        decided whether manual content ever feeds a11y readback — flagged, not grilled.
  - **Section separability (NEW, from Mixer M3) grilling — CORE LOCKED (SEP1–SEP8, 2026-07-18).** The
    **last** grilling candidate of the vision-upgrade sweep. Resolves M3's deferred "three sections as
    separable plugins" question: how to ship the generate / mix / effects sections as standalone plugins in
    their own right without poisoning the main architecture. Framing the developer set up front: **v1 (and
    the next few stages) do NOT build separate plugins — but no convention may be introduced that makes
    delivering them later needlessly hard; preparation happens at the moment of each relevant section's
    implementation/refactor, not speculatively up front** (the future-proof-over-locally-simplest stance).
    Branches locked:
    - **SEP1. Bindingness — prepare, don't build (LOCKED):** separability is a binding *design principle*,
      not a scheduled product. No separate-plugin targets in v1 or the immediate next stages. The obligation
      is purely negative-plus-preparatory: don't foreclose it, and actively prepare a seam when the relevant
      section is being built/refactored anyway. Nothing is paid speculatively.
    - **SEP2. Products — three carvable plugins + shared modulation (LOCKED):** **Generate, Mix, and Effects
      each ship as a standalone plugin.** Each derived plugin = **its one section tab + the shared Modulator
      Panel (§6.5) + the Mod-Matrix tab (§6.4)** (+ a possible **shared global-settings page** if the main
      preset-browser menu blooms enough to warrant one — that page is then also shared into the derived
      plugins). **Modulation is shared infrastructure present in *every* plugin, NOT a carvable section.**
    - **SEP3. Standalone mixer = AM/RM only, as its identity (LOCKED — resolves M3's FM/PM coupling):** FM/PM
      intrinsically reach into a destination oscillator's **phase accumulator** (M4/M2), which a standalone
      mixer on external DAW audio cannot provide. Accepted head-on: the **mixer plugin offers routing + AM/RM
      only**; FM/PM live solely in generator-bearing plugins. The matrix **mode-set is a compile-time
      definition selected per target** (full FM/PM/AM/RM vs. AM/RM-only) — **no runtime capability
      negotiation.** FM/PM is thus the **archetypal severable cross-link** (see SEP7): a link that simply
      compiles out when the generator section is absent.
    - **SEP4. Composition mechanism — compile-time manifest, one shared core (LOCKED):** **one shared core
      static library** (today's `Addictive` target — already the static lib `Addictive_Tests` links — grows
      into it) + **N thin `juce_add_plugin` targets**, each declaring a **compile-time section manifest** of
      which sections it contains (main = all; FX = effects+shared; Synth = generate+mix+shared; Mixer =
      mix+shared). Per-target compile definitions gate **tabs, mode-sets, param budget, and serialization
      schema.** **No runtime section toggling; no code duplication.** (Bonus: sidesteps the VST3
      **synth-vs-effect category** problem — `IS_SYNTH`/bus layout is fixed at plugin registration and can't
      be flipped at runtime in a single binary, so compile-time targets are the only clean answer anyway.)
    - **SEP5. Parameter budget — per-target subset, section-namespaced stable IDs (LOCKED; refines §12):**
      `ParameterRegistry` **assembles its param list from the target's section manifest** — each compiled-in
      section contributes its own slot block — rather than from one hardcoded global list. **IDs are
      section-prefixed and identical across every target that contains that section** (an `FX3_…` slot means
      the same thing in the FX plugin and the main plugin), which is what makes a section preset portable
      between them (dovetails with §7 component presets). **Derived plugins expose only their own params to
      the DAW — no phantom slots.** Feeds §12's "verify DAW param-count limits" OPEN item **per-plugin**:
      derived plugins are far leaner; the **main plugin remains the superset** that actually stresses the
      limit.
    - **SEP6. Serialization — section-partitioned tree, ingest-what-you-understand (LOCKED; refines §7/§8):**
      the state tree is **partitioned into per-section subtrees** (`<Generator>`/`<Mixer>`/`<Effects>`) **+ a
      `<Modulation>` subtree**, each carrying **section + version stamps** (version-gating per Mixer M6). On
      load, a plugin **reads the subtrees for sections it compiles in and ignores the rest**; **modulation
      assignments targeting an absent section are dropped** (exactly parallels §6.3's portable-effect-preset
      rule). **Consequence:** a derived plugin's *global* preset is **byte-identical to the main plugin's
      same-section preset** — cross-portable for free, and consistent with §7's scope rule. This simply
      **generalizes §6.3's existing `<EffectsPatch>` child-`ValueTree`** approach to all sections.
    - **SEP7. Section shape — minimal severable cross-links; formal `Section` interface DEFERRED (LOCKED):**
      the three sections are **almost-independent**, connected only by **minimal cross-links that compile out
      cleanly when a section is absent** (FM/PM is the archetype, SEP3). **Rules binding from now:** (a)
      section-namespaced param IDs (SEP5); (b) each section serializes to its own subtree (SEP6); (c) **no
      section reads another's internals via ad-hoc reach-ins** — cross-links are explicit, named,
      compile-gated boundary points. The **formal C++ `Section` interface** (a uniform
      engine/UI/params/serialization/mod-targets abstraction the processor/editor iterate) is **NOT built
      now**: a uniform interface designed from the *single* existing section (generator) would almost
      certainly be the wrong shape. **Extract it from two real examples when section #2 (mixer or effects) is
      built** — the developer's "prepare at implementation time" applied to the abstraction itself.
    - **SEP8. Folder convention — flat per-tab folders; `Generate/` has per-osc-type subfolders (LOCKED;
      → Chapter 5):** `src/` gains **flat per-tab folders** — `Generate/`, `Mix/`, `Effects/`, `Modulation/`
      — alongside the shared `Core/`, `Graphics/`, `Tests/`. The **carvable-vs-shared distinction lives in the
      compile manifest, not the tree** (`Modulation/` looks like a section but is shared). Today's
      `src/Generators/OvertoneGenerator/` becomes **`src/Generate/Overtone/`**, with `Generate/` holding **a
      subfolder per oscillator type** (future `Wavetable/`, `Basic/`) plus the generate-tab shared shell.
      **Section-specific configs relocate** out of `Graphics/Configs/` into their owning section folder.
      **Timing: done NOW, folded into Chapter 5** while it's cheap (only the generator exists), so the
      mixer/effects sections are *born* into the right shape; the formal `Section` interface still waits for
      section #2 (SEP7).
    - **Deferred / flagged (design-when-built, not grilled now):**
      - **Per-target plugin identity:** each new plugin gets its **own permanent GUID + plugin code + product
        name** (§1's "GUID set once, never changed" applies *per plugin*), and declares its **own VST3
        category + bus layout** (Generate = synth / MIDI-in; Mix, Effects = audio effect). The standalone
        **mixer's multi-input bus layout** (N external inputs → M bus outputs as a DAW plugin) is a real but
        deferrable "design when that plugin is built" detail.
      - **Modulation in a standalone effects plugin is global-only** (consistent with §4.1's "in effects
        section: global") — per-voice modulation sources don't apply without voices; whether the FX plugin
        even takes MIDI (for note-triggered global modulators / arp) is a design-when-built detail.
      - **Shared singletons** (`ColorManager`/`FontManager`/`ConfigFactory`/`GlobalScaleManager`/
        `UserSettingsManager`) are already section-agnostic shared core — no change needed, but `ConfigFactory`
        should ideally construct only **manifest-relevant** section configs (or harmlessly construct all —
        configs are cheap; decide when the section configs relocate under SEP8).
    - **`conventions.md` clash-check (done 2026-07-18) — no hard clash, two forward-looking flags:** SEP isn't
      binding on code being written *now*, so nothing graduates into `conventions.md` yet (it stays accurate
      for current code). Two reconciliations will be needed *at implementation time*, not now:
      - **SEP4 ↔ the CMake conventions (`conventions.md` "Build system / CMake").** Those rules already
        establish that a plain `add_library` "core" can't use `<JuceHeader.h>`, so a second `juce_add_*` target
        must link the *existing* `juce_add_plugin` shared-code target directly (`Addictive_Tests` links
        `Addictive`). This **confirms** SEP4's "shared core = today's `Addictive` target" but exposes an open
        tension: if derived plugins link the full `Addictive` target, they pull in *all* sections' compiled
        code, which is at odds with SEP4/SEP5's per-target subsetting. **⚠ clarification for implementation:**
        whether the core needs splitting into a genuinely section-less base that each plugin target compiles
        its sections on top of, vs. accepting all-sections-compiled-in with the manifest only gating
        registration. Not resolvable now (no second section exists); flagged.
      - **SEP8 ↔ `conventions.md` "Folder layout" / "Folder structure mirrors inheritance."** Those say configs
        live under `Graphics/Configs/{Components,Units}` mirroring the widget they style. SEP8 moves
        *section-specific* configs (e.g. the Overtone/HarmonicEditor/TuningPanel configs) out into their
        section folder, leaving only shared-widget configs in `Graphics/Configs/`. **The Chapter 5.1 checkbox
        that adds the section-folder convention must also reconcile these two existing entries** (shared-widget
        configs stay; section configs move) rather than leaving them contradictory.
    - **Section-separability core fully grilled (SEP1–SEP8). This was the last grilling candidate of the
      vision-upgrade sweep — the grilling phase is now complete.** The writeup (fold into `plugin-vision.md`:
      a new separability principle — §15 today only says "VST3 only during active development" — plus the
      §12/§8/§7/§6 touch-points and the §2/M3 reconciliation) is **pending, batched with the other vision
      writeups** at the end of the sweep, and should be written to the §1.2 "why" standard.
- [x] Cross-check `plugin-vision.md` against `docs/conventions.md` and recent plans for anything that has
  actually shipped and should graduate from "vision" to "locked convention" (the pitch-modulation plan's
  flat-inline-switch pattern already did this — confirm nothing else is overdue for the same move).
  *(Done 2026-07-22 — ran as the Chapter-1 reconciliation pass over `conventions.md`, `glossary.md`, and the
  three `docs/overviews/` (developer explicitly authorized "resolve all conflicts", overriding the standing
  flag-only rule for overviews this once). Findings & fixes:*
  - *Systematic **stale vision §-cross-refs** (from the vision reorder) corrected in both `conventions.md`
    and `glossary.md`: effects-patcher §6.3→§4.3, param-preallocation §12→§16, scale §20→§8, randomization
    §7→§11, cross-platform §15→§19, accessibility §14→§10, version-gating §8→§12, separability §15→§17.*
  - ***I10 modulator type-color identity** graduated into both files (new `conventions.md` convention +
    `glossary.md` term).*
  - *`conventions.md` keyboard-nav "recurring patterns" block **graduated to reference the now-LOCKED §10
    model**; stale `ButtonComponent` example → `ButtonTextComponent`.*
  - ***Three overviews reconciled in place**: future-architecture-snapshot got a top Reconciliation section
    (A1–A6: reversed Effect/Node vocab, patcher OPEN→LOCKED, randomize UI, mixer cell model, folder tree,
    cancelled LabelButton rename); state-color appendix got one (B1 license→AGPLv3, B3 assignment gesture now
    settled, A.11 kept open); perf-roadmap A4=440 bullet corrected (the scale pass happened but didn't touch
    it).*
  - *Two **stale vision §-refs in source comments** fixed: `NullTestRunner.h` §18→§21, `BaseComponent.h`
    #14→§10 (+ its now-false "flagged open rather than locked" clause corrected).*
  - ***I16** settings-store (`ApplicationProperties`) dependency added to vision §19. Nothing else found
    overdue to graduate from vision to convention.)*
- [x] Commit (likely one commit per doc file, or grouped if changes are small — see the commit-size note
  in `CLAUDE.md`'s plan-structure guidance).
  *(Done 2026-07-22 — reconciliation pass committed as one grouped commit. **Chapter 1 is now COMPLETE.**)*

### 1.1 — `docs/overviews/` conflict & clarification pass (NEW, added 2026-07-18)

Added 2026-07-18 at the developer's request. The vision-upgrade sweep has substantially enriched
`plugin-vision.md` (effects patcher §6.3, randomization §7, scale §17, mixer §2, manual system, section
separability, and the §19 `TODO.txt` backlog fold). The three documents in `docs/overviews/` predate most
of that and may now conflict with it or contain points needing clarification. **Runs before the §1.2 "why"
pass on purpose** — conflicts surfaced here should be resolved/flagged first, so the §1.2 rewrites (and the
batched vision writeups) don't re-enshrine stale reasoning. **This step will be run in a fresh
context** (the developer will clear context first). The three docs:
- `docs/overviews/2026-07-04_future-architecture-snapshot.md` (large — the granular interface-component
  inventory and forward-architecture synthesis; the most likely to have drifted against the sweep).
- `docs/overviews/2026-07-04_state-color-config-refactor-research-appendix.md` (large — color-system research;
  least likely to conflict, but check).
- `docs/overviews/2026-07-17_overtone-engine-performance-roadmap.md` (small, recent — cross-check against
  §19.8's harmonic-effects chain and the §12 param-budget/perf notes).

- [x] Read each of the three overviews and check it against the *current* `plugin-vision.md` (post-sweep)
  and this plan's grilling records — looking for **direct conflicts** (a claim the sweep has since reversed)
  and **clarification points** (something the sweep left ambiguous that the overview raises).
  *(Done 2026-07-18 — findings recorded below.)*
- [x] For each conflict/clarification found, **flag it** (don't silently "fix" an overview — per `CLAUDE.md`
  overviews are developer-managed): record it in this plan (a Chapter-1 findings list or the Known-issues
  section) and raise it with the developer, so it can feed the §1.2 pass and the batched vision writeups.
  *(Done 2026-07-18 — recorded as the findings list below; raised in the session summary.)*
- [x] Note explicitly whether any overview is now stale enough to be a candidate for the developer to move to
  `docs_old/overviews/` (flag only — the developer moves overviews manually).
  *(Done 2026-07-18 — staleness verdicts at the end of the findings list. None is a wholesale retire
  candidate.)*

#### §1.1 findings (recorded 2026-07-18)

Nothing below edits any overview — per `CLAUDE.md` overviews are developer-managed. These are flags to
feed the §1.2 "why" pass and the batched vision writeups. Grouped by overview.

**A. `2026-07-04_future-architecture-snapshot.md` — the most drifted (predates the whole sweep). Localized
drift, not wholesale.**

- **A1 — Terminology reversal (Effect/Node), §1.5 + §3.** The overview uses **"node" = the effect box** and
  **"port" = the attachment point** (`PatcherNodeComponent` = "one effect node box"; `PatcherPortComponent`
  = "one input/output connection point"; `PatcherAnchorNodeComponent` = "the always-present Audio In/Out
  nodes"). The frozen glossary/§6.3 terminology is now the **opposite**: **Effect** = the box, **Node** =
  the attachment point. So those three component names are mis-named against the frozen vocabulary — the
  box widget is an *Effect* component, the connection-point widget is a *Node* component, and the anchors
  are Audio In/Out *effects*.
- **A2 — §1.5 patcher marked OPEN throughout is now LOCKED (§6.3).** Its speculative branches are resolved:
  (a) `PatcherNodeSearchMenuComponent`'s searchable/filterable list — v1 is a **flat menu, no
  categories/search** (branch 19); search is post-v1, built on the `MenuDropdownComponent`/`MenuFolderComponent`
  family. (b) The single Audio In / single Audio Out anchor pair — now **one Audio In effect per output bus**
  (bus-constant-driven) + single stereo Audio Out (branch 3). (c) The node-face "analyzer"
  (`AnalyzerDisplayComponent`, "EQ curve, gain-reduction meter, waveform") now splits into the always-present
  param-driven **Visualizer** vs. the audio-consuming **Analyzer** *effect* (branch 20) — the overview
  conflates them.
- **A3 — §1.1 randomize cluster conflicts with R2/R3 (all still cite "§7 OPEN," now core-LOCKED R1–R7).**
  `RandomizeButtonComponent` (standalone header button) and `RandomizeModeMenuComponent` (persistent mode
  dropdown) are **reversed**: randomization now folds into the preset-browser **menu button** as a
  "Randomization" subfolder, no standalone button/mode-picker (R2). `ParameterLockButtonComponent` is now the
  *secondary* per-parameter **override**; the primary lock granularity is **per-sub-component, owned by the
  parent**, with always-visible padlocks (grey unlocked / `Color_1` locked) that participate in keyboard nav
  (R3).
- **A4 — §1.4 mixer cell conflicts with M1/M2.** The overview models **every** cell as "mode selector +
  depth knob" (`MixerModeSelectorComponent`/`MixerMatrixCellComponent`). New model: **two column groups** —
  osc→osc cells carry mode + bipolar depth; osc→bus cells carry **level only, no mode** (M1). Mode set is
  **FM/PM/AM/RM** — PM added, "pass-through" dropped as a mode (M2). Cells are **compact bipolar knobs**
  (M5/M6). Matrix shape is now **8 × (8 osc-mod + M output)** rather than "settled by testing."
- **A5 — §4 folder tree conflicts with SEP8 / Chapter 5.1.** The tree keeps `Generators/<Name>Generator/`
  and groups engines under `Core/Mixer|Effects|Modulation`; the section-folder convention now dictates
  `src/Generate/Overtone/`, `src/Mix/`, `src/Effects/`, `src/Modulation/` (flat per-tab, per-osc-type
  subfolders under `Generate/`). The overview's own "starting suggestion, not a naming decision" caveat
  softens this, but the tree now diverges from a LOCKED direction.
- **A6 — `LabelButtonComponent` rename is CANCELLED** (§1.2 "Rename note" + the `LabelButtonComponent
  [PROPOSED]` line in the §4 tree). The buttons already became `ButtonTextComponent`/`ButtonIconComponent`;
  `TODO.txt` marks the rename "[scratch this]." The tree entry is now a phantom — no `ButtonComponent` exists
  to rename. (Same item already flagged for Chapter 5 / the `conventions.md` stale-example note.)
- **A7 — Two overview recommendations the sweep *adopted* (alignment, not conflict, worth noting):** the
  FM-vs-PM "unstated load-bearing decision" (A.3/A.4) is now **resolved by M2** (ship *both*, as distinct
  labeled modes); the `AudioProcessorGraph`-as-patcher-engine recommendation (B.7) is **adopted by branch
  14**.

**B. `2026-07-04_state-color-config-refactor-research-appendix.md` — least conflict (as predicted). Its
code-level + JUCE-API findings (A.1–A.15, B.1–B.11, D.1–D.6) are all still valid/unaddressed. Sweep-adjacent
clarifications only:**

- **B1 — A.8 license (AGPLv3 vs GPLv3) still unresolved.** JUCE's free tier is **AGPLv3**, but §15 still
  reads "Open source: GPL v3." The sweep didn't touch §15's license line; the **batched SEP §15 separability
  writeup** is the natural place to reconcile the license wording at the same time — flag so it isn't missed.
- **B2 — A.11 (null-testing determinism) is NOT resolved by R7.** A.11 is about the random *modulator types*
  (random gater/signals/pitcher) needing a stored PRNG seed for baseline stability; R7 is about the
  *randomize action*'s undo/determinism. Distinct features — keep A.11 open; R7 doesn't cover it.
- **B3 — A.12 (non-drag modulation assignment for a11y) aligns with Effects branch 21**, which leaves the
  assignment *gesture* (drag vs. click) OPEN plugin-wide for the modulation-system pass. Minor vision-internal
  tension worth reconciling there: **§6.5 still states drag-and-drop as the assignment method**, while branch
  21 says the gesture is undecided.

**C. `2026-07-17_overtone-engine-performance-roadmap.md` — recent, fully consistent with the sweep (no
reversals). One clarification:**

- **C1 — A4=440 global tuning reference.** Its §4 point says "revisit only if/when the Global key-scale
  concept gets its own pass." That pass has now happened (S1–S5), **but** the scale grilling covered
  key/scale/mode + interval-list scale content (12-TET) only — it **did not** touch the A4 reference
  frequency, which stays hardcoded via `juce::MidiMessage::getMidiNoteInHertz()`. Flag explicitly so it
  isn't assumed "handled" by the scale pass; it's a related-but-separate still-open item.

**Staleness verdicts (flag only — developer moves overviews manually):**

- **`future-architecture-snapshot.md` — NOT a wholesale retire candidate.** Its ~55–60-component inventory,
  per-component config-scope field lists, JUCE-fit notes, §2 systems list, and §3 cross-system interactions
  remain valuable and largely accurate. Drift is **localized** to the sweep-touched regions (§1.1 randomize,
  §1.4 mixer, §1.5 patcher, §4 tree, the LabelButton rename). Recommend keeping it, treating those regions as
  superseded by vision §§2 / 6.3 / 7 / 17 and Chapter 5.1.
- **`state-color-config-refactor-research-appendix.md` — keep.** Findings still valid and mostly unaddressed.
- **`overtone-engine-performance-roadmap.md` — keep.** Recent and consistent; nothing implemented yet.

### 1.2 — `plugin-vision.md` "why" second pass (rationale & narrowing-history enrichment)

Added 2026-07-18, prompted by the developer's observation while grilling §17: the §6.3 (Effects Patcher)
rewrite — and `plugin-vision.md` generally — captures *what* was decided but is thin on *why*. The doc's
existing terse-bullet style optimizes for the conclusion; it drops the rationale, the user-interaction
reasoning behind a choice, and the history of how alternatives were narrowed to the chosen approach. The
developer wants this reasoning preserved in the vision doc itself for the historical record, not left only
in this plan's grilling branch records. The scale-S5 exchange is the exemplar of what's wanted: the value
isn't just "orthogonal key/scale/mode with dual-labeled modes" but *why* (bridges the scale-vs-mode
vocabulary gap), *how it maps to user interaction* (scale-thinkers vs mode-thinkers drive the same
control), and *what was rejected and why* (the flat single-list collapse). Much of this "why" already
exists in this plan's branch-by-branch records — so this pass is largely **folding that reasoning up into
`plugin-vision.md`**, not re-deriving it.

- [x] Establish a lightweight, **proportional** "why" convention for significant LOCKED decisions in
  `plugin-vision.md`: alongside the conclusion, carry (a) the rationale, (b) how it reflects the intended
  user-interaction pattern where relevant, and (c) the key alternative(s) rejected and why. Not every
  bullet needs an essay — reserve it for decisions where the reasoning is non-obvious or was hard-won.
  *(Done 2026-07-18 — the convention is the italic `*Why:*` / `*Rejected:*` / `*Accepted consequence:*`
  clause pattern now used throughout the §7/§20/§4.2/§21/§22 writeups; applied proportionally, not to every
  bullet.)*
- [x] Retrofit **§6.3 (Effects Patcher)** first — the freshest what-without-why example — drawing rationale
  from this plan's Effects-Patcher branch 1–22 records.
  *(Done 2026-07-18 — light pass; §6.3 already carried most rationale, so added `*Why:*` clauses to the two
  barest spots (DAG-only, auto-gain-comp default-off/fixed-at-creation). Deeper §6.3 enrichment can happen
  in the next-chapter whole-doc pass if wanted.)*
- [x] Extend the pass across the rest of `plugin-vision.md`, targeting sections that state decisions bare.
  *(DONE 2026-07-22. Last session (committed bbd51bb) grilled the "why" behind §1/§3/§5/§6/§7/§11–§16;
  session 2026-07-21 (committed abd5b1d) did §18 Oversampling + §19 Technical Constraints; §10 Accessibility
  was written the same day. **This session (2026-07-22) closed the checkbox by folding the last two grilled
  chapters into `plugin-vision.md`:**
  - **§4 Interface** — header LOCKED tag + revised layout diagram (compact modulator bar I2, always-on
    keyboard strip I17, extended window height); 4.1 rewritten (I12 navigational routing strip, I13 osc-count
    constant), 4.2 (I14 output-mixer binding + additive solo, I15 no beginner filter / default-patch),
    4.3's OPEN modulation-gesture note resolved (I1), 4.4 (I7 target-centric strips, I8 shared model), 4.5
    (I1/I2/I9 two-tier panel + arm-then-drag, I3/I4/I6 semantics, **I10 modulator type-color identity**),
    4.6 (I11 reconciled arc + I5 unified per-parameter popup), 4.7 (I17 always-on keyboard strip owning the
    performance params, pitch-bend/mod-wheel automatable). Propagations done in-doc: I13 → §16 (osc-count
    constant beside M6's bus constant); I10 → §6.1.
  - **§2 Roadmap** — intro gains the **build-early substrate track (RD4)**; Demo bullet gains the
    **modulation slice (RD1/RD5)** + born-in substrate enumeration; the cross-version separability line gains
    **RD3** (cross-module modulation routing = combined-plugin-only). Propagations done in-doc: RD2 →
    §6.1 (protected anchor amp-env, per-voice, 2 targets, chrome cue, candidate matrix-divider home) + §7
    (per-voice VCA + keyboard-strip UI home); RD3 → §17 (cross-module-modulation rule) + §6 cross-ref;
    RD1/RD5 → §21 Demo Scope (modulation slice + Mod-Matrix-tab-is-V1).
  - **Index:** §2 and §4 → ✅.
  **Deferred to the graduate-check checkbox below** (cross-doc, not vision-doc): I10 → `conventions.md` +
  `glossary.md` (new modulator-type-color convention/term); I16 → the `ApplicationProperties` settings-store
  dependency in §19; stale post-reorder **§14→§10** cross-refs in `src/Graphics/Components/BaseComponent.h`
  ("per plugin-vision.md #14") and `conventions.md`'s keyboard-nav "Auto-pan/zoom" bullet; graduating
  `conventions.md`'s keyboard-nav "recurring patterns (planned)" block to reference the locked §10 model. The
  §21 Demo Scope item 4 "as JSON" was corrected to "XML (§12)" inline while rewriting the section.)*

  **§4 Interface Layout grilling — COMPLETE (2026-07-22, this session). 17 branches LOCKED (I1–I17).**
  Grilled the 6 owed sub-sections (4.1/4.2/4.4/4.5/4.6/4.7; 4.3 patcher already LOCKED). Several were
  reconciliation against already-locked systems, but the pass also surfaced two NEW cross-cutting features
  (modulator type-color identity I10; an Onboarding system I16) and revised the §4 layout (always-on
  keyboard strip I17). Records:
  - *Modulation-assignment model — settles the §4.3-deferred plugin-wide gesture (4.5/4.6):*
    - **I1. Assignment model:** the main-panel modulator cards are wide full editors → they scroll → you
      can't reliably grab one to assign. A **second compact "modulator bar"** shows every modulator as a
      title-only card, always reachable. **Arm** = click+release inside a compact card → assignment mode for
      that modulator. **Assign + depth in one gesture:** while armed, **drag on any modulatable param** →
      immediate assign; drag distance = depth, direction = sign; **Alt = bipolar**. **Exit** = click any
      non-modulatable area, or **Escape**. Both this sticky-arm path *and* a direct drag-card-onto-param drop
      are offered. *Developer flag: expect refinement passes once it's real in-interface.*
    - **I2. Compact bar placement:** thin strip at the **top of the modulator panel** (doesn't scroll with the
      wide cards). Clicking a compact card **can also scroll/focus the wide panel** to that modulator — but
      that coupling is a **user setting, not hardcoded**; default TBD after user testing.
    - **I3. Assign-drag semantics:** reuses each control's **native drag mapping** — drag the control from its
      current value to where modulation should *reach*; delta = depth + sign (unipolar from current). **Alt =
      bipolar** (symmetric ± around current).
    - **I4. Multiplicity:** a param holds a **list** of assignments (many modulators per control). Armed-drag
      with X **edits X's own entry** (adjust if present, else add), never disturbing others. **Arming X sets
      global mod focus to X** → §4.6 shows X's arc everywhere. The per-control popup (I5) lists/edits all.
    - **I5. Unified per-parameter popup:** one **"everything about this parameter"** popup edits the param's
      **value** + hosts the **full modulator list** (each depth + direction inline). Reachable by **mouse
      (modifier + click)** and **keyboard**. Generalizes §4.6's old "editing popup." *Leaning Shift+click /
      Enter-on-leaf; finalize in-interface.*
    - **I6. Popup + gestures:** mouse armed-drag = fast assign; popup = precise editor; **§10 leaf-arrows keep
      plain "adjust value"** (no armed arrow reinterpretation — a real simplification). Keyboard modulation =
      arm from bar → §10-nav to target → **Enter assigns + opens popup** to refine.
  - *Mod Matrix tab + presentations (4.4/4.6):*
    - **I7. §4.4 Mod Matrix = target/parameter-centric strips.** One vertical strip **per modulated
      parameter.** Header: param name + **close-all** (remove every modulator from the param) + **bypass**.
      Body: vertically-scrolling **per-assignment blocks.** Footer: **global mod amount** (0–100% over all the
      param's assignments; likely also hosts bypass). Beside it a **vertical analyzer**: param **max top → min
      bottom**, a value line + a live summed-modulation line.
    - **I8. Three presentations, shared model only.** §4.4 tab, I5 popup, §4.6 on-control arc are **separate
      implementations over one shared assignment data model** (developer chose context-tuned over one shared
      widget). New per-param features live where they naturally fit per surface.
  - *Modulator panel + cross-cutting (4.5):*
    - **I9. Modulator representation:** two tiers — compact bar (I2, **title-only**) + wide panel = a
      horizontally-scrolling strip of **full device cards, Ableton-bottom-bar style** (main functionality
      on-surface; only specific detail sub-editors, e.g. detailed LFO-graph editing, open as **popups**).
      Global ADSR anchor card retained; 32 max; horizontal scroll.
    - **I10. Modulator type-color identity — NEW plugin-wide convention:** each modulator *type* = **outline
      color + slightly-dimmed background tint**, applied **everywhere a modulator is referenced** (compact
      bar, wide cards, §4.6 arc, I5 popup, §4.4 strips). **Documented in BOTH the §4 Interface and §6
      Modulation chapters** (developer, 2026-07-22) + `conventions.md` + `glossary.md`. *General principle
      flagged (not locked for other types): could extend to oscillator/effect types.*
    - **I11. §4.6 on-control display (reconciled):** unchanged core (one arc at a time via **global mod
      focus** = armed/last-touched; active card highlighted; click → I5 popup); arc now renders in the
      modulator **type-color** (I10); the summed view lives in the §4.4 analyzer.
  - *OSC tab (4.1):*
    - **I12. §4.1 routing strip, v1 "stricter":** a visual **arrow** from the osc output → 90° down → a
      **labeled channel box** ("Mixer 1"). **Click → switch to Mix tab + ~1 s glow-highlight** that osc's
      matrix row for wayfinding. Routing *editing* lives in the Mixer tab; the strip is navigational, not an
      editor, in v1. *Future V3+ (tentative, may drop): interactive strip to pre-sum signals before use as an
      FM/PM/AM/RM source.*
    - **I13. Oscillator count:** cap = Mixer Matrix source-row count = **single `Constants.h` value** (8 v1),
      constant-driven UI (same pattern as M6 buses). Rest of §4.1 (one osc at a time, vertical scroll, "+"
      inline type picker Overtone/Wavetable/Basic with locked defaults, smart default = one Overtone → Mixer
      1) already specified — carries into the writeup with "why" clauses.
  - *Mixer tab + beginner filter + onboarding (4.2):*
    - **I14. Output Mixer:** standard console strip; **additive/standard solo** (deliberately unlike the
      patcher's exclusive cable-solo). Binding: per-bus **volume + pan = APVTS automatable+modulatable**;
      **mute + solo = modulatable-only domain state.** Flow: matrix output cells → per-bus sum → strip →
      the bus's Audio In effect.
    - **I15. Beginner filter:** **no** special "main filter" module (dropped the mixer-strip filter/waveshaper
      — the patcher already processes each bus via its Audio In effect). The **default patch ships a
      pre-placed filter + minimal chain** in the patcher (familiar-by-default, modular-underneath; §1). "Pure
      init vs. minimal chain" becomes an onboarding option (I16).
    - **I16. Onboarding — NEW feature, documented as PART OF §10 Accessibility** (developer, 2026-07-22 — not
      a standalone section; it's an alternative-workflow on-ramp, so it belongs with the accessibility axis).
      Reuses the settings store + §9 manual + §13 skins. First-run detection via
      **`ApplicationProperties`/`PropertiesFile`** (a `hasOnboarded` flag; **no JUCE-native first-run call** —
      verified against the vendored submodule; the plugin needs this store anyway for the machine-global tier,
      skin/expertise). **First-run wizard**: default skin, init style (I15), **MAN3 expertise level**, + future
      questions. **Launchable tutorial**, near-free via the §9 manual popup (a curated sequence of relevant
      entries + a few custom first-use entries). Wizard + tutorial **re-launchable from the main menu** (which
      now hosts Accessibility skins, keyboard-nav help, and onboarding together).
  - *Keyboard strip (4.7):*
    - **I17. §4.7 Keyboard Strip:** **always visible**, pinned at the **bottom of the interface** (below the
      modulator panel); implementing it **extends the base window height** (revises §4's "optional strip" +
      the 1300×700 base-size note). It **owns** its performance params (pitch wheel, mod wheel, glide,
      portamento, mono toggle, voice count) — **no duplicate controls** elsewhere (the underlying §7
      voice-model state stays global; this is its single UI home). Rationale: wheels are keyboard-adjacent,
      pitch-bend drags up/down naturally, and the pitch work already here pulls glide/voice-count in. Stays a
      §8 scale-family member (out-of-scale dimming, owns its own key/scale/mode, receives broadcasts). Fine
      interaction (velocity curve, aftertouch, wheel ranges) stays under the OPEN research pass. **Pitch bend
      AND mod wheel are AUTOMATABLE (APVTS params), not merely MIDI-assignable** (developer flagged crucial,
      2026-07-22) — they join the automatable tier alongside the other bounded continuous controls (2 more
      pre-allocated params, minor against §16's budget).
  - **Propagations owed at writeup / graduate-check** (not done yet): I10 → documented in **both §4
    (Interface) and §6 (Modulation)** chapters + `conventions.md` + `glossary.md`; I16 → written **inside §10
    Accessibility** (not a standalone section) + the `ApplicationProperties` settings-store dependency
    (§19 deps table); I15 → default/init-patch content; I17 → the §4 layout diagram + base-size line + a §7
    cross-ref + **pitch-bend/mod-wheel in the automatable-param tier**; I13 → the oscillator-count
    `Constants.h` value alongside M6's bus constant.
  - **Still owed for the §1.2 checkbox after this:** the **vision-doc §4 rewrite** + the **§2 Roadmap
    rewrite** (both batched with §10 already-written), then **one commit** (§10 + §4 + §2). Then
    graduate-check.

  **§2 Roadmap grilling — COMPLETE (2026-07-22, this session). 5 branches LOCKED (RD1–RD5).** Grilled the
  one genuinely-open §2 fork the §10 pass had punted to the roadmap — *where the modulation system sits in
  the staging* — plus the two fold-ins the RESUME POINT named (the §10 build-early note; the CLAP/AU format
  staging, found already-threaded/settled, nothing to grill). Outcome: a **minimal modulation slice is pulled
  into the Demo**, so no demo component is born modulation-blind (the anti-retrofit logic §10 applies to
  accessibility, applied to modulation). Records:
  - **RD1. Demo modulation slice.** Two **hardcoded** modulator sources (no device picker / modulator
    library yet): a simplified **"demo LFO"** (built *with* a reduced editor card — full curve-editor LFO is
    later; so the wide modulator panel I9 *does* appear in the demo in reduced form, not just the compact
    bar) + the **protected global ADSR** amp envelope. The **real assignment system** ships from the demo —
    armed-drag onto a param (I1), **most params modulatable** with a few opt-out exceptions for deep
    technical reasons. **Null-testing must support modulation from the Demo onward** (a single ramp
    automation already proved its testing value). *Rationale:* the Demo exists to prove each born-in
    substrate end-to-end (§21); a design flaw in the assign→serialize→null-test path must surface in the
    Demo, not V1.
  - **RD2. Amp envelope = the anchor ADSR, per-voice, protected.** "Global ADSR" = the always-present
    **anchor** modulator (global in the *identity/UI* sense per I9); its **scope is per-voice** (§6.1's
    canonical amp-env case), making it the per-voice VCA since the Output Mixer is itself per-voice (§3).
    - **Protected default:** fully editable (depth; target) but **never removable to VCA-less** — no
      preset-load / randomize / stray edit can produce a gating or silent patch (the Serum-Env-1 convention,
      §1 "adopt the common language"). Flows through the **same modulation-assignment data model** as
      everything else — *no bespoke hardcoded-VCA code path* (dogfoods the assignment system, the reason to
      build it in the Demo at all).
    - **Visual protection cue:** the anchor ADSR card renders in the **modulator panel's boundary/chrome
      color** (the frame color of the component that hosts the *addable / editable / reorderable* modulators),
      so it reads as *part of the frame* — communicating "fixed, not a deletable/reorderable card."
    - **Two per-voice targets only:** *mixer input* (the oscillator's own send level, Generate-side) or
      *mixer output* (per-bus level, Mix-side; the **default** clean VCA — mixer-input instead also shapes the
      FM index if that osc feeds the matrix). **Not** main-output/effects: that is *past the per-voice→global
      sum* (§3), where a per-voice source cannot act — the developer's own instinct, confirmed against §3.
    - **Candidate second home:** a dedicated amp-env position at the **Mixer Matrix mod|output group divider**
      (M7 already calls for a divider/tint there) — conceptually clean (the VCA sits at "generation/modulation
      done, apply amp before output"). **Finalize during the §4.2/§6.2 matrix-UI build**, since the exact
      representation (single master lane vs. per-bus, how it reads against source rows) needs the matrix in
      front of you — not over-specified from the roadmap.
  - **RD3. NEW cross-cutting principle — cross-module modulation routing is combined-plugin-only.** RD2's
    ADSR mapping (mixer-input = Generate-side ↔ mixer-output = Mix-side) crosses the **module-separability
    boundary** (§17), *not* the per-voice→global seam (both targets are per-voice). So it's a main-plugin-only
    capability — the **direct generalization of FM/PM's severable cross-link (SEP2)**, which is severable for
    the identical reason (it needs oscillator phase (Generate) from inside the matrix (Mix)). General rule:
    **each separated plugin exposes only the modulation targets within its own module.** Precision on "only
    the main plugin takes MIDI": the deeper reason a separated Mix/Effects plugin can't host this isn't MIDI
    alone — it's the **absence of a voice system** (no per-voice state to attach a per-voice envelope to); a
    separated **Generate** plugin *keeps* a per-voice ADSR but only with within-Generate targets (loses the
    Mix-side mixer-output target). *Propagation owed:* record in **§17 (SEP)**, cross-ref **§6**, and point
    **§2's** separability-principle line at it.
  - **RD4. §2 gains an explicit "build-early substrate" category** (conceptually part of the front-loaded
    infra track, distinct from both §20's dev-tooling stack and the growing feature library): **accessibility
    / keyboard-nav (§10)**, the **modulation-target contract (§6/§4)**, **config-live-edit (§13/§14)** — the
    per-component substrates that must be born-in because retrofitting them across a large component surface is
    miserable (the anti-retrofit principle §10 states). The **Demo bullet enumerates them**, so the roadmap
    shows *why* the Demo is substrate-heavy rather than feature-heavy (it proves every born-in substrate
    end-to-end: one generator, one modulator + real assignment, keyboard-nav, config-edit, serialization,
    null-test). Right now §2's Demo bullet is silent on keyboard-nav *and* modulation even though §10 already
    declared keyboard-nav a demo deliverable — the rewrite fixes that.
  - **RD5. Demo modulation presentations (of I8's three surfaces):** Demo = **compact target bar (I2)** +
    **armed-drag assignment (I1)** + **§4.6 on-control arc (I11)** + **I5 unified per-parameter popup** (the
    minimal precise editor — set depth / retarget / remove, and prove that path serializes + null-tests). The
    **§4.4 Mod-Matrix tab (I7) is deferred to V1** — an overview/scaling surface whose payoff only appears with
    many modulators across many targets; a 1-osc / 2-modulator Demo gets nothing from it the bar + arc + popup
    don't already give. The target bar specifically lets the Demo observe **how §10 keyboard-nav meshes with
    the assignment gesture** (developer's stated reason).
  - **Consequences flagged (not forks):** (a) **Null-test determinism** — RD1's modulated null-tests require
    the demo-LFO to be **phase-deterministic** (seeded/reset at render start) and the ADSR deterministic, so
    modulated renders reproduce; flag for the null-test fixture design. (b) **Format staging** — CLAP-early /
    AU-gated / AAX-deferred is **already threaded** into §2 and settled in §19 (license = AGPLv3); carry it
    through the writeup, nothing to grill.
  - **Propagations owed at §2 writeup / graduate-check:** RD4 → §2 intro gains the build-early substrate
    category + the Demo bullet enumerates keyboard-nav + modulation-substrate + config-live-edit; RD1/RD5 →
    the Demo bullet + §21 Demo Scope gain the modulation slice (2 hardcoded modulators, real assignment, bar +
    arc + I5 popup, null-test-with-modulation) + the Mod-Matrix-tab-is-V1 note; RD2 → §6.1/§7 amp-envelope
    note (protected anchor, per-voice, 2 targets, visual chrome cue, candidate matrix-divider home); RD3 →
    **§17 (SEP)** cross-module-modulation-routing rule + **§6** cross-ref + **§2** separability line; the
    demo-LFO→full-curve-LFO and hardcoded→device-picker progressions noted across Demo→V1.

- [x] Write the pending **§7 (randomization)** and **§17 (scale)** sections to this "why" standard from the
  start (fold in R1–R7 and S1–S5 *with* their rationale/rejected-alternatives), rather than writing them
  terse and re-enriching later.
  *(Done 2026-07-18 — §7 rewritten (R1–R7); scale written as a new **§20** (S1–S5), out of §17. Both carry
  rationale + rejected-alternatives per the why-standard.)*

#### Decisions carried into this pass (surfaced by the 2026-07-18 writeup sweep — resolve here, before the checkbox closes)

Two items were **flagged, not decided** during the batched writeup sweep, because each is the developer's
call rather than a fold-up-existing-reasoning task. Both must be resolved in this whole-document
overview/clarification pass (which is also where the still-**ungrilled** chapters get their overarching
reasoning locked in):

- [x] **License: GPLv3 vs. AGPLv3 (§19, cross-linked from §17).** *(RESOLVED 2026-07-21 — **AGPLv3**.)*
  Chosen deliberately, not just as JUCE-free-tier compliance: the developer's stated goal is guaranteeing an
  open sound-design solution stays open, so AGPL's stricter (network-)copyleft is welcome extra protection;
  the network clause is effectively inert for a locally-run plugin, and the accepted trade is some lost
  contributions. Per derived plugin. The paid-JUCE path (→ GPLv3 / closed-source) stays open for a future
  commercial need. §19 updated (GPL→AGPL), the §17/SEP7 ⚠ cleared. *(Post-reorder the line lives in §19, not
  the old §15/§22 references above.)*
- [x] **Document numbering / ordering of the three new systems.** *(RESOLVED — option (b), done in the
  last session, committed bbd51bb.)* The whole doc was reordered into the approved order (Interface→§4,
  Global Scale→§8, Manual→§9, Section Separability→§17, planning chapters clustered at §20–§23) with a full
  §-reference sweep across `plugin-vision.md`; a top Index with per-chapter grill-status markers was added.
  The locked systems now sit in logical position rather than appended after the backlog.

---

## Chapter 2 — Human Documentation: finish Graphics, then the rest of `src/`

`docs/human-documentation/` currently covers only `src/Graphics/` (marked complete as of 2026-07-04 in
`_process.md`). `src/Core/`, `src/Generators/`, `src/Tests/`, and the root plugin files
(`PluginEditor.h/.cpp`, `PluginEntry.cpp`, `PluginProcessor.h/.cpp`) have no mirrored docs at all yet. Per
the developer's own read, grilling sessions are the main tool here (per `_process.md`'s own "How reasoning
gets sourced" process — draft from code/git history first, then ask targeted questions to fill the actual
reasoning gaps), with `git log -p` mined for original intent where it isn't obvious from the code alone —
`src/Generators/OvertoneGenerator/` in particular has an unusually rich recent history to mine, given the
pitch-modulation plan's five-bug, three-round debugging arc.

- [x] **`src/Graphics/` catch-up pass** — the verify step ran 2026-07-23 and `src/Graphics/` is **NOT**
  complete; `_process.md`'s "complete as of 2026-07-04" status line went stale within two days of being
  written. Four drifts found, all traceable to commits `5d5141a`/`3aabe4f`/`efa8156` (2026-07-05/06) plus the
  2026-07-10 component work. The developer chose (2026-07-23) a **full catch-up now**, and to **restore the
  1:1 mirror immediately** rather than waiting for Chapter 5.1 — Chapter 2's whole premise is that
  `src/Graphics/` is the finished reference model the `Core/`/`Generate/` docs get written against, so
  leaving it half-stale would propagate into everything written after it. Sub-steps:
  - [x] **(a) Re-mirror + link repair (mechanical, no prose).** — DONE 2026-07-23. `efa8156` reorganized
    `src/Graphics/Components/` into `General/`, `Interactive/`, `InteractiveSlider/`, `Viewport/`, but the 11
    component docs are still flat under `Components/`, violating `_process.md`'s 1:1 mirroring rule — which
    also broke **22 `**Source**:` links** (verified against the filesystem, not eyeballed). `git mv` each
    component doc into its matching subfolder, then re-resolve **every** relative link tree-wide: the moved
    docs change depth by one level, so their up-links (`../../../../conventions.md`), their `_module.md`
    link, and every sibling cross-link shift — as do the inbound links from `Configs/`, `Units/`, and
    `Components/_module.md`. Update the display labels on `**Source**:` lines to the real new paths too, not
    just the targets. Verify with a link-existence check over the whole `docs/human-documentation/` tree
    (0 broken) before committing. Note Chapter 5.1 will re-mirror some `Configs/` docs a second time when it
    relocates section-specific configs — that's a separate, smaller set and is expected.
  - [x] **(b) Document the 4 missing base classes** — DONE 2026-07-23. `BaseComponent.md`,
    `BaseInteractiveComponent.md`, `BaseInteractiveSliderComponent.md`, `BaseViewportComponent.md` written
    with all template sections incl. **History & evolution** (sourced from
    `docs/extra/2026-07-23_graphics-history-grill.md` + 2.1(a) findings, inlined so the docs stand alone per
    the `docs/extra/` volatility note). Cover: the composition→base reversal, the JUCE-diamond forcing three
    sibling bases, `BaseComponent`'s need-identified-in-resizes-design origin, the local→global downscale
    double-scale-bug fix, `BaseViewportComponent`'s mid-Chapter-3 addition, and the four-home slope-location
    arc on the slider base.
  - [x] **(c) Refresh the stale component docs against the Base migration.** DONE 2026-07-23. All 11 component
    docs now carry a **History & evolution** section and a link up to their base; the interactive-family docs
    (`ButtonText`/`ButtonIcon`/`MenuItem`/`MenuDropdown`/`TextLabelDraggable`) had their **Reference** and
    **Design** sections corrected — the inherited mouse handlers / `hovering`/`pressed` / `onClick` /
    `currentState()` / `resolveColor()` are now pointed at the base doc instead of listed as own members.
    `TextLabelDraggableComponent` was the most stale (now inherits the base's `final` handlers and only
    overrides `mouseDrag`/`mouseDoubleClick`, with new `dragging`/`dragSource` fields) and was fully
    rewritten. `Components/_module.md` was updated: the inheritance-vs-composition open question is marked
    **resolved**, the near-duplicate-widgets point reconciled against the base hierarchy, and the Reference
    list now groups base classes + subfolder-mirrored widgets. Verified with the link-existence check
    (**265 links, 0 broken**). *(Deferred to a later pass, flagged not silently skipped: `Graphics/_module.md`
    itself predates the base hierarchy + the percentage→FlexBox/`BaseUIComponent` ancestry and still lacks a
    History section — out of (b)/(c)'s named scope, but a real gap for finishing the whole `src/Graphics/`
    history; likewise the `Configs/`/`Units/` per-file docs still need their History sections written from the
    2.1(a) Configs/Units findings.)* **UPDATE 2026-07-24: this whole deferred gap is now CLOSED.**
    The `Configs/`/`Units/` History sections (all 20 per-file docs) **and** `Graphics/_module.md`'s own History
    are written and committed — the entire `src/Graphics/` history is complete (link check 313/0). See the
    RESUME POINT.
  - [x] **(d) Update `_process.md`** — replace the flat "complete as of 2026-07-04" line with something that
    records what the folder now actually contains (base-class docs, the subfolder mirror), and add the
    `Components/` subfolder ordering to the "Ordering of work" section. Consider noting that the link-existence
    check is worth re-running after any source-folder move, since this drift was silent for ~3 weeks.
    *(Done 2026-07-24: "Root & mirroring" status line rewritten from the flat claim into precise
    coverage-vs-History status — mirror-restored note (four base docs at `Components/` root + the four source
    subfolders), History done for base+11 component docs / still-owed for `Configs/`·`Units/`·`Graphics/_module.md`,
    and the drift lesson recorded; next-folder pointer set to `src/Core/` first. "Ordering of work" §3 now shows
    the `Components/` subfolder mirror + a dependency order threading the base classes in ahead of their subclasses.
    New "Staying in sync" bullet: re-run the link-existence check after any `src/` folder move. Verified the doc
    tree still mirrors `src/Components/` 1:1 before writing.)*

### 2.1 — Restore the "History & evolution" chapter (NEW, added 2026-07-23)

**This is the highest-value chapter in the human documentation, and it is currently missing entirely.** The
developer ran a long (80+ question) grilling session covering the project's full history — mining the
transcript of [this video](https://www.youtube.com/watch?v=pXiQL78bBjk) and walking the **old GitHub repo**
(`https://github.com/projektor-music/Addictive`) commit by commit, working through every major design change
and refactor together to build a detailed history. **None of it was ever written into the docs.**

A search this session established that it is **not recoverable**: the video ID and old-repo URL appear in no
Claude Code transcript for this project (57 sessions, back to 2026-06-27), and **no `History`/`Timeline`/
`Evolution` heading has ever existed in any commit** — it never landed, rather than landing and being
removed. The session almost certainly ran outside this project directory (it covered the era before Claude
Code and before this git repo, whose first commit is 2026-06-26 `d01275f`). So it has to be rebuilt.

> **Corrected 2026-07-23 (during (a)):** the *session* is indeed gone, but the two sources it was built from
> are **not** — the old GitHub repo is public and clonable, and the transcript is in `docs/extra/`. Read the
> "pre-repo era" findings section below before treating anything here as unrecoverable.

**Why this chapter matters most** (developer, 2026-07-23): implementation without its reasoning is close to
meaningless — future planning becomes impossible, and drift between what the developer believes the plugin
does and what it actually does becomes far more likely. Every decision should be captured **with the reason
an implementation was abandoned and why its successor was preferred**. The template in `_process.md` now
carries a required **"History & evolution"** section (added 2026-07-23) so this is structural, not optional.

**Sequencing (developer decision, 2026-07-23): 2.1 runs BEFORE Chapter 2's sub-steps (b) and (c).** Since
every human-doc now requires a History section, writing the four base-class docs and refreshing the eight
stale ones first would mean immediately reopening all twelve to add one. So: reconstruct + grill the history
across `src/Graphics/` first, then write (b) and (c) with their History sections already sourced.

**Also authorized 2026-07-23: reading `docs_old/plans/`** as historical evidence for this reconstruction —
treating those archived plans as a record of what was decided *at the time*, not as current instructions, and
flagging anything that looks later-reversed rather than acting on it.

Split deliberately into reconstruct-then-grill, so the expensive human time is spent only on what genuinely
can't be recovered mechanically:

- [x] **(a) Reconstruct as much of the timeline as possible without the developer.** *(Done 2026-07-23 —
  four findings sections below: `Components/`, `Configs/`, `Units/`, and the pre-repo era. All four sources
  named below were mined, including the old GitHub repo and the video transcript, which turned out to be
  available after all.)* Mine, in order: this
  repo's `git log -p` / `git log --follow` (2026-06-26 onward — richest for `OvertoneEngine`, per the
  pitch-modulation plan's five-bug three-round arc); the **old GitHub repo** for the pre-CMake era; the
  archived plans in `docs_old/plans/` (**ask before reading** — `docs_old/` is off-limits without
  permission, and these are exactly the superseded-decision documents that rule exists for); and the video
  transcript. Produce a **per-file/per-system draft timeline with explicit gaps marked** — the deliverable is
  as much a precise list of what *can't* be recovered as it is the recovered history, since that list is what
  makes (b) efficient. **Do not fill gaps by inference** — an invented "why" is worse than a marked unknown.
#### 2.1(a) reconstruction — findings so far (`src/Graphics/Components/`, recovered 2026-07-23)

Sources: `git log` (`5d5141a`, `3aabe4f`, `efa8156`) + the archived
`docs_old/plans/2026-07-05_component-manager-pattern-consolidation.md` (read with permission). This is
**recovered evidence, not inference** — everything below is stated in a commit message or that plan.

**The decisive reversal: composition was proposed, and rejected.** The original draft of the
component-manager plan asked whether `PanelComponent` should retire subclassing *in favor of composition*,
and **recommended composition**. Mid-grilling the developer pushed back with a concrete argument that won:
three cross-cutting needs were coming regardless of the `PanelComponent`/`Units` question specifically —
per-instance keyboard-focus/accessibility identification, a uniform "is this resizable" query, and
default-size-from-config for `Units` — and all three need exactly **one** place to live, which argues for a
shared base class rather than composition. That reversal "reshaped everything downstream of it." **This is
the single most important recovered decision in `Components/`** and is invisible from the code alone.

**Why three base classes instead of one — a JUCE constraint, not a taxonomy choice.** C++ can't cleanly
multiple-inherit two different `juce::Component`-rooted branches, so `BaseInteractiveSliderComponent` cannot
inherit `BaseComponent` alongside `juce::Slider`. `BaseViewportComponent` was **not originally scoped** — it
was added mid-Chapter 3 when `ViewportHorizontalComponent : public BaseComponent` hit the *identical*
diamond via `juce::Viewport` (confirmed against `juce_Viewport.h:53`), and was decided with the developer
rather than guessed. Consequence: `ViewportHorizontalComponent` first landed in `General/` (Chapter 2's
original text assumed it would be a plain `BaseComponent` descendant), then moved to `Viewport/` in
Chapter 3 once its own base existed — the two-step move visible in `efa8156` → `3aabe4f`.

**`StateColorConfig::getColor()` exists *because* of that constraint** — it is the single color-resolution
implementation the two interactive branches share precisely because they cannot share a base class. It
became the named example of a general convention: *prefer a shared value-object method over a shared base
class when two families can't share one*.

**Other conventions settled by the same session** (source of truth is `conventions.md`, listed here as
history): the `Base<Distinction><Type>` naming pattern; "folder mirrors inheritance, within `Components/`
only" — which is *why* the subfolder mirror matters and what sub-step (a) restored; "a base class exposes a
query, it doesn't act on its own" (`isResizable()` is consulted by a parent's layout code, never
self-applied); and "a Manager owns and vends, it never parses a file itself".

**A later developer override worth recording** (Chapter 7 of that plan): per-field setters
(`setOversamplingFactor(int)`) were chosen over a single `setSettings(const UserSettings&)`, overriding the
plan's own recommendation — `UserSettings` is expected to grow, and uniform setter-per-field was preferred
for future expandability over what the plan judged locally simplest.

**Known gaps for the (b) grill** — do **not** fill these by inference:
- Everything predating this repo (first commit 2026-06-26) — the Projucer era, the old GitHub repo, and the
  video-transcript material. Nothing recovered; git cannot reach it.
- Why the `Components/` vs `Units/` vs `Configs/` three-way split was chosen originally, and what was tried
  before it.
- ~~The pre-`ConfigFactory` styling approach~~ — **recovered 2026-07-23, see the `Configs/` section below**
  (the pre-config state is documented verbatim in the 2026-06-27 archived plan). What remains open is
  narrower: whether alternatives to the singleton+map shape were weighed at the time.
- Whether `PanelComponent`'s subclassing predated the plan by accident or by earlier deliberate choice.
- ~~The origin of the `StateColorConfig` co-location decision~~ — **recovered 2026-07-23** from the
  2026-07-02 archived plan's own "Resolved during a later grilling session (2026-07-03)" note; see the
  `Configs/` section below.

#### 2.1(a) reconstruction — findings (`src/Graphics/Configs/`, recovered 2026-07-23)

Sources: the three archived plans named in the RESUME POINT —
`docs_old/plans/2026-06-27_header-panel-config.md`, `2026-07-02_state-color-config-system.md`,
`2026-07-04_state-color-config-refactor.md` (all read with the standing 2026-07-23 authorization) — plus
`docs_old/plans/2026-07-06_resizes-implementation.md` §4.2 and this repo's `git log` (`a0bcf0e`, `a7d2200`,
`717ba34`, `c8c4b46`, `9e5666e`, `638fec2`, `3bd0dec`). Everything below is **stated** in one of those
sources; nothing is inferred.

**The state before configs existed** (2026-06-27 plan, "Current State"). `PanelComponent` was monolithic —
it drew its own header, owned the close/minimize `ButtonComponent`s, and used its own `mouseUp` to work out
which button had been hit. `PluginEditor` constructed **7 `PanelComponent`s inline with 15+ arguments each**,
where the five tab panels (generate/mix/effect/matrix/settings) were identical *except for the header text*.
That duplication is the concrete problem the whole `Configs/` system was built to remove. Two decisions fell
out of it in the same session: the header was extracted into its own `HeaderComponent` (with
`std::function<void()> onClose/onMinimize` callbacks, chosen to match the `ButtonComponent::onClick` pattern
already in the codebase rather than inventing a listener interface), and styling moved into typed config
objects vended by a factory.

**Rejected: a third shared-style config layer.** With five tab panels sharing one look, the obvious move was a
third struct holding the shared style above `HeaderConfig`/`PanelConfig`. It was **considered and rejected**:
`ConfigFactory` already removes the duplication by holding *one* `PanelConfig` instance that all five panels
reference, so a shared-style struct "would just move the duplication one level up without removing it." This
is the origin of the one-instance-per-key model the entire config system still rests on.

**Why config fields are private, non-`const`, with getters — a C++ constraint, not a style preference.**
`ConfigFactory` stores configs in `std::map` and writes them with `insert_or_assign`, which requires the value
type to be copy-assignable; **any `const` member deletes the copy-assignment operator** and breaks the map.
Non-`const` private fields keep the compiler-generated assignment while still hiding writes behind the class
interface. (Two smaller rules from the same source: `[[nodiscard]]` on every getter, since a getter call whose
result is discarded is always a mistake; and members named `floating`/`header`/`outline` rather than
`isFloating`/`hasHeader`/`hasOutline` purely because C++ forbids a member and a method sharing a name.)

**Why components hold `const XConfig&` rather than a copy — the skin-reload model.** Designed in the same
2026-06-27 session: on a skin change, `ConfigFactory::initialize()` rebuilds every config in place, then the
tree is repainted; because components read *through* their reference on every `paint()`, they pick up new
values on the next frame with no per-component wiring and no invalidation protocol. The reference-holding
convention exists to make that work.

**Abandoned: `enum class Panel { Main, Tab, Modulator }` per config type.** The first `ConfigFactory` shape
had one hand-written enum per config type living on the factory itself. Superseded by the key-based
`ConfigKeys.h` system (`a7d2200`, 2026-07-01), which also extracted `ConfigKeys.h` as its own header
**specifically to break the `Config` ↔ `ConfigFactory` include cycle** that keys otherwise create. Same
commit: configs were merged into header-only value objects, which is why `ConfigFactory.cpp` is to this day
the only `.cpp` under `Configs/`.

**Abandoned: configs embedding child configs by value.** `PanelConfig` originally held a `HeaderConfig`
*by value* (2026-06-27, Step 2). Replaced in `a7d2200` by configs holding child **keys** — the stated reason
being that editing one shared config in place should restyle the whole tree, which by-value embedding
defeats, since every owner carries its own copy.

**Existence via transparency: a `Transparent` sentinel, not `std::optional`** (2026-07-02). `TODO.txt` asked
for "null background = transparent, null outline = no outline (remove `hasOutline`)". Of the two mechanisms,
an alpha-0 `ColorManager::Transparent` enum entry won over `std::optional` because **painting then never
branches — alpha does the work**. Consequence: `PanelConfig`'s `bool outline` field and constructor parameter
were deleted outright and `hasOutline()` became a computed getter (`outlineMain != Transparent`). Deliberate
non-change in the same step: `Transparent` was **not** added to `GraphicsImporter`'s `stringToColourType` map,
because that importer parses colours from 6 hex characters (RGB only, no alpha), so an imported
`"Transparent"` would silently round-trip to fully-opaque black. It remains a fixed, non-importable sentinel
until the skin format grows an alpha channel.

**Rejected: tying component *behavior* to colour presence** (2026-07-02 grilling). The tempting reading of
"no hover colour" is "not hoverable". It lost on a concrete argument: a config can independently omit a hover
colour for its *background* but not its *outline*, and there is no sane way to resolve "is this clickable"
from that without either erroring or arbitrarily anointing one field the master. Visual-fallback-only
sidesteps the problem entirely — omitting a state colour changes only what `paint()` falls back to, never
what the component listens for.

**Why `StateColorConfig` covers *every* colour field, not just the four that duplicated.** Only
`ButtonTextConfig`/`ButtonIconConfig`/`MenuItemConfig`/`MenuDropdownConfig` had the real 9-field
background/outline/text × base/hover/clicked duplication. The system was extended to every
`ColorManager::Type` field in the project anyway, and the stated reason is forward-looking: the intended
live-tweak/export tool (`TODO.txt`'s "configurable constants") needs **individually named, addressable colour
units**, which only a uniform key system provides.

**The co-location rule for sharing a `StateColorType` key** (resolved in a 2026-07-03 grilling session,
recorded in the 2026-07-02 plan — this closes the gap the `Components/` pass left open). A key names *one
colour role for one owner*, not one component's whole palette. It may be shared across separate owning keys
**only when those owners are permanently co-located by design** (same parent, fixed relationship, no scenario
where they could diverge) — **never merely because their values happen to match today**. Two confirmed cases:
`CloseButton`/`MinimizeButton` (always header-mounted) share `HeaderButton_*`; `PresetBrowserMenuItem` and
`PresetBrowserMenuDropdown`'s trigger box (the dropdown owns and builds its rows) share
`PresetBrowserMenu_*`. Crucially the sharing happens **only at the colour-role level** — the owning config
keys stay separate, so font/sizing can still diverge later. A field unique to one merged owner keeps that
owner's own name (`PresetBrowserMenuDropdown_ListBackground`). Naming: concatenate grouping owner + component
family into one unbroken token, then exactly one underscore before the role (`HeaderButton_Background`, not
`Header_Button_Background`). Explicitly still **out of scope**: a true cross-*unrelated*-component shared
palette (one `InteractiveBackground` reused by arbitrary non-co-located components).

**Abandoned: `StateColorConfig`'s fixed base/hover/select triple** (2026-07-04, `c8c4b46`). It was replaced by
`base` + an open `std::map<State, ColorManager::Type>` because the fixed triple doesn't scale as more
component types share the config, and the number of interaction states a role needs genuinely varies. The
migration was proven safe first: all 61 `ConfigFactory` entries either set **all three** values or left
**both** optional ones unset, so flattening the fallback chain (select→hover→base became any-unset→base) was
a behavior no-op. Two things were explicitly kept out: **no compositing/priority system** (a component still
requests exactly one active state; a combination that needs its own look becomes its own named `State` later),
and **no keyboard-navigation input handling** (the capability to hold such a colour exists; nothing consumes
it — the same posture as the then-unconsumed `resizable` flag). `std::map` over `std::unordered_map` for
consistency with every other map in the codebase and because the key set is tiny.

**Abandoned: caching resolved colours on mouse events** (2026-07-04, `9e5666e`). All four hover-stateful
widgets re-resolved `StateColorConfig` → `ColorManager::Type` → `juce::Colour` in
`mouseEnter/Exit/Down/Up` and cached the result in `current*` members, with `paint()` only reading the cache.
The defect: a future live config/skin edit plus `repaint()` would redraw **stale** colours whenever the mouse
wasn't currently over the widget — `paint()` never performed the lookup at all. Explicitly *not* a
performance concern (mouse events are low-frequency; a map lookup per event is negligible). The successor —
`pressed`/`hovering` flags plus a `resolveColor()` helper called fresh from `paint()` — was chosen because
`TextLabelStaticComponent`, written later once the config system had matured, **already** resolved fresh in
`paint()`; the fix brought the four older widgets up to that existing standard rather than inventing a
pattern. The leftover question it raised — whether `resolveColor()` belongs on `StateColorConfig` itself —
is what `StateColorConfig::getColor()` (`5d5141a`) later answered, tying this directly to the `Components/`
finding above.

**Abandoned: the whole-component `bool resizes` flag** (`3bd0dec`, 2026-07-10). The flag was added as
unconsumed groundwork on every config back in `a0bcf0e` (2026-06-28) and lived for six weeks before anything
read it. It was replaced by a per-axis `std::optional<int> fixedWidth/fixedHeight` pair because **a single
bool cannot express "fixed width, flexible height"** — exactly what the tuning row needed; forcing it through
the bool produced two visible symptoms (centering drift and starvation overflow). The successor shares one
type (`std::optional<int>`) end-to-end between config field and component virtual **so that the illegal state
"fixed but no size" is unrepresentable**, and `isResizable()` became non-virtual and derived, which let the
compiler find every override that had to go. Deliberately *not* churned in the same pass: the bespoke size
fields (`HeaderConfig::height`, `MenuItemConfig::rowHeight`) that are candidates for later unification onto
`fixedHeight`.

**Recorded as history, not as a rule:** the 2026-07-04 visual regression where all static text fields and
text buttons rendered in one font was **not** caused by the refactor under way — `TabButton`,
`PresetBrowserMenuItem` and `PresetBrowserMenuDropdown` had carried `FontManager::Small` instead of
`FontManager::Main` as pre-existing bad data, confirmed via `git log -p` (`638fec2`).

#### 2.1(a) reconstruction — findings (`src/Graphics/Units/`, recovered 2026-07-23)

Sources: this repo's `git log` (`00dbac6`, `a7d2200`, `9e5666e`, `a21a62e`, `e1ec39f`, `e1f7a47`, `d21e90c`,
`8c07679`, `3bd0dec`) plus `docs_old/plans/2026-07-04_state-color-config-refactor.md` Phase 3 and
`2026-07-06_resizes-implementation.md`.

**`TuningComponent`'s redesign** (`a7d2200`, 2026-07-01). The original (`00dbac6`, 2026-06-27) laid out five
`DraggableTextLabel` children with proportional widths. The redesign introduced
`TextLabelStaticComponent`/`TextLabelStaticConfig` **as a new widget specifically for field descriptors**,
moved to a stacked layout, and converted to key-based construction (`ConfigKeys::TuningType`) — i.e. the unit
was the first consumer to force a "label that is only a label" component out of the draggable one.

**Deleted: `PresetBrowserComponent`'s `ParameterRegistry*`** (2026-07-04, `9e5666e`). It was stored and never
read. Investigating *why* it existed found it was speculative groundwork for a **randomization system that
had not been designed** — which is now `plugin-vision.md` §7's "Randomization (OPEN)". The decision, and its
reasoning, generalizes: the project *does* tolerate groundwork ahead of its consumer (the `resizable` flag
was exactly that), but here there was **no consuming logic anywhere and no near-term design**, so it was
deleted with the explicit intent to re-add it once randomization is actually designed. A lesson landed
alongside it: the plan asserted no call site passed a real registry pointer, and `PluginEditor.cpp` did —
call-site claims from a planning session need re-verifying at implementation time.

**`PresetBrowserConfig` had no `resizable` field at all** (2026-07-04, `9e5666e`) — an isolated omission
against the then-current convention, not a systemic `Units/` gap (`TuningConfig`, the only other `Units/`
config, already had it). It was fixed by mirroring `TuningConfig`'s exact shape — and then both were
superseded six days later by the per-axis optionals above. Worth keeping as history precisely because it
shows a convention being repaired and then replaced in the same week.

**Fixed sizes migrated out of components and into configs** (`a21a62e`/`e1ec39f`, 2026-07-09).
`TuningComponent::defaultWidth`/`defaultHeight` (200/60) were deleted and became `TuningConfig`
`fixedWidth`/`fixedHeight`, authored as **absolute pixel constants against the 1300×700 reference
resolution** per the resizes plan's design principle. `PresetBrowserConfig` gained `fixedHeight = 28` — the
value `ScreenshotTestRunner` had previously been hardcoding per entry, and the nominal height of both real
host rows — and `getWidth()` was renamed `getFixedWidth()` for uniformity with `TuningConfig`/`BaseComponent`.
The direction of travel is the point: the component stops being the source of truth for its own size, the
config becomes it, and the test harness reads the config instead of a duplicate constant.

**Units migrated onto `BaseComponent` with no `BaseUnit` intermediate** (`e1f7a47`/`d21e90c`, 2026-07-09) —
an explicit grilling decision, not an omission. Both units forward
`isResizable()`/`getFixedWidth()`/`getFixedHeight()` to their config inline in the header (`PanelComponent`'s
idiom) and call `applyFixedSizeFromConfig()` **at the end of the constructor, after all children exist**,
because `setSize()` fires `resized()` immediately. Chapter 1 was verified visually inert end to end
(24/24 screenshots at 0.00% diff).

**Fixed-size support generalized rather than subclassed** (`8c07679`, 2026-07-09). When `TuningPanelComponent`
became the first fixed-size panel, `PanelComponent` was given `getFixedWidth()`/`getFixedHeight()` overrides
reading optional `PanelConfig` fields — a deliberate deviation from the plan's letter, so that **future fixed
panels need only a config entry, no subclass override**. The same commit shows the `Transparent` sentinel
paying off in practice: `TuningPanelComponent` is "invisible by palette", its `TuningPanel_*` roles pointing
at `ColorManager::Transparent`, so no skin-JSON surface had to be touched to add an invisible wrapper.

**Additional known gaps for the (b) grill** (from this `Configs/`/`Units/` pass — again, do **not** infer):
- **Why `PresetBrowserComponent` and `TuningComponent` are `Units/` while everything else is `Components/`** —
  the *criterion* separating the two is stated nowhere in any recovered source, only applied.
- **Whether alternatives to the `ConfigFactory` singleton+map shape were weighed** in 2026-06-27, or whether
  it was adopted directly because `ColorManager`/`FontManager` were already singletons.
- **Where the 1300×700 reference resolution came from**, and why fixed sizes are authored against it as
  absolute pixels rather than fractions.
- **Whether skin-format alpha is still wanted** — `Transparent` was made non-importable *pending* an alpha
  channel in `GraphicsImporter`; whether that's a real roadmap item or a permanent decision is unrecorded.
- **A second lost grilling input:** the 2026-07-02 state-color plan names its source as `hamburger.txt`
  (grilled via `/grill-me`). That file does not exist in the working tree and appears in no commit — so, like
  the history session this whole chapter exists to rebuild, its raw material is gone. Anything the plan
  didn't itself write down from that session is unrecoverable.

#### 2.1(a) reconstruction — findings (**the pre-repo era**, recovered 2026-07-23)

**The two sources this chapter assumed were lost are both intact.** The old GitHub repo
(`projektor-music/Addictive`) is public and clonable — 30 commits, **2025-10-26 → 2026-05-01**, i.e. the
entire eight months before this repo's first commit — and the video transcript is in
`docs/extra/transcript youtube pXiQL78bBjk.txt`. Both were mined this session. Only the *grilling session*
about them is unrecoverable; its raw material is not. Old-repo commits are cited below by their own hashes
(they exist in no history here).

**The interface came first, and the DSP was a consequence.** Per the transcript, the project began as
interface work — "really focusing on what I wanted the interface to do… making sliders, buttons, and all kind
of interface windows" — and the move into DSP only followed the realisation that sound required it. The old
repo confirms the ordering exactly: `PanelComponent`/`ButtonComponent`/`ColourManager`/`FontManager` land
day one (`9f210f0`, 2025-10-26); `OvertoneEngine` does not appear until a week later (`0b13e01`, 2025-11-02).

**ABANDONED: `BaseUIComponent` and the "custom graphics library".** The original architecture — written up in
the old repo's Obsidian vault (`Docs/Architecture/Graphics Library.md`, `BaseUIComponent.md`) — was a custom
component library layered over JUCE, with **one root base class** (`BaseUIComponent`) that every widget
extended, and **16 planned component types** (`Container`, `Window`, `Slider`, `Knob`, `Button`, `Switch`,
`Label`, `Dot`, `Line`, `Square`, `Rectangle`, `Triangle`, `Circle`, `Ellipse`, `TabList`, `Tab`) — i.e. a
primitive-shape taxonomy, not the function-first widget set that exists today. Its defining mechanic was
**percentage-based layout**: each component stored position and size as fractions normalized to its parent
and converted to pixels at `setBounds()` time, so moving or resizing a container moved its children — which
required every child to know its parent's pixel size. Three separate things in the current codebase are the
*successors* to this design, and none of them is percentage-based: `BaseComponent` + siblings (2026-07-05),
`layoutRow()`'s FlexBox layout, and absolute pixel sizes authored against a reference resolution. **The 2025
doc is also where 1300×700 comes from** — "The interface has ability to rescale but has a default resolution
of 1300 x 700px" — which closes the gap the `Units/` pass opened about that number's origin. **Why the
percentage model was dropped is *not* stated anywhere and must not be inferred** — it is now the single most
valuable grill question in this chapter.

**The skin system predates all of it.** The same 2025 doc describes an "Appearance object… think of this as a
skin which can be modified by the user in real time," covering colours by role plus small style parameters
(knob size, button rounding). `GraphicsImporter` (`ae72bbf`, 2025-10-27 — "crude implementation… for handling
graphics settings with .json files") is that idea's first implementation, one day after the project started.
Everything the `Configs/` history above describes — `ColorManager` roles, `StateColorConfig`,
`ConfigFactory`'s rebuild-and-repaint model, the live-tweak/export tool that justified naming every colour —
is a continuation of a goal that has been fixed since day two.

**ABANDONED: `LookAndFeel`-based slider painting — and the bug that killed it.** The old repo has
`BoxSliderLookAndFeel` and `SlopedBoxSliderLookAndFeel` (`58de49f`, 2025-11-09); this repo deleted both,
along with the whole `LookAndFeels/` folder, in `a0bcf0e` — "sliders self-paint". The reasoning is written out
in full in the old vault's `Docs/Issues/Harmonic slider scaling issue.md` (`87a7dfc`, 2025-11-26), a
first-person post-mortem of a bug that took four commits across five weeks (`24c574c` "Attempt to fix
slider" → `1012a20` "temporary fix" → `90e54d0` "fixed slider" → `17a4a4e` "attempted to fix slope"). The
harmonic sliders' absolute↔relative *slope* morph was implemented **inside the LookAndFeel's
`drawLinearSlider()`**, which made the visual mapping a property of the draw path; the result was that
dragging snapped between discrete values (worse the higher the harmonic, because the sloped mapping magnifies
the parameter's step size), and neither a finer `setRange` step nor a 10000× `setMouseDragSensitivity`
fixed it. The developer's own conclusion in that doc — "maybe untying it is the only good option here and
maybe implementing the scaling inside the processor part of this component instead of the editor" — is the
decision the current self-painting, config-driven slider design implements.

**A settled value-domain convention, written in 2025 and still in force.** The same document reasons out
which representation each layer of the plugin uses, and why:
- **Presets: human-readable**, for two stated reasons — scripting presets is more intuitive, and *a later
  range change doesn't break existing presets*. Storing more than a normalized number is accepted because
  the extra information is useful.
- **Slider draw value: normalized, passed through the slope function** — the human-readable scale is
  irrelevant when the only job is putting pixels on screen.
- **Parameter/APVTS: 0..1**, because that is the DSP convention for volume and the DAW-automation standard.
- **Human-readable display: a dedicated readout element**, explicitly *not* the sliders.

  …which fixes the four conversion directions the codebase still owes: de-slope slider→APVTS, slope
  APVTS→slider, human-readable↔normalized on both preset directions, and normalized→human-readable for
  display. **Worth checking against today's `PresetSerializer` and `conventions.md` during (b)** — the preset
  half looks honoured (human-readable JSON fixtures exist), the slope half is worth confirming rather than
  assuming.

**The generator's four implementations, in order — and a conflict with the video's account.** The transcript
narrates: `std::sin` per sample (rejected on cost — ~220 harmonics × 44.1 kHz ≈ **10 million calls/second**
for one 100 Hz note) → **CORDIC** (rejected: it worked and was faster, but only took ~400% CPU to ~300%) →
**Fourier/IFFT considered and rejected** on two grounds, (a) the maths was beyond the developer's own
comprehension and he was unwilling to build the core generator on something he couldn't reason about, and
(b) **windowing** — the optimal block size depends on the frequency being generated, and there is no clean
way to carry a partial window across a `processBlock()` boundary → **recurrence relation** (angular frequency
from `2π·f·harmonic/sampleRate`; one `cos()` and two `sin()` per harmonic **at note-on only**, every later
sample derived from the previous two via the recurrence coefficients). That last one is what
`OvertoneEngine` still uses today (the `reccuranceCoefficients` typo `cb3710c` fixed is its fingerprint).
**But the old repo's commit order disagrees:** CORDIC (`8c99041`, 2025-12-21; completed `5c1d917`, 12-27) →
recursive sine (`d726e8c`, 2025-12-29) → **`daf07d8` "rudimentary FFT implementation"** (2026-01-09) →
**`f3a3369` "implemented semi functional IFFT based option"** (2026-01-21). So the FFT/IFFT route was
*actually built*, and built **after** the recurrence version, not rejected before it — at `HEAD`,
`OvertoneEngine.h` still carries `juce::dsp::FFT fft`, `fftBuffer`, `fftSize` and `renderBlockIFFT()`
alongside the CORDIC include. **Do not reconcile this by inference** — a grill question below.

**How the old repo ended.** Its final commits (2026-05-01) are six merge/revert commits, and `HEAD` is left
**broken**: `OvertoneEngine.h` contains unresolved conflict markers (`>>>>>>> parent of 5c1d917`) and
`OvertoneEngine.cpp` was deleted by the last merge.

> **RESOLVED by the developer 2026-07-23** (recorded before the (b) grill, since a prompt carrying reasoning
> is a documentation event). Both the FFT/IFFT contradiction above and this broken ending are artifacts of
> **data loss, not a design reversal.** All four implementations were written in **December**, on the
> developer's laptop while away from his desktop. The transcript's order (`std::sin` → CORDIC → Fourier/IFFT
> → recurrence) is the **true design order**, and the recurrence relation was the **preferred, final** one.
> Moving the project between laptop and desktop **lost the recurrence implementation and left the FFT version
> incomplete** — which is exactly why the old repo's surviving commits *end* on the FFT/IFFT experiments
> (`daf07d8`/`f3a3369`) and why `OvertoneEngine.h` still carries `renderBlockIFFT()`: the repo preserves the
> *incomplete* branch, not the *preferred* one. The recurrence code was later **restored from old ChatGPT
> chats** (only individual functions had survived, not a full git history), ported into the video script — it
> is **`CODE 5` in `docs/extra/SCRIPT.txt`**, the `noteOn`/`readSample` recurrence pair, alongside `CODE 4`
> (the CORDIC implementation) — and only reimplemented cleanly once this CMake repo began. So git disagreeing
> with the video is expected: **git recorded the wreckage, the video narrates the intent.**
>
> **Timeline that ties it together:** December (laptop, at his parents') — all four written. Laptop→desktop
> move — recurrence lost, FFT incomplete. A planned "quick" status video slipped several months; only while
> making it did the missing code surface, prompting the ChatGPT-chat restoration. Filmed early April, edited
> slowly, **posted 2026-06-30** — which is when development resumed and the **Projucer→CMake move** happened
> (`d01275f`, this repo's first commit and Claude's first task here). From that point the history is clean.
>
> **Still a marked gap (developer unsure):** the old repo's final commits are dated **2026-05-01**, but the
> developer believes the actual data-loss incident was **end-Dec/early-Jan** and cannot account for the May
> date. So the broken-merge *state* is explained (it is the lost branch's wreckage) but its *date* is not —
> left flagged, not reconciled by inference.

**Also recovered, smaller:** `ParameterRegistry` began as a "registry wrapper for parameters" (`a423a14`,
2025-11-29) added in the same commit as the slope-conversion rework — i.e. it exists *because* of the
conversion-layering problem above, not as generic infrastructure. `HorizontalViewport` and the harmonic-series
editor arrive together (`58de49f`, 2025-11-09), and the editor had **no file of its own** — it lived inside
`OvertoneComponent` until this repo split out `HarmonicEditor`. `ScopedTimer` (`d726e8c`) shows the
recurrence work was measured, not guessed. ~~The generator was scoped at **64 harmonics with 512 as the
target**, chosen because Harmor uses 512 ("Image Line knows what they're doing").~~

> **⚠ CORRECTED 2026-07-25** (Generators grill, Q9) — the struck-through claim above misread the video.
> **64 harmonics was only ever implemented *for the video*** ("I never actually tested like this during the
> actual development"): a presentation artifact, not a development scope, and never a step toward 512. The
> real sequence: the generator ran at **256** throughout the old repo, on a **mistaken belief** that 256
> would cover the audible range when played at a low octave. Researching the video was **the first time the
> number had to be justified** — that is where the **Harmor** reference came from, and that is when the
> developer realized he **needed to double it**. So Harmor is the reference found while checking an
> undefended number, not the origin of the choice. **512 is now LOCKED**, on two stated grounds: it matches
> another plugin's convention (user familiarity), and it covers most use cases.

**Revised gap list after this pass** — still do **not** fill by inference:
- **Why percentage-normalized layout was abandoned** for FlexBox + absolute pixels against 1300×700. The
  single biggest unknown; the 2025 design is fully documented, its replacement is fully documented, the
  transition between them is not.
- **Why the 16-primitive component taxonomy was dropped** for today's much smaller function-first widget set
  (and whether `Knob`, `Switch`, `Dot`/`Line`/shape primitives are still roadmap or abandoned outright).
- ~~**The FFT/IFFT contradiction**~~ — **resolved 2026-07-23** (data loss, not a reversal; see the boxed note
  above). Residual sub-question only: does any of `f3a3369`'s incomplete FFT code deserve recovering, or is
  the recurrence relation settled for good?
- ~~**Why the fresh repo**~~ — **largely resolved 2026-07-23**: development resumed at the 2026-06-30 video
  release with the Projucer→CMake move. Residual: why a *new* repo rather than continuing the old one, and
  the unexplained 2026-05-01 date on the old repo's final (broken) commits.
- **Whether the slope↔normalized conversion contract** from the 2025 issue doc was ever fully implemented, or
  only its preset half.
- Still open from the earlier passes: the `Components/`/`Units/`/`Configs/` split criterion; whether
  `PanelComponent`'s subclassing was deliberate; whether `ConfigFactory`'s singleton+map shape was weighed
  against alternatives; whether skin-format alpha is still wanted.
- **`hamburger.txt`** (source of the 2026-07-02 state-color grill) remains genuinely missing — not in this
  tree, not in the old repo.

- [x] **(b) Grill the developer to fill the gaps** — *Done 2026-07-23.* Streamed live into
  **`docs/extra/2026-07-23_graphics-history-grill.md`** (13 questions, 4 checkpoints). Cleared the whole (a)
  gap list plus emergent per-widget evolution. Headline recoveries: percentages abandoned as a
  **maintainability/recompile-churn** refactor (not the layout mechanic per se); the **single-functionality
  granularity principle** unifying every `Button`→`ButtonText`/`ButtonIcon` and `X`→`XHorizontal`/`XVertical`
  split; the config system's **reactive→proactive** origin and its **"deserves it" = developer-live-tweak-
  benefit-first** filter; the **slope feature's four-home location arc** (parent class → slider `LookAndFeel`
  → slider function → `HarmonicEditor`); and two cross-cutting meta-principles — **go-&-fix-later /
  demo-is-the-checkpoint** and **developer-reasoned vs AI-delegated confidence**. Also captured (Core-bound,
  for later passes): the manager **split→consolidate** reversal, **Cordic removal**, and the
  **preset-serialization drift** from the 2025 human-readable contract. The transcript is the self-contained
  input for the History write-up below; **it and the human-doc History sections are committed together when
  the whole `src/Graphics/` history is written, per the developer — not piecemeal.**
- [x] Document `src/Core/` (`FileHandling/`, `Managers/`, `Parameters/`, `Serialization/`, `Util/` — 9
  `.h`/`.cpp` pairs plus `Constants.h`/`ParameterConfigs.h`) — grilling session(s) per `_process.md`'s
  template, `_module.md` first per subsystem where one is warranted. **Approach chosen 2026-07-24: same
  reconstruct → grill → write sequence as `src/Graphics/` (2.1(a)→(b)→write).** Sub-steps:
  - [x] **(a) Mechanical reconstruction** — DONE 2026-07-24. Draft from code + this-repo `git log -p` + the old
    GitHub repo (incl. its Obsidian vault) + the three already-captured `(b)`-grill Core threads; findings +
    an explicit gap list recorded below, **no invented "why."**
  - [~] **(b) Grill the developer** to clear the gap list below (per `_process.md`'s "How reasoning gets
    sourced") — stream live into a `docs/extra/` working doc as with the Graphics grill. **Memory-answerable
    gaps DONE 2026-07-24**, streamed into `docs/extra/2026-07-24_core-history-grill.md` (6 questions). Cleared:
    what Core *is* (a needs-driven, still-evolving bag of independent general/boundary systems — files/streams/
    DAW, future MIDI/MPE/keyboard — explicitly not audio or interface, low inter-coupling; "plumbing" rejected);
    the manager split→consolidate reversal (an almost-immediate recognition it fought Core's own
    segmented-systems legibility, **not** settled — a future multi-importer-per-file-type need could reintroduce
    the split); the singleton posture (`ColorManager`/`FontManager` the root, reason unrecalled;
    `GlobalScaleManager` an AI decision the developer now doubts as "a bit much for 1 value"); `ParameterRegistry`'s
    `UndoManager` ctor = deliberate undo-system groundwork; the preset direction (demo decides, but **leaning to
    keep the normalized-APVTS system** and drop human-readable — updates plugin-vision §8); `ScopedTimer` retired
    for good. **Two items parked `[ENRICH FROM CHATGPT EXPORT]`** (root singleton "why"; how much of the modular-
    engine ChatGPT architecture became binding) — the developer is exporting his **full ChatGPT web-UI history
    from early dev**, expected in `docs/extra/` in "a few days" (may slip); `ColourManager`→`ColorManager` and
    the Constants/ParameterConfigs criterion resolved/deferred without grilling (git `cb3710c`; Chapter 4). Left
    `[~]` not `[x]` because the two ENRICH items reopen when the export lands.
  - [x] **(c) Write the docs** — DONE 2026-07-25, committed `b65bfaf`. **12 docs**, all with the full
    template incl. History: `Core/_module.md`, `Managers/_module.md`, and per-file docs for `ColorManager`,
    `FontManager`, `GlobalScaleManager`, `UserSettingsManager`, `JsonFileLoader`, `ParameterRegistry`,
    `ParameterConfigs`, `PresetSerializer`, `Constants`, `Cordic`. Only `Managers/` earned a subsystem
    module doc — the other four subfolders hold one or two files with no shared pattern to factor out.
    `_process.md` gained an "Ordering of work (src/Core/)" section. The two parked items are left as
    **explicitly marked `[ENRICH FROM CHATGPT EXPORT]` gaps** in `Core/_module.md` and `Managers/_module.md`,
    not filled by inference — §2.2(a)/(b) close them. Three code observations surfaced while writing and are
    recorded in the docs: `ColorManager::save()` is a stub that returns `true`, `FontManager::TypeStrings`
    has no reader anywhere, and `Cordic::cos()` is wrong in quadrants II and IV (the quadrant sign is the
    sine convention) — surviving precisely because nothing consumes it.
    **⚠ DECISION REVERSED 2026-07-25 — write now, don't keep waiting.** The 2026-07-24 decision was to hold
    (c) until the ChatGPT export landed, so the docs would be written once rather than reopened days later.
    The export has now slipped past its own "few days" estimate (re-checked 2026-07-25, still not in
    `docs/extra/`), and the developer's call is to **write everything we know now** and correct later:
    the two parked items stay in the docs as **explicitly marked `[ENRICH FROM CHATGPT EXPORT]` gaps**
    (never filled by inference — an acknowledged gap is the whole point), and §2.2(a)'s correction pass plus
    §2.2(b)'s export-triage grill are what close them. So (c) is **unblocked**; only those two specific
    "why"s remain owed.

  #### `src/Core/` reconstruction — findings (recovered 2026-07-24)

  Sources: this repo's `git log` (`d01275f`, `cb3710c`, `b547ea6`, `c6665ed`, `ff65816`, `f86ec7a`, `f30ccf1`,
  `22ea2d0`, `2daaa59`, `ddd39da`, `8cbc7dd`); the old GitHub repo (`Source/Graphics/`, `Source/`,
  `Source/Util/`, and its Obsidian vault — esp. `Docs/Concepts/ChatGPT Summary on modular PluginProcessor
  design.md` and the ADC21 CORDIC notes); and the three Core-bound threads captured in the 2026-07-23 Graphics
  grill. Everything below is **stated** in one of those sources; nothing is inferred.

  **Folder origin: `Core/` was created at the Projucer→CMake migration (`d01275f`, 2026-06-26 — this repo's
  first commit).** The old repo had no `Core/` at all: `ColourManager`/`FontManager`/`GraphicsImporter` lived
  in `Source/Graphics/`, `ParameterRegistry` at `Source/` root, `Cordic`/`ScopedTimer` in `Source/Util/`. The
  migration reorganized these into `Core/Managers/`, `Core/Importers/`, `Core/Parameters/`, `Core/Util/` — so
  `Core/` is an organizational structure introduced *with this repo*, grouping the non-Graphics, non-Generator
  infrastructure. `ScopedTimer` was dropped in the move; `ParameterConfigs.h` and `Constants.h` first entered
  git here too, though their headers date them 2026-05-03 (gap-period files, matching the laptop/data-loss
  timeline in the Graphics pre-repo findings — created after the old repo's last commit 2026-05-01, only
  tracked once the CMake repo began).

  **The modular engine-per-component architecture was a deliberate, documented 2025 design decision.** The old
  vault's `ChatGPT Summary on modular PluginProcessor design.md` records the developer working the architecture
  out: `PluginProcessor` as a "conductor" delegating to engines; the Editor talking **only** to APVTS, never to
  engines; **caching parameters once per block, not per sample** (the explicit 512-param cost concern); no
  allocations/locks/UI-calls on the audio thread; `prepareToPlay`-not-constructor for DSP state; and **isolating
  CORDIC in its own file so "`OvertoneEngine` never cares *how* sine is computed."** These are the stated origin
  of Core's shape — `ParameterRegistry` (the APVTS wrapper both Editor and engines go through), `Cordic` as a
  standalone `Util`, and the per-block param caching that later became cached atomic pointers. *(The developer
  questioned the doc critically in-session — e.g. pushing back on its plugin-examples list — so it's a consulted
  source he reasoned against, not a spec he copied; how much became binding is a grill question.)*

  **Managers.** `ColorManager`/`FontManager` were born as `ColourManager`/`FontManager` in the old repo's
  `Source/Graphics/` on **day one** (2025-10-26 `9f210f0`) — the interface-first origin. Moved to
  `Core/Managers/` at `d01275f`; the **`ColourManager`→`ColorManager` (British→American) rename** came in
  `cb3710c` "Standardise code conventions," not the move (the enum `Background_1…Transparent` is essentially
  unchanged since 2025). `GraphicsImporter` — the skin-JSON loader — was born 2025-10-27 (`ae72bbf`, "crude
  implementation… for handling graphics settings with .json files"), one day after the project started, carried
  into `Core/Importers/` at `d01275f`, then **dissolved into `ColorManager`** (`f30ccf1`). `GlobalScaleManager`
  and `UserSettingsManager` are both new to this repo (see below).

  **The manager split→consolidate reversal (the captured thread, now git-evidenced).** Under the
  "component-manager consolidation plan," `UserSettingsManager` was **SPLIT** into a Manager (state + per-field
  setters) + an Importer (JSON parsing), explicitly "matching the ColorManager/GraphicsImporter split"
  (`ff65816`, 2026-07-06 — that plan's *final* chapter). **Six days later** the resizes plan §5 **REVERSED** it
  (`f30ccf1`, 2026-07-12): `ColorManager` and `UserSettingsManager` now load/save their own format directly via
  a shared `JsonFileLoader` helper, and `GraphicsImporter`, `UserSettingsImporter`, and `UserSettings.h` were
  all dissolved into their owning Managers. Captured two-sided reasoning (2026-07-23 grill): split first for
  clearer **seams** (each part independently editable); reversed toward one-file-per-manager because it
  **simplifies the file structure massively** — *and* because making config editable needs an "input surface"
  that under the seam-split layout "would maybe mean another file," pushing toward consolidation (the
  config-growth↔manager-consolidation link already written into `Configs/_module.md`'s History). This is now
  `conventions.md`'s "A Manager owns, vends, and loads/saves its own file format."

  **`UserSettingsManager` (new this repo, `c6665ed` 2026-07-05)** — user-scoped preferences
  (`oversamplingFactor`, `editorWidth`/`Height`) as distinct from preset content. A mini-arc inside the
  split/merge: a **bulk `UserSettings` struct** with `setSettings(const UserSettings&)` was **rejected during
  the split** (`ff65816`, explicit developer override) in favor of **per-field setters** matching
  `ColorManager::set()`'s shape, for future expandability; the struct was then dissolved entirely at the merge.
  **`GlobalScaleManager` (new this repo, resizes plan)** — the scale-step ladder (`f86ec7a`) + the editor-wide
  downscale step (`2daaa59`, 2026-07-12). This is the **shipped scaling machinery** the Graphics history points
  at: downscale-only, composed with `BaseComponent`'s local starvation check (smaller wins). Reasoning lives in
  its header + `conventions.md`.

  **Parameters.** `ParameterRegistry` — the APVTS wrapper — was born in the old repo (`a423a14`, 2025-11-29,
  "added registry wrapper for parameters") in the **same commit as the slope-conversion-location fix** (already
  noted in the Graphics pre-repo findings): it exists *because of* the conversion-layering problem, not as
  generic infrastructure. Moved to `Core/Parameters/` at `d01275f`; later optimized (`ddd39da`, this repo) to
  **cache atomic pointers for the 5 tuning parameters instead of per-read string lookup** — a direct
  application of the ChatGPT-doc's "don't read APVTS per sample" rule. `ParameterConfigs.h` is a gap-period file
  (header 2026-05-03, first in git at `d01275f`) holding parameter IDs/ranges/defaults + the pitch-modulation
  strategy fields (`PitchUpdateStrategy`, `pitchRetunePeriodSamples`, `frequencyOffsetAliasingEnabled`); it is
  **Chapter 4's ongoing centralization target**.

  **Serialization.** `PresetSerializer` — new this repo (`b547ea6`, 2026-07-05). Two container flavors sharing
  one ValueTree/XML: **packed binary XML** (real host/preset persistence) + **plain-text XML** (git-diffable
  test fixtures); it closed the previously-empty `getStateInformation`/`setStateInformation` stubs. Constraint:
  `copyState()` is non-`const`, so `savePacked` takes a non-`const apvts&`. The captured **preset-serialization
  drift** (Graphics grill / plugin-vision Q7): the 2025 four-layer value-domain contract wanted **human-readable
  presets** (so a range change doesn't break existing presets); that was **deliberately superseded during
  null-testing work** in favor of the standard JUCE normalized-APVTS import path "to make everything easier,"
  pending demo-time re-evaluation, with **cross-plugin (separable-plugin) preset compatibility** as the live
  pressure keeping it open.

  **Util.** `Cordic` — born in the old repo (`8c99041`, 2025-12-19/21; full impl `5c1d917`), **sourced from the
  ADC21 talk "Additive Synthesis Using the CORDIC Algorithm — Cesare Ferrari"** (old vault notes). It is the
  rejected *intermediate* generator implementation from the Graphics generator arc (`std::sin` → **CORDIC** →
  Fourier/IFFT → recurrence relation). Today it is **dead code** — referenced only by `CordicTests.cpp`, unused
  by the audio path, carrying a **known unfixed `Cordic::cos()` sign bug** that survives precisely because
  nothing consumes it (the `angleTable` "was also constexpr but that causes compile errors" comment is a live
  artifact). Captured decision: **to be REMOVED for the demo / open-source cut** — deleting the last trace of
  the abandoned intermediate implementation (also a filed Known-issue). `Constants.h` is a gap-period file
  (header 2026-05-03, first at `d01275f`) holding the **1300×700 reference** (origin recovered in the Graphics
  history), the min/max window bounds, `harmonicAmount = 512` (chosen because Harmor uses 512), and the
  `componentScaleSteps` downscale ladder (resizes) — **Chapter 4's other centralization target**.

  **Gap list for the Core/ grill (do NOT fill by inference):**
  - **The `Core/` grouping criterion** — is "Core" defined as "non-Graphics/non-Generator/non-Effects
    infrastructure," or something sharper? Was the `FileHandling`/`Managers`/`Parameters`/`Serialization`/`Util`
    subfolder cut deliberate or incidental at the CMake migration? (Parallel to the unresolved
    `Components/`-vs-`Units/` criterion.)
  - **How much of the ChatGPT-consulted architecture became binding** vs. was adapted/rejected — the doc is a
    primary source for what was *proposed*; which principles the developer actually adopted, and which proved
    right or wrong in practice, is his to confirm.
  - **`ScopedTimer`'s removal** at the CMake migration — was the recurrence work simply done being measured, or
    is timing instrumentation wanted back?
  - **The singleton choice for the Managers** — same open question as `ConfigFactory` (pattern-matched vs.
    weighed); confirm it's the same "provisional-pending-demo" posture, and specifically why `GlobalScaleManager`
    is a singleton rather than owned by `PluginEditor` given it's editor-lifetime state.
  - **`ParameterRegistry`'s two constructors** (with / without `UndoManager`) — when is the UndoManager path
    used, and is plugin-vision's "global undo spans domain state" driving it?
  - **`ColourManager`→`ColorManager`** — purely the convention-standardization pass, or a deliberate call? (Low
    value; the British spelling persisted ~8 months.)
  - **The human-readable-preset question** (already flagged demo-time-open) — the developer's *current* read
    given the cross-plugin-compatibility pressure.
  - **Constants/ParameterConfigs centralization criterion** — this is **Chapter 4**; what earns a constant is a
    Chapter-4 / grill question, not to guess here.
  - Anything predating the old repo's first commit (2025-10-26) is unreachable, as with Graphics.
- [x] Document `src/Generators/OvertoneGenerator/` (`OvertoneComponent`, `OvertoneEngine`,
  `TuningPanelComponent`, `Units/HarmonicEditor`) — grilling session(s), leaning heavily on
  `git log -p` against the pitch-modulation plan's commits for `OvertoneEngine`'s design reasoning in
  particular. **Approach: same reconstruct → grill → write sequence as `src/Graphics/` and `src/Core/`.**
  Sub-steps:
  - [x] **(a) Mechanical reconstruction** — DONE 2026-07-25. Drafted from code + this-repo `git log -p` +
    the old GitHub repo (incl. its Obsidian vault) + `docs/lessons.md` + the already-recovered generator
    threads in the Graphics 2.1(a) findings; findings + an explicit gap list recorded below, **no invented
    "why."** Run *out of the plan's folder order* (ahead of `Core/`'s write step) because `Core/` (c) is
    paused on the ChatGPT export and this work is fully independent of it.
  - [x] **(b) Grill the developer** to clear the gap list below — DONE 2026-07-25, streamed live into
    `docs/extra/2026-07-25_generators-history-grill.md` (9 questions; **all 11 gaps cleared**, one of them —
    `maxNotes` — resolved from `plugin-vision.md` §7 without spending a question). Headline results: the
    `HarmonicEditor` extraction was a **layout** decision (`OvertoneComponent` positions *blocks*, blocks
    position their own children — the origin of the `layoutRow()` contract) and the placement rule
    *`Graphics/` = reusable, feature folder = feature-local* is **confirmed and asked to be written down**;
    `harmonic_switches` were never-built per-harmonic mute toggles, **killed in-session** in favor of a
    right-click menu path; parameter attachment has **no strategy** and is a **provisional
    implementation-only** rule with a named revisit condition, while *never ship half-wired bindings* is
    design-valued; the third array is **deferred**, with the **demo remapper effect** as what forces it;
    the envelope is simply unbuilt and **voicing may later move to `Core/`**; `OvertoneComponent` **is the
    swappable content** (lanes deferred to V1), though the developer leans *against* §5's lane-owns-the-
    parameters wording; `HarmonicEditor`'s missing config is a **confirmed oversight** that stayed invisible
    only because the console/live-editing system doesn't exist yet; and 256→512 happened because
    **researching the video forced him to justify a number he'd never defended** — correcting a 2.1(a) claim
    in place. Three items were routed out of the grill into the plan (Known issues ×3, Chapter 5 ×2) and two
    of Claude's own hypotheses were recorded as rejected.
  - [x] **(c) Write the docs** — DONE 2026-07-25, committed `6245b6a`. **5 docs**, all with the full template
    incl. History: `_module.md`, `OvertoneComponent`, `OvertoneEngine`, `TuningPanelComponent`,
    `Units/HarmonicEditor`. Framed per grill Q6 as **"the additive generator — one oscillator type among
    several,"** with the current lane/type fusion described as transitional and the parameter-ownership
    question recorded as a **lean with a named decision point (V1 planning)**, not a decision. No
    `src/Generators/_module.md` was created — with one generator type it would only duplicate
    `OvertoneGenerator/_module.md`. `_process.md` gained an "Ordering of work (src/Generators/)" section
    noting that `OvertoneEngine` can be written first (it depends only on `Core/Parameters/`), and that the
    generator-local `Units/` folder is deliberate and must not be "fixed" by moving `HarmonicEditor` into
    `Graphics/Units/`.

  #### `src/Generators/OvertoneGenerator/` reconstruction — findings (recovered 2026-07-25)

  Sources: this repo's `git log -p` (`d01275f`, `cb3710c`, `00dbac6`, `c4901a0`, `a0bcf0e`, `a7d2200`,
  `717ba34`, `3aabe4f`, `8c07679`, `a2df52c`, `3bd0dec`, `54cda4f`, `dbd5f0a`, `6c29b75`, `2daaa59`,
  `62b413a`, `0d65ca2`, `e2cb1cb`, `ddd39da`, `3e1ac84`, `8cbc7dd`); the old GitHub repo (`0b13e01`,
  `58de49f`, `a423a14`, `8c99041`, `5c1d917`, `d726e8c`, `daf07d8`, `f3a3369`, `ae7b21c`, plus its Obsidian
  vault — esp. `Docs/Architecture/Architecture.md` §1 and `Docs/Issues/Harmonic slider scaling issue.md`);
  `docs/lessons.md`; and the generator threads already recovered under the **Graphics 2.1(a) findings**
  above. Everything below is **stated** in one of those sources; nothing is inferred.

  **Already recovered — do NOT re-derive or re-ask.** Four generator-bound threads are settled and written
  up elsewhere in this plan; the write step should cite them, and the (b) grill should skip them:
  (1) the **four generator implementations** (`std::sin` → CORDIC → Fourier/IFFT → recurrence relation) and
  the **data-loss resolution** of git's disagreeing commit order — see the boxed RESOLVED note in the
  Graphics 2.1(a) findings; (2) the **slope feature's four homes** (parent class → slider `LookAndFeel` →
  slider function → `HarmonicEditor`) and *why* `HarmonicEditor` won — Graphics grill Q13; (3) the **slope
  interaction design** (absolute↔relative-to-saw blend, Ctrl-fine, 0.5 snap, slope-aware reset, and its
  three reuse tiers) — Graphics grill Q8; (4) the **local→global scale-step reversal** — five commit
  messages plus four `lessons.md` entries, summarized below.

  **Folder origin: `Source/Generators/` was created in the old repo at `0b13e01` (2025-11-02, "Added Tab
  system & started additive generator")** — the tab system and the additive generator arrive in the *same*
  commit. `OvertoneComponent.h/.cpp` and `OvertoneEngine.h/.cpp` all carry a `Created: 1 Nov 2025 4:22pm`
  header stamp, i.e. component and engine were created minutes apart and conceived as a pair from the
  start. The folder moved to `src/Generators/` unchanged at `d01275f` (Projucer→CMake). *(Chapter 5.1 will
  rename it to `src/Generate/Overtone/`; that has not happened, so this pass works against the current
  tree.)*

  **The engine's implementation arc — new mechanical detail on top of the already-resolved narrative.**
  - `8c99041` (2025-12-21) is the **first `OvertoneEngine`**: `std::array<float, 256>` phases/volumes, a
    hardcoded `baseFrequency = 440.0f`, `Cordic::sin(phases[i])` evaluated per harmonic per sample, no
    note/voice concept at all, and output written to **channel 0 only**. It also carries a visible
    phase-wrap bug (both `if` branches subtract `twoPi`).
  - `d726e8c` (2025-12-29) is where **the recurrence relation is born** — and **`ScopedTimer` is added in
    the very same commit**, alongside inline `juce::Time::getHighResolutionTicks()` instrumentation
    bracketing `readSample()` and a per-block `"render time: secondsReadSample="` log line. So the
    recurrence work was **measured in-code against the CORDIC baseline, not guessed**. → This is direct
    evidence bearing on the **`Core/` gap list's `ScopedTimer` question**: the timer was born *for* this
    work, which makes "the recurrence work was done being measured" the mechanically-supported reading —
    still the developer's to confirm, but no longer an open guess.
  - `daf07d8` (2026-01-09) **replaced** the recurrence entirely: the `recurrenceCoefficients`/`lastSample`/
    `secondLastSample` fields were deleted from `ActiveNote`, `processAudioBlock` split into
    `handleMidiMessage()` + `renderBlockIFFT()`, and debug scaffolding left in place (`fftBuffer[2*10] =
    1000.0f` force-writing bin 10, with before/after `Logger::writeToLog` calls). `f3a3369` (2026-01-21)
    then marked it "semi functional."
  - The old repo's `HEAD` (`ae7b21c`, 2026-05-01) is **broken**: `OvertoneEngine.h` carries unresolved
    `>>>>>>> parent of 5c1d917` conflict markers, `OvertoneEngine.cpp` was deleted by the last merge, and
    the merge even deleted the `harmonicAmount` constant the surviving header still references — so the
    file could not compile. This is the wreckage the RESOLVED note describes.
  - At `d01275f` the recurrence is **back and cleanly reimplemented**: coefficients and running state
    promoted `float` → `double` (volumes/phases stay `float`), `harmonicAmount` moved out to `Constants.h`,
    and the `reccuranceCoefficients` typo still present (fixed later at `cb3710c`).

  **`harmonicAmount`: 256 → 512.** The old repo hardcoded `static const int harmonicAmount = 256`
  **twice** (independently in `OvertoneComponent.h` and `OvertoneEngine.h`). Today it is a single
  `Constants::harmonicAmount = 512`. The *reasoning* for 512 is already recovered in the Graphics 2.1(a)
  findings (scoped at 64 with 512 as the target; 512 because Harmor uses 512). **What is not recorded
  anywhere is when or why 256 became 512** — it happened in the gap period, between the old repo's last
  generator commit and `d01275f`.

  **`HarmonicEditor` had no file of its own until the gap period.** From `58de49f` (2025-11-09, "started
  implementation of harmonic series editor on interface" — the same commit that added `HorizontalViewport`)
  through the old repo's `HEAD`, the entire harmonic editor lived **inside `OvertoneComponent`**: the
  slider/label/switch arrays, the viewport, the zoom/slope sliders, and `calculateSlopedSliderValue`/
  `calculateInverseSlopedSliderValue` were all members of that class. `Units/HarmonicEditor.h/.cpp` carry a
  `Created: 25 Jun 2026` stamp — **one day before this repo's first commit** — and are already present at
  `d01275f`. So the extraction is a **gap-period decision with no commit of its own** and no recorded
  rationale.

  **Three things the old in-component editor had that `HarmonicEditor` does not.** All three disappeared
  across the gap period; none is explained by any commit message:
  - **`harmonic_switches`** — a per-harmonic `std::array<std::unique_ptr<juce::Button>, harmonicAmount>`,
    present from `58de49f` to the old repo's `HEAD`, absent by `d01275f`. Its purpose is stated nowhere.
  - **`SliderAttachment` arrays** (`harmonic_volumes_attachment`/`harmonic_phases_attachment`) — the
    JUCE-standard slider↔parameter binding. Today `HarmonicEditor` drives parameters **by hand**
    (`beginChangeGesture()` → `setValueNotifyingHost()` → `endChangeGesture()`) and listens back via
    `APVTS::Listener` + `MessageManager::callAsync`. This is the mechanical consequence of the slope
    contract — an attachment has no hook to apply the slope↔normalized conversion — and it is consistent
    with the four-home slope arc already captured, but **the switch itself is narrated nowhere**, and
    `conventions.md` states no rule either way.
  - **Two `LookAndFeel` members** (`BoxSliderLookAndFeel`, `SlopedBoxSliderLookAndFeel`). Both classes were
    deleted at `a0bcf0e` ("Split BoxSlider into Vertical/Horizontal components + configs; delete
    BoxSliderLookAndFeel and the LookAndFeels folder (sliders self-paint)") — the Graphics-side half of the
    slope-location arc.

  **`OvertoneComponent` today carries two artifacts of that extraction.** It still declares
  `public juce::AudioProcessorValueTreeState::Listener` with an **empty `parameterChanged`**, and
  **nothing ever registers it** — `addParameterListener` appears only in `HarmonicEditor.cpp`. The
  inheritance dates from the old repo (present at `ae7b21c`), where the harmonic sliders lived in this
  class; it survived the split as dead weight. Separately, `ParameterRegistry& registry` is a **public**
  data member.

  **`OvertoneComponent`'s constructor collapsed in three steps**, tracking the Graphics config work rather
  than anything generator-specific: 16 positional args in the old repo → a `const PanelConfig&` at
  `c4901a0` → a single `ConfigKeys::PanelType` key at `a7d2200` → today's `(key, registry)`.

  **The layout arc.** `OvertoneComponent::resized()` originally used an `OvertoneLayout` fraction struct
  (percentage math), including a **`waveformWidthFraction` field reserving space for a waveform viewer that
  did not exist**. `a2df52c` (resizes plan Chapter 3) deleted that struct and made this the **first
  production consumer of `layoutRow()`** — the plan's actual stated fix being "TuningComponent no longer
  scales with the window." Per-axis fixed sizes followed at `3bd0dec`.

  **`TuningPanelComponent` (new this repo, `8c07679` 2026-07-09) exists for one structural reason**, stated
  in its own header and its commit: keep the 50/50 split (TuningComponent on top, the **future scale/key-lock
  component** reserved below) an *internal, hand-written* concern, so the panel participates in
  `OvertoneComponent`'s `layoutRow()` call as **one opaque, non-resizable row member** — without the
  wrapper, `layoutRow()`'s default cross-axis centering would silently change the split. It was made
  invisible by palette (its five `TuningPanel_*` `StateColorType` roles point at `ColorManager::Transparent`,
  reusing existing types so no skin-JSON surface was touched), and it is the **first fixed-size panel**
  (200×120 = TuningComponent's 200×60 top half plus an equal reserved half).

  **Then a five-commit correctness arc that ended in a full reversal** — the strongest "abandoned attempt +
  why the successor won" pair in this folder, and already fully evidenced by commit messages plus four
  `lessons.md` entries (2026-07-12, ×3, plus the multi-fixed-sibling one):
  1. `3bd0dec` — `fixedWidth=200`/`fixedHeight=nullopt` replaces fixed-both-axes, so the panel stretches to
     fill its row's cross axis instead of centering or starving at a frozen 120px.
  2. `dbd5f0a` — `getFixedWidth()` propagates the internal child's scale step outward so row siblings can
     reclaim freed width, with a `height == 0` guard (a fresh instance's first layout pass would otherwise
     floor the step; caught by a **screenshot-baseline regression**, not by reasoning).
  3. `6c29b75` — split into `outerWidthClaimStep()` (height-only, because checking its own width would be
     circular) and a full `selectScaleStep()` restored inside `resized()` (which runs after both axes are
     known). Sharing one helper had silently dropped width-based starvation entirely.
  4. `2daaa59` — `GlobalScaleManager` adds a single editor-wide step, composed with the local check
     (smaller wins).
  5. `62b413a` — **the local starvation system is removed entirely.** The two mechanisms compounded: the
     panel propagated its own ~0.7 step outward, and its parent's `layoutRow()` then treated that
     already-shrunk value as an ordinary authored size and applied *its* step on top. Observed live at
     roughly **0.2× instead of the intended 0.5× floor**. Today's class is the **post-reversal** shape — it
     overrides neither `getFixedWidth()` nor `getFixedHeight()`, computes no step, and `resized()` is a
     plain unconditional `removeFromTop()`; whatever transform its parent applies cascades down for free,
     since a JUCE component's transform affects everything painted inside it. The header comment says
     exactly this, explicitly contrasting itself with "an earlier version of this class."

  **The dummy panels are placeholders for a 2025-specified design.** `0d65ca2` added
  `waveformDisplayPanel` (resizable) and `outputSectionPanel` (fixed-width) as **deliberately throwaway**
  outline-only scaffolding, specifically to exercise `layoutRow()` with more than two members — which is
  what surfaced the multi-fixed-sibling and compounding-transform bugs above. What they stand in for was
  already written down in 2025: the old vault's `Docs/Architecture/Architecture.md` §1 "Generators Panel"
  specifies "a harmonic editor **and a wavecycle display** similar to a wavetable display but without the
  ability to show changes over time due to non harmonic frequency values," plus per-generator volume,
  panning, unison (detune & width), tuning, and a key-tracking graph.

  **The 2025 vault spec named THREE internal arrays, and the engine has two.** Same document: "Each
  generator produces a set of sine waves defined by three internal arrays: `Volume[X]`, `Phase[X]`,
  `Frequency[X]`", where X is "either a global setting or per generator" — plus **data-level effects** (its
  examples: phaser, filter, multiplier) that "manipulate the internal arrays instead of raw audio." Today's
  `ActiveNote` carries `volumes` and `phases`; there is **no per-harmonic frequency array** — frequency is
  derived as `fundamental × (h + 1) + frequencyOffset`. Whether the third array was dropped, deferred, or is
  what `frequencyOffset` partially stands in for is **stated nowhere** → gap below. It bears directly on
  `plugin-vision.md` §5/§22.8's harmonic-domain effects chain, which is the same "data-level effects" idea.

  **The pitch-modulation era (this repo, 2026-07-13 → 07-16) is the best-documented stretch in the folder** —
  four commits whose own messages already carry the abandoned-attempt reasoning, backed by five
  `lessons.md` entries. Summarized so the write step doesn't have to re-mine it:
  - `e2cb1cb` — `activeNotes` grew unboundedly via `push_back` on every note-on ever played and was never
    shrunk on note-off, **reallocating on the audio thread**. Replaced with a fixed-size pool sized once in
    `prepareToPlay()`, `allocateNote()` reusing free slots or stealing the oldest-triggered note.
  - `ddd39da` — per-read string-keyed APVTS lookup → **5 cached atomic pointers** resolved once in the
    constructor. This is a direct application of the 2025 ChatGPT modular-design doc's "don't read APVTS per
    sample" rule (the same doc recovered in the `Core/` reconstruction).
  - `3e1ac84` — `computeTunedFrequency()` (the pitch-combination formula) and `retuneHarmonics()` as the
    **shared helper both note-on and live retuning funnel through**; `noteOn()` now reads harmonic
    volume/phase **unconditionally**, fixing a latent silent-mute bug for harmonics that only become active
    after a later retune; `activeHarmonicCount` gates `readSample()` instead of a per-sample Nyquist
    recompute.
  - `8cbc7dd` — `PitchUpdateStrategy` (`SampleAccurate`/`Periodic`) plus **five correctness bugs found by
    manual testing across three rounds**, each with its discarded approach recorded:
    (i) *coefficient swap alone preserves amplitude* — **false**, and the research doc this plan initially
    built on assumed it; audible volume drift on every retune → exact algebraic phase/amplitude recovery
    from the **outgoing** angle, at unchanged per-sample cost;
    (ii) `frequencyOffset` folded into the fundamental **before** the per-harmonic multiply, which kept the
    series perfectly harmonic regardless of offset → moved to a **per-harmonic additive Hz shift**, with
    `frequencyOffsetAliasingEnabled` making negative-frequency fold-back an explicit opt-in;
    (iii) reactivating a harmonic reset its phase from the note-on default → a first fix approximating from
    elapsed-time-since-note-on **shipped, was tested against a real pitch-bend sweep, and broke** for any
    harmonic that left and returned mid-sweep → replaced with a **live phase accumulator advanced for all
    harmonics regardless of activity** (cheap arithmetic, no trig), which is the loop at the top of today's
    `retuneHarmonics()`;
    (iv) the octave drag sensitivity constant was **25× smaller** than every other tuning field despite
    covering the narrowest range (sensitivity is normalized-value-per-pixel, so a narrower range needs a
    *larger* constant — the intuitive reading is backwards);
    (v) a separately-investigated `frequencyOffset` peak-level swing was **confirmed not a bug** — RMS flat
    within 0.02 dB across all tested offsets; detuning breaks the default preset's tuned low-crest-factor
    phase relationship → logged as expected behavior for the planned output normalizer.

  **Open items already filed elsewhere — reference, don't re-derive:** Chapter 6.1 (`HarmonicEditor` zoom/
  slope control-bar sizing), 6.5 (`SampleAccurate` capped at host-block granularity — traced to JUCE's own
  VST3 wrapper, awaiting the developer's accept-vs-bypass decision), 6.7 (`HarmonicEditor` outline doesn't
  cover its control bar, drops a pixel on scroll), and the `docs/lessons.md` 2026-07-04 `jlimit`
  inverted-range crash whose guard is still live in `repositionViewport()`.

  **Gap list for the Generators/ grill (do NOT fill by inference):**
  - **`harmonic_switches`** — what were the per-harmonic buttons *for* (per-harmonic mute/enable? something
    else?), and why were they dropped? Roadmap or abandoned outright? (Parallel to the Graphics
    16-primitive-taxonomy question.)
  - **`SliderAttachment` → manual gesture/listener wiring** — deliberate consequence of the slope contract,
    or incidental to the rewrite? And is manual wiring now the **convention for every parameter-bound
    control**, or a `HarmonicEditor` special case? `conventions.md` states no rule.
  - **The `HarmonicEditor` extraction itself** (2026-06-25, gap period, no commit) — what prompted splitting
    it out of `OvertoneComponent`, and why into a `Units/` folder *inside the generator* rather than
    `Graphics/Units/`? This is the unresolved `Components/`-vs-`Units/` criterion applied in a **third**
    place, so it may sharpen that answer too.
  - **The third array (`Frequency[X]`)** from the 2025 vault spec — dropped, deferred, or partially
    superseded by `frequencyOffset`? Directly gates how `plugin-vision.md` §22.8's harmonic-domain effects
    would attach.
  - **256 → 512 `harmonicAmount`** — when and why did the bump happen (gap period, unrecorded)? The *why 512*
    is already answered; the *when/what prompted it* is not.
  - **`OvertoneComponent`'s vestigial `APVTS::Listener`** — safe to delete, or a placeholder for intended
    work? And is the **public `registry` member** deliberate or leftover?
  - **`HarmonicEditor::Layout`** — 9 hardcoded values plus `snapAmount` living in a private struct rather
    than a config. Is this Chapter 4.3's extraction target, or deliberately component-local? `harmonicTextScale
    = 0.561f` in particular reads as an empirically-tuned magic number whose origin isn't recorded.
  - **`maxNotes = 32`** is hardcoded in `PluginProcessor.h`, not `Constants.h`, and is not user-selectable —
    is that a Chapter 4 centralization target, and how does it meet §7's "user-selectable 1–32 voices"?
  - **Voice-model divergence from §7** — `noteOff()` deactivates *every* slot matching that MIDI note and
    cuts instantly (no release), there is no ADSR/VCA, and velocity is `juce::ignoreUnused`. Is this simply
    "not built yet," or an accepted interim shape? §7 requires a protected per-voice anchor ADSR, so the
    write step needs to know which.
  - **`PluginEditor`'s single hardcoded `testGenerator`** (`ConfigKeys::OscillatorPanel`) — when does §3/§4.1's
    8-lane model replace it, and does `OvertoneComponent` become *the lane* or *the swappable content*? This
    determines whether the folder's `_module.md` is written as "the additive generator" or "one generator
    type among several."
  - Anything predating the old repo's first commit (2025-10-26) is unreachable, as with Graphics and Core.
- [x] Decide how `src/Tests/` should be handled before documenting it — **DECIDED 2026-07-25** via a
  short grill, streamed to `docs/extra/2026-07-25_tests-handling-grill.md` (3 questions). The instinct was
  right: the folder is **two populations** — ~1146 lines of harness (53%) versus 10 `*Tests.cpp` files
  ranging from 28 lines/1 assertion to 300 lines/12 cases.
  - **No per-file docs for the 10 `*Tests.cpp`.** Where a test file is the best spec of a component's
    contract (`BaseComponentLayoutRowTests` for `layoutRow()`), link to it **from that component's doc**, so
    the reasoning stays next to what it explains instead of decaying in a parallel file.
  - **Write `Tests/_module.md` + per-file docs for `Main.cpp`, `ScreenshotTestRunner`, `NullTestRunner`.**
  - **The module doc carries more than a triage rule** — the developer wants the per-test "why" as a
    **catalogue** (which tests exist and why they were chosen), plus suite-level reasoning. It covers all
    **four** systems including **`pluginval`**, which has no `src/` file to mirror.
  - **Testing philosophy shift, and this is the session's real output.** Today's suite is largely
    **bug-derived** — tests written to confirm a fix worked — so it encodes "the behavior we implement,"
    not "the behavior we specify." The target is **design-derived tests established early, with bug-derived
    regression tests complementing them**, rather than a suite made only of the second kind. **TDD is
    opt-in, gated on "can the design be specified in advance?"** — explicitly *not* a global default.
    Named limit: **interface design is iterative and feedback-driven**, so screenshot tests will stay
    predominantly regression-shaped by nature. **No rewrite sweep** of existing tests — they keep their
    regression value; classify rather than redo. **Future tests document how the design forms them**, not
    which bug prompted them.
  - **Live TDD candidate:** the **global AHDSR** — highly specifiable in advance, and writing its tests
    first would force the §7 ADSR-vs-AHDSR / per-voice-vs-global ambiguity out *before* implementation.
    *(Claude's proposal, consistent with the developer's criterion; not explicitly confirmed as the first
    target.)*
- [x] Write the four `src/Tests/` docs decided above — **DONE 2026-07-25.** `Tests/_module.md` (four
  systems + triage rule + the design-derived/bug-derived convention + a per-test catalogue), `Main.md`,
  `ScreenshotTestRunner.md`, `NullTestRunner.md`. Link check: **59 docs, 618 targets, 0 broken** outside
  `_process.md`'s own placeholders. **A provenance check refined the developer's own impression** (recorded
  in the catalogue): of the 10 unit-test files, **6** are initial coverage written together when the system
  was built (`a825db4`), **2** accompany the feature they test (`BaseComponentLayoutRowTests`,
  `GlobalScaleManagerTests`), and **2** are bug-derived (`PanelComponentTests`, `TuningPanelComponentTests`).
  So "most tests are bug-derived" is accurate for **everything written after 2026-07-06** but not for the
  older half — and `BaseComponentLayoutRowTests`, though born with its feature, was substantially rewritten
  at `62b413a` for the reversal, so its current content is largely bug-shaped anyway. **None of the ten was
  written before its implementation**, which is the gap the new convention exists to close. Two further
  coverage gaps surfaced while writing: `HarmonicEditor` has **no screenshot coverage at all** (the suite
  enumerates `ConfigKeys`, and it has no key — the same root cause as its missing config, see 4.3), and the
  `StateColorConfig` hover/select states are verified only as config values, never rendered.
  *Sources used (recorded for the §2.2(a) correction pass):* `docs_old/plans/2026-07-04_testing-system.md`
  — §1's agent-invokable pattern and the "don't invoke Claude on a clean pass" departure, §5/§6 the two
  runners' design and their two deliberate scope reductions, §7's pluginval rationale (strictness 5 as
  thorough-without-false-positives, VST3-only), §8's one-binary-subcommand decision, §9's agent-integration
  layer. **Permission to read `docs_old/` granted 2026-07-25**; the standing rule is that it may be read
  **on request**, asked each time — not a blanket exemption.
- [x] **NEW (2026-07-25) — the `docs/human-documentation/scripts/` pass — DONE 2026-07-25.** `_module.md`
  plus per-file docs for `new_file.py` (1142 lines), `check_warnings.py` (462) and `build_debug_tests.py`
  (72, small but shared and lesson-bearing); the other seven scripts are catalogued in the module doc, per
  the reasoning-density rule `src/Tests/` established. Link check: **63 docs, 657 targets, 0 broken**
  outside `_process.md`'s placeholders.
  - **⚠ Finding that corrected an already-committed doc: the agent-integration layer was never built.**
    All three test wrappers are **raw tier only** and say so in their own docstrings; **`docs/test-results/`
    does not exist**; **only `check_warnings.py` calls Claude**, making it both the pattern's origin and its
    sole implementation. The `src/Tests/_module.md` written earlier the same day described the designed
    behaviour as current — **corrected in place** in this commit. General lesson worth carrying: a plan and
    three docstrings all describing a thing is not evidence it exists.
  - Also surfaced: **`run_unit_tests.py` does not exist**, so unit tests are the only system without a
    wrapper; **`check_warnings.py`'s `compile_commands.json` fast path never fires** (both build dirs use the
    VS generator, which ignores `CMAKE_EXPORT_COMPILE_COMMANDS`) — known, deliberately unfixed; and
    **`new_file.py` only knows the `Graphics/` config system**, hardcoding `src/Graphics/Configs/` paths,
    which is one mechanical contributor to `HarmonicEditor` having no config and which **Chapter 5.1's
    config relocation will break outright**.
  *Original scope note, retained for the record:*
  `_process.md`'s mirroring rule covers the **repo root**, not just `src/`, so `scripts/` was always in
  scope and simply had never been written. It holds real, previously-undocumented design reasoning:
  `check_warnings.py` is the **origin** of the agent-invokable pattern every test wrapper copies (and was
  retrofitted to stop calling Claude on clean runs); `build_debug_tests.py`'s deliberate always-reconfigure
  works around a targeted VS-generator build silently missing new `GLOB_RECURSE` files; and the
  baseline-approval workflow in `run_screenshot_tests.py`/`run_null_tests.py` is a real decision about how a
  human arbitrates a diff. **Sources named by the developer:** `docs/lessons.md`, commit messages, and the
  archived plans (esp. `docs_old/plans/2026-07-04_testing-system.md` §9). Do **not** fold this into the
  `src/Tests/` work — it is a separate pass on a separate top-level folder.
  **Ordering (confirmed 2026-07-25): this pass runs BEFORE §2.2**, not after. It creates new docs and
  therefore new link targets, and §2.2(c2) — the sweep for backticked terms that *should* link somewhere —
  is explicitly meant to run once every doc that could be a target already exists. Running §2.2 first would
  mean sweeping twice. Same logic that puts §2.2 at the end of the chapter in the first place.
- [x] Document the root plugin files — **DONE 2026-07-25.** `PluginProcessor.md`, `PluginEditor.md`,
  `PluginEntry.md`, placed directly at `docs/human-documentation/src/` as anticipated. **No `src/_module.md`**
  — with four documented subfolders plus three root files it would be a table of contents; the root-level
  architecture lives in `PluginProcessor.md`. Link check: **66 docs, 696 targets, 0 broken** outside
  `_process.md`'s placeholders. Two code findings filed below.
- [x] Update `_process.md`'s "Root & mirroring" status line and "Ordering of work" section as each folder
  above is completed, the same way it already tracks `src/Graphics/`'s completion.
- [x] Commit per completed subsystem/folder (matches how `src/Graphics/` was originally built up
  incrementally, and keeps each commit reviewable).

### 2.2 — Late-chapter passes (NEW, added 2026-07-25)

> **Runs LAST in Chapter 2 — after every folder above, including the deferred
> `docs/human-documentation/scripts/` pass.** Confirmed 2026-07-25. Anything that creates new docs creates
> new link targets, and (c2) is specifically the sweep that assumes they all already exist.

Three passes that deliberately run **near the end of Chapter 2**, not per-folder as it goes. The reason is
the same in each case: they operate on the *whole* doc tree, and doing them early means doing them
repeatedly. The developer's framing — write everything we can now, then correct once, rather than gate the
writing on information that hasn't arrived.

- [x] **(a) Correction pass over everything written this chapter — DONE 2026-07-26. Eight errors found and
  fixed; the tree is now 1603 link targets, 0 problems.** By design, `Core/` and `Generators/` docs were
  written from what was known *at the time*, with acknowledged gaps left explicitly marked. This pass
  re-read the chapter's output as a whole and corrected it. Explicitly in scope, and where the real yield
  was: **cross-folder contradictions** (a claim in `Core/` that a `Generators/` doc states differently),
  since per-folder writing can't catch those.
  - **Method — three mechanical sweeps, then targeted verification.** (1) All **51 commit hashes** cited
    anywhere in the tree were resolved against *both* repos (this one and `../Addictive_old`) and every
    hash/date pair cross-checked — all 51 resolve, and every date matches except the two below.
    (2) A leftover-marker grep (`[ENRICH…]`, `**Unknown**`, `TODO`) — **clean**, both parked gaps really
    are closed. (3) Doc claims spot-verified directly against the headers/`.cpp`s they describe. The four
    newest, least cross-checked docs named in the Status block (`OvertoneEngine.md`, `ParameterConfigs.md`,
    `Graphics/_module.md`, plus the export-touched `Core/` pair) were read in full first, as instructed.
  - **The eight fixes, by class:**
    - **Cross-doc contradictions (2).** `OvertoneEngine.md` dated the engine's first commit to `8c99041`
      (2025-12-21) while `Generators/_module.md` correctly had `0b13e01` (2025-11-02). The old repo settles
      it: `0b13e01` committed **empty 11-line stubs** alongside `OvertoneComponent`; `8c99041` is the first
      *implementation*, seven weeks later. Both facts now stated, since the stub-then-implement gap is
      itself the evidence that the engine was a separate class from the start. — And `Core/_module.md`
      credited `ParameterRegistry` with "the parameter ID/range/default definitions," which
      `ParameterConfigs.md` and the code both put in `ParameterConfigs.h`. Its Reference list was also
      missing `ParameterConfigs.md` and `Cordic.md` entirely; both added.
    - **Contradicted by git (1) — and this one grew into the pass's largest finding on follow-up.** "All
      four generator implementations were written **in December**" (in `OvertoneEngine.md` *and*
      `Cordic.md`) — `daf07d8` is **2026-01-09** and `f3a3369` is **2026-01-21**. First corrected to
      "December 2025 – January 2026". **Then the developer challenged it** (he recalled working at his
      parents' at end of December) and asked for a cross-check against the ChatGPT export — **which
      confirmed the correction and, unexpectedly, overturned the whole narrative order.** See the
      follow-up entry below.
    - **Stale — flagging a drift that was since resolved (3).** `OvertoneEngine.md`, `Generators/_module.md`
      and `Tests/_module.md` all still warned that `plugin-vision.md` §7 "says four-stage ADSR, per-voice —
      needs reconciling." That was settled 2026-07-25 and §6.1/§7 now reads AHDSR-five-stage with the
      identity-vs-scope distinction spelled out. All three rewritten to record the *resolution*. **This is
      the class of error most worth watching for**: a doc that was accurate when written and became wrong
      because the thing it pointed at moved.
    - **Wrong against the code (2).** `OvertoneEngine.md` said `ActiveNote` holds "eight" harmonic-sized
      arrays while listing seven — the header has seven. It also attributed the `0.67/(h+1)` saw defaults to
      `ParameterRegistry::createParameterLayout()`; they are `ParameterConfigs::harmonicVolumeDefault()`,
      which the layout merely reads.
    - **Ambiguous enough to mislead (1).** `PluginProcessor.md`'s "both files are stamped within minutes of
      each other, 2025-11-01" reads as *PluginProcessor + OvertoneEngine*, which is false —
      `PluginProcessor.h` carries **no** `Created:` stamp (untouched JUCE template) and predates the engine
      by a week. Clarified to the engine's own `.h`/`.cpp` pair.
  - **⚠ FOLLOW-UP 2026-07-26 — the generator's four-implementation order was WRONG, and the docs had
    invented the mechanism that hid it.** Prompted by the developer challenging the December/January
    correction above, the **ChatGPT export was cross-checked against git** — the first time either had been
    tested against a primary source rather than against recollection.
    - **Three sources now agree, and none of them is memory.** Git author dates equal commit dates (no
      rebase distortion). CORDIC: threads **2025-12-03** and **12-18→20**, commits `8c99041` 12-21 /
      `5c1d917` 12-27. Recurrence relation: thread **2025-12-25 → 12-31**, commit `d726e8c` 12-29.
      Fourier/IFFT: threads **"FFT IFFT Issue" 2026-01-13**, **"FFT Points Explanation" 01-20**, **"IFFT
      Phase Continuity Fix" 01-21**, commits `daf07d8` 01-09 / `f3a3369` 01-21. **There is no FFT/IFFT
      conversation anywhere in December.**
    - **The order is therefore `std::sin` → CORDIC → recurrence relation → Fourier/IFFT (abandoned)** — not
      the `…→ Fourier/IFFT → recurrence` the docs carried. **Developer ruled in favour of the evidence over
      his own recollection, 2026-07-26.** Corrected in `OvertoneEngine.md`, `Cordic.md`, and
      `Generators/_module.md`, each carrying a visible ⚠ note so a future reader knows the order changed.
    - **The failure mode is the point.** Git and the recollection disagreed, and instead of being marked
      unresolved, the gap was closed by **inferring a mechanism** — "data loss, not a design reversal" —
      which was plausible, was never sourced, and hardened into stated fact across two docs. This is exactly
      what `CLAUDE.md` forbids: *never invent a plausible-sounding rationale to fill a "why"*. **Data loss is
      still true of the old repo's broken *ending*** (HEAD on the FFT branch, conflict markers, recurrence
      recovered from chats and reimplemented) — it was never true of the *ordering*.
    - **The developer's memory was not wrong either**, which is why it survived review: end-of-December work
      at his parents' is real and well-evidenced — it is the CORDIC + recurrence burst of 12-18→12-31,
      including the 12-25 abandonment of the per-sample model. The **FFT half** had drifted onto those dates.
    - **Also corrected while in there:** `OvertoneEngine.md` called 2025-12-25 "the moment this search
      actually started." CORDIC was under discussion from 12-03 and committed 12-21 — four days *earlier*.
      12-25 is the **pivot** (per-sample model ruled out), not the opening.
  - **⚠ One finding escalated to Known issues rather than fixed here: `CordicTests` should be failing
    today.** Two docs claimed the suite "does not catch" the `Cordic::cos()` sign bug. It does — it sweeps
    all four quadrants. What is actually true is that **nothing runs it**, because unit tests are the one
    system with no wrapper script. Both docs corrected; the code decision (delete `Cordic` / fix the sign /
    accept a known-red test) is the developer's and is filed at the end of this plan.
- [x] **(b) ChatGPT export triage — DONE 2026-07-25, the day it landed. BOTH parked gaps closed.**
  Triage doc: `docs/extra/2026-07-25_chatgpt-export-triage.md` (volatile; all findings are **inlined**
  into `Core/_module.md`, `Core/Managers/_module.md`, `PluginProcessor.md`, `OvertoneEngine.md`).
  - **Scale:** 427 conversations (2023-05 → 2026-07); **47** carry any JUCE/DSP marker; **~6** are real
    design history; ~30 are implementation debugging (deliberately not mined — the code and `git log` are
    the better record); the rest is non-plugin personal history. **The raw export is gitignored**
    (`docs/extra/chatgpt/`, 44 MB) — it is the developer's entire chat history, most of it out of scope.
  - **Gap 1 — root Managers as singletons: ANSWERED, and it *weakens* the pattern.** 2025-10-26, thread
    "Additive synth project vault": the developer described `getInstance()` **from the requirement**
    ("store the font data in one place & call it in many places") and asked what the design was **called**
    — "I do recall that design having an actual design name also." The assistant supplied the *name*, not
    the architecture. Origin is `FontManager` alone; `ColorManager` inherited it by precedent. **There was
    never a deliberate stance on global state**, so the "provisional" reading in `Managers/_module.md` is
    now better supported than before.
  - **Gap 2 — how binding the modular-engine architecture became: ANSWERED — principles yes, interface
    no.** The vault's `ChatGPT Summary on modular PluginProcessor design.md` is a **paste of one
    conversation** ("Modular audio engine design", 2025-12-10) — proven by the developer's closing message
    asking how to paste the responses into Obsidian. He was **validating an already-made decision**
    (`OvertoneEngine` was split out 2025-11-01, over a month earlier) and **challenged the assistant's
    evidence** verbatim: *"did you verify their use of this architecture prior to listing them?"* Against
    today's `OvertoneEngine.h`, **two of six proposed functions survived by name, both with changed
    signatures**; the whole voice/MIDI model is his own. The *principles* (conductor split, Editor→APVTS
    only, per-block caching, no audio-thread allocation, isolated CORDIC) all survived.
  - **Bonus finds:** project inception is dated **2025-10-26** and already contains most of
    `plugin-vision.md` §2/§4 in one paragraph; **the three-array (`Volume`/`Phase`/`Frequency`) spec is
    from that same inception message**, confirming three arrays were day-one intent rather than a
    vault-doc error — **but the export does not say why the third was dropped, and it must not be
    inferred**; and the word **"conductor"** is a borrowed metaphor from the 2025-12-10 thread, not the
    developer's own coinage.
  - **✅ `Frequency[]` — ANSWERED by the developer 2026-07-25.** Dropped **(1)** to test pure saw setups
    and **(2)** because there was no use for the array in the current algorithm yet — so it is **deferred,
    not rejected**. **Live requirement carried forward: the plugin must still open by default on a saw
    wave.** Inlined into `OvertoneEngine.md`.
  - **⚠ CORRECTION to this triage's own method — the ~30 "just debugging" threads were NOT all noise.**
    The first pass dismissed them by title, reasoning that the code and `git log` already record bug fixes.
    **The developer challenged that and was right.** A second pass scanning the *developer's own* messages
    for redesign signals found **three architectural changes born inside debugging threads**:
    - **The per-sample additive model was abandoned on cost — 2025-12-25, thread "MidiBuffer Debugging
      Tips". This is the largest design reversal in the project's history and it is recorded nowhere
      else.** He had spent **two days optimizing** that model (stripping trig, recursive oscillators,
      normalization, block processing) before establishing the *computational model itself* could not
      carry Harmor-like harmonic counts polyphonically in real time on a consumer CPU. This is the origin
      of the recurrence relation, the `ScopedTimer` born in the same commit to measure it,
      `computeActiveHarmonicCount()`'s limiting, and the CORDIC work. **Inlined into `OvertoneEngine.md`.**
      It also produced a still-applied working rule: settle architecture and feasibility **before**
      implementing — the reason this project grills a design before building it.
    - **`ParameterConfigs.h` was explicitly requested on 2025-12-25**, inside a MIDI-debugging thread,
      modelled on `ColorManager`/`FontManager`, with a **"dynamic assignment"** requirement (IDs that
      survive a changed `harmonicAmount`) that is **the direct ancestor of Chapter 4.1**. Inlined into
      `ParameterConfigs.md`.
    - **The wrap-or-rebuild-JUCE fork was decided 2025-10-26**, day one. This sharpens the
      inheritance-vs-composition item in `lessons.md`: the *JUCE-boundary* half was decided immediately;
      only the *internal* half (subclassing `PanelComponent` vs composing in `Units/`) was never settled.
      Inlined into `Graphics/_module.md`.
- [x] *(b — original scope statement, kept for the reasoning behind it.)* **Grill the ChatGPT export itself when it arrives — a relevance-triage session, not a transfer.**
  The developer's own read: "once the transcript arrives we might need an individual grill session even on
  that to see which information is **actually relevant**." So the export is **not** assumed to be
  authoritative or wholesale-usable. Treat it as a **primary source to be interrogated**, exactly as the old
  vault's `ChatGPT Summary on modular PluginProcessor design.md` was — a doc he *reasoned against*, not a
  spec he copied (per the `Core/` (a) findings). Expected output: which threads are real design history,
  which are discarded exploration, and specifically the two parked items (root singleton "why"; how binding
  the modular-engine architecture became). **Do not fold export content into docs without this triage.**
- [x] **(c) Link pass over `docs/human-documentation/` — two distinct problems, don't conflate them.**
  - [x] **(c1) Broken relative targets — RESOLVED 2026-07-25.** The cause was **not** any of the four
    hypotheses recorded below, all of which were tested and eliminated first: path existence was clean
    (693 targets), **case-exact** resolution was clean, there were **no anchor fragments** anywhere in the
    tree, and **no target contained a space** (file-relative links climbed *past* the doc root without ever
    naming it — which is exactly why the space hypothesis looked dead).
    - **The cause is the reader, not the path** — no filesystem test could ever have found it.
    - **⚠ CORRECTED 2026-07-25, same day.** The first version of this entry stated as fact that *"CLion's
      markdown preview resolves link targets from the project root."* **That was wrong.** It came from the
      developer's own hedged guess ("clion expects paths from the project root I believe"), and I converted
      all 691 targets and wrote the claim into `conventions.md`, `_process.md` and `lessons.md` before
      anything tested it. He tested afterwards: **CLion's preview resolves neither form.**
    - **What is actually true:** the conversion works because **the project root doubles as the Obsidian
      vault root** (`.obsidian/` at the repo root), so a root-relative path *is* a vault-relative path.
      **Obsidian is the designated reader for this tree**; the developer has accepted that and moved to it.
    - **The rule survived the correction, but only on its renderer-independent merit** — root-relative
      targets are identical from every doc, killing the hand-counted-`../` failure mode. Had that not held,
      the whole conversion would have rested on a fiction.
    - **Accepted cost, stated plainly:** the new `## Source files` chapter is least useful in the reader
      that works. Obsidian follows doc-to-doc links but cannot usefully open a `.h`/`.cpp`; CLion could
      open the source file and won't follow the link. The developer called this "a bit annoying" and chose
      it anyway. **Do not revert toward CLion without a tested demonstration.**
    - **Decision — every link target in the tree is now project-root-relative** (`docs/…`, `src/…`).
      **691 targets rewritten across 65 files.** Path-shaped *labels* were normalized to match their
      targets exactly (434 of them); the 65 prose labels woven into sentences were left alone.
    - **Consequence that forced a second decision: the doc root was renamed
      `human documentation/` → `human-documentation/`.** Root-relative targets *name their own containing
      folders*, so the moment the rewrite landed, **463 of 693 targets contained a raw space** and broke at
      once. The developer chose the rename over percent-encoding: `%20` parses, but it makes every link
      noisy and any hand-written link that forgets it fails **silently** — the exact invisible-failure mode
      this pass existed to remove. **This reversed `docs/conventions.md`'s "folder names use spaces, never
      hyphens" rule**, which is now rewritten with the reversal and its reasoning recorded in place.
    - **Bonus durability win, recorded in `_process.md`:** the old scheme's depth was hand-counted per doc
      (five `../` from `src/Core/Managers/`, six from `src/Graphics/Components/General/`), so copying a link
      between docs of different depths broke it silently — the mechanism behind the 22-broken-link incident,
      and behind `_process.md`'s own worked example being wrong for three weeks. Root-relative targets are
      identical from every doc, so copying one is now the safe operation.
    - **Verification is now a three-part assertion, not one** (`_process.md` → "Linking"): every target
      resolves **case-exactly**, no target contains a **raw space**, no target starts with `.` or `/`.
      Current state: **692 live targets, 0 problems, 0 permanent exceptions** — the old "4 expected broken
      placeholders" are gone, since `_process.md`'s examples are now fenced code blocks rather than live links.
  - [x] **(c2) Missing links — DONE 2026-07-25, together with (c3)'s Related half in one pass.**
    **310 inline links added**, linking the **first** backticked mention per doc of every class/file that
    has a doc; the **Related** half of `## Source files` was populated across **63 docs** in the same read.
    Tree went from 693 to **1592 targets, 0 problems**, and the sweep is idempotent (a re-run is a no-op).
    - **Editorial rules settled while doing it, now in `_process.md` → "Linking":** first occurrence only
      (a class named twelve times would otherwise become twelve identical links); never self-link; never
      add an inline link when the same target is already linked on that line; `## Related docs` at the top
      does **not** suppress a prose link below it.
    - **Two things deliberately NOT linked, with reasons:** `` `_module` `` is shared by nine docs so a bare
      term can't identify one; and **`docs/glossary.md` defines its terms as bold text, not headings**, so
      there is no `#anchor` to target — linking every glossary term to the whole file was judged noise.
      **If glossary terms should be linkable, they need to become headings first** — a real change to
      `glossary.md`'s structure, not a linking decision, so it was not made unilaterally.
  - [x] *(c2 — the original scope statement, kept for the reasoning behind it.)* Many terms written in `` `backticks` `` **could** point
    at other documentation and don't. Two causes, and only one is now fixable: some targets **did not
    exist** (which this chapter is expected to fix by creating the `Core/`/`Generators/`/`Tests/`/root-file
    docs), but others "feel like they should exist but don't" — i.e. a doc *is* there and simply wasn't
    linked. Sweep for backticked class/file/term references that have a real doc, a `conventions.md`
    section, or a `glossary.md` entry behind them, and link them. **Run this after the last folder is
    written**, so newly-created docs are link targets by then rather than misses.
  - [x] **(c3) Split source-file links out into a trailing `## Source files` chapter — NEW, dictated by
    the developer 2026-07-25. MECHANICAL HALF DONE the same day: all 56 docs carrying a `**Source**:`
    line were migrated**, leaving `## Related docs` documentation-only. The 10 files without one (the
    `_module.md`s and `_process.md`) needed no change. **The chapter's "Related" half is deliberately
    NOT done here** — listing the *other* source files a doc's body mentions requires reading each doc's
    prose, which is exactly what (c2) does, so it is folded into that pass rather than re-reading all 66
    files twice. Previously every per-file doc opened with a `**Source**:` line inside `## Related docs`,
    mixing two different kinds of destination in one list. The shape, now also in `_process.md`'s template:
    - **`## Related docs` (top) links to documentation only** — `_module.md`s, `docs/conventions.md`
      sections, `docs/glossary.md` terms, sibling Component/Config docs.
    - **`## Source files` (always last) is the doc's index into `src/`** — the `.h`/`.cpp` pair the doc
      documents, plus every other source file the body mentions or is closely related to, one
      root-relative link each. Omitted-for-`_module.md` applies only to the "Documents" half; a module
      doc can still carry a "Related" half.
    - **Rationale is the developer's own framing, recorded as given and not embellished:** the body prose
      is for navigating *between docs*, and direct source links are a separate concern that belongs
      collected in one place rather than scattered through it. *(He did not state a deeper why; do not
      invent one.)*
    - **Sequencing: do (c3) before (c2).** (c2) adds links into body prose, and (c3) moves a class of link
      *out* of it — running (c2) first means re-touching every doc.

---

## Chapter 3 — Code comment conventions & documentation pass

Separate from Chapter 2's markdown design-reasoning docs: this chapter is about the comments living in
the source files themselves — **both** Doxygen `/** */` blocks **and** ordinary single-line `//`
comments above/beside individual statements; the developer explicitly widened scope to cover the latter
too (2026-07-17), not just block coverage. A rough baseline count taken while planning this chapter: **51
header files under `src/`, only 15 contain any `/** */` block at all, 30 blocks total against 58
class/struct declarations** — confirming the developer's own read that coverage is thin.
`docs/conventions.md` already mandates Doxygen `/** */` blocks (class + constructor, `@param` duplicated
in both) for every `Config` class specifically; the developer explicitly wants this extended to
**`src/Core/`** (Managers, Parameters, Serialization, FileHandling, Util) and to **`OvertoneEngine` as a
whole** — named concretely rather than left as an abstract "extend to non-Config classes" question, since
those are the areas the developer actually wants covered next.

The developer separately flagged that code comments should be **standalone** — a comment that only makes
sense by opening a cited plan or doc file isn't documentation, it's a pointer. A full grep during planning
found **7 files** with comments citing a `docs/plans/`/`docs/overviews/` path (listed in "Files to be
touched" above) — each needs the actual reasoning restated inline, with the citation kept only as
provenance (e.g. "(see `docs/plans/...` for the full discussion)"), never as the sole carrier of the
comment's meaning. These 7 hits are themselves single-line `//` comments, not Doxygen blocks — the
concrete case that prompted the developer to want single-line comment conventions grilled too, not just
block coverage.

> **⚠ A third comment problem, found 2026-07-25 while writing the root plugin-file docs — and it is worse
> than the two above, because these comments are actively *wrong* rather than merely thin or
> pointer-shaped.** Comments still describe `BaseComponent::effectiveScaleStep()` and
> `BaseComponent::selectScaleStep()` as live mechanisms. **Both were deleted at `62b413a`** when the local
> starvation-scaling system was removed in favour of the single global step. Known occurrences:
> - **`src/Core/Managers/GlobalScaleManager.h` — 4 references** (lines ~22, 25, 27, 41). Its whole header
>   comment still explains the local/global *composition* ("whichever is smaller wins") that no longer
>   exists. This is the most misleading instance in the codebase: a class's own documentation describing a
>   collaboration that was deliberately removed.
> - **`src/PluginEditor.cpp` (~line 140)** — attributes the `resized()` ordering requirement to
>   `effectiveScaleStep()`. The *requirement is still real* (`layoutRow()` reads `getScale()`), only the
>   named function is gone, so this one needs rewording rather than deleting.
>
> **Confirmed as this chapter's work (developer, 2026-07-25): "stale comments should already be mentioned as
> a thing to check for."** They are — but only for **Doxygen blocks** (see the "Cross-check existing `/** */`
> blocks against current code behavior for staleness" checkbox below). **Widen that checkbox to cover
> single-line `//` comments too**, which is where both known instances live, and work the two together rather
> than as separate passes. This case is grep-able
> (`grep -rn "effectiveScaleStep\|selectScaleStep" src/`) and needs **no grilling**, unlike the convention
> work below. Worth generalizing into the convention itself: **a refactor that deletes a function must grep
> for comments naming it**, since nothing else surfaces them — no compiler, no test.
> *(The mirrored docs are already correct: `GlobalScaleManager.md` documents the removal as history rather
> than repeating the stale claim.)*

**Needs a grilling session before any of the standard-setting/coverage work starts** (flagged by the
developer 2026-07-17, same reasoning as Chapter 4.4 — and, on a second pass, explicitly widened: "rigid
conventions together before we dive in and actually apply comments to the code"). The
plan/doc-reference rewrite below is mechanical — the 7 known hits just need rewriting regardless of what
the session decides. Everything else needs a real, deliberately-settled, codebase-wide convention first,
covering at minimum:
- **Doxygen block coverage**: which classes/methods warrant a `/** */` block at all (every public class?
  only non-obvious ones? per top-level folder?), what belongs in one per class *kind* (`Component` vs.
  `Config` vs. `Manager` vs. an engine class like `OvertoneEngine` vs. a `Tests/` class), and whether
  `docs/conventions.md`'s existing Config-only two-spot `@param` duplication rule (class + constructor,
  for CLion's Quick Documentation/parameter-info popups) extends past Config or needs a lighter variant
  elsewhere.
- **Single-line `//` comments**: when one is warranted at all versus when it shouldn't exist — `CLAUDE.md`
  already sets a baseline philosophy for this project generally ("default to no comments; only add one
  when the WHY is non-obvious — a hidden constraint, a subtle invariant, a workaround for a specific bug,
  behavior that would surprise a reader"; never explain WHAT well-named code already shows) — this
  session's job is sharpening that general house rule into concrete, checkable per-situation guidance for
  *this* codebase specifically: above a statement vs. trailing on the same line, how long is too long
  before it should become a `/** */` block instead, and — the concrete case that surfaced this whole
  question — never citing an external plan/doc path as the comment's only carrier of meaning (see the
  standalone-comment finding above).
- Record the settled outcome in `docs/conventions.md` once decided — that's the artifact the rest of this
  chapter (and every future new file) works against, not a one-off decision re-litigated per session.

- [x] Re-run the plan/doc-reference grep (`docs/plans|docs/overviews|docs/human-documentation|
  docs/plugin-vision|TODO\.txt` across `src/`) to catch anything added since this plan was written, then
  rewrite each hit so the comment is self-contained. (No grilling needed for this part — purely mechanical.)
  **Done 2026-07-26.** The narrow grep still returned exactly the 7 predicted files (no drift), but three
  developer decisions taken before starting widened the pass to **21 files**:
  - **Citations are dropped entirely, not redirected.** The considered alternative was pointing them at the
    mirrored `docs/human-documentation/` doc instead of the plan; rejected so comments can never rot into
    dead links at all. The deciding argument against keeping `docs/plans/…` paths: a finished plan is
    eventually moved to `docs_old/`, which `CLAUDE.md` forbids acting on — so those citations were already
    decaying into pointers at a forbidden file. Bare dates (`settled 2026-07-10`) are kept; they're facts.
  - **Scope widened past the plan's grep** to `conventions.md`/`lessons.md` references and to bare `§`
    section numbers / "see Known Issues" / "the plan". Rationale: the defect is *the citation being the sole
    carrier of meaning*, which is independent of how stable the cited file is. The bare-`§` and
    "see Known Issues" hits were the worst in the codebase — they don't even name the document.
  - **`Constants.h`'s `componentScaleSteps` staleness fixed early** (one of the three known stale sites)
    rather than deferred to the staleness checkbox, since that exact comment was being rewritten anyway.
    It now describes `GlobalScaleManager`'s actual snap-down behavior instead of the per-component
    starvation stepping deleted at `62b413a`. **The other two stale sites are untouched and still owed**
    (`GlobalScaleManager.h`'s 4 refs — only its citation clause was rewritten here, its body still describes
    the removed local/global composition — and `PluginEditor.cpp`'s `effectiveScaleStep()` attribution).
  - Settled outcome recorded in `docs/conventions.md` ("Code style") as two new rules — comments-are-
    standalone, and *deleting a function means grepping for comments that name it* — plus a `lessons.md`
    entry. Verified: grep returns **0 hits**; `run_screenshot_tests.py` builds clean and all **26 baselines
    pass at 0.00%**.
- [x] **Grilling session**: settle both halves of the convention above (Doxygen block coverage/content
  per class kind, including `Core/` and `OvertoneEngine` explicitly; single-line `//` comment placement
  and when one is warranted at all) and record the outcome in `docs/conventions.md`.
  **Done 2026-07-26** — 10 questions, recorded as `docs/conventions.md` → "Code comments" (a new
  top-level section; it outgrew the bullet under "Code style"), plus a "Code comments — the judgment
  half" block in `CLAUDE.md`. The ten rulings:
  1. **Three surfaces, three jobs.** `/** */` = the caller's contract; `//` in a body = why this
     implementation; `docs/human-documentation/` = design history. Chosen so they cannot overlap, since
     overlapping copies drift undetected.
  2. **Prescriptive, not permissive.** Non-contract prose is *removed* from headers — but every removed
     line must be verified present in (or moved to) the mirrored doc first. Never a bare deletion.
  3. **Coverage: every class/struct in a header**, including private nested ones; length scales with the
     contract. Settled by `OvertoneEngine::ActiveNote` — a caller-only rule would exempt precisely the
     least self-evident code in the project.
  4. **Methods: all, minus two mechanical exemptions** — one-line `return field;` accessors (122) and
     bare JUCE overrides. ~74 targets, 38 of them a `//` → `/**` conversion of prose that already exists.
  5. **`@param` on the constructor only** (reverses the Config-only two-spot rule). Evidence: the copies
     had already drifted in `MenuItemConfig.h`, and the *constructor* copy — the one the popup shows
     while you type — was the one that lost the `rowHeight`/`fixedHeight` disambiguation.
  6. **Content = six contract dimensions** (threading/RT, call-order, ownership, units, invariants,
     deliberately-not-handled), stated only when they apply. Chosen over five per-kind templates so
     Chapter 5.1's `Mix/`, `Effects/`, `Modulation/` need no new ruling.
  7. **The rewrite test** decides `//` vs `/** */`: reimplement it differently — still true → contract;
     no longer true → implementation; neither → delete.
  8. **Placement: always above**, with one exception — enumerators in an enum list keep trailing `//`.
     Carve-out settled on `ConfigKeys.h`, where 102 aligned annotations are a lookup table, not code.
  9. **No length trigger.** Meaning and location decide, never size. A 10-line `//` run is correct when
     it's implementation; a 2-line one is wrong when it's contract.
  10. **Enforcement splits.** New `scripts/check_comments.py` for the mechanical half; the judgment half
      lives in `CLAUDE.md`, explicitly noting that a clean script run is *not* evidence.
- [x] **Write `scripts/check_comments.py`** (new deliverable from the grilling — no build, no clang-tidy,
  no `claude` CLI, so it runs instantly; whole tree by default plus `--since <ref>`; exit 1 on findings).
  **Done 2026-07-26.** Also supports `--check <names>`, `--details`, `--list`, and a
  `check-comments-ignore` marker to silence a deliberate exception. **Measured baseline — this is the
  size of the remaining work:**

  | check | baseline | note |
  |---|---|---|
  | `banned-citation` | **0** | clean; would have caught the 11 the narrow grep missed |
  | `param-name-mismatch` | **0** | no drift today; catches future param renames |
  | `param-on-class` | 14 | the 14 Configs, per ruling 5 |
  | `no-block-class` | 17 | 9 in headers, 8 in `.cpp` |
  | `empty-stub` | 24 | |
  | `missing-asterisk` | 39 | prose exists but as `/*` or `//`, so no tooling sees it |
  | `trailing-outside-enum` | 71 | per ruling 8 |
  | `no-block-method` | 121 | |
  | **total** | **286** | 97 files |

  **Ruling 3 was extended while writing this**: its "58 declarations" count came from a headers-only
  grep, so `.cpp`-local classes (the unit-test classes, `FixedSizeHarness`, `CapturingUnitTestRunner`)
  had never actually been considered. Confirmed in scope — same rule everywhere; `conventions.md` updated.

  **Five parsing traps found and fixed during the build — do not re-introduce them.** Each was caught by
  hand-checking findings against the source, not by the script agreeing with itself:
  1. **Enum-depth reset fired on the line that opens the enum** (`enum Type // comment` sets pending
     state before its `{` is seen) — inflated `trailing-outside-enum` from 56 to 172.
  2. **A `;`-terminated line inside a *method body* read as a declaration.** `expect(...)`,
     `beginTest(...)` etc. produced **209** false `no-block-method` hits. The fix is requiring brace
     depth to equal the enclosing class body's depth, not merely "inside a class".
  3. **Non-greedy `/\*\*(.*?)\*/` backtracks across `*/`**, pairing one block's `@param` list with a
     later declaration's signature — `StateColorConfig.h` read as a mismatch when its two agree. Needs a
     tempered `((?:(?!\*/).)*?)`.
  4. **The mandated `//====` separator read as documentation**, so an undocumented class preceded only by
     it reported as `missing-asterisk` instead of `no-block-class`. Skip separator lines when scanning up.
  5. **`std::function<void()> onBack;` parsed as a method named `void`** — its first `(` belongs to the
     template argument. The name must be the identifier before the first paren at angle-bracket depth 0.

  `method_name()` has a 15-case check documented in the commit; re-run it after any change to that
  function, since every one of these bugs was invisible in the summary counts.
- [x] Drive the checks to zero **per top-level folder**, committing per folder. Order — `src/Core/` and
  `src/Generators/OvertoneGenerator/` (`OvertoneEngine` especially) first, per the developer's named
  priority; then `src/Graphics/`, then `src/Tests/` and the root plugin files. Each folder's pass covers,
  together rather than as separate sweeps: fill missing blocks, convert `/*` → `/**`, apply the rewrite
  test to existing `//` comments, trim non-contract prose (verify-or-move to the mirrored doc first), and
  de-duplicate `@param`.
- [x] Cross-check existing blocks and single-line comments against current code behavior for staleness —
  **folded into each folder's pass, not a separate sweep.** Both known sites are closed: `GlobalScaleManager.h`
  (×4 — rewritten as contract-only; the removed local/global composition arc was already recorded in full in
  its mirrored doc, so nothing needed relocating) and `PluginEditor.cpp` (×1 — reworded rather than deleted,
  since the ordering requirement is still real; it now states the requirement without naming the deleted
  function). Both had named `effectiveScaleStep()`/`selectScaleStep()`, deleted at `62b413a`. `Constants.h`'s
  instance was already fixed in checkbox 1.

  **Staleness the sweep also caught, beyond those two:** `ColorManager`'s enum warning named
  `loadFromString()` as the home of the colour-name map when it lives one level down in
  `applyGraphicsObject()`; `ColorManager.md` claimed a missing palette default vends *opaque black* when
  `juce::Colour`'s default constructor is `PixelARGB{0,0,0,0}`, fully transparent (so the failure draws
  nothing rather than something visibly wrong); and `TextLabelDraggableComponent::resized()` still carried
  the Projucer template comment about setting child bounds, in a body with no children.

  **Six real bugs surfaced from writing the contracts** — filed in Known issues, none fixed here, since
  every one is a behaviour change rather than a comment. The pattern in all six is the same: a claim that
  had to be verified before it could be written down turned out to be false.

---

## Chapter 4 — Constants & config centralization pass

This chapter absorbs and broadens the plan's original seed item. `ParameterConfigs.h` holds each
parameter's `ID`/`Min`/`Max`/`Default` as flat inline constants, but other per-parameter properties JUCE
lets a constructor default implicitly — `coarsePitch`'s step size is the confirmed example, currently
JUCE's own `AudioParameterFloat` default, recorded nowhere in `ParameterConfigs.h` — aren't tracked the
same way. This was surfaced investigating an unrelated report during the pitch-modulation plan (Chapter 6:
"does `SampleAccurate` retune every sample, or does it just sound that way"), where the answer hinged on
which parameters are continuous vs. stepped — information that should have been a one-line lookup, not
something needing a trace through JUCE constructor defaults. The developer separately asked for this to be
broadened into a general constants-extraction pass (anything hardcoded that belongs in `Constants.h`
instead) and a look at whether any hardcoded values inside `src/Graphics/` components/units should become
config fields instead, per the existing Config architecture (`docs/conventions.md`'s "Component and
config architecture" section already establishes the pattern this would extend, not invent).

### 4.1 — Parameter properties in `ParameterConfigs.h`

- [x] Audit every parameter in `ParameterRegistry.cpp` for properties currently relying on a JUCE
  constructor default rather than an explicit `ParameterConfigs.h` constant — step size/interval is the
  confirmed example (`coarsePitch`), but check for others too (skew factor on any future logarithmic-range
  parameter, string-vs-integer display formatting, `AudioParameterBool`'s on/off label strings).
  - [x] Produce a short table (parameter name → which properties are explicit today vs. implicit) before
    deciding the field-naming/shape for the fix below.

#### Audit result (2026-07-26) — five parameter *kinds*, not five parameters

`createParameterLayout()` builds 1029 parameters from five distinct construction sites. Every claim below
was checked against the pinned submodule (`lib/JUCE/modules/juce_audio_processors/utilities/`), not from
memory, because the whole point of the chapter is that these defaults are invisible at the call site.

Legend: **E** = explicit in `ParameterConfigs.h` · **R** = authored, but in `ParameterRegistry.cpp` ·
**J** = JUCE default, written nowhere · **—** = not authorable through the constructor used.

| property | `harmonic_N_volume` ×512 | `harmonic_N_phase` ×512 | `octave` / `semitone` / `cent` / `frequencyOffset` | `coarsePitch` |
|---|---|---|---|---|
| JUCE class | `AudioParameterFloat` (4-arg) | `AudioParameterFloat` (4-arg) | `AudioParameterInt` | `AudioParameterFloat` (**3-arg**) |
| ID | **E** `harmonicVolumeID(i)` | **E** `harmonicPhaseID(i)` | **E** | **E** |
| min / max | **R** `range0to1`, line 50 | **R** same object | **E** | **E** |
| default | **E** `harmonicVolumeDefault(i)` | **E** `harmonicPhaseDefault(i)` | **E** | **E** |
| step / interval | **R** `0.0000001f` | **R** `0.0000001f` | **—** hardwired `1.0f` | **J** `0.01f` |
| skew | **J** `1.0` (linear) | **J** `1.0` (linear) | **—** own lambdas, linear | **J** `1.0` (linear) |
| label (unit suffix) | **J** `""` | **J** `""` | **J** `""` | **J** `""` |
| category | **J** `genericParameter` | **J** | **J** | **J** |
| meta / automatable / inverted | **J** `false/true/false` | **J** | **J** | **J** |
| `stringFromValue` / `valueFromString` | **J** derived from interval | **J** | **J** `String(v)` / `getIntValue()` | **J** derived from interval |
| `versionHint` | **J** `0` | **J** `0` | **J** `0` | **J** `0` |

**Six things the table is hiding, in descending order of how much they should change the fix:**

1. **The interval is not cosmetic — it quantizes the stored value.**
   `RangedAudioParameter::convertFrom0to1()` (`juce_RangedAudioParameter.cpp:54`) wraps its result in
   `range.snapToLegalValue()`, and `AudioParameterFloat::setValue()` calls that inherited overload — *not*
   `NormalisableRange::convertFrom0to1()`, which does no snapping. So `coarsePitch` is silently quantized
   to **0.01 semitone** by a number nobody in this project wrote. This is the confirmed case, and it is
   worse than "an untracked property": it is an untracked property with audible reach.
2. **`AudioParameterInt`'s step is not authorable at all**, so a `octaveStep`-style constant for the four
   Int parameters would be a *lie*, not a centralization. `AudioParameterInt`'s constructor
   (`juce_AudioParameterInt.cpp:38`) builds its own `NormalisableRange` with `interval = 1.0f` and a
   round-to-int snap lambda, ignoring anything a caller might want. **Recommendation: do not add step
   constants for `octave`/`semitone`/`cent`/`frequencyOffset`** — record the structural `1` as prose in
   the header instead, so the next reader does not go looking for the missing constant.
3. **The interval also drives two derived behaviours**, which is why leaving it implicit costs more than
   one property: `RangedAudioParameter::getNumSteps()` returns `(max-min)/interval + 1` whenever the
   interval is non-zero (so the *host* is currently told `coarsePitch` has 9601 discrete steps), and
   `AudioParameterFloat`'s constructor derives its default `stringFromValueFunction`'s decimal-place count
   from the interval when no formatter is supplied.
4. **A coincidence that reads as a design, and is not one.** `coarsePitch`'s UI field
   (`ConfigKeys::TuningTextLabelDraggable_CoarsePitch`) prints 2 decimals via
   `TextLabelDraggableConfig::getDecimalPlaces()`, and JUCE's implicit interval happens to be `0.01` —
   also 2 decimals. They agree today by accident: `TextLabelDraggableComponent::paint()` reads the config,
   the parameter reads JUCE's default, and neither knows the other exists. Changing either one alone makes
   the displayed value stop matching the stored one. Making the interval explicit is what turns this from
   luck into a stated relationship.
5. **`harmonic_*`'s min/max are not in `ParameterConfigs.h` at all** — they live in the shared
   `range0to1` local at `ParameterRegistry.cpp:50`. This is the same defect class 4.1 exists to close, on
   the properties the file *already* claims to own, affecting 1024 of the 1029 parameters. Arguably a
   bigger miss than the step question that seeded the chapter, and it was invisible because the file's
   header prose promises "every parameter's ID, range and default, in one place."
6. **`versionHint = 0` everywhere is latent, not a bug.** `AudioProcessor::validateParameter()` only
   asserts on it under `#if JucePlugin_Build_AU`, and this project's `FORMATS` line is `VST3 Standalone`.
   It becomes real the day an AU build is added *and* a parameter is added after release. Worth a line in
   the header, not a constant.

**Not applicable today:** there is no `AudioParameterBool` and no `AudioParameterChoice` in the layout, so
the on/off label strings named in the checkbox above have nothing to attach to yet. No parameter uses a
non-linear range either, so skew is uniformly JUCE's `1.0` — the "future logarithmic parameter" the
checkbox anticipates does not exist, and inventing a `*Skew` constant for a linear parameter would be the
same defect as inventing a step constant for an Int one.

- [x] Decide the field-naming convention for the new properties (e.g. `coarsePitchStep` alongside
  `coarsePitchMin`/`coarsePitchMax`/`coarsePitchDefault`) — follow the existing flat-inline-constant style,
  not a new struct/grouping mechanism.

#### Naming decision (settled 2026-07-26)

Now recorded as a binding convention in `docs/conventions.md` → "General engineering conventions"; the
full rationale and both rejected suffixes live there, not here. The operative summary:

- **Suffix is `Step`.** `Interval` was rejected because *interval* already means a pitch distance in this
  domain, and `coarsePitch` is measured in semitones. `StepSize` was rejected on length.
- **Declaration order becomes `ID, Min, Max, Step, Default`** — the first three mirror
  `NormalisableRange`'s constructor arguments. Costs one moved line per parameter.
- **`harmonicVolume*` and `harmonicPhase*` get separate constants**, not one shared `0..1` set.
- **No step constants for the four `AudioParameterInt` parameters** — header prose instead, since JUCE
  hardwires their interval and a constant nobody can honour invites a change that silently does nothing.

**Scope decision, confirmed by the developer 2026-07-26:** the harmonic min/max rescue from
`ParameterRegistry.cpp:50`'s `range0to1` is **in 4.1**, not deferred to 4.2. Same defect class, same file,
and one null-test run covers both changes — and it is what finally makes `ParameterConfigs.h`'s own header
promise ("every parameter's ID, range and default, in one place") true.

Concretely, seven new constants: `coarsePitchStep`, plus `harmonicVolumeMin`/`Max`/`Step` and
`harmonicPhaseMin`/`Max`/`Step`.

- [x] Add the new constants to `ParameterConfigs.h` and wire `ParameterRegistry.cpp`'s construction sites
  to read them explicitly.
  - [x] `coarsePitch` must move off the 3-arg `AudioParameterFloat` constructor — that is the one
    injecting the invisible `0.01f` — onto the 4-arg one taking an explicit `NormalisableRange`.
    Behaviour-preserving **only** because `coarsePitchStep` is exactly `0.01f`, which is what makes the
    null test below a real check rather than a formality.
  - [x] Split the shared `range0to1` local into `volumeRange` and `phaseRange`.
  - [x] Add the header prose stating that the four Int parameters' step of 1 is structural and not
    authorable, so no constant is missing.
- [x] **Verify**: `python scripts/run_null_tests.py tests/audio/overtone_tests.json --details` — **all
  three** baselines still bit-identical (this is a refactor of where a value comes from, not a change to
  any value itself). *(The checkbox previously said "both" — the fixture has three cases, not two.)*

**Done 2026-07-26.** Seven constants added, both files wired, mirrored docs updated in the same pass.

- **Verification, all green:** null tests 3/3 at RMS diff `0.000000` with every window peak at
  `0.000000`; screenshots 26/26 at 0.00%; `check_comments.py` still TOTAL 0 across 97 files.
- **The null test earns its keep here.** Case #2 is "C4, non-default tuning (octave/semitone/cent/
  coarsePitch/frequencyOffset all active)", so `coarsePitch` is genuinely exercised rather than sitting
  at its default while the suite goes green for unrelated reasons. Had `coarsePitchStep` been anything
  but exactly `0.01f`, that case would have moved.
- **Placement in the file:** the harmonic Min/Max/Step constants sit between each family's ID function
  and its Default function, so every family reads `ID, Min, Max, Step, Default` in the settled order
  even though ID and Default are functions there while Min/Max/Step are constants.
- **`coarsePitch`'s step/decimal-places invariant is now stated at the declaration**, since it is a
  caller-facing constraint nothing enforces: the tuning field's two decimal places come from
  `TextLabelDraggableConfig::getDecimalPlaces()` and know nothing about `coarsePitchStep`.

### 4.2 — General `Constants.h` extraction pass

- [x] Grep `src/` for numeric/string literals that look like magic numbers or repeated hardcoded values
  not yet in `Constants.h` or `ParameterConfigs.h`, per `docs/conventions.md`'s existing "one source of
  truth for shared limits/constants" rule.

#### Audit result (2026-07-26) — and the chapter is smaller than expected

`src/Core/` is **clean**: `GlobalScaleManager`, `PresetSerializer`, `UserSettingsManager`,
`JsonFileLoader` and `ColorManager`/`FontManager` contain no uncentralized numeric literals at all. The
findings cluster in three places instead — the root plugin files, `OvertoneEngine`, and `Constants.h`
itself. The Graphics/Unit values are **not** re-listed here; they are already enumerated in the Status
block's handoff table and belong to 4.3.

**A. Belongs in `Constants.h` — clear-cut**

| site | value | note |
|---|---|---|
| `PluginProcessor.h:89` | `maxNotes = 32` | the known drift — see the conflict below, it is worse than "not centralized" |
| `OvertoneEngine.cpp:56-57` | `12`, `12.0` | semitones per octave, twice in two adjacent lines. `plugin-vision.md` §8 locks **12-TET** as a cross-cutting system, so this constant is going to be read from more places, not fewer |
| `OvertoneEngine.cpp:56` | `100.0` | cents per semitone |
| `OvertoneEngine.cpp:173`, `.h:239` | `std::array<float, 5>` | "there are 5 tuning parameters", in two places plus a five-element initializer list. Adding a sixth tuning parameter silently requires all three to change together |

**B. ⚠ `maxNotes` is a documented contradiction, not just a misplaced value**

`plugin-vision.md:395` locks it: *"user-selectable 1–32 voices. **LOCKED.** … The 32 ceiling is a
`Constants.h` value (§16)"*. The code comment sitting on the field asserts the opposite as a design
decision — *"Hardcoded here rather than being a shared constant or a user setting, so it is neither
configurable nor visible to anything that might want to display it."* Both cannot be right. **Moving the
value therefore means rewriting that comment, not just cutting and pasting the number** — and the comment
is the kind that gets trusted, since it reads as deliberate rather than accidental.

Mechanically the move is safe: `maxNotes` has exactly one consumer, `PluginProcessor.cpp:96` passing it
to `OvertoneEngine::prepareToPlay()`, which does `activeNotes.assign(maxNotes, ActiveNote{})`. Naming
needs a ruling though — the vision says *voices*, the engine says *notes* (`ActiveNote`, `noteOn()`).

**C. Not centralization — deletion and repair. Two dead named values, one of them shadowed by a literal**

- **`Constants::draggableTextLabelSensitivity` has zero readers.** Every other entry in the file is read
  2–24 times; this one is read **0** times. `TextLabelDraggableComponent` gets its sensitivity from
  `config.getSensitivity()` instead, so the constant was superseded by the config field and never
  removed. This is the chapter's own warning arriving from the opposite direction: *a value living in a
  central file is not evidence it belongs there.*
- **`PluginEditor::headerHeight = 28` is never read**, while `resized()` writes the literal `28` in
  **five** places — the `removeFromTop(28)` tab row and the four tab panels' `setBounds(0, 28, …)`. The
  single source of truth already exists and is being ignored in favour of the literal it was created to
  replace. Worse, the tab row's height and the panels' Y offset are the *same* quantity, so the five
  literals were free to drift into an overlap or a gap.
- ~~**`PanelComponentTests.cpp:39` duplicates `PanelComponent::lowerOffset` as a bare `3`**, with a comment
  already admitting it. The real fix is an accessor on `PanelComponent`, which is a source change driven
  by a test — worth naming as such rather than filing under "magic number".~~
  **✅ RESOLVED 2026-08-07** by the box-model rollout, and by a better route than the accessor predicted
  here: `lowerOffset` became the `Panel_Padding` `EdgeConfig` key, so the test reads *the same key the
  panel reads* rather than reading a getter that returns a private field. No accessor was needed. Worth
  noting the prediction was right about the shape of the fix (a source change driven by a test) and wrong
  about its form — centralizing the value removed the need for the accessor entirely.

**D. Genuinely ambiguous — needs a ruling before anything moves**

- **`"PARAMETERS"`, the APVTS state-tree ID**, hardcoded twice (`ParameterRegistry.cpp:17` and `:22`, the
  two constructors). It is load-bearing for serialization, not cosmetic. `Constants.h` or
  `ParameterConfigs.h`?
- **`PluginEditor`'s tab row** — `removeFromTop(28)`, four × `removeFromLeft(80)`, three ×
  `removeFromLeft(2)`, `tabrow.reduce(0, 1)`. Repeated and clearly layout, but `PluginEditor` has **no
  config**, so 4.3's "move it into the component's `*Config`" answer has nothing to move it into.
- **`modulatorDividerPercentage = 0.6f`** (`PluginEditor.h:62`) — already named and genuinely used, so it
  is only a question of whether the editor's proportions should be live-editable at all.
- **`44100.0`** in three places with **two different meanings**: `OvertoneEngine.h:248`'s pre-
  `prepareToPlay` fallback, and `NullTestRunner`'s fixture default (`.cpp:53`, `.h:122`). Sharing one
  constant across an engine fallback and a test default would couple two unrelated things.
- **`"Addictive"` / `"settings.json"`** (`PluginEditor.cpp:21-22`) — single-use today, but the plugin's
  own name is the sort of string a preset folder will want next.

**E. 4.3's, not 4.2's** — `OvertoneComponent.cpp:51`'s `(getHeight() / 5) * 3` split, plus everything in
the Status handoff table. Listed only so a later pass can see they were seen and routed, not missed.
- [x] Centralize whatever's found; note anything genuinely ambiguous (is this a `Constants.h`-level
  engine limit, or a `ParameterConfigs.h`-level per-parameter property, or a Graphics config field per
  4.3 below?) as its own line rather than guessing which bucket it belongs in.

**Done 2026-07-26.** Verified green: screenshots 26/26 at 0.00%, null tests 3/3 bit-identical,
`check_comments.py` TOTAL 0.

**Rulings taken from the developer, 2026-07-26:**
- `maxNotes` → **`Constants::maxVoices`**, taking `plugin-vision.md`'s vocabulary over the engine's. The
  engine's `prepareToPlay(…, int maxNotes)` parameter keeps its own name, matching `ActiveNote`/`noteOn()`.
- `"PARAMETERS"` → **`ParameterConfigs::parameterTreeID`**, as parameter-system vocabulary.
- `PluginEditor`'s tab row → **`Constants.h` now**, rather than deferring to 4.3.

**Landed in `Constants.h`:** `headerHeight`, `tabButtonWidth`, `tabButtonGap`,
`modulatorDividerPercentage`, `maxVoices`, `semitonesPerOctave`, `centsPerSemitone`.
**Landed in `ParameterConfigs.h`:** `parameterTreeID`, `tuningParameterCount`.
**Deleted:** `Constants::draggableTextLabelSensitivity`.

**The file gained an admission criterion, which it did not have before.** `Constants.h`'s header now
states that widget-level tuning values belong on a component's config, and that this file is for facts
that are the same everywhere. Without it there was no principled answer to "does this earn a place here",
which is how a dead widget constant survived in it.

**⚠ The editor-chrome constants are a stated exception, not a precedent.** Layout values belong on a
config everywhere else in this codebase. They are in `Constants.h` only because `PluginEditor` is not a
`BaseComponent` and resolves no config, so 4.3's answer had nothing to move them into. **Recorded in
`Constants.md` as "revisit if the editor ever gains a config"** — do not cite this as grounds for putting
other layout values there.

**`headerHeight` was worse than "an unread member".** The tab row's height and the four tab panels' Y
offset are the *same* quantity, expressed as five independent literals. They could have drifted into an
overlap or a gap with nothing to catch it — the constant makes that impossible, which is the actual win.

**`maxNotes`'s comment asserted the opposite of the locked decision**, so the move meant rewriting the
reasoning rather than relocating a number. Half the drift remains open and is recorded in
`PluginProcessor.md`: §7 requires voice count to be user-selectable 1–32 with a default of 8, and
`maxVoices` is still both the ceiling and the fixed pool size. **That is now a `Constants.h` value to
build on, which was the point.**

**Deliberately not centralized, each for a stated reason:**
- **`44100.0`** — three sites, but two unrelated meanings (the engine's pre-`prepareToPlay` fallback vs.
  `NullTestRunner`'s fixture default). One constant would couple an engine detail to a test default.
- **`"Addictive"` / `"settings.json"`** — single-use today. Revisit when the preset system needs the
  plugin name too.
- **The tab row's two one-off `1`s and the modulator divider's `2`s** — each appears once in its own
  meaning. Extraction for its own sake is the defect this chapter warns about.
- **`OvertoneComponent.cpp:51`'s `(getHeight() / 5) * 3`** — routed to 4.3, it has a config.

**Deferred, not done:** `PanelComponentTests.cpp:39`'s duplicate of the private `PanelComponent::
lowerOffset`. The fix is an accessor on `PanelComponent` — a source change driven by a test, and a
Graphics change — so it belongs with 4.3's pass rather than here.

### 4.3 — Config-extraction audit

> **⚠ SCOPE WIDENED 2026-07-25** (from the Generators history grill, Q7). This section was titled "Graphics
> config-extraction audit" and scoped to `src/Graphics/Components/` + `src/Graphics/Units/`. That scoping is
> exactly how the problem below got missed once already, so it is deliberately broadened here.
>
> **What the folder-scoped version misses.** `HarmonicEditor` — the codebase's densest Unit — **has no
> config at all**: no `HarmonicEditorConfig`, no `ConfigKeys::` constructor argument, ten authored values in
> a private `Layout` struct instead. Every other Unit (`TuningComponent`, `PresetBrowserComponent`) takes a
> config key. The cause was **geography, not judgement**: `HarmonicEditor` was extracted 2026-06-25, days
> before the config system existed (`c4901a0`, `a7d2200`), and every conversion pass afterwards was scoped to
> `Graphics/` — which it had just left. A `Graphics/`-scoped audit would miss it a second time. The developer
> confirmed it as an oversight and asked explicitly that "we should prevent chapter 4 from not catching it
> again."
>
> **Why nobody noticed for a month, and why that generalizes.** A missing config has **no symptom today** —
> the console / live-UI-editing system (`plugin-vision.md` §14) is unbuilt, so nothing exercises configs at
> runtime. **Config coverage therefore cannot be validated by use; it has to be checked structurally.**
> `HarmonicEditor` is unlikely to be the only gap.

- [x] **Audit config *coverage* first, then config *contents*.** Enumerate every `BaseComponent` subclass
  (and sibling-base class) **across all of `src/`, not just `src/Graphics/`**, and check each one actually
  resolves a config. Anything constructed without a `ConfigKeys::` key is a coverage gap, not a
  hardcoded-value gap, and needs a config created before its values can go anywhere.

#### Coverage audit result (2026-07-26)

Twenty classes in the hierarchy: 16 concrete components and 4 base classes, across `src/Graphics/` **and**
`src/Generators/`. The registry itself is clean — **14 `ConfigKeys` enums ↔ 14 `ConfigFactory` getters ↔
13 config classes plus `StateColorConfig`**, a 1:1 match with no orphan in either direction.

> **Counts as of the audit, 2026-07-26. `HarmonicEditorConfig` has since been added**, so the registry is
> now 15 ↔ 15 ↔ 14 + `StateColorConfig`, and the "resolves none" row below is empty.

| state | count | which |
|---|---|---|
| resolves **its own** config | 13 | `HeaderComponent`, `PanelComponent`, `TextLabelStaticComponent`, `ButtonIcon`, `ButtonText`, `MenuDropdown`, `MenuItem`, `TextLabelDraggable`, `BoxSliderHorizontal`, `BoxSliderVertical`, `ViewportHorizontal`, `PresetBrowser`, `TuningComponent` |
| **borrows** a base class's config | 2 | `OvertoneComponent`, `TuningPanelComponent` — both `ConfigKeys::PanelType` → `PanelConfig` |
| resolves **none** | 1 | **`HarmonicEditor`** — confirmed, as predicted |
| base classes, correctly none | 4 | `BaseComponent` (abstract), `BaseViewportComponent` (defaulted ctor, subclass holds the key), and the two interactive bases which *do* take a key |

**⚠ The checkbox asks a binary question and the answer has three states.** "Does it resolve a config?" is
satisfied by `OvertoneComponent` and `TuningPanelComponent` — they take a `ConfigKeys::PanelType` and get
a `PanelConfig`, because they inherit from `PanelComponent`. But that is the *panel's* config, describing
the frame they draw as panels; **neither has a config that can hold its own interior layout.** A
coverage audit that only checks for a `ConfigKeys::` argument passes both and misses this.

This is not hypothetical for one of them:
- **`OvertoneComponent::resized()` has `(bounds.getHeight() / 5) * 3`** — the vertical split between the
  editor row and whatever sits below. There is nowhere to put it: `PanelConfig` is shared by every panel
  in the plugin, so adding a `topRowRatio` there would attach an `OvertoneComponent`-specific number to
  `WaveformDisplayPanel`, `OutputSectionPanel` and every other panel. **Needs a ruling** — see below.
- **`TuningPanelComponent` is latent, not actual.** Its `resized()` reads `getFixedHeight()` off the
  child's config and hardcodes nothing, so it has no orphaned value *today*. It is listed because the
  structural gap is identical and the next value added to it will have nowhere to go.

**`PluginEditor` is the same gap outside this checkbox's scope.** It is a `juce::AudioProcessorEditor`,
not a `BaseComponent`, so it is not in the enumeration — but it resolves no config of its own, which is
exactly why 4.2 had to park its chrome constants in `Constants.h` and record that as an exception.

**✅ Ruled 2026-07-26 — and the answer was not one of the three options this section had listed.** The
question was framed as "own config vs. grow the inherited config vs. stay hardcoded", assuming a config
was owed either way. The developer rejected the premise: **a config is awarded, not automatic.**
`TuningPanelComponent` gets none (structural util panel), `OvertoneComponent` gets its own (a generator's
main surface). See "The awarding rule" under the `HarmonicEditorConfig` sub-checkbox below, and
`docs/conventions.md` for the binding form. Growing `PanelConfig` was never taken up — it would attach an
`OvertoneComponent`-specific ratio to every panel in the plugin.
  - [x] Named candidate, already confirmed: **create `HarmonicEditorConfig`** + its `ConfigKeys` entry and
    `ConfigFactory` wiring, and convert `HarmonicEditor`'s constructor to take a key like every other Unit.
    **DONE 2026-07-26**, together with the six-field block below — a config class with no fields has
    nothing to hold, so the two checkboxes were one commit. Four decisions the plan had left open were
    put to the developer first and are recorded under "Decisions taken while executing" in Status.

##### The awarding rule (settled by the developer 2026-07-26) — apply it during this step

The coverage audit's three-state finding forced the question "does *every* component need a config?", and
the answer is **no**. Now a binding convention in `docs/conventions.md` → "Component and config
architecture"; the operative summary:

> **A config is awarded, not automatic. Only components that actually require live editing get one.**

**The developer's reasoning, in their framing:** giving every component a config "makes the whole thing
too busy", and it would keep "any future system from being bloated with config parameters that will never
be edited". The criterion is *will a user ever want to edit this component's appearance live?* — not
*is this a component?* **Rejected alternative:** a config for every component. That is the
locally-simplest rule (no per-component judgement, perfect uniformity), and it loses because the
uniformity is paid for by every future editing surface forever, not once at implementation time.

**The two rulings that came with it:**

| component | config? | why |
|---|---|---|
| `TuningPanelComponent` | **no** | a default panel whose whole job is grouping two real unit components; nobody styles it independently of the panel it already is |
| `OvertoneComponent` | **yes** | a generator's main surface — its interior proportions are exactly what live editing is for |
| `HarmonicEditor` | **yes** | already confirmed; the densest Unit in the codebase |

**Consequence for a component with no config: values are lifted, not left.** They become named
`inline`/`constexpr` constants **in that component's own header** — not bare literals in `resized()`, and
not promoted to `Constants.h`, which is for facts shared across the plugin. **Verified 2026-07-26:**
`TuningPanelComponent` has exactly one production instantiation (`OvertoneComponent.cpp:20`; the other
references are the screenshot harness and its unit tests), so its own header is an appropriate home. Note
it has **no hardcoded values today** — its `resized()` reads `getFixedHeight()` off the child's config —
so this is the rule for its next value, not outstanding work.

- [x] **Open sub-decision — RULED 2026-07-26: the child key.** The developer's words: *"hold the panel
  key as a child key (which I believe is the standard throughout the project)"* — and it is.
  `OvertoneConfig` holds a `ConfigKeys::PanelType`, and `OvertoneComponent(ConfigKeys::OvertoneType key,
  registry)` passes `config.getPanelKey()` up to `PanelComponent`. **Rejected: two constructor
  arguments** — more direct, but it breaks the project-wide "one key plus per-instance content"
  construction shape and pushes a decision onto every call site that belongs in the config.
  - **The wrinkle worth recording: this is the child-key pattern pointed at a *base class*, not at
    composed children.** `TuningConfig` holds four keys for widgets its component *builds*; this holds
    one key for the config its component *inherits*. Identical mechanism, opposite direction — and
    "child key" reads as composition, so the inheritance case is easy to miss. Now in
    `docs/conventions.md` → "Hierarchy — child configs via keys".
  - **Implementation note that cost a compile to notice:** the base class is constructed before any
    member, so the base-initializer has to do its own `ConfigFactory` lookup rather than reading the
    derived class's `config` reference — that member does not exist yet. Two lookups of the same entry.
  - [x] `OvertoneComponent::resized()`'s `(bounds.getHeight() / 5) * 3` is now its first field — the
    orphaned value the coverage audit found.
    - **Stored as a numerator/denominator pair, not one float ratio, deliberately.** `(h / 5) * 3`,
      `h * 3 / 5` and `static_cast<int>(h * 0.6f)` disagree by up to a pixel under integer truncation.
      Divide-then-multiply is the form the layout was authored and eyeballed against, so it is preserved
      exactly. **This mattered more than usual because `OvertoneComponent` has no screenshot baseline** —
      nothing would have caught a one-pixel drift. Whether the truncation is worth keeping is a real
      question, just not one a relocation should answer silently; a candidate for Chapter 6.
- [x] **`PluginEditor` gets no config — RULED 2026-07-26** ("not for now"). It stays the one component
  the awarding rule cannot resolve, because the blocker is structural rather than about deserving one:
  it is a `juce::AudioProcessorEditor`, not a `BaseComponent`, so there is no established path for it to
  resolve a config at all. Its chrome values stay in `Constants.h` as the stated exception. **Revisit
  when the live-editing system is designed** — that is what would make the gap actually cost something.
- [x] Audit source (`paint()`/`resized()`/layout methods primarily) for hardcoded style/layout values that
  should instead be config fields, following the existing `ConfigFactory`/`*Config` pattern rather than
  ad-hoc constructor arguments or in-file magic numbers. **Same widened scope** — include
  `src/Generators/` and the root plugin files, not only `src/Graphics/`. **DONE 2026-07-26 — see
  "Extraction audit result" below.**
  - **Not every value graduates** *(a standing rule, deliberately not a checkbox — it governs how each
    other item is judged rather than being work of its own).* The developer's rule: "some of these params might stay as hard coded
    values **not to be edited via the live UI editing system later**." So the per-value criterion is
    *should this be live-editable?* — decided value by value, not folder by folder. (Third appearance of the
    same "deserves it" filter that governs which configs exist at all and which controls earn permanent
    screen space.) For `HarmonicEditor::Layout` specifically, an **unconfirmed** starting proposal: the
    style/geometry values (`controlBarHeight`, `controlGap`, `contentPadding`, `labelHeight`,
    `textWidthThreshold`, `defaultSliderWidth`) look like config material, while the interaction values
    (`snapAmount`, `minZoom`/`maxZoom`) are tied to the slope model's behavior and may belong with the
    component — this was **not** ruled on, so treat it as a proposal to put to the developer, not a plan.
    - **✅ Fully ruled 2026-07-26 — see "Zoom, slope & snap controls" below.** Every interaction value
      named above graduates to a config field: `minZoom`/`maxZoom`/`defaultSliderWidth` **and**
      `snapAmount`. The proposal above guessed the opposite for all three of them. Nothing in
      `HarmonicEditor::Layout` is left unruled except `harmonicTextScale`, which stays disowned.

#### Zoom, slope & snap controls (ruled 2026-07-26)

Requested directly by the developer: min/max/default for the zoom slider, **default only** for slope,
`snapAmount` into the config alongside them, and a double-click reset for slope to match zoom's. This is
the first ruling on 4.3's "not every value graduates" filter, and it reverses that section's tentative
guess that the interaction values should stay with the component — all of them graduate.

**Why slope gets no min/max, stated properly.** The developer's framing was that slope is "so tight to
behavior a min and max doesn't make sense", and the code backs that harder than the phrasing suggests:
`0..1` is not a *range choice* for slope, it is the **definition of the transform**.
`calculateSlopedSliderValue()` interpolates on a `slopeAmount` documented as 0..1, and the midpoint snap
fires only at slope *exactly* `1.0`. A configurable slope max would silently break the snap and put the
transform outside its own defined domain. So slope's `0.0`/`1.0` are structurally fixed in exactly the
way `AudioParameterInt`'s step is, and fall under the same settled rule: **prose, not a constant.**

**What the audit found that the request did not anticipate:**

- **Zoom already has all three values** — `minZoom = 5`, `maxZoom = 40`, `defaultSliderWidth = 15`. So
  this is a *rename-and-relocate*, not an invention. Nothing about the UI's behaviour should change.
- **`defaultSliderWidth` is misnamed for its actual job.** It is read in exactly two places, both the
  zoom slider (`HarmonicEditor.cpp:207-208` — initial value and double-click reset). Layout uses the live
  `harmonicSliderWidth` member instead, never this. It names the *effect* (a column width) rather than
  the *control*, which is why it doesn't read as the third member of the `minZoom`/`maxZoom` family
  despite being exactly that.
- **`minZoom`/`maxZoom` are ordered opposite to the convention settled in 4.1** (`<name><Property>`, so
  `coarsePitchMin` not `minCoarsePitch`). Aligning them is why the rename is worth doing at all rather
  than just moving the existing names across.
- **Slope has no double-click reset**, unlike zoom — **now ruled in, 2026-07-26.** The developer's
  reasoning: if zoom resets to its default on double-click, slope should behave the same way, and the
  reset target is simply the default already being named, so **no separate constant for it**. This
  mirrors zoom, which likewise passes one value to both `setValue()` and `setDoubleClickReturnValue()`.
  - **This is a deliberate behaviour change inside an otherwise behaviour-preserving chapter** — call it
    out in the commit message rather than letting it ride along with the rename.
  - Not a no-op like zoom's: slope's `onValueChange` rewrites all 512 harmonic sliders' display values
    and their own double-click targets. A double-click reset fires that lambda exactly as a drag to 0.0
    would, so the cascade is correct and needs no special handling — worth stating because "reset a
    slider" reads like a cheap operation and here it is not.

**Field names**, following 4.1's settled `<name><Property>` convention and its `Min, Max, Step, Default`
ordering:

| field | from | notes |
|---|---|---|
| `zoomMin` | `layout.minZoom` (5) | reordered to match the convention |
| `zoomMax` | `layout.maxZoom` (40) | reordered to match the convention |
| `zoomDefault` | `layout.defaultSliderWidth` (15) | renamed into the zoom family |
| `slopeDefault` | bare `0.0`, `HarmonicEditor.cpp:222` | first time this value is named at all |
| `slopeStep` | bare `0.01`, `HarmonicEditor.cpp:221` | see below |
| `snapAmount` | `HarmonicEditor::snapAmount` (0.03f) | already named; moves as-is, no rename needed |

**`snapAmount`'s home, settled 2026-07-26: `HarmonicEditorConfig`, not `ParameterConfigs.h`.** The
rejected option had a real case — `harmonicVolumeDefault()`'s doc comment in `ParameterConfigs.h` already
describes the snap ("the 'standard series' the harmonic editor's slope control blends toward and that its
0.5 snap position snaps to"), so the tolerance would have sat beside the series that defines it. It lost
because `snapAmount` is a **mouse-interaction tolerance**, not a property of any parameter: no host sees
it, no preset stores it, and `ParameterConfigs.h`'s own header promises "every parameter's ID, range and
default". Keeping it with the other four interaction values also means one file to look in when tuning
how the editor *feels*.

**The snap target `0.5f` stays hardcoded, with prose.** It is a bare literal in three places
(`HarmonicEditor.cpp:155`, `287`, `299`, all as `raw > (0.5f - snapAmount) && raw < (0.5f + snapAmount)`),
so the snap is really two values and only the tolerance was ever named. But `0.5` is **structural**: at
slope exactly 1.0 the sliders display values *relative* to the standard series, so the midpoint means
"zero deviation from it". Any other target would snap to a position that means nothing. Third application
of the same rule as slope's `0..1` and the Int parameters' step — **a value the algorithm fixes gets
prose, not a field.**

**Steps, decided 2026-07-26 — slope's only.** Zoom's `1.0` stays hardcoded with prose: a zoom value *is*
a column width in whole pixels, and `harmonicSliderWidth` is an `int` that the `onValueChange` lambda
populates via `static_cast<int>`, so a fractional step cannot survive the cast. A `zoomStep` field would
be the "constant nobody can honour" defect verbatim. Slope's `0.01` is a genuine resolution choice — 100
steps across the transform — and earns a field.

- [x] Add all six fields — `zoomMin`/`zoomMax`/`zoomDefault`, `slopeDefault`/`slopeStep`, `snapAmount` —
  to `HarmonicEditorConfig` (which the coverage checkbox above creates), and retire `minZoom`/`maxZoom`/
  `defaultSliderWidth` from `Layout` plus `snapAmount` from its own `static inline constexpr`.
  **Declared in `Min, Max, Step, Default` order** per 4.1's settled convention, so `slopeStep` precedes
  `slopeDefault` — the table above lists them the other way round and 4.1's rule wins.
- [x] Replace `HarmonicEditor.cpp:206-208` and `221-222`'s literals with the config reads, and the three
  `snapAmount` reads at lines `155`/`287`/`299`.
  - [x] Note that `calculateSlopedSliderValue()`/`calculateInverseSlopedSliderValue()` (lines 287/299)
    are **`static`**, so they cannot reach an instance's config the way the rest of the class can.
    **Resolved: both gained a `float snapAmount` parameter**, ahead of `snapToHalf`. The developer chose
    this over making them non-static members (which would have needed no call-site change, since every
    one already has a `this` in scope) because staying static keeps them pure, which is what the header
    already advertises as the reason the listener lambda can call them. Four call sites updated.
- [x] Add `slopeSlider->setDoubleClickReturnValue(true, <slopeDefault>)` next to its `setValue()`,
  mirroring zoom's pairing at lines 207-208.
- [x] Add header prose for the three values that deliberately get no field: slope's `0..1` domain, zoom's
  integer step, and the snap target `0.5f`, each saying *why* no constant exists so the next reader stops
  looking for one. **Written into `HarmonicEditorConfig.h`'s class doc** — a reader wondering why there is
  no `zoomStep` is looking at the config, not at `createControls()` — with one-line `//` notes at the
  three consuming sites in the `.cpp`.
- [x] **Verify**: `python scripts/run_screenshot_tests.py --details` — the rename-and-relocate half has no
  intended visual change, so every baseline must stay at 0.00%. **26/26 at 0.00%.** Also `check_comments.py`
  at 0 (98 files) and `Addictive_Tests.exe unittest` clean apart from the known-red `Cordic` suite, with
  the new `ConfigFactory / HarmonicEditorConfig` round-trip case passing.
  - [x] **The manual half — VERIFIED by the developer 2026-07-26: "Slope resets correctly on double
    click."** Screenshots could not cover it (the runner captures idle state and never synthesizes a
    double-click), so this was the one step in Chapter 4 that needed a human at the plugin.
  - [x] **Do not extract `harmonicTextScale = 0.561f`.** It is disowned and slated for replacement, not
    centralization — see 6.1(b). Honoured: it is the only value left in `Layout` besides the five
    geometry ones.
- [x] For each candidate found, move it into its component's existing `*Config` class (new field, not a
  new config) unless it's shared across many configs, in which case flag it against
  `docs/conventions.md`'s "Standardized behavioral config fields" note (already tracking `textHeight`-style
  fields as a similar future-unification candidate) rather than doing an ad-hoc fix independently.
  **DONE 2026-07-26 in six commits.** The checkbox's own either/or turned out to be the right split, but
  it under-described the second branch: the "shared across many configs" case was not just *flagged*, it
  was **executed as its own standardization pass per concept** — which is the part that needed the
  developer's ruling, since the checkbox as written implies flagging and moving on.
  **Broken out per the rulings above — one commit each:**
  - [x] **A1 — `textHeight` on four configs. DONE 2026-07-26.** `ButtonTextConfig`, `ButtonIconConfig`,
    `MenuDropdownConfig`, `TextLabelDraggableConfig` each gained `int textHeight` directly after `font`,
    matching `MenuItemConfig`'s ordering; all four `paint()` methods read it. Values are the literals
    that were already there (`14`×3, `18` for the draggable), so **26/26 screenshots stayed at 0.00%**.
    `MenuDropdownConfig` got its **own** field rather than reading the rows' — trigger and rows are
    co-located and share colour keys, but their text sizes are independent authorial choices.
    - **`HeaderConfig` was deliberately left out of the mechanical pass**, and this is the finding worth
      keeping: the other four were *missing* a field, but `HeaderConfig` *had* `textHeight` while
      `HeaderComponent::paint()` sized the title font from `getHeaderHeight()`, leaving the field to
      drive only the `drawText()` box. **A field cannot fix that one**, so it was put to the developer
      instead of guessed at.
  - [x] **A1b — `HeaderConfig::textHeight` → `textHeightRatio`. DONE 2026-07-26.** The developer's ruling
    picked **neither** of the two options the question was framed around ("font follows `textHeight`" vs
    "font follows `getHeaderHeight()`, rename the field"): the field becomes a **ratio**, where `1` keeps
    the existing derived calculation and other values scale it, so `0.5` is 50% size.

    > **The general rule this establishes, now in `conventions.md`: when a component's font is derived
    > from a dimension its config already owns, the authored value is the *fraction*, not the pixel
    > count.** That keeps the two proportional instead of needing them kept in sync by hand — and it is
    > why a header could never have joined the pixel-`textHeight` family no matter how the field was
    > written.

    It carries a **different name on purpose.** "Standardized behavioral config fields" is about one
    concept keeping one name *and one meaning*, so a ratio sharing the name `textHeight` with four pixel
    fields would break exactly the standard it appears to join. Same-name-same-semantics cuts both ways.

    Authored at `1.0f`, so rendering is unchanged — **26/26 at 0.00%**, including the `drawText()` box
    growing from `11` to `20`, which turns out to be invisible under `topLeft` justification with no
    wrapping. The old `11` was never doing visible work.
  - [x] **A2 — `outlineWidth` on four configs. DONE 2026-07-26.** `BoxSliderVerticalConfig`,
    `BoxSliderHorizontalConfig`, `PanelConfig`, `TextLabelDraggableConfig` each gained a `float
    outlineWidth`, matching the four that already had it — same name, type and getter shape, all
    authored at `1.0f`. **26/26 at 0.00%.** Consumers needing an `int` cast at the call site (following
    `MenuDropdownComponent`'s existing precedent) rather than the field's type varying per config.
    - **The box sliders justified the whole exercise**: each read the value **twice** — once as the box
      stroke, once as the value fill's inset — so as two bare `1`s they were two independent numbers that
      merely happened to agree. Both now read one local from one field.
    - `PanelConfig`'s is **unused when `outlineMainKey` resolves to `Transparent`**, since `paint()`
      skips the border entirely. Documented rather than special-cased.
    - Note for 4.4: `HarmonicEditor.cpp`'s `.reduced(1)` still duplicates `PanelComponent`'s outline
      width across a file boundary — but it now has a **source of truth to point at**, which it did not
      before. That makes it a cheaper fix than when 4.4 was scoped.
  - [x] **A3 — `Constants::ctrlFineDragRatio`. DONE 2026-07-26.** Replaces the `4` at
    `TextLabelDraggableComponent.cpp` (divides) and both box sliders (multiply). **26/26 at 0.00%** —
    though note screenshots prove only that nothing *else* broke: the runner never holds Ctrl, so the
    ratio's actual effect is unexercised by any test. It is a pure literal-for-constant swap at three
    sites, which is why that was judged acceptable rather than needing a manual check.
    - **The multiply/divide split is preserved and documented at the constant**, because it looks like
      a bug otherwise: the two families' sensitivity units are inverted (box sliders store pixels per
      full range, so multiplying slows the drag; `TextLabelDraggableComponent` stores value per pixel,
      so dividing does). Both mean "four times finer".
    - Both box-slider configs' `@param dragSensitivity` prose updated to name the constant instead of
      saying "4x", so the two cannot drift.
  - [x] **B1 — `ViewportHorizontalConfig::scrollAmount`. DONE 2026-07-26.** Its first field that is not a
    fixed size.
    - **This reversed a documented deferral, which is worth being explicit about.** The mirrored docs
      recorded `scrollAmount` as *deliberately* left in the component pending a unified
      accessibility/input-device pass, on the argument that the several small input hardcodes across
      `Components/` should be consolidated as one set of behavioural rules rather than fixed one file at
      a time. **That argument still stands for everything else it covered** — what changed is narrower:
      the extraction sweep's question was only *where the value lives*, and moving it decides nothing
      about what wheel behaviour should be. The remap logic is untouched and still deferred.
  - **B2 — DROPPED 2026-07-26** *(not a checkbox: dropped items are not pending work).* The developer's
    ruling: `TuningComponent`'s ratio variables "can for now stay where they are." The
    `middleRatio`/`widthDivideRatio` duplication question therefore stays open rather than being
    answered — nothing was frozen into a config either way.
    **Confirmed independently by 4.4 (2026-08-07):** the box-model criterion reached the same conclusion
    from a different direction — a ratio says how a thing *divides*, which is structure, not spacing —
    so `middleRatio` stayed local while every real distance around it converted. `widthDivideRatio` was
    renamed `descriptorRatio` during the `resized()` rebuild, which also answers the duplication
    question by making the two names say what they each split.
  - [x] **B3 — `PresetBrowserConfig::gap`. DONE 2026-07-26**, replacing the `constexpr` local in
    `PresetBrowserComponent::resized()`. `2` in both entries.
  - [x] **C — `PluginEditor`'s four literals named in `Constants.h`. DONE 2026-07-26**, as
    `generatorOffsetX`/`OffsetY`/`WidthReduction`/`HeightReduction`. This was the last set of bare
    literals in `resized()`.
    - **The asymmetry is preserved verbatim and called out at the constants**: the generator is offset
      `5`/`25` from the top-left yet gives up `100`/`150` of the panel's size, so the space left on its
      right and bottom is much the larger share. **Naming a value is not endorsing it** — this is exactly
      the kind of thing Chapter 6 should revisit.
    - `PluginEditor` remains structurally the **same gap `HarmonicEditor` had**, one level up, and the
      one instance the awarding rule cannot resolve: the blocker is that it is a `juce::AudioProcessorEditor`
      rather than a `BaseComponent`, not whether it deserves a config. Naming these deliberately does
      **not** settle that question.
  - [x] **Verify each**: `python scripts/run_screenshot_tests.py --details` stayed at **26/26 0.00%** for
    every one of A1, A1b, A2, A3, B1, B3 and C — each is a relocation with no intended visual change, so
    any diff would have been a bug in the move.
  - **Not doing: B4** (`HeaderComponent`'s bar drawing) and **B5** (`OvertoneComponent`'s row split,
    blocked on `OvertoneConfig`). See the rulings above.

#### Extraction audit result (2026-07-26)

Every `paint()`/`resized()`/layout method under `src/Graphics/Components/`, `src/Graphics/Units/`,
`src/Generators/` and the root plugin files, read against what its config actually offers. **Every one of
the 2026-07-17 candidates below still exists** (their line numbers have all shifted — Chapter 3's comment
pass moved them), and the sweep added **three findings that list missed**, marked ⭑ below.

**The single most useful thing this audit produced is that the candidates do not all belong to 4.3.**
They fall into four groups, and only group B is "move it into its component's existing `*Config`" — the
thing the next checkbox describes. Groups A and C need a different answer.

##### Group A — one concept, many configs. Do **not** fix these ad hoc.

These are the case the next checkbox already carves out: "shared across many configs → flag against
`docs/conventions.md`'s *Standardized behavioral config fields* note rather than doing an ad-hoc fix
independently." All three want the same field added to several configs at once, so fixing them one file
at a time is what *creates* the inconsistency the note exists to close.

| # | concept | hardcoded at | configs that already have the field | configs missing it |
|---|---|---|---|---|
| A1 | **text height** | `ButtonTextComponent.cpp:39` (`14.0f`), `ButtonIconComponent.cpp:39` (`14.0f`), `MenuDropdownComponent.cpp:219` (`14.0f`), `TextLabelDraggableComponent.cpp:86` (`18.0f`) | `MenuItemConfig`, `TextLabelStaticConfig`, `HeaderConfig` | `ButtonTextConfig`, `ButtonIconConfig`, `MenuDropdownConfig`, `TextLabelDraggableConfig` |
| A2 | **outline width** | `BoxSliderVerticalComponent.cpp:72`+`76`, `BoxSliderHorizontalComponent.cpp:70`+`74`, `PanelComponent.cpp:51`, `TextLabelDraggableComponent.cpp:95` — all bare `1` | `ButtonTextConfig`, `ButtonIconConfig`, `MenuDropdownConfig`, `MenuItemConfig` | `BoxSliderVerticalConfig`, `BoxSliderHorizontalConfig`, `PanelConfig`, `TextLabelDraggableConfig` |
| A3 ⭑ | **the Ctrl fine-drag ratio** | `TextLabelDraggableComponent.cpp:59` (`/ 4.0f`), `BoxSliderVerticalComponent.cpp:52` (`* 4`), `BoxSliderHorizontalComponent.cpp:50` (`* 4`) | none | all three |

- **A1 is already named in `conventions.md`** as "the next concrete candidate" for standardization, so
  this audit is confirming a known gap rather than finding a new one. One extra wrinkle the note does not
  mention: **`HeaderComponent` drives its font size from `getHeaderHeight()` (the strip height) at
  `.cpp:59`/`:62`, while its `getTextHeight()` field is used only to size the text *rectangle* at `:94`.**
  So `HeaderConfig` is in the "has the field" column but does not use it for the font — it is a fourth
  inconsistency, not a reference implementation.
- **A2's two reads per slider are the same value used twice** — `drawRect(bounds, 1)` and then
  `.reduced(1)` to keep the fill inside that outline. Whatever field this becomes has to serve both, or
  the fill and the outline can disagree. This is also the cross-file case 4.4 was created for:
  `HarmonicEditor.cpp`'s `.reduced(1)` duplicates `PanelComponent`'s outline width with no link between
  them.
- **A3 ⭑ is new.** The direction differs by design — `TextLabelDraggableComponent` *divides* because its
  sensitivity is value-per-pixel, the two sliders *multiply* because theirs is pixels-per-range — but the
  `4` is one plugin-wide interaction feel, and `docs/conventions.md` already has a "Ctrl → finer control"
  entry it belongs to. Three sites, three configs, and **no** config has the field. Because it is a
  plugin-wide feel rather than a per-widget style, `Constants.h` may be the better home than four config
  fields; that is a decision, not a conclusion.

##### Group B — one config, component-local. This is what the next checkbox is actually for.

| # | site | values | config to receive them |
|---|---|---|---|
| B1 | `ViewportHorizontalComponent.cpp:33` | `scrollAmount = 150.0f` | `ViewportHorizontalConfig` — **would be its first real field**; it carries nothing but fixed size today |
| B2 | `TuningComponent.cpp:70-72`, `:92`, `:112` | `middleRatio=0.6f`, `gap=3`, `middleGap=10`, `widthDivideRatio=0.6f`, `totalGapHeight=5*gap` | `TuningConfig` |
| B3 | `PresetBrowserComponent.cpp:62` | `gap = 2` | `PresetBrowserConfig` |
| B4 | `HeaderComponent.cpp` — the decorative-bar subsystem | `barrierX`'s `+5` (`:68`), rule/edge thickness `2` (`:75-77`), `rightReservedWidth()`'s `+2` ⭑ (`:126-129`), and all of `drawHeaderBars()` (`:138-160`: alphas `0.3f`/`0.05f`/`0.4f`/`0.15f`, loop count `5`, the `height/6.0f` divisor, `lineThickness=1.0f`, the opacity formula `0.25f + 0.15f*sin(i*0.8f)`, glow width `3.0f`) plus `drawHeaderBarsFloating()`'s `i % 4` (`:171`) | `HeaderConfig` |
| B5 | `OvertoneComponent.cpp:51` | `(bounds.getHeight() / 5) * 3` | **blocked** — needs `OvertoneConfig`, which is the still-unruled sub-decision above |

- **B2's `widthDivideRatio` is a near-duplicate of `middleRatio`** — both `0.6f`, different methods. Worth
  deciding whether they are genuinely one value before either becomes a field, because making them two
  fields freezes a coincidence into the config.
- **B4 is much larger than the rest of group B put together** and is a styling *recipe*, not a handful of
  numbers — the opacity formula in particular is code, not a value. It is the one candidate that plausibly
  deserves its own pass rather than being folded in here.

##### Group C — nothing to move it into. Same gap as `HarmonicEditor` was, one level up.

`PluginEditor` resolves no config (it is a `juce::AudioProcessorEditor`, not a `BaseComponent`), which is
why 4.2 had to park its chrome constants in `Constants.h` as a stated exception. The audit found the
exception is doing less work than 4.2 assumed — **four bare literals survive in one statement**:

```cpp
// PluginEditor.cpp:176 -- ⭑ not on the 2026-07-17 list
testGenerator->setBounds(5, 25, generatePanel->getBounds().getWidth() - 100,
                                generatePanel->getBounds().getHeight() - 150);
```

Plus `tabrow.reduce(0, 1)` (`:150`), `bounds.removeFromBottom(1)` (`:165`), and the `+2`/`-2` pair around
`modulatorBoundryY` (`:178`). **This is the worst single site the audit found** — an unnamed inset and an
unnamed margin for the generator panel, with no config and no constant. It is out of scope for a checkbox
titled "move it into its component's existing `*Config`", because there is no config.

##### ✅ Rulings on the audit (developer, 2026-07-26)

1. **Group A happens now, in 4.3 — one commit per family.** Rejected: deferring to 4.4 or a dedicated
   standardization pass. So `textHeight` goes onto `ButtonTextConfig`/`ButtonIconConfig`/
   `MenuDropdownConfig`/`TextLabelDraggableConfig`, `outlineWidth` onto `BoxSliderVerticalConfig`/
   `BoxSliderHorizontalConfig`/`PanelConfig`/`TextLabelDraggableConfig`, and the Ctrl ratio into
   `Constants.h` — each as its own commit, not one sweep.
2. **B4 is dropped — `HeaderComponent`'s bar drawing stays hardcoded.** The developer's reasoning, in
   their words: *"I don't want the actual variables used in drawing the header bar because I am not
   satisfied with the current design, some future pass will improve the code, for that reason we leave
   the HeaderComponent header drawing stuff hardcoded for now."*

   > **This is the `harmonicTextScale` case again, and the rule it makes explicit is worth keeping:
   > a disowned design does not get centralized, it gets replaced.** Extracting values out of a
   > mechanism you intend to rewrite spends effort on preserving it, and worse, promotes them into a
   > config that then advertises them as tuneable. **Centralization presumes the design is settled.**
   > Third instance of the same "deserves it" filter — after which configs exist at all, and which
   > values graduate.

   Scope of the drop: all of `HeaderComponent`'s drawing values — `paint()`'s `barrierX + 5` and the
   `2`-thick rules, plus both `drawHeaderBars*()` bodies. **`rightReservedWidth()`'s `+2` (`:126-129`)
   is left unresolved** rather than assumed in or out: it is button *layout* spacing, not bar drawing,
   so the ruling does not obviously reach it. Ask before touching it.
3. **Group C: name `PluginEditor.cpp:176`'s four literals in `Constants.h`**, joining the editor-chrome
   constants 4.2 already parked there for exactly this reason — that exception was documented as
   covering PluginEditor's chrome, and this makes it actually cover it. Rejected: giving `PluginEditor`
   its own config (a real design question about how a non-`BaseComponent` resolves one — bigger than
   4.3), and leaving them as-is. Names still to be settled when the commit is written.
4. **The Ctrl fine-drag ratio goes in `Constants.h`, not on three configs.** It is one plugin-wide
   interaction feel, and `conventions.md` already carries "Ctrl → finer control" as a global convention;
   `Constants.h`'s own admission criterion is "facts that are the same everywhere." Rejected: a field per
   config — consistent with `dragSensitivity` being per-config, but it would be three fields always
   holding the same number, which by the awarding rule is a live-editing knob nobody will move.

##### Group D — verified correctly hardcoded, no action

- `MenuItemComponent.cpp:34`'s `- 0.5f` — a half-pixel offset landing the divider on the pixel grid.
- `BoxSliderVerticalComponent.cpp:23`'s `setRange(0.0, 1.0, 0.0000001)` — the normalised parameter domain,
  plus a resolution deliberately fine enough to survive the slope transform (the 2025 quantization bug).
- `TuningPanelComponent` — **still has no hardcoded values at all**, as the coverage audit found; its
  `resized()` reads `getFixedHeight()` off its child. Re-verified 2026-07-26. Per the awarding rule it
  gets no config, so its *next* value goes in its own header.
- `HarmonicEditor::Layout`'s five remaining geometry values — deliberately left unruled by the previous
  step, not overlooked here.

---

**Candidates found during an initial pass (2026-07-17) — superseded by the audit above, which re-verified
every entry and corrected its line numbers. Kept because the developer still needs to decide which of
these are actually worth centralizing vs. left as-is:**

- **Repeated `14.0f` font-size literal**, hardcoded instead of read from a config `textHeight` field —
  `ButtonTextComponent.cpp:37`, `ButtonIconComponent.cpp:37`, `MenuDropdownComponent.cpp:202` — while
  `MenuItemComponent.cpp:37` already does this correctly via `config.getTextHeight()`, showing the field
  belongs on the others too.
- **Repeated outline-width literal `1`**, instead of `config.getOutlineWidth()` (already the pattern on
  `ButtonTextComponent`/`ButtonIconComponent`/`MenuDropdownComponent`) — `BoxSliderVerticalComponent.cpp:
  67,71`, `BoxSliderHorizontalComponent.cpp:65,69`, `PanelComponent.cpp:51`,
  `TextLabelDraggableComponent.cpp:78`.
- **`TextLabelDraggableComponent.cpp:72`'s hardcoded `font.withHeight(18.0f)`** — the direct cause of
  Chapter 6.2's clipping bug below; `TextLabelDraggableConfig` has no text-height field at all today.
- **`ViewportHorizontalComponent.cpp:31`'s `scrollAmount = 150.0f`** — a local literal where sibling
  sliders use `config.getDragSensitivity()` for the equivalent concept.
- **`HeaderComponent.cpp`'s whole decorative-bar sub-system has no config backing** — `barrierX`'s
  hardcoded `+5` gap (line 68), outline thickness `2` (lines 73-75), and `drawHeaderBars()`'s entire
  styling recipe (lines 141-154: loop count `5`, alpha values `0.3f/0.05f/0.4f/0.15f`, the opacity formula,
  a `height/6.0f` divisor, edge-glow width `3.0f`) and `drawHeaderBarsFloating()`'s spacing/thickness
  (line 163) — a large, self-contained candidate on its own, probably worth its own dedicated pass rather
  than folding in with the smaller one-line fixes above.
- **`TuningComponent.cpp`'s layout ratios/gaps** — `middleRatio`/`gap`/`middleGap` (lines 65-67),
  `widthDivideRatio` (line 84, a near-duplicate of `middleRatio`), `totalGapHeight = 5 * gap` (line 104) —
  all local `constexpr`s in `resized()` despite the constructor already resolving a `TuningConfig`. Same
  file as Chapter 6.2's bugs below, so likely worth doing together.
- **`PresetBrowserComponent.cpp:59`'s `gap = 2`** — same pattern, config resolved in the constructor but
  spacing hardcoded in `resized()`.

### 4.4 — `EdgeConfig`: a keyed per-edge box-model system (SCOPED 2026-07-26 via grilling)

**Scoped in a grilling session on 2026-07-26.** The original 2026-07-17 framing is preserved at the end
of this section as "Original framing (superseded)", because two of its three motivating sites were closed
by 4.3 and the conclusion it pointed at turned out to be the wrong unit of work.

#### Why the original framing no longer holds

4.4 was justified by three hardcoded-spacing sites. 4.3 closed two of them: `HarmonicEditor.cpp`'s
`.reduced(1)` now duplicates a `PanelConfig::outlineWidth` field that *exists* (so it is a "read the
field you already have" fix, not a padding motivator), and `PresetBrowserConfig::gap` is already a config
field. Only `TuningComponent`'s local `gap` remained uncentralized.

The exploration that reframed the section found the real problem is not the field, it is the **reader**:

- **`BaseComponent::layoutRow()` has exactly one production caller** — `OvertoneComponent.cpp:67`. The
  other fourteen `resized()` implementations set bounds by hand.
- **`fixedWidth`/`fixedHeight` — the universal-field precedent 4.4 wanted to copy — is itself mostly dead
  weight.** It sits on all fifteen configs but is genuinely read only for `OvertoneComponent`'s four
  children. `HeaderConfig.h:47` says so outright: *"currently unconsumed by any header call… nothing is
  laid out through `layoutRow()` yet."*

So adding a universal `padding` field today would reproduce that exactly — a field on fifteen configs
with one real reader. **The simplification the developer wanted is a layout-mechanism adoption, not a
config-field addition.** The field is the cheap half.

#### Rejected alternatives, and why

| option | what it was | why it lost |
|---|---|---|
| **(a-now)** | universal field + convert all 14 `resized()` in one chapter | Honest scope is a fourteen-file diff with a screenshot re-approve each; too large to review, violates the plan's own "favor smaller commits" rule |
| **(b)** | vocabulary convention + targeted fields, no `layoutRow` adoption | Fails the developer's own acceptance test: *"go with (a) if and only if it means we can simplify some of the other spacing concepts."* Under (b) nothing gets simplified — the numbers get tidier names and stay per-file |
| **(c)** | drop 4.4, declare 4.3 to have absorbed it | `TuningComponent`'s `gap` and the `removeFromLeft(gap)` chains stay; the graphics layer stays the per-file mess the developer described |
| **preset spacing palette** | `ConfigKeys::SpacingType` with shared named roles (`WidgetGap`, `PanelInset`) | Explicitly rejected by the developer. Keys are named after their **owner**, not an abstract role — the same convention `StateColorType` already uses (`HeaderButton_Background`) |
| **`SpacingConfig` / `InsetConfig` / `PaddingConfig`** | spacing-flavoured class name | Re-narrows a type the developer wants generic; would be a lie the first time it holds a per-edge `borderWidth` |
| **base-plus-map storage** (`StateColorConfig`'s shape) | one mandatory value + optional per-edge overrides | No fallback semantics to preserve, unlike colour states. Four resolved ints is simpler and lossless |

**Chosen: (a-staged).** Settle the field shape and the generic reader now, convert the two components
that already have a spacing concept as the proof, then convert the rest once that proof passes.

#### The box model — the developer's own framing

Applied against the component's **current** bounds every pass, never baked in at construction (this is
`isResizable()` — true iff both axes flex — applied to insets):

```
component's internally-tracked width & height
  → subtract margin        (outside the border)
  → draw the border
  → subtract padding       (inside the border)
  → draw the component's internals
```

**These two names were transposed in the developer's first description** (padding outside, margin
inside) and corrected during the session — the stated goal was always to follow the standard, and the
inversion was a misremembering, not a deliberate divergence. Recording it here because the corrected
order is the one that matters and a future session must not "restore" the original: **margin is outside
the border, padding is inside**, matching CSS and matching `juce::FlexItem::withMargin()`, which insets
an item from its siblings. The three-band model is otherwise identical to CSS's.

The reason this mattered enough to correct: the vocabulary is going onto every config and into
`docs/conventions.md`, and a convention that fights universal muscle memory gets misapplied silently —
no compiler and no test catches an inset put in the wrong band.

#### `EdgeConfig` — the type

A **generic per-edge numeric value type**, deliberately *not* named for spacing so that a future per-edge
`borderWidth` can reuse it without the name fighting it. Lives in `Graphics/Configs/Shared/` beside
`StateColorConfig`, which is the other shared (non-component-owned) config.

Constructor arities, following CSS shorthand:

| args | meaning |
|---|---|
| 0 (or the key left `std::nullopt`) | no inset at all |
| 1 | `all` — same value on all four edges |
| 2 | **horizontal, then vertical** |
| 4 | top, right, bottom, left |

**The 2-arg order is a deliberate divergence from CSS**, which is vertical-then-horizontal. JUCE's own
width-then-height convention (`juce::Rectangle(x, y, w, h)`, and this codebase's own
`fixedWidth`/`fixedHeight` ordering) wins over CSS here — internal consistency beats external
familiarity, since every other pair in this codebase reads horizontal first. Document it as an explicit,
reasoned deviation; it is exactly the kind of thing a CSS reflex gets wrong.

`all`/`x`/`y` are **constructor arities, not stored members** — resolved in the constructor. Storage is
four ints; getters are `getTop()`, `getRight()`, `getBottom()`, `getLeft()` only.

#### Keying

Keyed, exactly like `StateColorConfig`: one `ConfigKeys::EdgeType` enum, one `ConfigFactory` map named
`EdgeConfig` per the rule-3 naming convention, resolved via `getEdgeConfig()`. Keys are named
`<Owner>_<Role>` — `PresetBrowserButtonIcon_Margin`, `TuningTextLabelDraggable_Padding` — and
`ConfigKeys.h` rules 7–9 (when two owners may share one key) apply unchanged.

Component configs gain **two** parameters, both optional: `marginKey` and `paddingKey`, each
`std::optional<ConfigKeys::EdgeType>` defaulting to `std::nullopt` (= no inset).

#### Two derived rules

1. **Margins add, never collapse.** FlexBox adds adjacent margins and hand-written
   `removeFromLeft(margin)` chains add them too, so collapsing would need special-casing in both.
   **Consequence for conversion:** `PresetBrowser`'s current single 3px `gap` between two adjacent
   children becomes 3 on *one* side only, not 3 on each — authored values change during conversion, so
   screenshots will move and each needs a deliberate re-approve rather than a 0.00% pass.
   **⚠ Flagged by the developer for further discussion** — agreed provisionally, but they want to
   re-examine it before it becomes binding, on the grounds that they may not yet be reading the
   consequence correctly. Do not treat as settled.
2. **Edges scale with the global step**, like fixed sizes already do. A raw pixel inset would not survive
   a resize, and the developer's stated concern is that the interface *near* those edges is exactly what
   would look wrong if they didn't scale.

#### `textHeight` becomes a maximum (supersedes 6.2's fix)

`TextLabelDraggableComponent::paint()` currently does `font.withHeight((float) config.getTextHeight())`
then `drawText(..., getLocalBounds(), centred)`. The font is sized from **neither** the box's width nor
its height — it is a flat authored constant, which is why it renders taller than its own box. (The
developer's suspicion was that it was width-derived; the code shows it is derived from nothing, which
makes the case for this system stronger, not weaker.)

The developer's ruling: **convert the config entry to a *max* size**, with the component computing the
actual display size from the post-margin, post-padding width *and* height constraints. This makes the box
self-consistent at any size and **supersedes 6.2's simpler "add a flat `textHeight` field" fix** — 4.4
must land before 6.2 is revisited, not after.

#### What 4.4 still does *not* fix

6.1's Zoom/Slope label truncation is a **width-allocation** problem (a fixed proportional fraction of the
control bar's width with no measured-text floor). Insets don't create room in a box that is already too
small; that needs its own measured-text-based minimum width regardless.

#### Implementation sequence

The developer's ordering: prove the system on the simpler of the two live components before committing
the other, and convert a component's **children** before rebuilding the component's own layout — the
children carry the margins that replace the parent's hand-computed gaps.

**Foundation**
- [x] Write `EdgeConfig` in `Graphics/Configs/Shared/EdgeConfig.h` — four stored ints, four constructor
  arities (0/1/2/4, horizontal-then-vertical on 2), four getters. No fallback/resolve logic.
  *(Done 2026-07-30, `82702eb`. The 1-arg constructor is `explicit`, matching `StateColorConfig`'s,
  so a bare `int` can never silently become an `EdgeConfig`; the 2- and 4-arg forms are not, matching
  `OvertoneConfig`. Members default to `0` so the default constructor is `= default`. Nothing includes
  the header yet, so it is not compiled by anything until the `ConfigFactory` family lands — no build
  verification is owed for this step, and none was run.)*
- [x] Add `ConfigKeys::EdgeType` to `ConfigKeys.h`, alphabetically placed, and extend the file's own
  header rules to cover `<Owner>_<Role>` edge keys.
  *(Done 2026-07-30. Placed between `ButtonTextType` and `HeaderType`, set off with a separator and a
  doc comment mirroring `StateColorType`'s treatment as the other cross-cutting `Shared/` enum. **Seeded
  with Proof 1's two keys** — `PresetBrowserButtonIcon_Margin`, `PresetBrowserMenuDropdown_Margin` —
  rather than left empty, decided with the developer: an empty enum would have left the checkbox-5 helper
  test able to cover only the `std::nullopt` path, since no key value would be constructible. Proof 1 now
  authors their **values**, not their names. **Rule 10** added to the `ConfigKeys.h` comment and verbatim
  to `docs/conventions.md`; it folds in the rejected `WidgetGap`/`PanelInset` palette so that decision
  outlives this plan.)*
  *Found while doing this: `docs/conventions.md`, `ConfigKeys.md` and `Configs/_module.md` all claimed the
  rules were mirrored verbatim above `ConfigFactory.cpp`'s first `emplace()` too. **That copy has never
  existed** — the .cpp carries only rule 1's ordering half. All three corrected; lesson recorded.*
- [x] Add the sixteenth `ConfigFactory` family: `getEdgeConfig()` + its `EdgeConfig` map.
  *(Done 2026-07-30. **Compiles**, and a developer interaction pass raised no exceptions — the first
  build any of 4.4's three files had been through. It is
  the **seventeenth** family, not the sixteenth — the plan was written before 4.3's `OvertoneConfig`
  landed as the sixteenth. Placed alphabetically between `ButtonText` and `Header`, matching where
  `EdgeType` sits in `ConfigKeys.h`; `StateColorConfig`-last remains the one pre-existing exception,
  now stated in `ConfigFactory.h`'s own comment rather than left implicit.*
  *The map is **deliberately unpopulated** — authoring the two keys' values is answering derived rule 1,
  which is still the developer's to settle. `getEdgeConfig()` throws for both keys until Proof 1, which
  is the standard unpopulated-key contract, and is noted in `ConfigFactory.cpp` next to the constructor
  comment so it does not read as an oversight.*
  *Stale counts corrected while here: `ConfigFactory.cpp` said "fourteen parallel families" and
  `ConfigFactory.md` said "14 times over / 42 separate lines"; both now say seventeen/51.*
  ***Owed, not done:** `ConfigFactoryTests.cpp` has a round-trip test per family, and every previous
  family addition added one in the same commit. `EdgeConfig`'s cannot follow that pattern yet — the
  test fetches an existing entry, flips a field and restores it, which needs a populated key, and there
  is no `erase` on the factory to undo a test-injected one. Fold it into Proof 1, when the keys get real
  values.)*
- [x] Add the inset helper to `BaseComponent` — resolves margin/padding against **current** bounds,
  applies the global step, and is callable from any hand-written `resized()`/`paint()`, not only from
  `layoutRow()`. `layoutRow()` becomes one caller among many, not the owner.
  *(Done 2026-07-30. Two virtuals `getMarginKey()`/`getPaddingKey()` returning
  `std::optional<ConfigKeys::EdgeType>` and defaulting to `std::nullopt`, forwarded by concrete
  components exactly the way `getFixedWidth()` already is — so `BaseComponent` resolves keys without
  ever holding a config. Two public readers, `getBorderBounds()` (bounds − margin, where the border is
  drawn) and `getContentBounds()` (− padding, where internals go), sharing one private `removeEdges()`.*
  ***The scaling condition is the real finding of this step.*** *The step is applied iff
  `!isTransformed()`, NOT iff the component has a fixed axis. A component `layoutRow()` gave a fixed
  axis carries `AffineTransform::scale(step)`, which already cascades to everything painted inside it —
  scaling the edges too would **square the step**. Verified in the pinned submodule that
  `setTransform(identity)` **resets** JUCE's stored transform to null rather than storing an identity,
  so `layoutRow()` clearing a step of 1.0 correctly reports as untransformed. `layoutRow()` is also
  confirmed as the only `setTransform()` call site in `src/`, so reading `isTransformed()` and
  re-deriving the fixed-axis branch agree today — reading it is what keeps this correct if that stops
  being true.*
  *Insets clamp to an empty rectangle rather than asserting: outgrowing the box is a layout outcome at a
  low step, not a programming error. Verified: builds clean, **26/26 screenshots 0.00%** (a fresh
  pre-Proof-1 baseline, and the helpers are inert so any movement would have been a bug), unit suite
  unchanged at the known-red 14 Cordic failures and nothing else.*
  ***Not done here, deliberately:*** *`layoutRow()` is not yet wired to apply a child's margin via
  `juce::FlexItem::withMargin()`. Doing so would change `OvertoneComponent`'s layout — the one
  production `layoutRow()` caller — which is a visual change needing a deliberate re-approve, i.e.
  Proof territory. The checkbox's "one caller among many, not the owner" is satisfied by where the
  helper lives, not by rewiring `layoutRow` now.*
- [x] Unit-test the helper and `EdgeConfig`'s arities (mirrors `BaseComponentLayoutRowTests`' style).
  *(Done 2026-07-30. `src/Tests/UnitTests/BaseComponentInsetTests.cpp`, 12 cases, all passing; suite
  total still 14 failures, all Cordic. Four arity cases (the 2-arg horizontal-then-vertical one is the
  point), four composition cases, and three scaling cases. The pair that matters is
  **untransformed-scales vs transformed-does-not** — getting it backwards squares the step, and only at
  non-1.0 scales, which idle screenshots at the reference size would never surface.*
  *A third scaling case asserts a **JUCE** behaviour on purpose: that `setTransform(identity)` reports
  as untransformed. That is the assumption `removeEdges()` branches on, so if a JUCE update ever
  changed it, every edge on a component `layoutRow()` had cleared back to 1.0 would silently stop
  scaling. This test is the guard for that.*
  *⚠ The file **populates its two keys without restoring them**, unlike `ConfigFactoryTests`' save/
  flip/restore — there is no prior value to restore and no `erase` on the factory. Safe today because
  nothing reads the keys and `unittest`/`screenshot` are separate process invocations. **Switch this
  file to save/restore as part of Proof 1**, once those keys have authored values.)*

**Proof 1 — `PresetBrowserComponent`** (the simpler of the two)
- [x] Give its children (`ButtonIconConfig`, `MenuDropdownConfig`) their margin keys, reproducing the
  current 3px `gap` as child margins.
  *(Done 2026-07-30. **The gap was 2px, not 3** — the plan's figure was wrong, checked against
  `ConfigFactory` before converting, so the odd-number problem the design feared never arose. Only
  `marginKey` was added to each config, not the `paddingKey` the design section describes — nothing
  reads a padding here, and a field with no reader is precisely what 4.4's scoping set out to avoid.
  It lands on a config when a component actually reads one.)*
  ***Final value `EdgeConfig(3, 0)`, chosen by the developer** — a deliberately roomier look than the
  browser had before, not a reproduction of it: 4px between every button and the dropdown, 2px inset at
  the row's outer ends. An earlier claim in these notes that `EdgeConfig(1, 0)` "reproduces today's 2px
  spacing exactly" was **wrong** and has been corrected here and in `conventions.md` — see the bleed
  finding on the next checkbox.*
- [x] Rebuild `PresetBrowserComponent::resized()` on the new system, replacing the
  `removeFromLeft(gap)`/`removeFromRight(gap)` chain.
  *(Done. `resized()` now has **no spacing arithmetic at all** — three slots laid end to end, gaps
  falling out of adjacent margins meeting. That was the developer's stated acceptance test for the
  whole design, so this is where it paid for itself.)*
  ***Two things the conversion surfaced that the design missed:*** *(1) **`fillAll()` is incompatible
  with a margin** — it floods the margin band and silently defeats the model; both components now use
  `g.fillRect(getBorderBounds())`, and it is written into `conventions.md` because nothing detects it.
  (2) **A parent needs the margin's size, not just the inset box** — a margin sits inside the child's
  bounds, so a slot of exactly the intended size shrinks the child instead of spacing it.
  `BaseComponent` gained `getTotalMarginWidth()`/`getTotalMarginHeight()`. `MenuDropdownComponent::
  updateListBounds()` also had to move onto the border box, or the opened list would sit wider and
  lower than the trigger the user clicked.*
- [x] Remove `PresetBrowserConfig::gap` once nothing reads it (4.2's "count readers, don't just judge
  placement" lesson applies — 4.3 left exactly this kind of residue before).
  *(Done — field, getter, ctor parameter, both factory entries and the `ConfigFactoryTests` round-trip
  all updated. It had existed for four days; its mirrored doc now records why the concept moved one
  level down to the children rather than being deleted as a mistake.)*
- [x] Verify screenshots. Expect movement, not 0.00% — re-approve deliberately, per derived rule 1.
  *(Done 2026-07-30. 8 of 26 moved and were re-approved after the developer viewed them:
  `ButtonIconComponent`, `MenuDropdownComponent`, both `PresetBrowserComponent` keys, both headers and
  the two panels containing them. **26/26 pass at 0.00% again**, unit suite unchanged at its 14 Cordic
  failures. `ConfigFactoryTests` gained its `EdgeConfig` round-trip — checkbox 3's debt, payable now
  that the keys have values — and `BaseComponentInsetTests` switched to save/restore.)*
  ***THE FINDING OF THIS SECTION — an outline eats into the margin.*** *JUCE strokes centred on the
  path, so half of `drawRoundedRectangle`'s width bleeds back outward from the border box into the
  margin on each side. **`visible gap = (2 × authored edge) − outlineWidth`.** At the browser's `2.0f`
  outline: an authored `1` renders adjacent widgets **touching**, `2` reproduces a 2px gap, `3` gives
  4px. Not anticipated by the design session at all. Author against the visible number, and re-derive
  it per component whenever `outlineWidth` differs. Recorded in `conventions.md`, `EdgeConfig.md` and
  `lessons.md`; the formula sits in a comment beside the `ConfigFactory.cpp` call.*
  ***Process warning that cost most of an hour:*** *`run_screenshot_tests.py` only writes the
  `*.new.png` files when **`--details`** is passed. Without it the pass/fail percentages are current
  but the images on disk are stale from an earlier run — which produced three rounds of confident,
  entirely wrong analysis that the box model was broken. Pass `--details` whenever the render is going
  to be inspected, and prefer a throwaway `juce::UnitTest` logging real bounds over inferring layout
  from pixels. In `lessons.md`.*

**✅ CLOSED — make an authored edge mean the real per-side inset (requested 2026-07-30, resolved
2026-08-07 as a no-op)**

Requested by the developer immediately after seeing the bleed finding above, and it was slotted before
Proof 2. Their words, verbatim, because the exact intent needed confirming before anything was built:

> *"the next step should be converting the margin & padding system to make it so that if 2 or 1
> parameters are provided, those also map equally to the side, so whatever the parameter is, say 3
> pixels gets taken of each side exactly."*

**The answer was the second reading: this is about the 1- and 2-argument shorthands expanding equally
per side, which is already how `EdgeConfig` works.** Nothing to build. The outline bleed stays an
**authoring-time** concern — the author picks a number that produces the look they want, knowing the
formula, rather than the system compensating for the stroke behind their back.

- [x] **Ask which reading is meant before designing anything.**
  *(Asked and answered 2026-08-07. The developer chose "shorthand expands per side" over the
  compensate-for-the-bleed reading, and over a third option offered — that the authored number should
  be the finished gap between two siblings — which would have reopened derived rule 1 ("margins add,
  never collapse") four days after it was settled. It did not.*
  ***Why the rejected reading lost:** compensating inside the system would make an authored `3` silently
  apply a nominal `3 + outlineWidth/2`, so the stored number and the applied number would differ, and
  `EdgeConfig` — which deliberately knows nothing about what its numbers mean — would have needed a
  route to the owning config's `outlineWidth`. Keeping the bleed at authoring time keeps
  `EdgeConfig` a dumb four-int container and keeps stored values honest.*
  ***Verified already true, not assumed:*** *`EdgeConfig.h`'s four constructors expand the shorthands
  once at construction (`EdgeConfig(3)` → 3 on all four; `EdgeConfig(3, 0)` → L/R 3, T/B 0), and
  `BaseComponentInsetTests.cpp:91–125` covers all four arities including the horizontal-then-vertical
  divergence. All passing.)*
- [x] ~~Once confirmed, settle where the compensation lives.~~ **Moot** — there is no compensation
  under the confirmed reading. `EdgeConfig` keeps no access to `outlineWidth`, as designed.
- [x] ~~Settle what happens for a component with **no** outline.~~ **Moot** — nominal and visible agree
  there already, and nothing special-cases it.
- [x] ~~Re-derive every already-authored `EdgeConfig` value.~~ **Moot** — `PresetBrowserButtonIcon_Margin`
  and `PresetBrowserMenuDropdown_Margin` keep `EdgeConfig(3, 0)` and their approved screenshots. No
  visual change, so no re-approve.

*No code, test or doc changes resulted. The bleed formula stays where Proof 1 put it —
`conventions.md`, `EdgeConfig.md`, `lessons.md`, and the comment beside the `ConfigFactory.cpp` call —
and remains the thing to re-derive per component whenever `outlineWidth` differs.*

**Proof 2 — `TuningComponent`** (only if proof 1 passes)
- [x] Give its children (`TextLabelDraggableConfig`, `TextLabelStaticConfig`) their margin/padding keys.
  `TuningComponent`'s `gap = 3` is confirmed to be the same concept: it serves as outer inset *and* row
  spacing simultaneously (`setBounds(gap, gap, …)`; `(height - (gap * 4)) / 3` reserving four gaps for
  three rows; `gap * 2 + …` for inset-plus-inter-column; `totalGapHeight = 5 * gap` and
  `step = elementHeight + gap` in the right column). One number, two roles, both expressible.
  *(Done 2026-08-07. `gap = 3` verified in the source this time, not taken from the plan — it is right.
  **This proof is fully contained**: `TuningComponent` is the only consumer of both
  `TextLabelStaticComponent` and `TextLabelDraggableComponent` (grepped), so nothing outside it can move.*
  ***Three keys, not two.*** *`TuningComponent_Padding` was added alongside the two child margins, because
  an outer inset and an inter-child gap are different sums — `padding + one margin` versus `two margins` —
  so one number cannot serve both roles under the adding rule. This is the first use of `padding` in the
  codebase, and it is what let the outer inset stay at 3 while the gap moved to 4.*
  ***The developer's three decisions (asked before anything was written):***
  *1. **Gap 3 → 4px**, child edge `2`. A symmetric gap is always even (it is a sum of two equal margins),
  so 3 could not survive; 4 was chosen over 2 to match the preset browser's own gap.
  2. **Outer inset normalised to symmetric.** It was 3px on the left/top/bottom but **8px** on the right —
  5px of that falling out of the `middleGap` column-split arithmetic rather than being a chosen value.
  Padding `1` + child margin `2` reproduces the 3px on all four sides. The right column's fields will grow
  ~5px wider; that is a deliberate visual change to be re-approved at the verify step.
  3. **`middleRatio`/`middleGap` stay as local constants** — a ratio is structure, not spacing, matching
  what the existing code comment already says about interior proportions. Only `gap` leaves.*
  ***THE FINDING OF THIS STEP — `drawRect` does not bleed, and the 2026-07-30 rule said it did.*** *Proof
  1's bleed finding was measured on `drawRoundedRectangle` alone and then written into `conventions.md`,
  `lessons.md` and `EdgeConfig.md` as a general fact about JUCE, naming `drawRect` alongside it. Verified
  false in the pinned submodule: `LowLevelGraphicsContext::drawRect`'s default builds its four edge bands
  with `removeFromTop/Bottom/Left/Right` **inside** the rectangle, and the Direct2D override comments that
  it reduces by half the stroke width precisely to match. **The formula is per drawing call:**
  path-stroked gives `(2 × edge) − outlineWidth`; `drawRect` and no-outline give a plain `2 × edge`.
  Tuning's children use `drawRect` and draw no outline respectively, so a full outline width would have
  been subtracted from every value here. All four docs corrected; new `lessons.md` entry covers the
  meta-lesson (a framework behaviour measured at one call site got generalised to its siblings unchecked).*
  *Verified: builds clean, **26/26 screenshots 0.00%** — the step is inert, as intended, since nothing
  reads the keys until `resized()` is rebuilt. Unit suite unchanged at its known-red 14 Cordic failures.
  `check_comments.py` 0 across 101 files.*
- [x] Convert `textHeight` to a max and derive the rendered font height from the post-inset box — this is
  the 6.2 sweep, folded in here as the developer identified it as the best use case for the new system.
  *(Done 2026-08-07. `BaseComponent::resolveTextHeight(int maxTextHeight)` is the single implementation,
  placed next to the box-model helpers because Rollout will want it on six more configs. Both `paint()`
  methods moved fully onto the box model in the same step — that seam is cleaner than splitting a single
  `paint()` across two checkboxes, so checkbox 3 below is now purely `resized()`.*
  ***HEIGHT ONLY — the recorded ruling asked for width AND height, and the developer overrode it once the
  consequence was concrete.*** *A width fit sizes each instance from its own string, so two fields sharing
  one config would diverge as soon as their values differed in length, and a field would visibly resize
  **mid-drag** as its value crossed 9 to 10 or gained a minus sign. Overflowing a narrow box is accepted
  instead: that is width allocation, not font sizing. Recorded in `conventions.md` with the rejection.*
  ***⚠ A semantics change to a standardized field, currently half-applied.*** *Six configs carry
  `textHeight`; only the two here have the new meaning, since only their components read a content box.
  `conventions.md`'s standardized-field rule says all of them change in one pass, so this divergence is
  **owed at Rollout** and is now a checkbox there rather than an unwritten intention.*
  *Also fixed here, both flagged in Proof 1's notes as owed: `TextLabelDraggableComponent::paint()` used
  **`fillAll()`** (which floods the margin band and silently defeats the model) and both children drew text
  into `getLocalBounds()`. Now `fillRect(getBorderBounds())` and `drawText(..., getContentBounds())`.*
  *Verified: builds clean; **6 screenshots moved and are deliberately NOT re-approved** — the tuning render
  is mid-conversion until checkbox 3 redistributes the rows, so approving now would bake in an
  intermediate. Blast radius is exactly the tuning path (3 draggable keys, 1 static, 2 `TuningComponent`,
  `TuningPanelComponent`); the other 20 stayed at 0.00%. **6.2's clipping is confirmed gone** — the right
  column's `0.00` no longer overflows its box — but the text is very small at the current row heights,
  which is what checkbox 3 fixes. 4 new unit cases in `BaseComponentInsetTests`, all passing; suite
  unchanged at its known-red 14 Cordic failures.)*
- [x] Rebuild `TuningComponent::resized()` and drop `drawLeftComponent`/`drawRightComponent`'s `gap`
  parameter and the local `constexpr int gap`. `middleRatio`/`middleGap` **stay** as local constants
  (developer's call — a ratio is structure, not spacing); only `gap` leaves.
  **▶ The rows are not evenly split any more.** The developer's ruling on seeing the clamp's effect:
  *"do increase height of the draggable components within the 60 pixels"* — so the unit keeps its
  `fixedHeight` of 60 and the draggable fields take vertical space **from the static descriptors**
  instead. Raising the unit's own height was explicitly not the chosen fix.
  *(Done 2026-08-07. **`resized()` now has no spacing arithmetic at all** — children tile their column
  exactly, every gap is two adjacent margins meeting. That was the stated acceptance test for the whole
  design, met by a second component now.*
  ***`fieldRatio = 0.6`*** *implements the ruling: the value gets 60% of each descriptor/field pair in the
  right column, the descriptor 40%. Effect at 200×60 — the right column's fields go from a 7px resolved
  font (checkbox 2's intermediate) to **13px**; the left column's reach 15px and its descriptors render at
  their full authored 14. `descriptorRatio = 0.6` (horizontal, left column) is the old `widthDivideRatio`
  renamed to say what it splits.*
  ***Row edges are derived, not accumulated.*** *Each row spans `(height * i) / n` to `(height * (i+1)) / n`
  rather than removing a fixed row height n times — integer division would otherwise strand a pixel at the
  bottom and make the last row's outer inset differ from the first's by one. Cheap to get right here,
  invisible and annoying to find later.*
  ***Renamed `drawLeftComponent`/`drawRightComponent` → `layoutLeftColumn`/`layoutRightColumn`.*** *Both
  took `juce::Rectangle<int>` instead of four ints, so the signatures changed regardless, and both of
  their own doc comments already said "despite the name it draws nothing". Grepped for stale references:
  the mirrored doc had three, now updated.*
  ***Two consequences worth knowing, both accepted rather than overlooked:*** *(1) the right column's
  descriptors render visibly smaller than the left column's — three rows and four elements cannot fill the
  same 58px at the same size, so this is structural; (2) **`middleGap` is now separation on top of ordinary
  widget spacing**, since the two innermost children each contribute a margin, so the authored 10 renders
  as 14. Both are in `TuningComponent.md`. If either is wrong visually, they are one constant each.*
  *Verified: builds clean, `check_comments.py` 0 across 101 files, unit suite unchanged at its known-red
  14 Cordic failures. Screenshots still show the same 6 moved keys, **awaiting the developer's approval**
  at the next checkbox.)*
  ***Readability pass, 2026-08-07, on the developer's review of the render.*** *The right column's
  descriptors were still only an 8px font. Their ask: +4px on those two labels, half sourced from the
  fields and half from the margins, with the fields keeping the size they already had. Both halves landed
  as constants, no hardcoded pixels: **`fieldRatio` `0.6 → 0.52`** moves 2px of bounds from each field to
  the descriptor above it (a 29px pair goes 12/17 → 14/15), and **both child margins go `EdgeConfig(2)` →
  `EdgeConfig(2, 1)`**, returning 2px of content height to every child. Net: descriptor content 8 → 12
  (**+4**), field visible box **unchanged at 13** — its bounds lost 2 and its margin gave 2 back — sitting
  1px lower than before.*
  ***The insight worth keeping:*** *with `textHeight` capped by the content box, a vertical margin pixel
  is spent straight out of a font size while a horizontal one only narrows a box. The axes stop being
  interchangeable, so an asymmetric `EdgeConfig(horizontal, vertical)` is often right where a uniform
  value is not — the first time `EdgeConfig`'s per-edge design earned its keep. In `conventions.md`.*
  ***⚠ Side effect on the left column, reported not hidden:*** *both columns share one margin key per
  child type, so the left column inherited the vertical drop it did not need — row gaps 4px → 2px, outer
  top/bottom inset 3px → 2px, and its value fields' font 15 → 17 (nearer the authored 18). Splitting the
  keys per column would buy independence for two more keys; judged not worth it while the shared result
  looks right, but that is the fix if the developer disagrees.*
- [x] Verify screenshots + re-approve. Confirm 6.2's clipping is actually gone.
  *(Done 2026-08-07. **7 keys** re-approved after the developer viewed the renders — the 3
  `TextLabelDraggableComponent` ones, `TextLabelStaticComponent`, both `TuningComponent` variants and
  `TuningPanelComponent`. Session notes above had said "6" from checkbox 2 onward; the count was wrong,
  the set was not. **26/26 back at 0.00%**, unit suite unchanged at its known-red 14 Cordic failures.*
  ***6.2's clipping is confirmed gone*** *— the right column's `0.00` renders inside its box at both the
  reference size and the starved variant, where it previously overflowed. Fixed by construction rather
  than by tuning: the font is now derived from the box, so it cannot outgrow it at any size.*
  ***PROOF 2 COMPLETE. The box model is proven on both target components and the design is locked.***)*

**Rollout — scoped in a grilling session on 2026-08-07**

The chapter deliberately shipped this section without a component list, gated on both proofs passing.
This is that list. **The criterion came first, because it decides every entry below it:** a number is a
box-model number **only if a human chose it to create empty space**. That excludes two whole classes
that look like insets and are not — *stroke-derived* values, which must keep tracking `outlineWidth`
rather than being authored beside it, and *structural* ratios/sizes, which say how a thing divides or
how big it is rather than how far apart things sit.

A second rule settled here and applies codebase-wide: **spacing is always an `EdgeConfig`, even for a
single edge.** Three unused zeros are the price of "where is this component's spacing?" having exactly
one answer — and of a second edge later being a value edit rather than a refactor.

- [x] **Convert `PresetBrowserConfig::verticalOffset` to a margin on the browser itself.** It is a
  vertical margin implemented as *"the parent shrinks my slot"* — `HeaderComponent` calls
  `area.reduce(0, verticalOffset)` before `setBounds`. Proof 1 converted the browser's *children* and
  left the browser's own spacing in the old shape, so "is the preset browser converted?" currently has
  no clean answer.
  - New key `PresetBrowser_Margin` = `EdgeConfig(0, 2)`; `PresetBrowserConfig` gains a `marginKey`.
    **Two configs, two answers**: the `PresetBrowserComponent` key takes it, `PresetBrowserComponentMain`
    takes `std::nullopt` — its offset is already 0.
  - `PresetBrowserComponent` overrides `getMarginKey()`; its `resized()` moves from `getLocalBounds()`
    to `getContentBounds()`.
  - `HeaderComponent` drops the `area.reduce()` call. Delete `verticalOffset`'s field, getter, ctor
    parameter, both factory entries and its `ConfigFactoryTests` round-trip line.
  - **Expect pixel-identical**: `side` derives from the available height either way. Any movement here
    is a bug, not a re-approve.
  *(Done 2026-08-07. Suite green, `check_comments.py` 0/101, unit suite at its known-red 14 Cordic.*
  ***⚠ The scoping session got one fact wrong: `HeaderComponent` was NOT the only consumer.***
  *`PluginEditor.cpp:162` did the same `area.reduce(0, getVerticalOffset())`, against the same
  `PresetBrowserComponent` key. The scoping grep used a narrow file list instead of the tree — the exact
  failure `lessons.md` already records under "do not trust a narrow pattern". Caught by a tree-wide grep
  for surviving references **before** building, not by a test: nothing would have failed, the browser
  would just have rendered 4px too tall in the main tab row. Both hosts now hand over the full slot.*
  ***The "pixel-identical" prediction was right in situ and wrong in isolation.*** *Every hosted render
  held at 0.00% — both headers, all panels, the tab row, `...Main`. The standalone widget baseline moved
  35.56%, because the screenshot harness is a host that never called `reduce()`: it had been rendering
  the browser at its full 28px for weeks, a state no real host ever produced. Approved by the developer
  as the baseline becoming truthful. **Worth generalising: an isolated-widget baseline silently diverges
  from reality whenever a host applies geometry the harness does not** — converting a host-applied inset
  into a self-applied one is exactly what exposes it.*
  *Also fixed opportunistically: this config's `ConfigFactoryTests` round-trip now carries `marginKey`
  through rather than dropping it, since the line had to change anyway. The other families still drop
  their trailing optionals — see Known issues.)*
- [x] **Convert `PanelComponent::lowerOffset` to a padding key on `PanelConfig`.** Highest-leverage
  entry — `PanelComponent` backs seven screenshot keys. Today it is a hardcoded `int lowerOffset = 3`
  member, zeroed in the constructor when the panel has no header.
  - `getContentTop()` becomes `headerStripHeight() + (hasHeader ? resolved top edge : 0)`. **The
    conditional stays in code** — an `EdgeConfig` cannot say "only if I have a header".
  - Kills the magic `3` *and* its duplicate: `PanelComponentTests.cpp:37` hardcodes the same 3 today,
    with a comment admitting it is a copy because the field is private. It reads the factory instead.
  - ⚠ **Known wrinkle to write down, not to solve:** this padding is read via `getContentTop()`, *not*
    via `getContentBounds()`. The header is a child placed at `(0, 0, width, headerHeight)`, which sits
    inside the padding band — so `getContentBounds()` is the wrong helper for placing it. This is the
    one place the band vocabulary and the code diverge; say so rather than pretending otherwise.
  - **Expect pixel-identical.**
  *(Done 2026-08-07, and it was: **26/26 at 0.00%**, both `PanelComponent` unit tests passing,
  `check_comments.py` 0/101, unit suite at its known-red 14 Cordic.*
  *`Panel_Padding` = `EdgeConfig(3, 0, 0, 0)` — top edge only. **Just two configs carry it**:
  `ModulationPanel` and `OscillatorPanel` are the only panels with a header; the other seven leave it
  `std::nullopt`.*
  ***The `hasHeader` conditional stayed, and for a sharper reason than "an EdgeConfig can't express
  it".*** *`getContentTop()` returns 0 outright for a headerless panel rather than relying on those
  `std::nullopt`s, because the padding means **"clear of the header"**, not "inset from my top edge" — a
  headerless panel must read 0 even if someone later authors a key onto it.*
  ***Resolving the top edge without `resolveEdges()`***, *which is private to `BaseComponent`:
  `getContentBounds().getY() - getBorderBounds().getY()` is the scaled top padding, and subtracting the
  border box's own Y keeps it right if a panel ever gains a margin too.*
  ***The Known-issues entry about the duplicated `3` is closed by this*** *— and by a better route than
  it predicted. It called for an accessor on `PanelComponent`; centralizing the value into a key meant
  the test could read **the same key the panel reads**, so no accessor was needed at all.)*
- [x] **Convert `MenuItemConfig::textOffset` to `MenuItem_Padding` = `EdgeConfig(0, 0, 0, 6)`.** The
  purest padding in the codebase: `withTrimmedLeft(textOffset)` is a left inset and nothing else.
  - `MenuItemComponent` overrides `getPaddingKey()`; `drawText` takes `getContentBounds()`. The bottom
    divider line stays on the border box — it spans the full width, padding or not.
  - Delete `textOffset`'s field, getter, ctor parameter, factory entry and round-trip line.
  - **Expect pixel-identical**: top/right/bottom are 0, so `resolveTextHeight()` is unaffected.
  *(Done 2026-08-07. **26/26 at 0.00%**, `check_comments.py` 0/101, unit suite at its known-red 14 Cordic.*
  ***⚠ Scope widened, with the developer's approval: `textOffset` was on THREE configs, not one.*** *This
  checkbox named only `MenuItemConfig`; a tree-wide grep found `MenuDropdownConfig` using it identically
  (`border.withTrimmedLeft(6)`, same value) and `HeaderConfig` using it too. Converting one would have
  left a standardized field name meaning "a padding key" on one config and "a plain int" on two — the
  exact divergence that bit `textHeight` three days earlier, and which `conventions.md` now has a rule
  against. Both menu configs converted in one pass: `MenuItem_Padding` and
  `PresetBrowserMenuDropdown_Padding`, both `EdgeConfig(0, 0, 0, 6)`.*
  ***`HeaderConfig` deliberately keeps its `textOffset`, and the reason is the useful part:*** *there the
  number is **both** a rectangle's X position **and** a term in a width sum (`textWidth +
  getTextOffset()`), so it is not the same concept wearing the same name. Recorded in `conventions.md` as
  the case that shows the standardized-field rule is about **concepts** — identical names do not always
  share one, and the test is what the number is used for, not what it is called.*
  ***`MenuDropdownComponent` is now the first component reading both bands through the standard
  accessors*** *— margin outside the border, padding inside it.*
  *Both round-trips in `ConfigFactoryTests` now carry their new keys through rather than dropping them.*
  *One self-inflicted finding: the factory comment I wrote cited `conventions.md` by name, which
  `check_comments.py` correctly flagged as a banned citation. Rewritten to state the reason inline —
  which is the point of the rule, since a comment naming a doc decays the moment the doc moves.)*
- [x] **Sweep the remaining `fillAll()` calls onto `fillRect(getBorderBounds())`** —
  `ButtonTextComponent`, both `BoxSlider`s, and `MenuDropdownComponent`'s list paint. Legal today since
  none carries a margin, but it is the call that silently defeats the model the moment one does, and
  Proof 1 lost time to exactly that failure: the margin was authored correctly and the render still
  looked wrong. **Provably inert** — with no margin key `getBorderBounds()` returns `getLocalBounds()`,
  and `fillAll()` fills the clip region, which *is* the component's bounds.
  *(Done 2026-08-07. 26/26 at 0.00%, `check_comments.py` 0/101, unit suite at its known-red 14 Cordic.*
  ***⚠ This checkbox's premise was wrong, and the correction is worth more than the sweep.*** *It named
  four components and assumed all four could take `getBorderBounds()`. A tree-wide grep found **six**
  `fillAll()` calls, of which only **two** were eligible:*
  - ***`ButtonTextComponent`** and **`MenuItemComponent`** — converted. Both also moved their text onto
    `getContentBounds()` while there; `MenuItemComponent`'s divider now spans the border box's width, so
    it tracks the row's edge rather than the padding that insets its label.*
  - ***Both `BoxSlider`s and `MenuDropdownComponent::ListHolder` are INELIGIBLE.**
    `BaseInteractiveSliderComponent` derives `juce::Slider` and `ListHolder` derives `juce::Component`,
    so neither has `getBorderBounds()` — and the slider base declares **no** box-model API whatsoever,
    not even the fixed-size contract (it still carries its own older `isResizable()` pure virtual).
    **They cannot carry a margin at all**, so their `fillAll()` is safe structurally rather than by luck.*
  - ***`HarmonicEditor`'s** `fillAll()` is left per the "leave it alone entirely" ruling. It is the one
    eligible-but-excluded case; converting it is one line whenever that changes.*
  ***The general finding, now in `conventions.md`:*** *`BaseInteractiveSliderComponent` and
  `BaseViewportComponent` sit outside the box model entirely, because they must derive `juce::Slider` /
  `juce::Viewport` and so cannot derive `BaseComponent`. Bringing them in means re-declaring the contract
  on those bases — real work, not a sweep. **"Does this derive `BaseComponent`?" is the eligibility test
  to apply before planning any future box-model change**, and applying it up front would have caught this
  checkbox's premise at scoping time.)*

**Deliberately NOT converted — recorded so it is not re-proposed**
- [x] Record these exclusions and their reasons in `docs/conventions.md` alongside the criterion.
  *(Done 2026-08-07/08. Three of the four had already landed as each was decided, per the
  document-during-implementation rule — the stroke-derived class, the structure/size class, and the
  `HeaderComponent` near-miss test. **`HarmonicEditor`'s was the one genuinely missing, and it needed a
  rule of its own rather than a mention**: its `controlGap` **passes** the criterion — it is authored
  spacing between two components — and is excluded anyway, because `Layout`'s documented
  not-live-editable boundary predates the box model. So the write-up gained a fourth rule: **satisfying
  the criterion makes a number eligible, not obligatory**; an existing documented decision about where a
  value lives outranks a later system's appetite for it. Without that, the exclusion reads as an
  oversight and gets "fixed" by a future session. A closing summary of what the box model does and does
  not cover was added alongside it.)*
  - **Both `BoxSlider`s' `getLocalBounds().reduced(outline)`** — stroke-derived, not authored. The fill
    *must* sit inside the stroke, so the inset has to track `outlineWidth`. Authoring it separately
    recreates the two-numbers-that-merely-agree bug that standardizing `outlineWidth` existed to kill,
    and `BoxSliderVerticalComponent.cpp:72` already carries a comment saying exactly that.
  - **`HarmonicEditor`, entirely.** Its `Layout` struct documents a deliberate boundary — geometry lives
    there *because* it is not worth editing live, where `HarmonicEditorConfig` holds what is. 4.4 never
    listed it as a target; it appeared only in the superseded original framing. `controlGap` was the one
    clean candidate (the viewport owns its own key) and is left with the rest rather than converting a
    struct piecemeal.
  - **`HeaderComponent`'s three `+ 2` clearances.** Not a margin at all: `resized()` places the buttons
    **flush**, and the 2px is extra *reserved* width so the title and header bars stop short of them. No
    component's bounds contain that space, so no margin can hold it. Header spacing is also the area
    reserved for the developer.
  - **Ratios and sizes** — `middleRatio`, `controlWidth = width/4`, `controlBarHeight`, `labelHeight`,
    `textWidthThreshold`. Structure and dimensions, not spacing.
- **`HeaderConfig` stays deferred** (unchanged from the original entry below). **Deliberately not a
  checkbox** — it is a standing decision reserved for the developer, not outstanding work, so a future
  session should not read it as the chapter being unfinished. Its scope grew slightly during the
  rollout and is now: `HeaderConfig`'s own spacing-shaped values, `HeaderComponent`'s three `+ 2`
  clearances, and `HeaderConfig::textOffset` (which stayed behind when the two menu configs converted,
  because there the number is both a rectangle's X and a term in a width sum).
- [x] **Finish the `textHeight`-as-a-max semantics change across all six configs.** Proof 2 gave the new
  meaning to `TextLabelDraggableConfig`/`TextLabelStaticConfig` only; `ButtonTextConfig`,
  `ButtonIconConfig`, `MenuDropdownConfig` and `MenuItemConfig` still treat it as a fixed size. Point each
  at `BaseComponent::resolveTextHeight()`. `conventions.md`'s standardized-field rule is explicit that a
  shared field name changes on every config in one pass, so leaving four behind is the exact divergence
  that rule exists to prevent — this is a correction owed, not an optional tidy-up.
  *(Done 2026-08-07. All four components swapped their direct `config.getTextHeight()` for
  `resolveTextHeight(config.getTextHeight())`, and all four `@param textHeight` contracts now say MAXIMUM.
  Every one already derived `BaseInteractiveComponent` → `BaseComponent`, so the helper was in scope with
  no plumbing.*
  ***Verified inert at 26/26 screenshots 0.00%, and the inertness is the informative part*** *— it proves
  none of the four was rendering text taller than its own box, so the cap changes nothing today and is
  purely a guard for when those components get resized. Contrast the tuning fields, where the same change
  moved pixels immediately because they genuinely overflowed.*
  ***`HeaderConfig` is correctly NOT in this set*** *— its `textHeightRatio` is a ratio of the header's own
  height, deliberately named differently precisely so it does not join a standard it would break. That is
  a separate deferral from the `HeaderConfig` margin/padding one below.)*
- **`HeaderConfig` is deferred** *(a standing decision reserved for the developer, deliberately not a
  checkbox — see the fuller entry under Rollout above, which carries its grown scope).* The developer
  does not recall what its values were originally for and does not believe they are replaceable by this
  system. Do not convert it without asking.
- [x] Record in `docs/conventions.md`: the box-model band order, the 2-arg horizontal-then-vertical
  deviation, and the margin-adds rule (once derived rule 1 is actually settled).
  *(Verified complete 2026-08-07 — all three had already been written as they were settled, per the
  "document during implementation" rule, rather than batched here: band order at the head of the box-model
  block, the horizontal-then-vertical divergence and the margins-add rule as bullets under it. The block
  has since grown four more entries the checkbox never anticipated — the `fillAll()` prohibition, the
  margin-lives-inside-bounds slot-sizing rule, the transform/scaling condition, and the path-stroke-vs-
  `drawRect` bleed distinction — each added the day it was learned.)*

#### Original framing (superseded)

Preserved verbatim for provenance — its three motivating sites and its "what this would/wouldn't fix"
analysis are what the scoping session was run against.

> The developer's own framing, prompted by Chapter 6.7's outline bugs: several of Chapter 6's UI bugs
> trace back to hardcoded, ad-hoc spacing/inset literals scattered per-file (`HarmonicEditor.cpp`'s
> `.reduced(1)` duplicating `PanelComponent`'s hardcoded outline width; `TuningComponent.cpp`'s local
> `gap`/`middleGap` constants; `PresetBrowserComponent.cpp`'s local `gap`) rather than a shared,
> config-driven concept — proposing a standardized margin/padding field (or field pair) the way
> `fixedWidth`/`fixedHeight` already standardized per-axis sizing. This is a genuine config-architecture
> decision spanning potentially every config, not a one-off bug fix, so the field shape itself needs
> deciding before writing implementation checkboxes — flagged as a candidate for a proper design pass
> (grilling session) rather than guessed at here.
>
> **What this would fix, confirmed:** 6.7's `.reduced(1)` duplication and the border-vs-content-panel
> structural issue; 6.2's coarsePitch/frequencyOffset text clipping, *if* reframed as deriving the
> rendered font height from the box's own height minus a config-driven padding, which would supersede
> 6.2's simpler "add a flat `textHeight` field" fix.
>
> **What this would *not* fix:** 6.1's Zoom/Slope label truncation, a width-allocation problem
> (a fixed proportional fraction of the control bar's width with no measured-text floor).

### Chapter 4 wrap-up

- [x] Commit (likely one commit per sub-section — 4.1/4.2/4.3/4.4 are independently reviewable units).
  *(Done — and finer-grained than planned. 4.4 alone landed as **fourteen** commits rather than one,
  because each foundation step, each proof and each rollout conversion was independently verifiable
  against the screenshot suite. That granularity is what let every conversion state an expected outcome
  ("pixel-identical", "inert", "expect movement") and be checked against it immediately, which is how
  three wrong premises got caught — the `drawRect` bleed claim, the single-consumer claim about
  `verticalOffset`, and the `fillAll()` eligibility list.)*

**✅ CHAPTER 4 COMPLETE (2026-08-08).** 4.1, 4.2, 4.3 and 4.4 are all closed. The box model is
implemented, proven on two components, rolled out across every eligible one, and its criterion,
exclusions and coverage are recorded in `docs/conventions.md`. Green at 26/26 screenshots 0.00%,
`check_comments.py` 0 across 101 files, unit suite at its known-red 14 Cordic failures and nothing else.

Three things are outside the box model **by decision, not by omission**: `HarmonicEditor` (its `Layout`
struct's documented boundary), the header family (reserved for the developer), and the slider/viewport
families (structurally unable to derive `BaseComponent` — see Known issues, which is the one item here
worth turning into real work).

---

## Chapter 5 — General codebase cleanup ✅ COMPLETE

Still an intentionally under-scoped placeholder. Chapters 1–4 above absorbed most of what the developer
had described so far (documentation currency, code comments, constants/config centralization) — this
chapter is for whatever's left over once those are underway: naming drift, dead code, or anything from
`TODO.txt` not already covered. Don't invent checkboxes here without the developer's confirmation — guessing
scope is exactly what `CLAUDE.md` asks to avoid.

**Cancelled item (2026-07-18):** the `ButtonComponent → LabelButtonComponent` rename (flagged in
`docs/overviews/2026-07-04_future-architecture-snapshot.md` §1.2 and previously listed here) is **no longer
happening** — `TODO.txt` now marks it "[scratch this]", and the buttons already became
`ButtonTextComponent`/`ButtonIconComponent`. Two stale references to it should be cleaned up as part of this
chapter (not acted on): (1) `conventions.md` line ~142 uses `ButtonComponent` as a content-vs-style example
(Chapter 1's spot-check already flagged it — rewrite it to a real current class, e.g. `ButtonTextComponent`);
(2) `docs/structure.md` line ~17 and the overview's §1.2 reference (developer-managed — flag only).

- [x] Scope this chapter with the developer once Chapters 1–4 are further along and it's clearer what, if
  anything, is still left uncovered. **Done 2026-08-08 — see "Scoping outcome" below.**
- [x] Clean up the two stale `ButtonComponent → LabelButtonComponent` references above (rewrite the
  `conventions.md` example; flag the `structure.md` / overview ones for the developer).
  **✅ Done 2026-08-08 — but only one of the two still existed, and the fix reframed the item.**
  - **`conventions.md` needed no work.** The `ButtonComponent` content-vs-style example at line ~142 is
    **gone entirely** — Chapter 4.4 rewrote that whole passage into the `EdgeConfig` stroke-derived-insets
    discussion. `grep ButtonComponent docs/conventions.md` returns nothing. A stale item can be resolved by
    unrelated work; **verify before acting on a flagged finding, however carefully it was recorded.**
  - **`docs/structure.md:17` was the real one, and the developer's ruling changed what the fix is.** The
    plan proposed swapping the stale example for a current one. The developer's answer instead defined what
    the file *is*: **"TODO.txt is for my own mental TODO list, not a guiding TODO on the project itself that
    you should adhere to at any time."** So the annotation now says that, rather than naming any example —
    which also stops the same class of rot recurring, since there is no longer an example to go stale.
  - **`TODO.txt` itself: left completely alone**, on the developer's explicit instruction. The
    `[scratch this]` marker is the record of a decision, not noise to prune.
  - **The overview is flag-only and needs nothing.** `2026-07-04_future-architecture-snapshot.md:26` already
    carries the correction ("the entry is a phantom — there is no `ButtonComponent` left to rename"). Lines
    258-259 and 1450-1451 still describe the rename as pending, but overviews are dated snapshots and
    developer-managed, so they stay as-is.
  - **Root cause worth naming:** a scratched thought became tracked project scope purely by being quoted in
    a durable doc (`TODO.txt` → `structure.md` → this plan). Recorded in `docs/glossary.md` under
    `TODO.txt`.

### Scoping outcome (2026-08-08)

The chapter was scoped with the developer at the start of the 2026-08-08 session. Three rulings, all
his own calls, plus one item that turned out to be already fixed:

1. **Cordic is deleted now, not at the demo cut.** The grill had framed removal as a demo/open-source-cut
   action; the deciding argument the other way only appeared later — `CordicTests` is the unit suite's one
   red suite, so `Cordic` is not inert dead code, it is dead code that breaks the tests, and deletion is
   the cheapest fix. Its precondition (history captured in
   `docs/human-documentation/src/Core/Util/Cordic.md`) was already satisfied.
2. **Three Known-issues entries are promoted into this chapter** — the 22 empty destructors, the two stale
   `ButtonComponent` doc references (already a checkbox above), and `TextLabelDraggableComponent`'s
   unmatched `endChangeGesture()`. Checkboxes for the first and third are below. The rest of Known issues
   stays there for whatever plan comes next.
3. **5.1 runs last**, after the small items. Rationale: the deletions are small, independent, one commit
   each; 5.1 touches every `#include` path *and* the whole `docs/human-documentation/` mirror, so it wants
   a focused pass of its own rather than being interleaved with unrelated deletions. The rejected
   alternative — 5.1 first, so the deletions land in the final structure — loses because the deletions
   remove files rather than move them, so doing them first strictly *reduces* what 5.1 has to relocate.

**Drift found while scoping (2026-08-08):** `settingsPanel` has moved from the plan's stated
`PluginEditor.h:52` to `PluginEditor.h:70` (construction still `.cpp:43`) — Chapters 3 and 4 shifted it.
The `OvertoneComponent` line numbers have shifted too (`Listener` base now `.h:49`, `parameterChanged`
`.h:70`, `registry` `.h:72`). Treat every line number in this chapter as approximate.

**Confirmed scope added 2026-07-25** (from the Generators history grill, Q8 — the developer's own routing:
"both fixes are small enough that we can put them as part of the general codebase cleanup chapter"). Both are
residue of the 2026-06-25 `HarmonicEditor` extraction, which moved the sliders out of `OvertoneComponent` but
left its parameter-listening scaffolding behind:

- [x] **Remove `OvertoneComponent`'s dead `AudioProcessorValueTreeState::Listener` inheritance.** Delete the
  base class from the declaration (`OvertoneComponent.h:34-36`) and the empty `parameterChanged` override
  (`.h:43`, `.cpp:38-40`). **Nothing registers it** — `addParameterListener` appears only in
  `HarmonicEditor.cpp` (verified by grep across `src/`), so this is an empty interface implementation that
  falsely advertises the component as parameter-reactive. Developer: *"clearly remove, leftover code from old
  implementation."*
- [x] **Make `OvertoneComponent::registry` private** (`OvertoneComponent.h:45`, currently in the `public:`
  section). Nothing outside the class reads it. Developer: **"if future access is needed that should be
  provided through a get method, not by having the field public, mark as oversight."** So if a later consumer
  (lane system, preset/randomization enumeration) needs it, add a `getRegistry()` accessor rather than
  reverting to a public field.
- [x] **Verify** both: `python scripts/run_screenshot_tests.py --details` (no visual change expected) plus a
  successful build — these are declaration-level changes with no behavioral surface.

**✅ Done 2026-08-08, one commit.** Both greps that the plan relied on were re-run and still hold:
`addParameterListener`/`removeParameterListener` appear **only** in `HarmonicEditor.cpp`, and no consumer
anywhere reads `testGenerator->registry`. Verified at **26/26 screenshots 0.00%**, `check_comments.py` 0
across 101 files, and the unit suite at its known-red 14 Cordic failures with nothing new — the last
matters because `TuningPanelComponentTests` constructs an `OvertoneComponent` directly.

**⚠ One finding while doing it: `registry` is not read by *anything*, including this class.** In the
constructor *body* the name `registry` resolves to the constructor **parameter**, which shadows the member,
so the two children are handed the parameter and the member is written once and never touched again. It was
still made private rather than deleted, because the ruling was "make it private" and deleting a member is a
larger call than the one that was given — but the reason it survives is now only that the reference must
outlive the children, which is a weaker justification than the plan assumed. **Worth an explicit
delete-or-keep decision** if a `getRegistry()` never materialises. Recorded on the class and in its
mirrored doc.

**Further confirmed scope added 2026-07-25** (found while writing the root plugin-file docs):

- [x] **Delete `PluginEditor`'s orphaned `settingsPanel`** — the member declaration (`PluginEditor.h:52`) and
  its construction (`PluginEditor.cpp:43`). It is never added to a parent and never laid out.
  **ANSWERED 2026-07-25 — it is neither abandoned work nor groundwork; the *feature* is deferred pending an
  inventory that doesn't exist yet.** The developer: a settings panel is "only to be implemented if we find
  an actual use for it **and enough features to populate it well** — would be strange to have that tab for
  one or 2 settings." The decision naturally comes later, once "a list of settings, menu actions, constants
  & other resources is made"; **from that list** he'll decide how to structure the information and whether a
  settings panel is even the right shape for it.
  → So the *decision* is genuinely open, but the *dead member* is not load-bearing to it — re-adding is one
  line if the inventory says yes, and a constructed-but-orphaned `unique_ptr` reads as an oversight to every
  future reader. Deleting is Claude's call from that reasoning, not an explicit instruction; the reasoning
  itself is preserved in `plugin-vision.md` (below) so it survives the deletion.
- [x] **Record the settings-panel deferral in `docs/plugin-vision.md`** (§22 backlog is the likely home), with
  the criterion stated: **it is gated on a settings/menu-action/constants/resources inventory**, and that
  inventory decides both the structure *and* whether a panel is warranted at all. Without this, deleting the
  member above loses the only trace that the idea was considered.
  **✅ Landed as §22.9**, following the §22 numbering rather than an inline note, because it is a backlog
  item with an open decision behind it — not a footnote to another section. It states the criterion as *not
  a date*: the open question is what the inventory contains and whether a panel serves it better than menu
  items or a preferences file, with a tab being one candidate answer rather than the assumed one. §14 and
  §22.1 are named as likely inputs to that same list.

**✅ Both done 2026-08-08, one commit.** The write-up went in **first**, so the deletion could never land
without its reasoning already recorded. Also removed: the stale `.cpp` comment claiming "the four tab panels
**and the settings panel** all share the headerless TabPanel config" — a comment naming a deleted member is
exactly what no compiler or test would have caught. `PluginEditor.md`'s Open-questions entry is struck
through with the resolution rather than deleted, matching how that file already handled its 2026-07-26
resolved entry, and its Reference list drops from five tab panels to four.

Verified at **26/26 screenshots 0.00%**, `check_comments.py` 0/101, unit suite at the known-red 14 Cordic
failures and nothing new. `grep -rn settingsPanel src/` returns nothing. One reference is left standing
deliberately: `docs/overviews/2026-07-04_state-color-config-refactor-research-appendix.md` names it in a
list, but overviews are dated snapshots of what was true when written — and developer-managed.
- [x] **`headerHeight = 28` (`PluginEditor.h:40`) is decorative** — `resized()` uses the literal `28` twice
  instead. Either use the member or delete it. Note the literal is also a Chapter 4.3 extraction candidate,
  so sequence this after that decision rather than fixing it twice.
  **✅ Already resolved by Chapter 4.3 (confirmed 2026-08-08).** The "sequence this after that decision"
  note turned out to be the whole answer: 4.3's group C moved `PluginEditor`'s four literals into
  `Constants.h`, and `resized()` now reads `Constants::headerHeight` at four sites. The decorative member is
  gone from `PluginEditor.h`. No action left — kept as a checkbox rather than deleted so the resolution is
  visible.

**Promoted from Known issues 2026-08-08** (developer's call during the scoping above — see "Scoping
outcome"). Both were recorded as Known-issues entries with no chapter behind them, which is the same way
Cordic nearly fell off the end of the plan:

- [x] **Fix `TextLabelDraggableComponent`'s unmatched `endChangeGesture()`.** The constructor wires the
  inherited `onClick` as its gesture-end hook, but `BaseInteractiveComponent::mouseUp()` fires `onClick`
  unconditionally — drag or no drag — while `beginChangeGesture()` is only called from `mouseDrag()`. A
  plain click on any of the five tuning fields therefore ends a gesture that never began, tripping
  `jassert (isPerformingGesture)` in `AudioProcessorParameter::endChangeGesture()`. **The fix is one line:**
  return early from the `onClick` lambda when `dragging` is false, before touching the gesture. While there,
  initialise `dragStartValue` at its declaration — harmless today (only read while `dragging`) but one guard
  away from mattering. The hazard is currently documented at the site; that comment becomes wrong once
  fixed, so update it in the same commit.
  - **Verification is manual** — screenshots capture idle state only and never synthesize a click. Run a
    Debug build, click (do not drag) a tuning field, confirm no assertion fires; then drag one and confirm
    the value still changes and the host still sees a gesture.

**✅ Done 2026-08-08, one commit (`55eb96a`).** Verified manually under the CLion debugger — click, drag
and double-click on a tuning field, no assertion. `check_comments.py` 0/98.

**Why it was never actually observed, established while verifying.** The developer's own reaction was *"I
don't recall ever having issues with this in the first place"* — and that is correct, for a reason the
plan's write-up had wrong. This entry (and the Known-issues entry behind it) called the bug "reachable by
an ordinary single click." It is not: **JUCE applies no drag threshold.**
`MouseInputSourceImpl::setPointerState()` sends `mouseDrag` whenever `newPointerState != lastPointerState`
while a button is down (`juce_MouseInputSourceImpl.h:299-310`), so *one pixel* of movement between press
and release begins the gesture and the following `endChangeGesture()` is matched. Only a click with
literally zero movement — a trackpad tap, or an unusually still mouse — reached the unmatched path. That,
plus Debug-only assertions and no click synthesis in any suite, is the whole reason it survived three
weeks. **Rarity was not a reason to skip it:** the failure mode is a Debug-session assertion crash at an
unpredictable moment, whose cause reads as unrelated to the click that caused it.

**⚠ Verification method matters here, and cost a detour.** `launch_standalone_debug.py` starts the exe
`DETACHED_PROCESS`, and `jassert` is `__debugbreak()` — with no debugger attached a tripped assertion
does not print or prompt, it kills the process. So that script can only ever distinguish "crashed" from
"didn't." CLion's own `Addictive_Standalone` run configuration under **Debug** is the right tool for
anything assertion-based. Recorded in `docs/lessons.md`.

**One correction to the mirrored doc, found by spot-checking it against the code** rather than by any
tool: its Open-questions entry claimed Ctrl-for-finer-control was unimplemented. It has been implemented
for some time (`getCurrentModifiersRealtime()`, divided by `Constants::ctrlFineDragRatio`). Struck through
with the correction rather than deleted. It also reads modifiers **live** where the box sliders read
`e.mods`, so Ctrl mid-drag takes effect here and not there — a real behavioural difference now recorded
instead of assumed away. **Nothing detects a resolved Open-questions entry that was never struck through.**

- [x] **Remove the 22 empty user-declared destructors** (`~Foo() {}` where an implicit one would do).
  **Purely cosmetic, and deliberately so** — the entry's original rationale ("suppresses implicit move
  operations") was wrong and is corrected in Known issues: `JUCE_DECLARE_NON_COPYABLE*` already declares a
  deleted copy constructor, which is what suppressed the moves, so there is no cost to recover. This is
  noise removal.
  - **⚠ Not a blanket replace.** For a polymorphic base an out-of-line destructor definition deliberately
    anchors the vtable to one translation unit instead of emitting it in every one. The four
    `Base*Component`s — and any other polymorphic base — are a **separate judgement** from the leaf classes;
    handle the leaves first and decide the bases explicitly rather than sweeping them in.
  - **Zero classes currently use `= default`**, so whatever is chosen for the polymorphic bases sets the
    house style; record it in `docs/conventions.md` once decided.
  - **Verify**: successful build plus `python scripts/run_screenshot_tests.py --details` (no visual change
    possible) — destructor removal is the kind of change that either compiles or does not.

**✅ Done 2026-08-08, one commit. Developer's ruling: "leave the polymorphic bases alone, just do the leaf
classes."** 17 leaves lost their destructor; 5 bases kept theirs. 34 source files, pure deletion.

**The split is 17/5, not 18/4 — the plan undercounted the bases.** `PanelComponent` is a base
(`OvertoneComponent` and `TuningPanelComponent` derive from it) despite not being named `Base*`, so it was
excluded along with the four `Base*Component`s. **Found by grepping for subclasses rather than by trusting
the name**, which is now the rule recorded in `docs/conventions.md` → "Empty destructors".

**Two of the section's own premises were wrong and are corrected:**
1. *"Zero classes currently use `= default`"* — `ScreenshotTestRunner.cpp:101` already did. It is left as-is
   and explicitly **not** the pattern to copy: the house style for a leaf is to remove the destructor
   outright, since `= default` still declares one. `= default` earns its place only when a destructor must
   exist but do nothing (a base's vtable anchor, or an incomplete member type forcing it into the `.cpp`).
2. *The suite was never "50/50".* `CordicTests.cpp` contained a **single** `beginTest` block — the "14
   failures" were 14 failed expectations inside that one block, not 14 tests. The suite went 65 → 64 when
   Cordic left, and today's green run is **64/64**. Status corrected.

**Two safety checks before touching anything, both worth repeating for any future sweep of this shape:**
- **Incomplete member types.** A destructor defined out-of-line is sometimes load-bearing, because a
  `unique_ptr` to a forward-declared type needs the complete type at the destruction site. Checked: **no
  header in `src/` forward-declares anything**, every one includes its member types, so no leaf was relying
  on this. Had one been, removing its destructor would have failed to compile rather than failing silently.
- **Move semantics.** Removing a user-declared destructor un-suppresses the implicit move operations —
  harmless only because `JUCE_DECLARE_NON_COPYABLE*` declares a deleted copy constructor, which suppresses
  them anyway. **`OvertoneEngine` is the one leaf without that macro**, so it genuinely gained an implicit
  move constructor. Inert in practice: it is a by-value member of `AddictiveAudioProcessor`
  (`PluginProcessor.h:88`) and is never moved or copied. Flagged rather than skipped.

**One near-miss worth recording.** The removal was scripted, and the regex for the `.cpp` definitions
matched `ListHolder::~ListHolder()` inside the fully-qualified
`MenuDropdownComponent::ListHolder::~ListHolder()`, leaving the `MenuDropdownComponent::` prefix behind to
glue onto the following function signature. It compiled as garbage
(`MenuDropdownComponent::void MenuDropdownComponent::ListHolder::rebuildRows(...)`) and was caught only by
reading the diff — specifically by checking that **every** changed file was a pure deletion, which this one
was not (`+1/-5`). A scripted edit needs that check; "the script printed ok" is not verification.

**Verified: 26/26 screenshots 0.00%, unit suite 64/64 green, `check_comments.py` 0/98.** The build is real
coverage here — `run_screenshot_tests.py` compiles `Addictive_Tests` against every touched file, and a
destructor removal either compiles or does not.

**Cordic removal — added 2026-07-26.** This was carried as a Known-issues entry only (routed there from the
Graphics history grill, "do it in the `Core/` documentation/cleanup pass, Chapter 4/5"), but **no chapter
ever grew a checkbox for it**, so it would have fallen off the end of the plan. Filed here rather than in
Chapter 4 because it is dead-code deletion, exactly like the three items above — not constants
centralization. **Its stated precondition is now satisfied:** the grill required the *reason* Cordic existed
to be captured before the code is deleted, since deletion removes the last in-repo evidence of that step —
and `docs/human-documentation/src/Core/Util/Cordic.md` now holds the full arc, the ADC21 source, the
`400% → 300%` figure, and the quadrant-sign bug. **Nothing blocks the deletion.**

- [x] **Decide the timing first — this is the developer's call, and the checkbox below is written for
  "now."** The grill recorded the intent as removing it *"for the demo release / open-source cut."* Doing it
  now is defensible for a different reason that only appeared later: `CordicTests` is a **red test** (see
  Known issues), so `Cordic` is not inert dead code, it is dead code that breaks the unit suite. Deleting it
  now is also the cheapest of the three fixes for that. If the answer is "wait for the demo cut," leave this
  section unchecked and say so here.
- [x] **Delete `src/Core/Util/Cordic.h` / `Cordic.cpp` and `src/Tests/UnitTests/CordicTests.cpp`.** The test
  is the file's only consumer anywhere in `src/` (verified by grep 2026-07-26), so the three files leave
  together and nothing else needs an include change. No CMake edit is required — source discovery is
  `file(GLOB_RECURSE ...)`.
- [x] **Delete the mirrored doc? No — keep `Cordic.md`, and update it.** It exists *specifically* to outlive
  the code (its own opening line: "Read this file as history, not as architecture"). Rewrite its `## Source
  files` chapter to record that the source is gone and name the commit that removed it, and change the Role
  line from "dead code … scheduled for removal" to removed-at-`<hash>`. **Deleting the doc would destroy the
  only remaining record of the abandoned intermediate implementation** — the exact outcome the precondition
  above was written to prevent.
- [x] **Update the docs that point at it**: `docs/human-documentation/src/Core/_module.md`'s Reference and
  Source-files lists, `src/Tests/_module.md`'s unit-test catalogue (drops from 10 files to 9, and its
  provenance table's "Initial coverage" row from 6 to 5), and `docs/structure.md`. Re-run the three-assertion
  link check afterwards — removing files is the case most likely to leave dangling `src/` targets.
- [x] **Verify**: `Addictive_Tests.exe unittest` now passes (it should go green the moment the red suite
  leaves), plus a successful build. Note this is the one verification step with **no wrapper script** — see
  the `run_unit_tests.py` gap in Known issues.

**✅ Cordic is gone, 2026-08-08 — two commits.** The **unit suite is now fully green for the first time**:
`50/50`, down from 64 tests with 14 failing. 26/26 screenshots 0.00%, `check_comments.py` 0/98.

**Split across two commits deliberately**, because this section asks the doc to *name the commit that
removed the code* and a commit cannot cite its own hash: `2276614` deletes the three source files, then the
doc pass records `2276614` in `Cordic.md`, `Core/_module.md` and `Tests/_module.md`. The alternative — a
date instead of a hash — loses the ability to read the implementation back out of history, which is most of
what keeping the doc is for. `Cordic.md` now tells a reader to use `2276614^`.

**A prediction in the old doc was confirmed by finally running the thing.** `Cordic.md` and
`Tests/_module.md` both claimed the suite "should be failing today," derived by reading the reduction logic
against the test's angle sweep rather than by executing it, and both named `2π·9/32 ≈ 1.767 rad` with
`+0.195` vs `−0.195`. The run failed 14 of 64 and test 20 reported that exact angle and those exact values.
Recorded in `Cordic.md` as a case where static reasoning about numerical code held up.

**`Cordic.md` is now the mirror's one deliberate exception** — a doc with no live source behind it. Its
"Source files" chapter says so explicitly, so a future link check finding no `src/` target there reads as
expected rather than as rot. Its Reference list is relabelled *Historical* and the `angleTable` entry no
longer defers to an in-code comment that no longer exists.

**`docs/lessons.md` gained an entry**, because the *meaning of a red unit run changed*: a session no longer
needs to know "14 Cordic failures are expected" to read one, so any failure is now a real regression.

### 5.1 — Section-folder convention (SEP8, confirmed 2026-07-18)

**Runs last in this chapter** (developer's call, 2026-08-08 — see "Scoping outcome" above): every other
Chapter 5 item deletes files or edits a line, while this one moves a folder and rewrites every consumer's
include path plus the whole `docs/human-documentation/` mirror. Doing the deletions first also strictly
reduces what this step has to relocate.

Establishes the flat per-tab `src/` folder layout from the section-separability grilling (SEP1–SEP8, Chapter
1) **now, while it's cheap** — only the generator section exists, so this is essentially a rename + config
relocation + include-path fix, not a real refactor. Doing it now means the mixer/effects sections are *born*
into the right shape (SEP8). Purely organizational; **no runtime behavior changes**, so it's covered by the
existing screenshot/unit suites (a green run after = no regression). The formal C++ `Section` interface is
**deliberately NOT part of this** — it waits for section #2 (SEP7). Note: `src/` is the single include root,
so every moved file's consumers need their `#include` paths updated (mechanical find-replace on the old
relative paths).

- [x] Rename `src/Generators/OvertoneGenerator/` → **`src/Generate/Overtone/`** (the generate tab gets a
  subfolder per oscillator type per SEP8; `Overtone/` is the first). Fix all `#include` paths that reference
  the old `Generators/OvertoneGenerator/...` prefix.
- [x] Relocate the generator-tab **section-specific configs** out of `src/Graphics/Configs/` into the section
  folder (e.g. an `OvertoneComponent` config → under `src/Generate/`), leaving only the genuinely shared
  reusable-widget configs (Button/Menu/Panel/Header/BoxSlider/etc.) and cross-cutting configs in
  `Graphics/Configs/`. Decide the exact in-section config sub-path when doing it (mirror the section's own
  layout). Update `ConfigKeys.h`/`ConfigFactory` include paths accordingly — the ConfigFactory registration
  itself is unaffected (still keyed by enum).
- [x] Create the empty (or `.gitkeep`-seeded) sibling section folders **`src/Mix/`**, **`src/Effects/`**, and
  the shared **`src/Modulation/`** so the convention is visible in the tree before those sections are built —
  *or* defer creating them until each section's own work begins (developer's call at implementation time;
  low stakes either way).
- [x] Update **`docs/structure.md`** to the new tree (`Generate/Overtone/`, `Mix/`, `Effects/`, `Modulation/`
  replacing `Generators/`), and add the **flat-per-tab section-folder convention** (+ the carvable-vs-shared
  distinction living in the compile manifest, not the tree) to **`docs/conventions.md`**. **Also reconcile
  `conventions.md`'s existing "Folder layout" and "Folder structure mirrors inheritance" entries** — they
  currently say all configs live under `Graphics/Configs/{Components,Units}`; amend to "shared-widget configs
  stay in `Graphics/Configs/`; section-specific configs live under their section folder" (the SEP8
  reconciliation flag recorded under the Chapter 1 SEP record).
- [x] Update any doc/path references to the old `Generators/OvertoneGenerator/` location (e.g. Chapter 2's
  Human-Documentation checkboxes, `docs/human-documentation/` mirror paths, `docs/glossary.md` if it names
  the path) so nothing points at the renamed folder.
- [x] Run the screenshot + unit suites to confirm the move is behavior-neutral, then commit (one commit,
  scoped to the folder move + its doc updates).

**✅ 5.1 DONE 2026-08-08, one commit — Chapter 5 is complete.** `src/Generators/OvertoneGenerator/` →
**`src/Generate/Overtone/`**, via `git mv` so history follows the files. 8 `#include`s across 5 files,
369 path references across 41 docs. **Verified: 26/26 screenshots 0.00%, unit suite green,
`check_comments.py` 0/98** — and the rebuild is the real proof here, since a wrong include path cannot
compile.

**Two developer rulings shaped the final scope, both narrowing it:**
1. **`TuningComponent`/`TuningConfig` stay in `Graphics/`.** They are used *only* by
   `TuningPanelComponent`, so section-locality had a real case — but the ruling was that a tuning field is
   a **reusable widget**, so it stays beside `PresetBrowserComponent` in `Graphics/Units/`. The rejected
   alternative was `src/Generate/` (tuning as per-oscillator-generic infrastructure a future wavetable
   oscillator reuses). **This resolved the config-relocation checkbox to "nothing to do"**: `OvertoneConfig`
   and `HarmonicEditorConfig` were already inside the section folder from the 2026-07-26 plugin-specific-
   config rule, and `TuningConfig` now stays put.
2. **`Mix/`, `Effects/`, `Modulation/` are NOT created yet.** An empty `.gitkeep` folder is inert
   scaffolding `file(GLOB_RECURSE)` ignores anyway, and an empty `Mix/` reads as work-in-progress rather
   than as intent. The convention is recorded in `conventions.md` instead, which is where a session looks.

**⚠ The dangerous part of a mass path rewrite is the references that are *correct as written*.** A blanket
find-replace across 369 hits would have corrupted true statements about the past. Three had to be left
alone deliberately: `Overtone/_module.md`'s *"The folder moved to `src/Generators/` at the CMake migration
(`d01275f`, 2026-06-26)"* is history and stays; `NullTestRunner.md` quotes `plugin-vision.md` §21
verbatim ("test cases for the `OvertoneGenerator`") and a quotation is not a path; and
`ConfigFactory.cpp:295`'s `"OvertoneGenerator"` is the oscillator panel's **UI header text**, so renaming
it is a user-facing decision, not part of a folder move. **Left standing and flagged** — see Known issues.
The mechanical rewrite was therefore scoped to `src/` + `docs/human-documentation/` only, with every
remaining mention edited individually after reading it.

**Link check clean.** All 1699 `](target)` links in the doc tree resolve case-exactly, none contain a raw
space. The one broken link found (`PanelComponent.md` → a `Tests/UnitTests/PanelComponentTests.md` that
never existed) **predates this work** — introduced at `8c6ea86`, already filed in Known issues by the
Cordic step. The four "broken" hits in `_process.md` are false positives: two are its deliberate ❌
counter-examples of the wrong link form, two are the literal `](target)` placeholder in its own prose.

**`docs/extra/` (11 refs) and `docs/overviews/` (3) were deliberately not rewritten** — dated transcripts
and snapshots, developer-managed, and none of their references is a link target, so nothing breaks.

---

## Chapter 6 — Interface changes

The developer found six concrete UI bugs during manual testing (framed as general cleanup, not feature
work), listed below with root causes already traced during planning — the developer is still testing and
expects to find more, so this chapter should stay open to new sub-sections. Per `CLAUDE.md`, capture a
fresh screenshot baseline (`python scripts/run_screenshot_tests.py --details`) before starting any of
these if one doesn't already look current, since this whole chapter is UI/UX component work.

### Scoping outcome (2026-08-08)

Scoped with the developer once Chapter 5 closed. **Chapter 6 is now bug-fixes-only** — five live items
(6.1, 6.3, 6.4, 6.6, 6.7), with 6.2 already done and the two items that turned out to be feature work
moved out. Four rulings:

1. **6.1's text-scaling replacement: reuse `BaseComponent::resolveTextHeight()`.** The direction 6.1
   listed as "size the label from the box rather than the column" now has a **built mechanism** —
   Chapter 4.4 added `resolveTextHeight()`, which caps an authored text height against the content box,
   and it is what made `TuningComponent`'s clipping impossible by construction rather than tuned away.
   The same defect is at work here, so the same fix applies. **`maxZoom` stays at 40.**
2. **6.4 splits.** (a) the background fill stays here as a small fix; (b) preset folder browsing becomes
   **Chapter 7**. The developer offered "6.8 or maybe chapter 7 … if you think this requires its own
   chapter" and left the judgement to Claude. It gets its own chapter because **this chapter's own frame
   is "UI bugs found during manual testing, not feature work"** — and (b) is three unbuilt features
   (directory scanning, a nested-menu UI, list virtualization), larger than the rest of Chapter 6
   combined. Filing it as 6.8 would contradict the frame and make Chapter 6 uncloseable.
3. **6.5: fork the wrapper — option (b), the developer's explicit call.** Read
   `data.inputParameterChanges`' real points and retune within the block rather than accepting JUCE's
   collapse. He chose this knowing it is the larger path. **⚠ See 6.5 for the placement question this
   raises** — it is not a Chapter 6-sized checkbox.
4. **The chapter stays open** for whatever further testing turns up, per the original preamble —
   "we might find other things before the chapter is finished."

**Drift found while scoping:** 6.4(a) instructs `g.fillAll(...)`, which Chapter 4.4 **banned** for any
component carrying a margin — and `PresetBrowserComponent` carries one (`PresetBrowserComponent.h:75`).
Corrected in place below. Line numbers throughout this chapter predate Chapters 4 and 5; treat them as
approximate.

### 6.1 — `HarmonicEditor` zoom/slope control-bar sizing

Two related bugs, both in `src/Generators/OvertoneGenerator/Units/HarmonicEditor.h/.cpp`'s control bar
(the "Zoom:"/"Slope:" labels + sliders under the harmonic editor).

**(a) Zoom/Slope labels ellipsize below large window widths.** `HarmonicEditor.cpp:81-89` gives each label
a width of exactly `controlBar.getWidth() / 16` — a fixed proportional fraction with no minimum floor and
no measured-text sizing:
```cpp
const int controlWidth = controlBar.getWidth() / 4;
const int labelWidth = controlWidth / 4;               // = controlBar width / 16
```
Worse, `controlWidth` is computed as if 4 zones exist, but only 2 (`zoomZone`, `slopeZone`) are ever sliced
off (lines 84-89) — the other half of `controlBar`'s width is silently unused dead space, not reclaimed
for the two zones that do exist. Below a large-enough window width, `labelWidth` shrinks under what
`"Zoom:"`/`"Slope:"` need at `juce::Label`'s default 0.7 minimum-horizontal-scale, so JUCE starts
ellipsizing (no custom ellipsis code exists — this is stock `Label` behavior).

- [x] Stop wasting half of `controlBar`'s width — slice only two zones from its actual full width, not a
  width computed for four.
- [x] Give each label a width floor from measured text (`juce::Font::getStringWidth("Zoom:")`-based),
  not a fixed proportional fraction, so it can't shrink below what the text actually needs.

**(b) Text bleeds into the phase-slider row at high zoom.** `HarmonicEditor.h:54-55`'s zoom slider range
is `minZoom=5`..`maxZoom=40` (pixel width per harmonic column, not a 0–1 fraction — flagging this
explicitly since the developer described the threshold as "zoom above about 0.8", which most likely means
roughly 80% of the slider's own travel, i.e. `harmonicSliderWidth ≈ 33`, not a literal 0.8 value anywhere
in the code — worth confirming). The harmonic label's font is set to `layout.harmonicTextScale (0.561f) *
harmonicSliderWidth` (`HarmonicEditor.cpp:78`), inside a box only `layout.labelHeight + 6 = 20px` tall
(line 70). At `harmonicSliderWidth = 33` that's an 18.5px font needing ~22px of line height for a 20px
box; at the current max of 40 it's 22.4px — both overflow, worse at the top end, consistent with the
report.

> **⚠ RE-SCOPED 2026-07-25** (from the Generators history grill, Q7) — **do not implement the original
> checkbox as written.** It read: *"Lower `HarmonicEditor::layout.maxZoom` from 40 … e.g. `maxZoom ≈ 32`
> gives an 18px font in a 20px box,"* taken from the developer's own earlier suggestion to "make the max
> slightly smaller." **His position has since moved.** `harmonicTextScale = 0.561f` was "an attempt at a
> **first fix** to the text size changing when the harmonicEditor zooms in or out," and: **"I'm not happy
> with it now, so it is temporary & a better system should be implemented."**
>
> So lowering `maxZoom` would **trade away a third of the zoom range to preserve a mechanism he has
> disowned** — treating the symptom while entrenching the cause. The label font is currently a bare linear
> multiple of the column width (`harmonicTextScale * harmonicSliderWidth`) drawn into a fixed-height box
> (`labelHeight + 6 = 20px`), so the two scale independently and inevitably collide at the top of the range.

- [x] **Design a replacement for the linear text-scaling mechanism.** ✅ **SETTLED 2026-08-08 — use
  `BaseComponent::resolveTextHeight()`, i.e. size the label from its box rather than from the column.**
  Of the four directions originally listed, this one stopped being hypothetical: Chapter 4.4 **built** the
  mechanism, and `TuningComponent` is the worked precedent — the identical defect (a font derived from an
  authored constant with no relation to the box it lands in) was fixed there by capping the height against
  the content box, which removed the clipping *by construction* rather than by tuning a number.
  **`maxZoom` stays at 40** — the whole point is that text fit stops constraining the zoom range.
  - The rejected alternatives, for the record: **let the label box grow with zoom** (preserves the
    "labels grow as you zoom" feel most directly, but keeps two independently-scaling quantities that must
    be kept in agreement — the exact shape of the current bug); **clamp the computed font** (a cap bolted
    onto the linear mechanism rather than a replacement for it, so `harmonicTextScale` survives); and
    **drop labels above a size threshold** (mirrors the existing `textWidthThreshold` hiding, but answers
    "the text is too big" with "show no text", losing information at exactly the zoom level where the
    user is looking most closely).
  - **⚠ Check the analogy holds before implementing.** `resolveTextHeight()` caps against the *content
    box*, and the harmonic label's box is `labelHeight + 6 = 20px` — a constant, not a config-derived
    content box. Confirm the harmonic label actually goes through `BaseComponent`'s box model (it is
    drawn inside `HarmonicEditor`, which does derive `BaseComponent`) rather than assuming it; if the
    label's 20px box is not a real content box, the fix is to make it one, not to bypass the helper.
- [x] Once the mechanism is settled, **remove `harmonicTextScale` from `Layout`** rather than moving it into
  the new `HarmonicEditorConfig` (see 4.3, which explicitly excludes it from extraction).
- [x] **Verify**: confirm with the developer that "zoom" here does mean this control (not
  `GlobalScaleManager`'s separate 0.5–1.0 UI-scale ladder, which doesn't touch this component at all per
  this bug's own investigation) before landing the fix.
- [x] **Verify — manual. ✅ CONFIRMED by the developer 2026-08-09.** Dragged the zoom slider to its max;
  harmonic-number labels no longer overlap the phase-slider row. **The screenshot baseline is taken at the
  default zoom of 15 and cannot see this** — the bug only appears near `maxZoom`, and nothing renders that
  state, so this confirmation is the only evidence the fix works and it is not reproducible from here.


**✅ 6.1 DONE 2026-08-08, one commit. Chapter 6's live items are now all closed.** Verified at **27/27
screenshots**, unit suite green, `check_comments.py` 0/98.

**(a)** The bar now splits in two rather than in four, reclaiming the abandoned right-hand half, and
`controlLabelWidth()` measures the text: preferred `zone/4`, floored at measured width, capped at
`zone/2` so the slider always keeps half. "Zoom:" and "Slope:" render in full.
**⚠ The API this section named is deprecated:** `juce::Font::getStringWidth` carries
`[[deprecated]]` in JUCE 8 (`juce_Font.h:546`). Used `juce::GlyphArrangement::getStringWidthInt`, which
is also what `juce::Label::attachToComponent()` uses internally — so the measurement cannot disagree with
the widget doing the drawing.

**(b)** `harmonicTextScale` is **deleted**, per the settled ruling. `harmonicLabelFontHeight()` derives
the font from the label strip's height minus the label's own border, so overflow is impossible by
construction and `maxZoom` stayed at 40.

**⚠ The caveat filed during scoping was correct: `resolveTextHeight()` could not be called.** It caps
against *the calling component's* content box, and these labels are plain `juce::Label` children of the
content panel — no content box of their own, and `HarmonicEditor`'s own box is the whole editor. **The
principle transferred; the call did not.** Worth remembering as the general shape: "reuse the helper" and
"apply the helper's rule" are different rulings, and only the second one held here.

**The visible change is far smaller than the arithmetic implies.** At the default zoom of 15 the font
moves from `0.561 × 15 ≈ 8.4px` to 14px — but `juce::Label` renders via `drawFittedText`, which was
already shrinking the text to fit a box only `columnWidth + 6` wide, so the labels look much as before.
**The screenshot diff is almost entirely the control bar.** The concern that deleting the zoom-tracking
would visibly enlarge every label did not materialise, and it is worth knowing *why* rather than treating
the quiet result as luck.

**Side effect:** the bare `3`/`6` literals in the label's `setBounds` became `Layout::harmonicLabelInflation`.
The font is derived from that number now, so leaving it unnamed would have hidden an input to a size
calculation.

### 6.2 — `TuningComponent`: coarsePitch/frequencyOffset clipping + missing background

> **⚠ The clipping half of this section is SUPERSEDED — do not implement it from here.** Scoping 4.4 on
> 2026-07-26 folded it into that chapter's Proof 2. The reason: `TextLabelDraggableComponent::paint()`
> sizes its font from a flat `config.getTextHeight()` derived from **neither** the box's width nor its
> height, so a flat `textHeight` field only re-hardcodes the same mismatch. The settled fix is
> `textHeight`-as-a-**max**, with the real size derived from the post-margin/post-padding box — which
> needs `EdgeConfig` to exist first. **4.4 must land before this is revisited.** The *missing background*
> half below is independent and still lives here.

Two bugs in `src/Graphics/Units/TuningComponent.cpp`/`TextLabelDraggableComponent.cpp`, worth doing
together since both touch the same file's `resized()`.

**(a) Font too tall for the coarsePitch/frequencyOffset boxes.**
`TextLabelDraggableComponent.cpp:71-72` hardcodes the rendered font height, ignoring the component's own
box size entirely:
```cpp
auto font = FontManager::getInstance().get(config.getFont());
g.setFont(font.withHeight(18.0f));   // fixed regardless of box height
```
`TextLabelDraggableConfig` (`src/Graphics/Configs/Components/TextLabelDraggableConfig.h:41-81`) has no
text-height field to read instead. Box height itself is a `TuningComponent::resized()` layout artifact,
not a config value: the left half (octave/semitone/cent, `drawLeftComponent`, `TuningComponent.cpp:82-100`)
computes `16px`-tall boxes; the right half (coarsePitch/frequencyOffset, `drawRightComponent`,
`TuningComponent.cpp:102-112`) computes only `11px`-tall boxes — both smaller than the hardcoded 18px
font, the right side clipping worse, matching the report.

- [x] Add a text-height field to `TextLabelDraggableConfig` (per this plan's Chapter 4.3 candidate list)
  and have `TextLabelDraggableComponent::paint()` read it instead of the hardcoded `18.0f`.
- [x] Decide the actual value(s): likely needs to differ between the left half (16px boxes) and right
  half (11px boxes) unless `TuningComponent::drawRightComponent()`'s box-height formula
  (`TuningComponent.cpp:104-106`) is widened instead — either fixes the clip, but they're different levers
  (font down vs. box up); pick one deliberately rather than both by accident.

**(b) No background is painted at all.** `TuningComponent::paint()` (`TuningComponent.cpp:56-61`) only
draws an outline (`g.drawRect`), never a fill — and `TuningConfig`
(`src/Graphics/Configs/Units/TuningConfig.h:42-81`) has no `backgroundKey`/`StateColorType` field to draw
from in the first place (confirmed via grep: no `TuningComponent_Background` key exists anywhere in
`ConfigKeys.h`). This is a missing field, not an unused one.

- [x] Add a `backgroundKey` (`ConfigKeys::StateColorType`) field to `TuningConfig`, a matching
  `TuningComponent_Background` key in `ConfigKeys.h`/`ConfigFactory.cpp`, and a `g.fillAll(...)` call in
  `TuningComponent::paint()` before the existing outline draw.
- [x] **Verify**: `python scripts/run_screenshot_tests.py --details` — confirm the new background renders
  and doesn't regress the existing outline.


**✅ 6.2 IS NOW ACTUALLY COMPLETE — 2026-08-08. Its (b) half was still open, despite this plan saying
otherwise for two weeks.**

**⚠ The Status section claimed "6.2 was folded into 4.4 and is fixed". That was half right, and the
wrong half was load-bearing.** 4.4 fixed **(a)**, the clipping — `textHeight` exists on
`TextLabelDraggableConfig` and is capped by the content box. **(b), the missing background, was never
touched**: `TuningConfig` had no `backgroundKey` and `TuningComponent::paint()` drew only `drawRect`.
Found by checking the claim against the code rather than trusting it, which is exactly what
`CLAUDE.md` says to do with a doc asserting its own completeness. **The checkboxes were never ticked —
that was the visible signal, and it disagreed with the prose above it.**

**(b) implemented now:** `TuningComponent_Background` key, a `backgroundKey` field on `TuningConfig`, and
a fill in `paint()`. **Not `g.fillAll(...)` as this section specified** — same box-model drift 6.4 had.
It is `fillRect(getBorderBounds())`, drawn *before* the outline so the stroke sits on top of its own edge
rather than being half covered by the fill.

**The bug was invisible because an ancestor was covering for it.** `TuningPanelComponent` is deliberately
transparent (a pure layout wrapper), so the fill a user actually saw came from the oscillator panel two
levels up. The unit now paints its own surface instead of depending on whatever it happens to sit inside.

**`ConfigFactoryTests` needed the new argument**, same as 6.4 — the unit suite, not the compiler alone, is
what surfaces a config signature change, since the test is the only non-factory construction site.

Verified at **27/27 screenshots** (three re-approved: both `TuningComponent` keys and
`TuningPanelComponent`), unit suite green, `check_comments.py` 0/98.

### 6.3 — Header close/minimize color scheme — match the preset browser's palette

The developer's own framing: keep `HeaderButton_*` and `PresetBrowserButtonIcon_*`/`PresetBrowserMenu_*`
as separate config keys (no merging), but bring their actual colors in line so the two don't look like
they're from different skins. Current values (`ConfigFactory.cpp`):

| Role | Header (`HeaderButton_*`, :67-72) | Preset browser (`PresetBrowserButtonIcon_*`/`PresetBrowserMenu_*`, :135-140) |
|---|---|---|
| Background | `Text_header` base / `Foreground_2` hover / `Color_1` select | `Background_2` base / `Background_3` hover / `Selected` select |
| Outline | `Foreground_2` base / `Color_1` hover / `Foreground_2` select | `Foreground_2` base / `Foreground_3` hover / `Foreground_2` select |
| Text/Icon | `Foreground_2` base / `Foreground_3` hover / `White` select | `Text_alt` base / `Text_header` hover / `White` select |

Outline already matches closely; Background and Text/Icon are structurally different palettes (header
leans on the `Text_header`/`Color_1` accent-blue scheme, preset browser uses the neutral
`Background_2/3/Selected` ramp).

- [x] Repoint `HeaderButton_Background` (`ConfigFactory.cpp:67-68`) to the
  `Background_2`/`Background_3`/`Selected` triple (matching preset browser's background ramp).
- [x] Repoint `HeaderButton_Text` (`ConfigFactory.cpp:71-72`) to `Text_alt`/`Text_header`/`White`
  (matching preset browser's text/icon ramp).
- [x] Leave `HeaderButton_Outline` as-is — already close enough to preset browser's outline values.
- [x] **Verify — manual**: side-by-side visual check of the header close/minimize buttons against the
  preset browser buttons; confirm they now read as the same visual family.
- [x] **Verify**: `python scripts/run_screenshot_tests.py --details` — this is a deliberate visual change,
  so re-approve the affected baselines rather than treating a diff as a regression.


**✅ 6.3 DONE 2026-08-08, one commit.** Both repoints applied exactly as specified; the outline left
alone as specified. Verified at **27/27 screenshots**, unit suite green, `check_comments.py` 0/98.

**Six baselines changed, and the diff overlay confirmed the change is correctly scoped**: `CloseButton`
and `MinimizeButton` (86.22% each — they *are* the change), `OscillatorHeader`/`ModulationHeader`
(8.10%/4.05%), and `OscillatorPanel`/`ModulationPanel` (0.54%/0.41%, because the panels carry header
strips). The overlay showed red on the two rightmost buttons only, with the preset-browser region
untouched — i.e. the repalettising did not bleed into the neighbours it was meant to match. All six
re-approved as a deliberate visual change.

**The keys stayed separate, per the developer's framing — matching values, not shared keys.** The two
surfaces are not co-located in the `StateColorType` sense, so sharing a key would couple their *future*
restyling rather than merely aligning them now. **The duplicated values are therefore deliberate and are
not a `StateColorConfig` extraction candidate** — recorded at the config site and in `HeaderComponent.md`
so a later dedup pass does not "fix" it.

**⚠ One divergence remained by decision, and it did not survive contact with the running plugin.**
`HeaderButton_Outline`'s **hover** was left on `Color_1` where the browser uses `Foreground_3`. The
section said to leave the outline alone and that was followed — but it was the *only* thing separating
the two families. Flagged here as "worth a look during the manual check; if it reads wrong, it is a
one-line change." **Both halves of that prediction were correct.**

- [x] **Verify — manual. ✅ DONE 2026-08-09 — and it FAILED, which is the point of the check.** The
  developer's report: *"no match, outline on hover is blue for minimize and close while on preset stuff
  it does not change, icon turns white correctly. clicking shows correct colors."* So idle matched,
  select matched, the icon ramp matched — **hover alone broke the family**, exactly where the flag said
  to look.
- [x] **Fix applied 2026-08-09, one line:** `HeaderButton_Outline`'s hover repointed `Color_1` →
  `Foreground_3`. The comment above it, which documented the divergence as deliberate, was rewritten to
  document the match instead; the block above `HeaderButton_Background` was widened from "background and
  text" to "all three ramps".
  - **The numbers explain why "already close enough" was wrong.** `Foreground_2` is `#0E222B` and
    `Foreground_3` is `#11242D` — three units apart per channel, i.e. the browser's outline *visibly does
    not change* and its icon carries the entire pointer cue. `Color_1` is `#1C8CC4`. The header was not
    "a slightly different hover", it was the only control in the strip that flared bright blue.
  - **⚠ The verification here is the developer's eye and nothing else.** Re-ran at **32/32 screenshots,
    0.00%** — *no baseline moved, correctly and unavoidably*, because the suite renders idle state only
    and this change exists exclusively in the hover state. A green run proves the fix touched nothing it
    should not have; it cannot prove the fix works. Unit suite fully green, `check_comments.py` 0/106.
  - **The transferable lesson: a colour decision defended on paper is not verified until it is seen.**
    "The outlines were already close" was a judgement made by reading two hex ramps side by side in a
    config file, and it did not survive a pointer moving across the real widget. Recorded in
    `HeaderComponent.md`.
### 6.4 — Preset browser: background fill  *(folder/subfolder support split out to Chapter 7)*

Two related findings, but of very different sizes — flagged separately so the second doesn't get
underestimated.

**(a) Background doesn't span full width — small fix.**
`PresetBrowserComponent::paint()` (`PresetBrowserComponent.cpp:53-55`) is empty — there is no
component-level background fill at all today. What currently reads as "the background" is actually each
child (the back/forward/menu `ButtonIconComponent`s, and the `MenuDropdownComponent` trigger box) painting
its own bounds independently; `resized()` (`PresetBrowserComponent.cpp:57-72`) deliberately carves the
dropdown's rect out of the middle, excluding button widths + gaps on each side, so the dropdown's own fill
only ever spans that middle strip, not the browser's full width.

- [x] Add a background fill in `PresetBrowserComponent::paint()` for a unified full-width background
  behind the buttons + dropdown (needs its own config field/key, following the same pattern as 6.2(b)
  above — check whether `PresetBrowserConfig` already has anything suitable before adding a new one).
  **⚠ NOT `g.fillAll()` over `getLocalBounds()`, as this checkbox originally said** — Chapter 4.4 made
  `fillAll()` the one call that silently defeats the box model, and `PresetBrowserComponent` carries a
  margin (`PresetBrowserComponent.h:75` forwards `config.getMarginKey()`), so `fillAll()` would flood the
  margin band. Use `g.fillRect(getBorderBounds())`, matching what `TextLabelDraggableComponent::paint()`
  and the other converted components already do.
- [x] **Verify**: `python scripts/run_screenshot_tests.py --details`.

**(b) Folder/subfolder test data — MOVED OUT 2026-08-08.** This half is not a data-authoring task and
not a UI bug; it is three unbuilt features. **It is now Chapter 7** — see there for the full investigation
(no directory scanning exists, no nested-menu UI, and `ListHolder` builds one live child per row with no
virtualization). Nothing about it belongs in this chapter's bug-fix frame.


**✅ 6.4 DONE 2026-08-08, one commit.** Verified at **27/27 screenshots**, unit suite green,
`check_comments.py` 0/98.

**`PresetBrowserConfig` gained its first colour field ever.** It had been the project's example of a
*purely compositional* config — zero colour keys, all visual identity delegated to the child keys it
holds, matched by an empty `paint()`. `backgroundKey` ends that, so the config is now the same shape as
`TuningConfig` (a unit that draws one thing itself). Both mirrored docs asserted the old property in
prose and have been corrected; **that claim was load-bearing documentation, not a passing remark.**

**The `fillAll()` drift caught during scoping was real and would have broken the box model.** The fill is
`fillRect(getBorderBounds())`. The diff overlay confirmed the fix is exactly right: red appears **only in
the gaps** `resized()` leaves between the buttons and the dropdown — the controls themselves are
unchanged — which is precisely the "background doesn't span full width" the developer reported.

**One incidental fix:** `ConfigFactoryTests.cpp` constructs `PresetBrowserConfig` directly and had to
take the new argument. Worth noting that the unit suite, not the compiler alone, is what surfaces a
config signature change — the test is the only non-factory construction site.

**Colour choice is `Background_2`, matching the controls that sit on it**, so the strip reads as one
surface carrying outlined controls rather than a row of tiles floating on the header. That is a visual
judgement, not a derived value — **easily changed if it reads wrong in the running plugin.**

### 6.5 — `SampleAccurate` pitch updates are capped at host-block granularity (JUCE constraint, not a local bug)

Different in kind from 6.1–6.4: not a fixable local bug, a JUCE/VST3 architectural ceiling. The developer
found via DAW automation (a live sweep on a tuning parameter) that pitch retuning visibly happens in
discrete steps that look aligned to the host's buffer size, not every sample or even every
`pitchRetunePeriodSamples` (64) — undermining the whole point of the pitch-modulation plan's
`SampleAccurate` strategy for the one case (host automation) that currently drives these parameters at
all.

**Root cause, confirmed from the vendored JUCE source itself** (`lib/JUCE/modules/
juce_audio_plugin_client/juce_audio_plugin_client_VST3.cpp`), not inferred: `processParameterChanges()`
(lines 3615-3660) takes **only the last point** in each parameter's per-block automation queue —
```cpp
if (const auto change = getPointFromQueue (paramQueue, numPoints - 1))   // line 3653
{
    if (auto* param = comPluginInstance->getParamForVSTParamID (vstParamID))
        setValueAndNotifyIfChanged (*param, (float) change->value);
}
```
— and applies it exactly once, at the very top of `process()` (line 3710), *before* the entire block is
rendered (`processAudio<float>(data)`, line 3730). This holds regardless of how many distinct automation
points the host itself queued for that block — every point except the last is silently discarded, never
exposed to `AudioProcessor` subclass code at all. So the APVTS atomic tuning parameters — read every
sample by `OvertoneEngine`'s dirty-check — physically cannot change value more than once per host
`processBlock` call when driven by host automation. `SampleAccurate`'s per-sample check and `Periodic`'s
64-sample cadence are both already finer-grained than anything that could ever arrive; the ceiling sits
entirely upstream of `OvertoneEngine::processBlock()`, in JUCE's own VST3 wrapper. `retuneHarmonics()`/
`tuningParametersChanged()` are doing everything correctly with the one value per block they're handed —
this is not a defect in this plugin's own retuning code.

- [→] **MOVED to §6.5's own plan 2026-08-09** (see the placement ruling below). Independently confirm
  empirically: automate one **continuous** tuning parameter (`coarsePitch` is
  cleanest — a continuous `AudioParameterFloat`, unlike the stepped `octave`/`semitone`/`cent`/
  `frequencyOffset`) across a sustained held note, export a WAV, and measure the sample-distance
  between detected frequency steps. A tight cluster around the DAW's actual buffer-size setting confirms
  the mechanism from an independent, empirical angle.
  - **⚠ `analyze_pitch_steps.py` NO LONGER EXISTS and must be rewritten.** It was a stdlib-only Python
    diagnostic written 2026-07-17 and left in that session's scratchpad, which has since been cleared —
    verified absent from the repo 2026-08-09. It was never moved somewhere durable, exactly as this
    checkbox's original wording warned it should be. **Budget for writing it, not for finding it**, and
    put it in `scripts/` this time.
- [x] **Decide what to do about this.** ✅ **DECIDED 2026-08-08 — (b), fork the wrapper.** The developer
  chose the larger path deliberately, over the cheaper "accept and document" option and over verifying
  empirically first. So `SampleAccurate` is to actually become sample-accurate under host automation,
  not merely justified by future internal modulation sources.
  - **✅ PLACEMENT RESOLVED 2026-08-09 — it gets its own dedicated plan.** The developer ruled it out of
    this plan entirely. (b) means customizing or
    forking the vendored VST3 wrapper, because JUCE's public `AudioProcessor` API never exposes the
    discarded intermediate points to plugin code. That is "a substantially bigger undertaking than
    anything else in this plan, likely deserving its own dedicated plan rather than a Chapter 6
    checkbox." **That assessment did not change when the option was chosen — it is exactly why the
    option is the expensive one.** Chapter 6 is scoped as UI bug fixes; this is a DSP/host-integration
    change touching vendored third-party code, so it fails this chapter's own frame the same way 6.4(b)
    did before it became Chapter 7. The difference from 6.4(b) is scale: that one was still UI work and
    could stay in this file as a chapter, whereas this one touches the audio path and a vendored
    third-party module, so it earns a file rather than a heading.
  - **Nothing about §6.5 is unfinished *here* any more** — the diagnosis, the two options and the reason
    (b) won are recorded above and are the new plan's starting material. **This section is now a
    reference, not a work item.** Everything left to do moved with it.
  - **Do the empirical confirmation first, in that plan** (the checkbox above, now marked moved). It is
    cheap, it is the only
    thing that proves the diagnosis rather than inferring it from reading the wrapper, and a fork built
    on a misdiagnosis is the worst possible outcome here. Note its diagnostic script has to be rewritten.
  - The two options as originally written, kept because the rejected one carries the reasoning for why
    `SampleAccurate` exists at all:
  - **(a) Accept as a documented JUCE/VST3Wrapper limitation.** `SampleAccurate` still has a real reason
    to exist for any *future* per-sample-internal modulation source (an LFO/envelope writing to these
    same parameters directly at audio rate, once `ModulationRouter` exists) — it just can't be exercised
    by host automation alone today. Cheapest path; changes nothing in code.
  - **(b) Bypass JUCE's default collapse and read `data.inputParameterChanges`'s multiple points
    directly**, splitting/retuning within the block at each point's own `offsetSamples` instead of
    trusting the single collapsed value. Would require customizing or forking the vendored VST3 wrapper
    (JUCE's public `AudioProcessor` API never exposes the discarded intermediate points to plugin code
    today) — a substantially bigger undertaking than anything else in this plan, likely deserving its own
    dedicated plan rather than a Chapter 6 checkbox if chosen.
- [x] `docs/lessons.md`: capture this regardless of which path is chosen — "a `PitchUpdateStrategy`'s
  cadence is capped by JUCE's VST3Wrapper collapsing a block's automation queue to its last point,
  applied once before the block renders" is exactly the non-obvious-discovery shape `lessons.md` exists
  for.
  **✅ Done 2026-08-09**, tagged `#juce,vst3,parameters,dsp,architecture`. **Written before the fork
  starts, on purpose** — the finding is what justifies the fork, so it must survive independently of
  whether the fork ever ships. It records the mechanism, the two-strategies-are-equivalent-today
  consequence, and the fact that the diagnosis is read from source and still owes an empirical check.
- [~] **N/A — (b) was chosen, not (a).** If (a) had been chosen: add a note to `docs/conventions.md`'s
  existing `PitchUpdateStrategy` entry that
  both strategies are host-automation-equivalent today, pending a genuine internal (non-host-driven)
  modulation source.
  - **The observation itself is still true and is not lost** — it is in the `lessons.md` entry above.
    What (a) would have added is a *convention* saying the equivalence is permanent and accepted, and
    that is exactly the claim (b) exists to falsify. Writing it now would have to be un-written later.

### 6.6 — Tuning fields don't refresh when their parameter changes externally (host automation, undo, future preset load)

Small and contained — not another 6.5. `TextLabelDraggableComponent::paint()`
(`TextLabelDraggableComponent.cpp:67-79`) already reads the live parameter value fresh on every
repaint (`parameter.convertFrom0to1(parameter.getValue())`, line 74), so this isn't stale cached data —
nothing ever *calls* `repaint()` when the value changes from outside the widget itself. `repaint()` is
only invoked from `mouseDrag()`/`mouseDoubleClick()` (lines 56, 64) — i.e. only when the user drags or
double-clicks that exact label. `TuningComponent` (the only current owner — five instances, for
octave/semitone/cent/coarsePitch/frequencyOffset, `TuningComponent.cpp:25-29`) never registers any
listener for these parameters at all. `HarmonicEditor` already shows the correct pattern for its own
harmonic volume/phase sliders: it registers as `juce::AudioProcessorValueTreeState::Listener` and
dispatches `juce::MessageManager::callAsync` in `parameterChanged()` to update on the message thread —
`TuningComponent` never adopted the equivalent.

**Recommended fix — put the listener on `TextLabelDraggableComponent` itself, not on `TuningComponent`.**
It already holds a direct `juce::RangedAudioParameter&`, and JUCE parameters support listeners natively
via `juce::AudioProcessorParameter::Listener` — a lighter, different mechanism than the APVTS-level
`Listener` interface `HarmonicEditor` uses, needing no `ParameterRegistry`/APVTS dependency, so it stays
a project-agnostic `Graphics/Components/` class. Fixing it here means every future consumer of this
component gets correct automation-following behavior for free, instead of every owner needing to
remember to wire it up individually — only one owner exists today, but this is the same
shared-widget-over-owner-side-workaround default this project already uses elsewhere.

- [x] Have `TextLabelDraggableComponent` implement `juce::AudioProcessorParameter::Listener`; call
  `parameter.addListener(this)` in its constructor and `parameter.removeListener(this)` in its destructor.
- [x] In `parameterValueChanged(int, float)`, dispatch `juce::MessageManager::callAsync` (matching
  `HarmonicEditor`'s own pattern) to call `repaint()` on the message thread — guard the lambda with a
  `juce::Component::SafePointer<TextLabelDraggableComponent>`, since the async hop can outlive the
  component; worth checking whether `HarmonicEditor::parameterChanged`'s existing `[this, i, newValue]`
  capture has the same latent risk while this is fresh in mind.
- [x] `parameterGestureChanged(int, bool)` needs no real implementation — an empty override satisfying
  the interface's other pure virtual.
- [x] **Verify**: `python scripts/run_screenshot_tests.py --details` — no visual change expected (this is
  a live-behavior fix; screenshot tests only cover the static/idle render).
- [x] **Verify — manual. ✅ CONFIRMED by the developer 2026-08-09** — automated from the host, the
  on-screen tuning value now follows instead of staying frozen at whatever it showed at
  plugin-open or last manual drag. **Nothing automated covers this** — screenshots are idle-state, and the
  unit suite never drives a parameter from another thread, so the green run above said only that the code
  compiled and changed no static render. Undo and preset load exercise the same path and are now
  reasonable to assume working, though only host automation was actually exercised.


**✅ 6.6 DONE 2026-08-08, one commit.** Implemented exactly as recommended, on the component rather than
on its owner. Verified at **27/27 screenshots with no visual change** — correct, and also the point:
this is live-behaviour, and idle-state renders cannot see it. Unit suite green, `check_comments.py` 0/98.

**The destructor had to come back.** The 2026-08-08 empty-destructor sweep had removed
`~TextLabelDraggableComponent()` three commits earlier; it now exists again to call
`parameter.removeListener(this)`. **That is the convention working as written, not a reversal** — the
rule is "no *empty* destructor", not "no destructor" (`conventions.md` → "Empty destructors"). Worth
noting as the first case where the sweep and later work interacted.

**⚠ FINDING — the check this section asked for came back positive.**
`HarmonicEditor::parameterChanged` captures **raw `this`** in both its `callAsync` lambdas
(`HarmonicEditor.cpp`, the `_volume` and `_phase` branches). Its destructor calls
`removeParameterListener`, which stops *future* calls but **cannot recall a lambda already in the message
queue** — so a parameter change landing just as the editor is destroyed dispatches into freed memory.
Concretely: close the plugin window while a harmonic parameter is being automated. Same bug class 6.6
just fixed here, which is why the fix used a `SafePointer`.
- **Not fixed** — out of 6.6's scope, and the section asked only that it be checked. **The fix is the
  same two lines used here.** Filed in Known issues.

### 6.7 — `HarmonicEditor` outline/border doesn't cover its own control bar, and drops a pixel on scroll

Two related outline bugs, both traced to the same structural cause: `HarmonicEditor` uses a
`PanelComponent` (`harmonic_border_panel`) purely for its background+outline, but its bounds and its
scrollable child's bounds were never set up to make that outline behave like a single, continuous frame
around the whole widget.

**(a) The border doesn't extend down over the zoom/slope control bar.** `HarmonicEditor::resized()`
(`HarmonicEditor.cpp:46-56`) slices the control bar (`controlBarHeight=12`) and a gap (`controlGap=4`)
off the *bottom* of `HarmonicEditor`'s own bounds **before** calling `repositionViewport(bounds)`, which
then does `harmonic_border_panel->setBounds(viewportArea)` (`HarmonicEditor.cpp:255`) — so
`harmonic_border_panel`'s own rectangle (and therefore its `PanelComponent::paint()`-drawn outline,
`PanelComponent.cpp:41-53`) only ever covers the area *above* the control bar. The control bar itself is
never inside any bordered region at all; it's laid out directly against `HarmonicEditor`'s own bare
background.

**(b) The outline appears to lose a pixel on the left once you scroll.** `harmonic_content_panel` — the
component that actually scrolls inside `harmonic_viewport` — is *itself* a full `PanelComponent`
(`HarmonicEditor.cpp:25`, `ConfigKeys::HarmonicContentPanel`), so it paints its **own** background +
1px outline around its own bounds (0,0 to `harmonicSliderWidth * harmonicAmount` × visible height,
`HarmonicEditor.cpp:257-259`) — redundant with `harmonic_border_panel`'s outer outline, since the content
panel was never meant to be its own bordered element, just the scrollable content. At rest (scrolled to
`x=0`, the viewport's default "anchored left" position), the content panel's own left-edge outline line
sits immediately behind `harmonic_border_panel`'s `.reduced(1)`-inset viewport edge
(`HarmonicEditor.cpp:256`) — close enough to read as one continuous frame. The moment you scroll away
from `x=0`, that inner line scrolls out of view along with the rest of the content, while the *outer*
border panel's own outline doesn't move at all (it's a sibling of the viewport, not affected by scroll
position) — so what disappears is specifically the content panel's own redundant self-outline, not the
real border. **This explanation is grounded in the component structure but not yet visually confirmed —
worth a quick look at a screenshot/live render before committing to the fix below**, since I can't see
actual pixels from source alone.

- [x] Restructure so `harmonic_border_panel` spans `HarmonicEditor`'s **full** bounds (control bar
  included), with the viewport and the control bar both laid out as its children/content — rather than
  slicing the control bar off *before* the border panel gets a rectangle at all.
- [x] Stop giving `harmonic_content_panel` its own background+outline — it's scrollable content, not a
  bordered element in its own right; either use a plain `juce::Component` for it, or give
  `PanelConfig`/`ConfigKeys::HarmonicContentPanel` a transparent/no-outline styling so nothing gets drawn
  there redundantly.
- [x] **Verify**: `python scripts/run_screenshot_tests.py --details` for the idle-state layout, then a
  manual scroll-drag check that the (now single, outer) border stays visually continuous throughout.

**Connection to the developer's proposed margin/padding config system**: the `.reduced(1)` inset
(`HarmonicEditor.cpp:256`) is a hardcoded literal duplicating `PanelComponent`'s own hardcoded outline
width (`PanelComponent.cpp:51`, also flagged in Chapter 4.3's candidate list) rather than being derived
from one shared value — exactly the kind of magic-number duplication a real padding/margin concept would
centralize. See Chapter 4.4 below, which is where the actual field design for that system now lives
(moved out of Chapter 6 since it's a config-architecture decision, not a one-off UI fix).


**✅ 6.7 DONE 2026-08-08, one commit.** Both bugs had the same structural cause and both are fixed.
Verified at **27/27 screenshots** (26 + a new `HarmonicEditor` key), unit suite green,
`check_comments.py` 0/98.

**(a)** `resized()` now gives `harmonic_border_panel` the editor's **full** `getLocalBounds()` *before*
slicing the control bar off, and `repositionViewport()` no longer positions the border panel at all —
framing the widget belongs to `resized()`, positioning the scrollable region belongs to
`repositionViewport()`. **The structure was not what this section described:** the viewport is a *child*
of the border panel and the control widgets are siblings added after it, so they already paint on top —
no reparenting was needed, only reordering. Corrected in the Reference chapter of the mirrored doc.

**(b) The premise was right and is now confirmed.** The vanishing line was `harmonic_content_panel`'s own
redundant outline scrolling away with the content, never the real border. Fixed by pointing
`HarmonicContentPanel`'s background and outline at `ColorManager::Transparent` — **the developer chose
restyling over swapping in a plain `juce::Component`**, accepting a `PanelComponent` that draws nothing in
exchange for keeping the key, its config and its screenshot entry alive. That oddity is stated at the
config site and in the mirrored doc so it does not read as an oversight.

**⚠ The bugs were invisible to the whole test suite, and that is the finding worth keeping.**
`HarmonicBorderPanel` and `HarmonicContentPanel` each had a green screenshot baseline throughout — **a
per-key baseline tests a component's own `paint()`, never how a parent arranges it**, so a bug living in
the assembly is invisible to every key involved. `HarmonicEditor` now has its own composite entry
(`ScreenshotTestRunner.cpp`), baselined *after* the fix per the developer's call. General rule now
recorded in `ScreenshotTestRunner.md`: enumerate keys to find widgets, but add composites deliberately.

**Still not covered by anything automated: the scroll behaviour.** Screenshots are idle-state, so the
central claim — the frame stays continuous *while scrolling* — rests on the structural argument plus a
manual drag check. **✅ CONFIRMED by the developer 2026-08-09**: scroll-dragged the harmonic editor, the
border stays continuous. That confirmation is the whole of the evidence for (b) and always will be
unless a scroll-state capture is ever built.

**`HarmonicContentPanel`'s standalone baseline is now a blank image, deliberately.** It asserts "this
panel draws nothing", which is exactly what regresses if its color keys are ever re-pointed.

### 6.8 — `HarmonicEditor` control bar has no breathing room (NEW, 2026-08-08)

Raised directly by the developer after seeing 6.1's render: the control bar was laid out edge to edge —
flush against the editor's bottom outline, flush against the left and right, and with its four elements
(two labels, two sliders) touching one another. His request, verbatim in intent: *a gap between the bottom
of the harmonic editor and the zoom/slope labels & sliders, plus a few pixels horizontally between each
element and between them and the left/right border.*

- [x] Add `Layout::controlBarInset` (left/right/bottom clearance) and `Layout::controlElementGap`
  (horizontal spacing between elements), both `4`.
- [x] Inset the bar before slicing it, and `reduce()` it horizontally; split the two zones from the width
  **minus one gap**, giving the slope zone the remainder so integer division cannot strand a column at the
  right edge.
- [x] **Verify**: `python scripts/run_screenshot_tests.py --details`, re-approving `HarmonicEditor` as a
  deliberate change.

**✅ Done 2026-08-08, one commit.** 27/27 screenshots, unit suite green, `check_comments.py` 0/98.

**The values live in `Layout`, not `HarmonicEditorConfig`** — following the boundary `Layout`'s own
comment states: geometry stays in `Layout`, and only what is worth editing live (zoom, slope, snap) goes
in the config. Spacing is geometry. **Note this is the one component where that boundary is documented and
deliberate**, so it is not a candidate for the usual "extract it to config" reflex.

**⚠ A 4px change repainted most of the component, and the reason is worth knowing.** The gap is taken out
of the *viewport*, not out of the widget: insetting the bar hands `repositionViewport()` four fewer
pixels, which shrinks `heightSlider` and shifts the label strip and phase row with it. The screenshot diff
is correspondingly large (12.86%) despite the change being four pixels. That is the correct trade — the
editor's overall size is its host's decision, so internal spacing has to come out of internal content —
but a reviewer seeing that diff should not go looking for a second change.

**Not covered automatically:** the baseline renders at 400x200 and the default zoom. Whether the spacing
reads well at the real editor size is a manual look, along with the two checks already owed on this widget.

### Chapter 6 wrap-up

- [x] Commit per sub-section (each is independently reviewable and testable). **Held throughout.**
- [x] **The chapter stayed open for further testing, and closed 2026-08-09.** The developer had said
  2026-08-08 that he expected more to turn up — *"we might find other things before the chapter is
  finished"* — and the policy was to extend with new sub-sections (6.8, 6.9, …) rather than open a new
  chapter for each. **It earned its keep exactly once and then closed**: the manual pass produced one new
  finding (6.3's hover divergence), which was a one-line fix inside an existing sub-section rather than a
  6.9, and nothing else. **Closing on the manual results was the agreed condition and it is met.**
  - **The frame held for the whole chapter:** this chapter is **UI bugs found during manual testing**.
    Anything that turned out to be feature work, or to need unbuilt machinery, got its own home — that is
    why 6.4(b) became Chapter 7, and why 6.5 left for its own plan. **Both exits were the frame working,
    not the chapter failing**, and the same test should be applied to whatever the next plan collects.
- [x] **Live items: 6.1, 6.2, 6.3, 6.4, 6.6, 6.7, 6.8 — ALL DONE as of 2026-08-08.**
  - **6.2 was listed as done here and was not** — only its clipping half had been folded into 4.4; the missing
    background was still open. Corrected and completed 2026-08-08. See 6.2.
  - **✅ 6.5 HAS LEFT THIS CHAPTER (2026-08-09).** Direction (fork the wrapper) was chosen 2026-08-08;
    placement was ruled 2026-08-09 — **its own dedicated plan.** Its section stays here as the written-up
    diagnosis and is no longer a work item. **Chapter 6 therefore has no open implementation left.**
  - **✅ ALL FOUR MANUAL CHECKS ARE DONE — run by the developer 2026-08-09.** None could be performed
    from a session; all four were on states no idle-state baseline renders.

    | check | result |
    |---|---|
    | 6.1 max-zoom label overflow | ✅ confirmed fixed |
    | 6.3 header/browser palette | ❌ **hover mismatch found** — outline flared `Color_1` blue where the browser does not change. Fixed same day, one line |
    | 6.6 host automation follows | ✅ confirmed fixed |
    | 6.7 scroll-drag border | ✅ confirmed fixed |

    **Three of four passed and the fourth is why manual checks are not a formality.** 6.3 had been
    *reasoned* safe on 2026-08-08 ("the outlines were already close") and the reasoning was wrong; only
    a pointer on a real widget could show it, since the divergence exists solely in the hover state.
    The flag left on that section predicted both the failure and its one-line fix.

---

## Chapter 7 — Shared menu-system wave: nested menus (NEW, split out of 6.4 on 2026-08-08)

> **Renamed 2026-08-08 after grilling.** It was filed as "preset folder/subfolder browsing", which is what
> it looked like from 6.4. It is not: the source is a stub, no preset code is touched, and the deliverable
> is the shared menu infrastructure four systems are waiting on. **Preset folders are the first consumer,
> not the subject.** The old name is kept here because it is what the Known-issues entry and 6.4 call it.

Split out of Chapter 6 by Claude's judgement, on the developer's delegation ("make a 6.8 or maybe chapter
7 … if you think this requires its own chapter"). **It is its own chapter because Chapter 6 is framed as
UI bugs found during manual testing, and this is feature work** — three unbuilt pieces, larger than the
rest of Chapter 6 combined. Keeping it inside 6.4 would have made Chapter 6 uncloseable.

**It began as a test-data task and is not one.** The original ask was "author some folder/subfolder test
presets" so the preset dropdown could be stress-tested. Investigating it found there is nothing to author
*into*: **no preset folder/subfolder browsing exists anywhere in the codebase.**

- `presetDropdown`'s contents are a **hardcoded 3-item list** (`PresetBrowserComponent.cpp:41-42`,
  `{"Default", "Preset 1", "Preset 2"}`) — no directory scanning anywhere.
- `PresetSerializer` is a pure APVTS↔XML/binary serializer with **no hierarchy concept at all** — it has
  no notion of a folder.
- There is **no nested-menu UI**. `MenuFolderComponent` — a folder row that opens a submenu — is listed in
  `docs/overviews/2026-07-04_future-architecture-snapshot.md` §1.2 as not yet built.
- `MenuDropdownComponent::ListHolder::rebuildRows` (`MenuDropdownComponent.cpp:30-42`) eagerly creates
  **one live `MenuItemComponent` child per item**, with no virtualization. Hundreds of presets in one
  folder means hundreds of real child components and a proportionally huge list height — a real
  perf/memory problem, and precisely what the developer's own stress-test scenario would expose.

**So the stress test cannot be run before the thing it stresses exists.** That inversion is the reason
this is a chapter: the test data was never the work.

### Scoping outcome (2026-08-08, via grilling)

Scoped with the developer in a `grilling` session. **The chapter's own framing was wrong, and the grill's
main output is that correction: this is a menu-system chapter, not a preset chapter.** Eight rulings.

**Three findings from the codebase reframed the whole thing before any ruling was made:**
1. **The preset browser is pure chrome.** `PresetBrowserComponent::onPresetSelected` is declared and
   forwarded but **never assigned by any owner** — selecting a preset does nothing. The only production
   `loadPacked` call is the host's `setStateInformation`; `loadXmlFile` appears solely in tests. **No
   preset file is ever loaded at runtime.**
2. **The demo does not want a preset browser.** `plugin-vision.md` §20 lists a *"placeholder preset
   browser"* for the Demo milestone. Browsing is explicitly not demo scope.
3. **`MenuFolderComponent` is not a preset component.** The vision commits it to **four** consumers —
   the effects add-menu (§4.3), the Randomization subfolder (R2), the Broadcast Scale submenu (S2), and
   deferred manual search — and says they arrive as one wave, alongside two sibling menu capabilities.


**The rulings:**

1. **Build it whole, now.** Rejected: splitting virtualization out and deferring folders to the
   MenuFolderComponent wave; deferring the chapter entirely; a throwaway minimum unblock. The developer
   chose to let preset folders be the forcing function that brings the shared menu wave into existence.
2. **UI-only, against a stubbed source.** No load path, no `PresetSerializer` change, no §11/§12 version
   stamping or preset scopes. **This dissolves the "where does folder awareness live" fork entirely** —
   with a stubbed tree there is no storage decision to make, and `PresetSerializer`'s documented contract
   ("a pure transformation of an APVTS someone else owns") stays intact.
3. **A recursive `MenuNode` struct, with selection reported by stable id.** Rejected: an index path (every
   consumer would have to re-walk the tree, and it breaks on reorder); a flat list with depth markers (the
   tree is implicit and malformed sequences are representable); a lazy child-provider callback (the best
   fit for a real filesystem, but the source here is a stub).
4. **Measure virtualization, do not build it.** Feed the stub a few hundred nodes and watch. **That is the
   stress test this chapter originally existed for** — it answers the question with a number instead of
   machinery. Virtualize only if it actually hitches, and record the measurement either way.
5. **Flyout submenus**, reusing the existing reparent-to-top-level trick. Rejected: inline accordion
   (simpler, but three levels gets tall and reads unlike the "submenu" the vision describes everywhere);
   drill-down with a back row (constant size, but hides siblings).
6. **"Don't close on select" rides along.** Flyouts force `close()` to become a cascade across open panels
   regardless, so an opt-in keep-open flag is nearly free at that moment; deferring means re-opening the
   same code. It ships with no Chapter 7 consumer — presets close on select — so it is exercised only by a
   test, which is the accepted cost. The other sibling capability (**host arbitrary child components in a
   menu item**, R4's continuous Vary slider) stays deferred.
7. **Open-state screenshots plus geometry unit tests.** See Verification below — this turned out to be
   possible, contrary to the standing assumption.
8. **A flat convenience overload survives.** `std::vector<juce::String>` builds a single-level tree using
   each label as its own id. The vision says the v1 effects menu ships flat with no categories, so the
   simple case is the common case, not a legacy path.

**⚠ The decisive architectural finding, which none of the original four forks anticipated:**
`ListHolder` — the class that actually builds and floats the row list — is a **private nested class inside
`MenuDropdownComponent`**. But **only one of the four consumers uses a dropdown trigger.** Randomization
and Broadcast Scale hang off the preset browser's **menu button** (`ButtonIconComponent` + `onMenu`), and
the effects add-menu spawns at a **right-click point** or from a keyboard button. Leaving the list welded
to the dropdown would have built folders that only the preset dropdown could ever use — failing the very
reason ruling 1 was chosen. **So `ListHolder` is promoted to a standalone `MenuListComponent`.**

```
MenuListComponent          // floats, owns rows, handles nesting + close cascade
  ^ opened by
MenuDropdownComponent      // trigger + selection  (client 1, this chapter)
ButtonIconComponent        // R2 / S2 menu button  (client 2, later)
right-click at a point     // effects add-menu     (client 3, later)
```

**Migration cost is near zero, which is what made the contract change safe to choose.** `onSelect` has
exactly **one** assignment site in the whole codebase (`PresetBrowserComponent.cpp:44`, forwarding to a
callback nobody assigns), and `MenuDropdownComponent` has two construction sites
(`PresetBrowserComponent.cpp` and `ScreenshotTestRunner.cpp`).

**Naming.** `MenuFolderComponent` is a **row**, not a panel — the vision defines it as "a folder row that
opens a submenu", so it is a sibling of `MenuItemComponent` and lives in
`src/Graphics/Components/Interactive/` per the folder-mirrors-inheritance convention. The floating panel is
`MenuListComponent`, which the vision does not name because it did not know the list was trapped inside
the dropdown.

### Contract

Once this chapter is done, the rest of the codebase can rely on:
- **`MenuNode`** — a label, an id, and children. No children means a leaf; children mean a folder. Nesting
  is arbitrary-depth.
- **`MenuListComponent`** — give it nodes and a position, and it floats a list that escapes clipping, opens
  flyouts for folders, and closes the whole cascade on an outside click. Any trigger can own one.
- **`onSelect(const juce::String& id)`** — fires for leaves only. Folders navigate; they never select.
- **Opt-in keep-open** on a leaf, so a menu can serve rapid repeated actions.
- **No preset semantics anywhere in the menu system.** The tree is data; who supplies it is the consumer's
  business.

### Steps

Sized so each checkbox is one commit.

- [x] **Introduce `MenuNode`** and the flat-to-tree conversion. Header-only value type, homed alongside
  `MenuListComponent`. No behaviour change yet — nothing consumes it.
  **✅ Done 2026-08-08.** `src/Graphics/Components/Interactive/MenuNode.h` + `MenuNodeTests.cpp`.
  27/27 screenshots unchanged (correct — nothing consumes it), unit suite green, `check_comments.py` 0/99.
  - **Homed next to the menu family, not with `MenuListComponent`** — that component does not exist until
    the next step, and the step as written assumed it did. **It is the first non-component header under
    `Components/`**, where every other file is a `*Component.h`/`.cpp` pair. That does not violate the
    folder-mirrors-inheritance rule, which governs component *classes* — but it is unprecedented, so it is
    recorded in `structure.md` and the mirrored doc rather than left to look accidental.
  - **⚠ A header nothing includes is never compiled**, so this step would have shipped unverified code.
    `MenuNodeTests.cpp` was written in the same commit for that reason as much as for coverage — it is
    what proves the header parses at all until the next step consumes it. **Worth remembering for any
    future header-only step.**
  - **⚠ Finding — `new_file.py` stamps the wrong author.** It writes `Author:  projektor-music` (the git
    user name), while all 99 existing files say `Author:  Projektor`. Kept the tool's output rather than
    hand-diverging from the project's own generator, so `MenuNode.h` is currently the odd one out. **Fix
    the script, not the file** — otherwise every future generated file repeats it. Filed in Known issues.
- [x] **Extract `ListHolder` into `MenuListComponent`**, a first-class component, with
  `MenuDropdownComponent` as its first client. **Pure refactor: no nesting, no new behaviour** — the
  screenshot baselines must not move. `OutsideClickWatcher` moves with it, since dismissal is a property of
  the floating list rather than of the trigger.
  **✅ Done 2026-08-08. Baselines did not move**, which was the success criterion. Unit suite green,
  `check_comments.py` 0/102.
  - **The floating itself moved too, not just the rows.** `MenuListComponent` now owns reparenting,
    positioning and dismissal; the trigger only says *where* the list goes, in its own coordinates, and the
    list converts. Neither class has to understand the other's coordinate space. `updateListBounds()` split
    into `listAreaInLocalSpace()` (the trigger's job) plus a call into the list.
  - **`MenuDropdownComponent` lost its `opened` flag.** The list already knows whether it is showing, so a
    mirrored bool was a second source of truth that could drift; `isOpened()` delegates.
  - **The list reports dismissal rather than closing itself** (`onDismiss`). Closing is only half of what
    has to happen — the trigger repaints too — so a list that closed itself would force every owner to
    react to a change that had already happened.
  - **⚠ Flagged for client 2:** `MenuListComponent` still takes a `MenuDropdownConfig` — the config of its
    *first client* rather than of itself. Harmless while a dropdown is the only opener, but a menu button
    opening one would be handing it a dropdown's config to style a list it does not own. It likely wants
    its own config, or a shared list-style key, when Randomization or the effects menu lands.
- [x] **Add `MenuFolderComponent`** — the folder row, with its caret affordance. Per `conventions.md`
  rule 8 it is **permanently co-located** with `MenuItemComponent` in the same list, so it shares the
  `PresetBrowserMenu_*` `StateColorType` keys rather than growing a parallel set.
  **✅ Done 2026-08-08.** 28/28 screenshots, unit suite green, `check_comments.py` 0/104.
  - **It shares the whole `MenuItemConfig`, not just the colour keys.** The step asked for the
    `StateColorType` keys; sharing the config satisfies that *and* closes the same gap for font, text
    height, row height and padding — all of which two adjacent row types must agree on or the list looks
    broken. Sharing makes the agreement structural instead of something two key sets are kept matching
    by hand.
  - **⚠ The shared drawing is duplicated from `MenuItemComponent`, and that is a real cost.** The two are
    siblings under `BaseInteractiveComponent` because the folder-mirrors-inheritance convention places
    components in a subfolder named after their **base class**, with no place for a two-level hierarchy
    inside `Interactive/`. So a row-styling change must be made twice and nothing detects the drift. The
    screenshot baseline is the mitigation. **Extract a shared base when a third row type appears** — at
    two, the duplication is cheaper than the structure.
  - **It has a baseline but no runtime consumer**, since nothing builds a folder row until the list
    learns to nest. That baseline is the only thing exercising it, and is deliberately the guard against
    the duplicated paint drifting.
  - **⚠ FINDING — `ScreenshotTestRunner::approve()` matches on `keyName` alone.** The entry was first
    registered as `PresetBrowserMenuItem`, matching the config key it styles from — the same keyName
    `MenuItemComponent` already used. `--approve PresetBrowserMenuItem` then approved the **wrong**
    entry, silently, and the new baseline stayed NEW. Renamed to `PresetBrowserMenuFolder`.
    **The baseline files never collided** (they are stored per component type), so only approval was
    ambiguous — which is the dangerous half, since it fails quietly. Filed in Known issues.
- [x] **Teach `MenuListComponent` to nest**: a folder row opens a child list beside itself, positioned to
  flip at the window edge. `close()` becomes a cascade over the open chain.
  **✅ Done 2026-08-08.** 28/28 screenshots unchanged, unit suite green with 7 new geometry cases,
  `check_comments.py` 0/105.
  - **Nesting is recursive by construction** — a submenu is just another `MenuListComponent`, so there is
    no submenu type and no depth limit. A folder row toggles.
  - **✅ THE EDGE-FLIP UNKNOWN IS SETTLED** (it was filed under "Known unknowns" when this chapter was
    scoped): prefer the right, flip left when the right edge would leave the top-level, then **clamp
    inside the window regardless**. When neither side fits, the clamp is what applies and the submenu
    **overlaps its parent**. The ranking chosen: overlapping is worse than not overlapping, and both are
    far better than invisible. A test pins each of the three cases.
  - **Only the root list watches for outside clicks.** A submenu that also watched would fire on every
    click inside its own parent, so the root's watcher asks `chainContains()`, which walks the open chain
    — a click on a submenu is outside the root's bounds but inside the menu.
  - **`resized()` closes any open submenu**, because a submenu is positioned against a row and
    re-laying-out invalidates that. Silently re-deriving the position would move a menu out from under
    the cursor.
  - **The dropdown gained a temporary `selectById()` adapter.** The list now reports a leaf id, while
    this class's public `onSelect` is still index-based until the next step — so the id is mapped back to
    an index. **That adapter exists to be deleted**; the next step removes it.
  - **⚠ The geometry tests reach rows via `getChildComponent()` and fire their public `onClick`.** That is
    the same surface a real click goes through and touches no private state — but it is worth knowing
    that this is the *only* way the nesting can be exercised at all: an open submenu needs a real
    component hierarchy, which no screenshot baseline has.
- [x] **Move `onSelect` to the id contract**, updating the one assignment site and both construction sites.
  Keep the flat overload.
  **✅ Done 2026-08-08.** 28/28 screenshots unchanged, unit suite green, `check_comments.py` 0/105.
  - **The whole index surface is gone, not just `onSelect`** — `getSelectedIndex()`, `selectItem()`,
    `selectedIndex`, and the temporary `selectById()` adapter the nesting step introduced. Verified by
    grep: no reference to any of them remains in `src/`. **This was safe because nothing outside the class
    ever consumed any of it** — `getSelectedIndex`, `getSelectedText`, `setItems` and `initialSelectedIndex`
    had zero external callers, the same as `onSelect`.
  - **The flat constructor survived and maps index→id at the boundary.** `std::vector<juce::String>` plus
    an initial index still works and delegates to the node constructor, naming the label at that index as
    the initial id. An out-of-range index yields an empty id and a blank trigger rather than an assertion,
    matching what an empty menu already did.
  - **`setNodes()` clears a selection that no longer exists** rather than falling back to the first leaf:
    a trigger showing something the user never chose is worse than a blank one.
  - **`findLeafById()` was added to `MenuNode.h`** for `getSelectedText()`, since a label can now live at
    any depth. It searches folders through but never returns one — an id belongs to a leaf — and returns
    the first match, which is exactly where the type's deliberate lack of id-uniqueness enforcement shows.
  - **`PresetBrowserComponent::onPresetSelected` became id-based too.** It only forwards what the dropdown
    hands it, so leaving it index-typed would have meant inventing an index to pass. Still assigned by
    nobody — the browser remains chrome.
- [x] **Add opt-in "don't close on select"** to `MenuItemComponent`, exercised by a unit test since no
  Chapter 7 consumer uses it.
  **✅ Done 2026-08-08.** 28/28 screenshots unchanged, unit suite green at 78 cases,
  `check_comments.py` 0/105.
  - **The flag had to live on `MenuNode` as well as the row**, which the step did not anticipate. A row
    is *built from* a node, so the tree is the only per-entry content the menu has — putting the flag
    solely on the row would leave nothing able to set it.
  - **The row reports the flag; it does not act on it.** A row owns no menu to close. `MenuListComponent`
    passes it alongside the id, and `MenuDropdownComponent` decides: a keep-open leaf skips `close()` but
    still fires `onSelect`, so only the closing differs.
  - **Two tests, because there are two things to get wrong**: that the flag reaches the callback, and that
    it reaches the row itself (`shouldKeepOpenOnSelect()`). The second matters for a future visual
    affordance distinguishing a repeatable row.
  - **⚠ `check_comments.py` rejected a comment saying "No Chapter 7 consumer sets this"** — a banned
    citation, since `chapter` is one of the bare words it matches on. Reworded to carry the reason
    without the reference. Exactly the case `CLAUDE.md` warns about when it says not to trust a narrow
    `docs/plans` grep.
- [x] **Feed the preset dropdown a stubbed nested tree**, replacing the hardcoded
  `{"Default","Preset 1","Preset 2"}`. **Comment it as a stub at the site**, so the future preset system
  replaces it rather than building on it.
  **✅ Done 2026-08-08.** `makeStubPresetMenu()` in `PresetBrowserComponent.cpp`, with two levels of
  nesting (Bass/Lead, and Lead > Plucks three deep) so folders and flyouts have real content to render.
  **"Default" stays first deliberately**, so the trigger's initial text is unchanged and the browser's
  screenshot baselines do not move — 28/28 unchanged.
  The comment says outright that a real preset source should **replace** the function rather than grow
  from it: a filesystem scan produces its own tree, and the path-shaped ids resolve to nothing.
- [x] **Measure the row-count ceiling**: build a stub of a few hundred nodes, open it, and record what
  actually happens. **Write the number into this section**, whichever way it goes. Virtualize only if it
  hitches — and if it does, that becomes its own checkbox rather than being folded in here.

  **✅ MEASURED 2026-08-08 (`MenuListScaleTests`). Debug build, 500 rows:**

  | | |
  |---|---|
  | `setNodes()` build | **1.62 ms** |
  | child components | **500** (one per row) |
  | full off-screen paint | 585 ms — *upper bound nobody pays; a window clips* |
  | resulting list height | **11 000 px** |
  | editor height | 700 px |
  | ratio | **15.7× taller than the whole editor** |
  | rows that fit in a full-height editor | **31** |

  **⚠ THE MEASUREMENT CONTRADICTS THE ASSUMPTION THIS ITEM WAS BUILT ON — do not virtualize.**
  The concern was that hundreds of rows would be slow. **Building is not slow: 1.62 ms for 500 rows.**
  And painting is bounded by the window, not by row count, because JUCE clips to the visible region —
  the 585 ms figure is a deliberate upper bound from rendering the entire 11 000 px component off-screen,
  which no window ever does.
  - **The binding constraint is height, and it bites at ~31 rows, not 500.** The list has **no height cap
    and no scrolling**, so past about 31 entries it simply extends beyond the editor and those rows become
    unreachable. A user hits that at a few dozen presets, long before any performance concern exists.
  - **So virtualization is the wrong fix and is NOT being filed.** Virtualizing would make an unusably
    tall list cheaper to build, which solves nothing. **What is actually missing is a maximum height plus
    scrolling** — and that is a real gap, filed in Known issues.
  - This is exactly why the ruling was "measure, don't build": the expensive machinery would have been
    built for a problem the numbers say does not exist, while the real one went unnoticed.

### Verification

- [x] **Open-state screenshot entries.** ✅ **Done 2026-08-08 — both obstacles solved, three baselines
  now capture an actually-open menu.** The path there is worth keeping, because the original reasoning
  was wrong twice.
  - **Obstacle 1: `showFor()` refuses a parentless anchor**, and `renderEntry()` snapshots exactly that.
    Solved with an `OpenMenuHarness` that hosts the dropdown, so the list has a real top-level to land
    on — and one whose bounds the snapshot covers. Same shape as the existing `FixedSizeHarness`.
  - **Obstacle 2: `renderEntry()` sized *after* `build()`**, so a lambda opening the menu positioned it
    against empty bounds. Solved with an **`afterSize` hook on `Entry`**, called after `setSize()` and
    before the snapshot. Optional, so every existing entry is untouched.
  - **⚠ The first flyout render came out wrong, and the screenshot is what caught it.** The harness
    initially gave the trigger its **full** width, so the list was as wide as the harness, a submenu had
    no room beside it, the edge-flip fired and the clamp put it **back on top of its parent**. The
    baseline showed the submenu covering the rows it should have sat beside. Fixed by giving the trigger
    a fixed 180px width and making the flyout entry's harness wider. **This is the open-state coverage
    justifying itself on its first run** — no geometry test would have failed, because the geometry was
    correct for the bounds it was given.
  - Three entries: `_Open` (flat list), `_OpenWithFolder` (a folder row with its caret), `_OpenFlyout`
    (a submenu beside its parent, top-aligned to its row). 28 → **31 keys**.
  - **This also unblocks open-state capture for every future menu**, and narrows the standing
    "hover/select screenshot coverage is blocked" note in `Tests/_module.md`: that note is about
    *input-driven* states, and an opened menu turns out not to be one.

- [x] **Geometry unit tests** asserting node-to-row mapping, flyout placement, and edge-flip behaviour. A
  pixel diff says something moved; these say what. Follows the standing preference for a throwaway
  `juce::UnitTest` logging real bounds over inferring layout from pixels.
  **✅ Done — 19 cases across `MenuListNestingTests` and `MenuListScaleTests`** (of 88 in the suite):
  submenu placement, the three edge-flip cases, the folder toggle, the close cascade, hover-open and its
  no-toggle rule, the depth marker handing up and down the chain, keep-open, the column rules, row-major
  order, and the whole-row height snap.
  - **They repeatedly caught what pixels could not.** The submenu alignment bug after rows moved into the
    viewport was a test failure, not a visual one — the render still looked plausible.
- [x] **Screenshot baselines must not move** for the extraction step, and *should* move for the nesting
  steps. Treat an unexpected diff in the extraction commit as a real regression.
  **✅ Held exactly.** The extraction commit (`0829cd2`) touched **zero** baseline files, and every later
  step moved them deliberately with the render inspected before approval.
  - **And the pixels caught what the tests could not, twice** — the mirror image of the point above. The
    first flyout render put a submenu *on top of* its parent, and later a 6-column submenu did the same,
    both because the bounds handed to correct positioning logic were themselves wrong. **No geometry
    assertion failed in either case.** The two layers are not redundant: tests check the arithmetic,
    baselines check the inputs.

### Known unknowns

- ~~**The flyout's edge-flip rule is unspecified.**~~ **✅ Settled 2026-08-08 while implementing** — prefer
  right, flip left, then clamp inside the window regardless, accepting an overlap when neither side fits.
  Recorded on the step above, in `MenuListComponent.md`, and pinned by three tests.
- **Nothing exercises `MenuListComponent` from a button or a right-click in this chapter.** Clients 2 and 3
  stay hypothetical until Randomization or the effects menu lands, so the extraction is designed against
  one real consumer and two documented ones. **This is the same risk SEP7 names for the `Section`
  interface** — the difference is that these consumers' trigger styles are already written down in the
  vision, which is what made the extraction decidable now rather than premature.

## Known issues / follow-ups (for whatever plan comes next)

> ### ▶ AUDITED 2026-08-09 — read this before using the list below
>
> Every entry was re-checked **against the current code**, not against its own status line. The list had
> accumulated entries that were fixed by later chapters and never struck, so **a bare read of it
> over-states the backlog by about a third.** Nothing below was deleted — the reasoning in a resolved
> entry is still worth having — but the resolved ones are named here so the next plan does not re-scope
> work that is done.
>
> **✅ VERIFIED RESOLVED — no action, despite what the entry says:**
> - **Empty destructors (22 of them)** — `0` remain in `src/`. Chapter 5 did it (17 leaves removed, 5
>   polymorphic bases kept).
> - **Four configs lack a text-height field** — `ButtonTextConfig`, `ButtonIconConfig`,
>   `MenuDropdownConfig` and `TextLabelDraggableConfig` all carry one now. Chapter 4.3's `textHeight`
>   pass covered exactly these four.
> - **`Constants.h`'s `componentScaleSteps` comment is stale** — it now correctly describes the
>   `GlobalScaleManager` editor-wide mechanism, not the deleted per-component "allotted space" one.
> - **`PanelComponentTests` hardcodes `lowerOffset`** — it now derives the boundary from the same
>   `EdgeConfig` the panel reads. The duplication comment survives in past tense, which is what made this
>   entry look open.
> - **Stale `§`-references after the `plugin-vision.md` reorder** — spot-checked `glossary.md`,
>   `conventions.md`, `lessons.md` and the whole `human-documentation/` tree against the current chapter
>   numbering; every ref resolves correctly. This was reconciled at some point and never struck.
> - **Cordic removal (three entries, incl. "`CordicTests` is almost certainly RED")** — `src/Core/Util/`
>   contains only `Constants.h`. The suite is fully green.
> - **`MenuListComponent` has no maximum height / no scrolling (two entries)**, **`coarsePitch`'s unit**,
>   **`plugin-vision.md` §7 ADSR-vs-AHDSR drift**, **`TextLabelDraggableComponent`'s unmatched
>   `endChangeGesture()`**, and **`initialize()`'s deletion** — all already marked done; listed here only
>   so the count is honest.
>
> **⚠ TWO ENTRIES UNDERSTATE THEMSELVES, and the next plan should use the corrected version:**
> - **The slider/viewport contract entry blames `BaseInteractiveSliderComponent` alone.** Both families
>   declare their own `isResizable()` pure virtual — `BaseInteractiveSliderComponent.h:49` **and**
>   `BaseViewportComponent.h:42`. It is two classes a version behind, not one.
> - **The plugin-vision grill-progress entry can no longer be verified from the doc.** It tracked
>   remaining chapters by ✅/◑/⬜ markers in the Index; **the Index has since been reformatted and the
>   markers are gone.** From chapter headings alone, §4, §10, §18 and §19 are now LOCKED and §2 Roadmap is
>   written — all four were listed as outstanding — leaving §20, §22 and §23 as the plausible remainder.
>   **Confirm with the developer rather than inferring it.**
>
> **Line references that drifted (the entries are still valid):** the `.reduced(1)` duplication is at
> `HarmonicEditor.cpp:339`, not `:276`; the `"OvertoneGenerator"` display string is at
> `ConfigFactory.cpp:322`, not `:295`.
>
> **Two gaps are implied by entries here but are not themselves filed as items:** there is still no
> `run_unit_tests.py` (the reason a red suite went unnoticed for weeks) and no `check_doc_links.py`.
> Both are new scripts, so both need the developer to ask for them.

- **⚠ `HarmonicEditor::parameterChanged` dispatches `callAsync` capturing raw `this` — latent
  use-after-free (found 2026-08-08 while doing 6.6, which fixed the same bug in
  `TextLabelDraggableComponent`).** Both the `_volume` and `_phase` branches queue a message-thread
  lambda holding a bare `this`. `~HarmonicEditor()` calls `removeParameterListener` for all 1024
  parameters, which prevents *new* callbacks but cannot cancel one already queued, so the lambda can run
  against a destroyed editor. **Reachable by closing the plugin window while a harmonic parameter is
  automated or otherwise changing.** Debug builds may not trip anything; it is a genuine dangling access
  either way.
  - **The fix is two lines**, exactly as applied in `TextLabelDraggableComponent::parameterValueChanged`:
    capture a `juce::Component::SafePointer<HarmonicEditor>` and null-check it inside the lambda.
  - Deliberately not fixed in 6.6's commit — that section's checkbox asked only that the risk be
    *checked*, and fixing a second component would have widened a scoped step.

- **⚠ Scrolling a large menu lags, reported by the developer 2026-08-08 and NOT fixed.** A 400-preset
  folder scrolls visibly poorly even after the row-major/vertical-scroll rework, which fixed the *reading
  order* and the sliced bottom row but not the smoothness.
  - **This corrects an earlier conclusion in this plan, and the correction matters.** The measurement step
    concluded "virtualization is the wrong fix" because building 500 rows costs ~2 ms and painting is
    clipped by the window. **That reasoning was about opening a menu, not scrolling one.** A snapshot pays
    the clipped paint once; scrolling pays it every frame, with 400 live `MenuItemComponent` children
    inside the viewport. So the earlier finding stands for *open* cost and does not cover *scroll* cost —
    the two were conflated.
  - **Virtualization is therefore back on the table as the likely remedy**, having been ruled out on
    evidence that turned out not to address this case. Recycling a screenful of rows would cut the live
    component count from 400 to roughly the visible dozen.
  - **Measure before building it**, same as last time — and measure the *scroll* path specifically, not
    another one-shot paint. The existing `MenuListScaleTests` is the place: it already logs a full paint,
    and wants a repeated-repaint-while-scrolled case beside it.
  - Cheaper things worth ruling out first, since they may be the whole problem: `setBufferedToImage` on
    rows or on the holder, `setOpaque(true)` where the fill is genuinely opaque (JUCE repaints beneath
    non-opaque children), and whether every row is being repainted per scroll step rather than only the
    newly exposed band.

- ~~**⚠ `MenuListComponent` has no maximum height and no scrolling.**~~ **✅ FIXED 2026-08-08**, the same
  day it was filed — the developer put 100- and 200-preset folders into the menu and the failure was
  immediate and visual: the submenu clamped to the top of the window, lost its alignment to its own
  folder row, ran off the bottom, and presets 15-100 were unreachable. Rows now live in a
  `juce::Viewport` and a floating list caps itself to the window (`fitInside()`), which **moves before it
  shrinks** — a slid menu is whole, a shrunk one has lost rows behind a scrollbar. Ideal 2204px, actual
  300px in a 300px window, all 100 rows reachable.
  - **One real bug surfaced during the fix**, caught by a geometry test rather than by eye: a submenu
    aligned itself using `getLocalPoint(this, row.getBounds())`, but a row's bounds became relative to
    the holder *inside* the viewport — so the conversion dropped the outline inset and, worse, ignored
    the scroll offset, aiming a submenu at where its row would be if the list had never been scrolled.
    Now converted from the row's own space.
  - **Virtualization is still not built and still is not the answer** — building 500 rows takes ~2 ms.
  - Left open: **no scroll-position memory** (a reopened menu starts at the top, with no "scroll to the
    selected row"), which a folder of hundreds makes noticeable.

- **⚠ The original entry, kept for the reasoning:** `MenuListComponent` had no maximum height and no
  scrolling, so a menu became unusable at about 31 rows (measured 2026-08-08, `MenuListScaleTests`). The list's height is `rowHeight × rowCount` with no
  cap, so a 500-row menu is 11 000 px tall against a 700 px editor — 15.7× — and every row past the
  window edge is unreachable. **31 rows is where it starts**, which a real preset folder reaches easily.
  - **This is not a performance problem and virtualization does not fix it.** Building 500 rows takes
    1.62 ms, and painting is clipped by the window. The missing mechanism is a height cap plus a scroll,
    not fewer live components.
  - Likely shape: cap the list at the available space below (or above) its anchor and put the rows in a
    viewport. Note `ViewportHorizontalComponent` already exists as a family precedent, though this needs
    the vertical case.
  - **Only then would virtualization become worth measuring again** — with a capped, scrolling list,
    live-component count is the remaining cost, and it was never the binding one.

- **⚠ `ScreenshotTestRunner::approve()` matches on `keyName` alone, so two entries sharing a name are
  indistinguishable to it** (found 2026-08-08 adding `MenuFolderComponent`'s entry). Approving one
  silently approves whichever it finds first and leaves the other NEW. Baseline *files* are safe — they
  live under per-component-type folders — so the collision is invisible until an approval does nothing.
  - Worked around by making the keyName unique. **The real fix is to match on component type + keyName**,
    or to reject an ambiguous name outright rather than picking one.
  - Note the natural naming instinct causes this: an entry's keyName usually mirrors the `ConfigKeys`
    enumerator it is built from, and **two component types sharing one config key is normal** — exactly
    what the co-location rule encourages.

- **⚠ `scripts/new_file.py` stamps `Author:  projektor-music` where every existing file says
  `Author:  Projektor`** (found 2026-08-08 creating `MenuNode.h`). The script derives the name from the
  git user; the 99 files that predate it use the short form. `MenuNode.h` currently carries the script's
  version, deliberately — hand-editing it would diverge from the project's own generator and leave the
  next generated file with the same mismatch.
  - **Fix the script**, then decide whether the one odd file is worth touching. Cosmetic, but it is in a
    file-header banner that `check_comments.py` explicitly does not check (a known blind spot), so
    nothing will surface it again.

- **⚠ The oscillator panel's header still displays the literal text `"OvertoneGenerator"`**
  (`src/Graphics/Configs/ConfigFactory.cpp:295`, the `OscillatorHeader` `HeaderConfig`). Left untouched by
  5.1's folder move **on purpose** — it is user-facing display text, not a path, so renaming it is a UI
  decision rather than a mechanical consequence of the rename. Now slightly odd: the folder it was named
  after is `Generate/Overtone/`, and the section vocabulary is "Overtone". Worth deciding what the panel
  header should actually say (`Overtone`? the lane name? the oscillator type?) when Chapter 6's interface
  work is scoped.

- **A broken link in `PanelComponent.md`, found by the link check Chapter 5's Cordic step called for
  (2026-08-08).** Line 27 links `PanelComponentTests` to
  `docs/human-documentation/src/Tests/UnitTests/PanelComponentTests.md`, **which does not exist and never
  will** — `Tests/_module.md`'s scope note says the `UnitTests/` files deliberately get no per-file docs.
  Introduced at `8c6ea86`, unrelated to Cordic; left unfixed to keep that commit scoped. Point it at
  `docs/human-documentation/src/Tests/_module.md`, or at `src/Tests/UnitTests/PanelComponentTests.cpp`
  directly.
  - **⚠ The link check needs a filter, or it will keep crying wolf.** A bare "every `](target)` resolves"
    sweep reports **five** hits, and four are false positives in `_process.md` — three are literal examples
    of *wrong* link forms (`../../conventions.md`, `/docs/conventions.md`, each marked ❌ in the doc itself)
    and one is the prose token `](target)`. Only the `PanelComponent.md` hit is real. Anything automating
    this assertion has to skip `_process.md`'s example block, or the signal is 20%.

- **The slider and viewport families are outside the box model, and outside the *fixed-size* contract too
  (found 2026-08-07).** `BaseInteractiveSliderComponent` must derive `juce::Slider` and
  `BaseViewportComponent` must derive `juce::Viewport`, so neither can derive `BaseComponent`. Neither
  re-declares `getMarginKey()`/`getPaddingKey()`/`getBorderBounds()`, so no slider or viewport can carry
  a margin or padding. **More surprising: `BaseInteractiveSliderComponent` still declares its own
  `isResizable()` pure virtual** rather than the per-axis `getFixedWidth()`/`getFixedHeight()` pair that
  replaced it everywhere else on 2026-07-10 — so that family is a version behind on a *second* contract,
  not just this one. `BaseComponent.h` already anticipates the fix ("the two families that cannot derive
  this class able to re-declare the same contract locally"), but nothing has re-declared anything yet.
  Worth scoping deliberately: it is the difference between the box model covering the UI and covering
  most of it, and the sliders are where per-edge spacing would plausibly be wanted next.

- **The box model does NOT fix 6.7's `.reduced(1)` duplication — found while scoping the rollout,
  2026-08-07.** `HarmonicEditor.cpp:276` does
  `harmonic_viewport->setBounds(harmonic_border_panel->getLocalBounds().reduced(1))`, where the `1`
  duplicates `PanelComponent`'s outline width. 4.4's *original* framing named this as a thing the
  margin/padding system would fix; it will not. Under the criterion settled on 2026-08-07 it is a
  **stroke-derived** inset, not authored spacing — the viewport has to sit inside the panel's outline,
  so the number must track that outline's width rather than be authored next to it. **The real fix is
  for `PanelComponent` to expose its own outline width** (it already reads `config.getOutlineWidth()`)
  so the caller derives the inset instead of restating it. Small, but it belongs to whatever addresses
  6.7, not to the box-model rollout.
- **`HeaderComponent::rightReservedWidth()` reserves 2px per element more than `resized()` places
  (found 2026-08-07).** `resized()` positions the close/minimize buttons flush (`x -= sz`), while
  `rightReservedWidth()` sums `sz + 2` for each. The extra is clearance so the title text and header
  bars stop short of the button strip — intentional, but stated nowhere, and the two functions have to
  be read together to see that they disagree on purpose. Worth a comment at minimum; worth checking the
  2px is still the wanted clearance whenever `HeaderConfig` comes off deferral.

- **`ConfigFactoryTests`' round-trips silently drop trailing optional config fields (found 2026-08-07).**
  Each family's test rebuilds a config from `original.getX()` getters, flips `fixedWidth`, stores it and
  restores the original. Every one of them stops at `fixedHeight`, so any field added *after* that — today
  `marginKey` on `ButtonIconConfig`, `TextLabelDraggableConfig` and `TextLabelStaticConfig`, and
  `paddingKey` on `TuningConfig` — is reconstructed as `std::nullopt`. Harmless in practice (the original
  is restored, and tests run sequentially so nothing observes the gap), but the test **claims** to prove
  the factory round-trips a config and no longer does for those fields; a real serialization bug in a
  margin key would pass. Not introduced here — Proof 1 established the pattern and this step followed it
  rather than diverging mid-proof. Fix by carrying every getter through, or by giving the configs
  equality operators so the round-trip can assert on the whole object instead of one field.

- **Empty user-declared destructors, 22 of them, codebase-wide (found while closing Chapter 3, 2026-07-26).**
  Nearly every class in `src/` defines `~Foo() {}` out of line where an implicit destructor would do:
  `ParameterRegistry`, `OvertoneEngine`, `OvertoneComponent`, `TuningPanelComponent`, all four
  `Base*Component`s, all eleven concrete components, `ListHolder`, both `Units/`, and
  `AddictiveAudioProcessor`. **Zero classes use `= default`.**
  - **Filed here because it was about to fall through.** `ParameterRegistry.md`'s Open questions predicted
    "the kind of thing the Chapter 3 comment/cleanup pass would flag" — but it is a code change, not a
    comment, so Chapter 3 was never going to fix it, and it was recorded nowhere actionable. Chapter 5.
  - **⚠ Its stated rationale there was wrong, and is corrected.** The claim was that an empty destructor
    "suppresses implicit move operations for no benefit". It does not: `JUCE_DECLARE_NON_COPYABLE*` already
    declares a deleted **copy** constructor (`juce_PlatformDefs.h:250`), and declaring a copy constructor is
    what suppresses the implicit moves. The moves were already gone. So this is **noise to remove, not a cost
    to recover** — which changes its priority from "real if cosmetic" to "purely cosmetic".
  - **Do not blanket-replace with `= default`.** For a polymorphic base, an out-of-line destructor definition
    deliberately anchors the vtable to a single translation unit rather than emitting it in every one. The
    four `Base*Component`s and any other polymorphic base are a separate judgement from the leaf classes.

- **⚠ `void AddictiveAudioProcessorEditor::initialize()` was declared, never defined, never called —
  deleted (2026-07-26 `src/` root comment pass).** A leftover declaration with no symbol behind it: calling
  it would have been a link error. Deleted rather than given a fabricated doc block, since documenting a
  function that does not exist is worse than no comment. Zero-risk (nothing referenced it, and there was no
  definition to remove), but recorded here because it is a code deletion made during a comment pass —
  Chapter 5's territory, done early only because the alternative was inventing a contract for a phantom.

- **⚠ `ScreenshotTestRunner::buildDiffOverlay()` reads out of bounds on a size mismatch (found in the
  2026-07-26 `src/Tests/` comment pass).** It sizes the overlay from the *baseline* and indexes straight
  into both bitmaps with `juce::Image::BitmapData::getPixelColour()`, which JUCE documents as doing **no
  bounds checking** — "it's the caller's responsibility"
  (`lib/JUCE/modules/juce_graphics/images/juce_Image.h:355`). A smaller `rendered` is therefore an
  out-of-bounds read, not a garbled image.
  - **The reachable path is short and ordinary.** `percentPixelsDiffering()` *tolerates* a size
    mismatch by returning `-1.0`, which `diffEntry()` converts to 100%, which exceeds the threshold, which
    makes the entry **Fail** — and `writeDetails && Fail` is exactly the condition that calls this. So:
    change an entry's `width`/`height` in `registerEntries()`, run `run_screenshot_tests.py --details`,
    and the overlay builder runs on mismatched images. That is precisely the moment a developer *would*
    pass `--details`.
  - **Fix is a guard**: return an empty image (or the baseline) when the sizes differ, since there is no
    meaningful overlay to draw anyway. Left unfixed — comment pass. The contract is now stated on
    `buildDiffOverlay()` in full, including that its caller is the one that tolerates the mismatch.

- **`PanelComponentTests` hardcodes `PanelComponent::lowerOffset` (same pass).** It computes
  `headerHeight + 3` because `lowerOffset` is private with no accessor and `getContentTop()` is protected.
  If that constant ever changes, the test keeps compiling and keeps passing while no longer probing the
  boundary it exists to probe. Noted at the site. Cheapest real fix is making `getContentTop()` reachable
  from a test rather than exposing the field.

- **✅ FIXED 2026-08-08 in `55eb96a` — see Chapter 5. Kept here for the correction it earned, not as an
  open item.** Two claims below are wrong: it fires on *every plain click* (no — JUCE has no drag
  threshold, so only a zero-movement click reaches it), and `dragStartValue` is described as merely
  "uninitialised" (it was, and it got an initialiser). Left standing because the overstated frequency is
  what made this look urgent, and the correction is the useful part.
  **⚠ `TextLabelDraggableComponent` calls `endChangeGesture()` unmatched on every plain click —
  asserts in Debug (found in the 2026-07-26 `src/Graphics/` comment pass).** The constructor wires the
  inherited `onClick` as its gesture-end hook, but `BaseInteractiveComponent::mouseUp()` fires `onClick`
  **unconditionally**, drag or no drag. `mouseDrag()` is what calls `beginChangeGesture()`, and it only
  runs if the mouse actually moved. So clicking a tuning field without dragging it calls
  `endChangeGesture()` with no matching begin, which trips
  `jassert (isPerformingGesture)` in `AudioProcessorParameter::endChangeGesture()`
  (`lib/JUCE/modules/juce_audio_processors/processors/juce_AudioProcessorParameter.cpp:97`). JUCE's own
  comment there says it "might be fine in most hosts, but it would be better to keep the calls matched".
  - **Reachable by an ordinary user action** — a single click on any of the five tuning fields.
  - **The fix is one line**: return early from the `onClick` lambda when `dragging` is false, before
    touching the gesture. Left unfixed because this was a comment pass; the hazard is now stated at the
    site instead.
  - **Also note `dragStartValue` is uninitialised** until the first drag. Harmless today, since it is only
    read while `dragging`, but it is one guard away from mattering.

- **❓ Four configs lack a text-height field, so four font sizes are hardcoded (same pass).**
  `ButtonTextConfig`, `ButtonIconConfig`, `MenuDropdownConfig` and `TextLabelDraggableConfig` all carry a
  `getFont()` but no height, so their components hardcode `withHeight(14.0f)` (the two buttons and the
  dropdown trigger) and `withHeight(18.0f)` (the draggable label). `MenuItemConfig` **does** have
  `getTextHeight()`, which is why a dropdown's trigger and its own rows can disagree in size. Every
  button in the plugin therefore renders text at one fixed size regardless of its bounds.
  **Chapter 4 territory** — the sites are now commented to say why the literal is there. Related:
  `ViewportHorizontalComponent`'s scroll rate (`150.0f`) and `TuningComponent`'s interior ratios/gaps are
  local constants for the same reason, and `ViewportHorizontalConfig` carries no styling at all.

- **⚠ `OvertoneEngine::noteOn()` allocates on the audio thread — every note-on, 1024 times (found in
  the 2026-07-26 `src/Generators/` comment pass).** It reads each harmonic's volume and phase with
  `registry.getParameterValue(ParameterConfigs::harmonicVolumeID(h))`, and those ID helpers *build* a
  `juce::String` (`"harmonic_" + juce::String(h) + "_volume"`). **`juce::String` has no small-string
  optimisation** — `StringHolderUtils::createUninitialisedBytes()` is a plain `new char[]`
  (`lib/JUCE/modules/juce_core/text/juce_String.cpp:82`) — so each concatenation heap-allocates. `noteOn()`
  is called from `processBlock()`, so that is ~2048 harmonic reads' worth of allocation plus 1024 string
  lookups per note-on, on the audio thread.
  - **This is the same defect `ddd39da` fixed, left half-done.** That commit cached the *five tuning*
    parameters as atomic pointers precisely to stop per-read string lookups; the 1024 harmonic reads were
    never given the same treatment. The header now states the hazard rather than implying the path is clean.
  - **The fix is the same shape:** resolve the 1024 pointers once (constructor or `prepareToPlay()`) and
    read through them. Cheap, and it removes the last allocation from the audio path.
  - **Found by reading, not by measurement** — no dropout has been observed. Worth doing before the AHDSR
    work, since an envelope makes note-ons more frequent rather than less.

- **⚠ `retuneHarmonics()`'s amplitude recovery is wrong for negative-frequency harmonics (latent; found in
  the same pass).** The already-running branch recovers the outgoing angle's sine as
  `std::sqrt(std::max(0.0, 1.0 - cosOld * cosOld))` — always non-negative. That is correct only while the
  angle is in `(0, pi)`. With **`frequencyOffsetAliasingEnabled == true`**, a harmonic driven to negative
  frequency is still counted active by `computeActiveHarmonicCount()` (which tests only
  `< sampleRate / 2.0`, and a negative number passes) and still audible by `isAudibleNow`, giving it a
  *negative* angular frequency — so `sinOld` takes the wrong sign, `y` comes out phase-reflected, and the
  rebuilt `secondLastSample` is wrong for that harmonic on every retune.
  - **Gated entirely on that flag, which defaults to false.** On the default path a harmonic crossing to
    non-positive frequency is zeroed instead, and crossing back re-enters through the *newly-active* branch,
    which does not use this algebra. So it is genuinely latent, not currently broken.
  - **Anyone turning that flag on inherits this**, and the symptom would look like the wandering-amplitude
    bug `8cbc7dd` fixed — worth knowing, since that one is documented as solved. The comment at the site now
    states the precondition and names the flag as the case it does not cover.
  - **Derived by reading the reduction logic, not by running audio.**

- ~~**❓ `coarsePitch`'s unit is unrecorded.**~~ **ANSWERED by the developer 2026-07-26 and recorded.**
  It is **semitones**, the same unit *and* the same range as `semitone`, and float "for the ability of smooth
  pitch slides". So the pair is not redundant: the difference is continuity, not scale — stepped
  transposition and continuous pitch movement are separate musical acts, given separate controls rather than
  one control with a configurable step size. Written into `coarsePitchID`'s block and into
  `ParameterConfigs.md`'s Design reasoning, along with the consequence that follows: a parameter that only
  lands on integers never needs a mid-note retune to sound smooth, so `coarsePitch` is what the live-retuning
  path and the `pitchUpdateStrategy` switch exist to keep up with — which makes `SampleAccurate`'s
  host-block granularity limit a real constraint rather than a theoretical one. The units of all four pitch
  parameters are now stated, plus the fact that they sum into one semitone offset rather than composing in
  stages.

- **Stale `§`-references after the 2026-07-18 `plugin-vision.md` reorder (deferred, do after the reasoning-grill).** The vision doc was reordered/renumbered (new §-order: Interface→§4; Global Scale→§8, Manual→§9, Section Separability→§17; planning chapters clustered at §20–§23; a new §2 Roadmap and a top Index added). This left genuine plugin-vision `§X` refs stale in the **auto-maintained** docs — `glossary.md` (~15, e.g. §6.3→§4.3, §12→§16, §8→§12, §7→§11, §2→§3, §20→§8, §15→§19, §6.5/§6.6→§4.5/§4.6), `conventions.md` (§14→§10, §6.3→§4.3, §2→§3, §17, §7→§11, §15→§19, §10→§14, §12→§16), `lessons.md` (§9→§13), and `docs/human-documentation/**` (§7→§11, §9→§13, §10→§14, §2→§3). **Critical:** these docs also carry `§4.x` refs to the *resizes plan* and `§2` to `future-architecture-snapshot.md` — a blind sweep corrupts those, so reconcile per-line, plugin-vision refs only. The old→new top-level map: `{1:1,2:3,3:5,4:6,5:7,6:4,7:11,8:12,9:13,10:14,11:15,12:16,13:18,14:10,15:19,16:20,17:23,18:21,19:22,20:8,21:9,22:17}` (sub-numbers unchanged). Overviews (`docs/overviews/**`) also drifted but are left for the developer to handle manually per the lifecycle rules.

- **`plugin-vision.md` reasoning-grill — progress (2026-07-18 session).** A top-to-bottom grilling pass is enriching the vision doc with the *why* behind each decision (tracked by the ✅/◑/⬜ markers in the doc's new Index). **Done this session (now ✅):** §1 Core Identity, §3 Signal Chain, §5 Oscillator Types, §6 Modulation, §7 Voice Model, §11 Preset System, §12 Serialization, §13 Skin/Config, §14 Command System, §15 Null Testing, §16 Parameter Pre-allocation (plus §8/§9/§17 already ✅ from prior grills). **Still ⬜ for a future session:** §10 Accessibility, §18 Oversampling, §19 Technical Constraints (fold in the flagged *"simple + honest limitation over a clever system"* pragmatism principle here), §20 Development Priority Stack, §22 Backlog & Staging, §23 Open Questions; then **§4 Interface Layout deliberately last** (a synthesis chapter capturing global UI patterns from the other chapters), and **§2 Roadmap at the very end** (summary of everything). Cadence in use: grill one chapter → write it in → mark ✅; foundational/dependency order, not chapter-number order.

- **Secondary doc-maintenance pass wanted (conventions.md / glossary.md / lessons.md).** Beyond the stale-`§`-ref reconciliation above, do a broader pass over these three for any updates surfaced by the grill — new conventions/terms/lessons that the reasoning pass established (e.g. the generalized state-preservation padlock from §5, "format follows the consumer" from §12, the three-tier modular preset hierarchy from §11, "adopt the industry-standard common language" and "user testing is the ultimate arbiter" from §1).

- **Testing gap — repeated open/close of the same "thing" is untested (from the 2026-07-23 Graphics history grill, Q13).** Repeatedly opening and closing the *same* UI thing — where "thing" ranges from a component *type* down to something as granular as "the 3rd `OvertoneGenerator` in a row with no other generators in between" — has no test coverage today. The developer worries some earlier-implemented functionality "is not up to par," which is part of why the retroactive design/documentation pass is valuable. Feed this into a future test case (screenshot and/or unit) once the testing system can drive repeated construct/destruct cycles. Related concrete symptom already in the record: `PanelComponent`'s `updateChildVisibility` one-way-hide bug (fixed 2026-07-10) was exactly a repeated-state-transition defect.

- **Preset serialization drifted from the 2025 human-readable-domain-value contract (from the Graphics history grill, Q7).** The 2025 design (old-repo issue doc) specified storing *human-readable domain values* in presets so a later parameter-range change wouldn't break existing presets. Current `PresetSerializer` instead saves the **raw normalized APVTS** ValueTree/XML (its "readable" flavor is git-diffable *test fixtures*, not human-readable domain values) — a deliberate pragmatic simplification made during null-testing work to use the standard JUCE import path. Consequence: presets today **would break on a parameter range change**, the exact failure the 2025 reasoning set out to prevent. Left open, not a bug to fix blindly: whether to switch back is "something the demo should answer," and a live pressure keeps it open — cross-plugin preset compatibility between the separable plugins (§17 SEP) may push toward a more portable (possibly human-readable) representation. **Core / plugin-vision territory (§12), flagged for that pass.**

- **✅ SCHEDULED 2026-07-26 — Cordic removal now has real checkboxes in Chapter 5** (it had none anywhere;
  this entry said "do it in Chapter 4/5" and no chapter ever picked it up). Its precondition — capture the
  reasoning before deleting the code — **is satisfied** by `docs/human-documentation/src/Core/Util/Cordic.md`.
  The open part is *timing* (now, versus the demo/open-source cut as originally intended), which Chapter 5's
  first checkbox puts to the developer. *(Original entry kept below for its reasoning.)*

- **Cordic removal (from the Graphics history grill; Core/Util topic).** `src/Core/Util/Cordic.*` is **dead code** — referenced only by its own `CordicTests.cpp`, unused by the audio path (the recurrence relation superseded it; see the generator arc in 2.1(a)), and carrying a **known unfixed `Cordic::cos()` sign bug** that survives precisely because nothing consumes it. The developer intends to remove it for the demo release / open-source cut — deleting the last trace of the abandoned intermediate generator implementation. Do it in the `Core/` documentation/cleanup pass (Chapter 4/5), not here; capturing the *reason* Cordic existed (the ~10M-`std::sin`-calls/sec → CORDIC → Fourier/IFFT → recurrence-relation arc) into the `Core/Generate` History docs should happen *before* the code is deleted, since deletion removes the last in-repo evidence of that step.

- **⚠ UNCONFIRMED BUG — `OvertoneEngine::noteOff()` can silence two voices at once (from the 2026-07-25 Generators history grill, Q5).** `noteOff()` (`OvertoneEngine.cpp:256-263`) loops **every** slot and clears `isActive` on **all** whose `midiNote` matches, while `allocateNote()` (`:175-187`) never checks whether that pitch is already sounding. So when one MIDI note occupies two slots — reachable when a second note-on for a pitch arrives before its note-off (fast repeats, overlapping or sustained MIDI) — a **single note-off silences both**. Today's instant cutoff (no release phase) keeps the exposure window narrow; **the incoming global AHDSR widens it a lot**, since a still-ringing released voice can then share a pitch with a freshly struck one. **Not confirmed by the developer** — raised by Claude from code reading; he noted he'd need to investigate what "multi-slot kill" means concretely. **Distinct from the already-fixed unbounded-voice-growth bug** (`e2cb1cb`, "`activeNotes` grew unboundedly via `push_back`… never shrunk on note-off"), which is what he initially recalled. Worth resolving **alongside** the AHDSR work rather than after it.

- **✅ RESOLVED 2026-07-25 — `plugin-vision.md` §7 drift. Both halves closed, one of them by retracting a bad flag.**
  **(a) Stage count — real, and it was the document disagreeing with *itself*, not with the developer.** §22.6 already specified **AHDSR (5-stage)** for V1 while §6.1/§7 still said "anchor ADSR." The developer settled it in favour of **AHDSR everywhere** and authorised editing the LOCKED chapter. His reasoning is now recorded at the §6.1/RD2 definition: **hold is a common need**, and — the load-bearing argument — **because this envelope is fixed in place, it must be correspondingly flexible** (a modulator you can delete and replace can afford to be minimal; one protected from removal cannot, since its limits become the instrument's limits). How much of the envelope's full feature set the *demo* ships is deliberately left open; the Hold stage itself is settled. Renamed throughout (`anchor ADSR` → `anchor AHDSR`, 6 sites), leaving §6.1's one generic "the ADSR-per-voice case is widespread" as-is since that describes the industry norm, not this envelope.
  **(b) "per-voice vs global" — NOT a conflict; this flag was Claude's error.** §6.1's RD2 bullet already disambiguated it and had done so all along: *"global"* is the **identity/UI** sense (it is the one anchor card of §4.5), *"per-voice"* is the **scope**. Two different axes. The flag was raised without reading that line. §6.1 now says so explicitly so the same false alarm can't recur.
  *(Original entry, superseded:)* ~~**⚠ `plugin-vision.md` §7 drift — ADSR vs AHDSR, per-voice vs global (from the 2026-07-25 Generators history grill, Q5).**~~ §7 is marked **LOCKED** and states *"the per-voice VCA is the protected anchor **ADSR**… always-present amp envelope is **per-voice-scoped**."* The developer described the imminent work as a **"global AHDSR (5 stage instead of 4)."** Two mismatches: **(a)** stage count — ADSR (4) vs AHDSR (5); **(b)** scope wording — "per-voice" vs "global," which may be a benign wording difference (a plugin-wide envelope *module* instantiated per voice) or a real scope change, but the readings differ materially. **Resolve before the AHDSR is implemented**, since it is about to be built against a locked chapter that disagrees with the plan. Also note §7's related open item (voice count × unison) is untouched by this.

- **Voicing may move to `Core/` as a separated system (from the 2026-07-25 Generators history grill, Q5).** Developer-volunteered forward note: "the voicing system might be one of the parts of the plugin that later needs to be part of the core files, as a separated system, rather than having each oscillator doing voice handling itself." Today `OvertoneEngine` owns its own fixed pool, allocation, and oldest-note stealing. A future extraction would fit `Core/`'s own stated identity (Core grill Q1: a bag of independent general systems any plugin could use) and would touch `plugin-vision.md` §7. Not scheduled — recorded so the eventual `Core/_module.md` and the Overtone docs both carry it as an open direction rather than presenting today's per-engine ownership as settled.

- **Reflect the evolved working cycle in `CLAUDE.md` (not yet done — capture provided here).** Recent workflow has shifted toward **more automated design**: plans implemented by the agent after adequate discussion + grilling beforehand; **grilling top-level design downward** to establish a shared plugin vision that implementation plans are based on; and a future **detailed roadmap with dates & estimates**, tracked automatically by the AI system. The intended cycle: **1.** find a plan to implement based on the roadmap; **2.** gather project knowledge; **3.** discuss with the programmer; **4.** grill until a final, checkpoint-based plan is established; **5.** execute; **6.** review the plan once finished; **7.** fix directly-fixable bugs/issues, and turn deferred items into the next plan or record them in a longer-term document; **8.** update documentation — code docs, human-readable docs & overviews, conventions, plugin-vision, lessons, glossary, and the future roadmap (progress tracked in a single, human-readable file). The workflow will keep evolving — user testing, GitHub issues, and other things open-sourcing enables.

- **`docs/clang tidy check/` is now the only spaced folder left, and it is a latent link bug (found
  2026-07-25 during the §2.2(c1) link pass).** `docs/conventions.md`'s folder-naming rule was reversed to
  hyphens because a raw space breaks a project-root-relative markdown link target. That folder was **not**
  renamed with the doc root, for one concrete reason: its path is **hardcoded in
  `scripts/check_warnings.py`** (line 56, `DOCS_DIR`, and the line-452 status print), so renaming it is a
  code change rather than a docs change and did not belong in a documentation pass. It causes no symptom
  today only because the folder is **empty and nothing links into it** — the moment a generated fix-plan
  report needs linking to, every link to it breaks the same way the doc tree's did. **Rename it together
  with the two `check_warnings.py` references** whenever that script is next touched.

- **No automated link checker exists — the three-assertion check is currently a throwaway script.**
  `_process.md` → "Linking" now specifies exactly what a valid check asserts (case-exact resolution, no
  raw spaces, no `.`/`/` prefixes), but nothing in `scripts/` implements it, so it is re-written ad hoc
  each time. Given the doc tree is now 692 links across 66 files and `CLAUDE.md` requires a link check
  after **any** `src/` move, this is a good candidate for `scripts/check_doc_links.py`. **Not created here
  — new scripts are only added when the developer asks for one.**

- **`docs/glossary.md`'s terms are not linkable, and fixing it is a structural change to that file
  (found 2026-07-25 during the §2.2(c2) link sweep).** The glossary defines ~30 terms as `**Term** —
  definition` — **bold text, not headings** — so there is no `#anchor` for a markdown link to target. A
  doc wanting to link "Co-located", "Per-axis fixedness" or "Scale step / ladder" can only reach
  `docs/glossary.md` as a whole, which is close to useless when the file is that long. The sweep therefore
  linked class/file names (which have real per-file docs) and **deliberately skipped glossary terms**
  rather than pointing 30 different terms at one file. **The fix is to promote each term to a `### Term`
  heading**, after which `docs/glossary.md#co-located` works in Obsidian — but that restructures a
  doc the developer owns and reads constantly, so it was not done unilaterally. Worth a decision: it is
  the difference between the glossary being linkable vocabulary and being a document you have to
  remember to open.

- **⚠ NEEDS YOUR CONFIRMATION (narrowed 2026-07-26 — the doc and the code are now both correct; only the
  *necessity* question is left) — `PluginEntry.md` described a build mechanism that does not exist (found
  2026-07-26 during the human-doc readability pass).** The doc stated that keeping `createPluginFilter()`
  in its own file "lets the build include it for the plugin targets and **exclude it for the test target**."
  **`CMakeLists.txt` contains no such exclusion.** `src/*.cpp` is globbed wholesale into `Addictive`, and
  the only `list(FILTER … EXCLUDE …)` runs the *other* direction — keeping `/src/Tests/` out of the shipping
  plugin. The doc has been corrected to describe **translation-unit granularity in static-library linking**
  instead: `Addictive_Tests` links `Addictive` as a static lib, nothing there calls `createPluginFilter()`,
  so `PluginEntry.cpp`'s object is never pulled in — whereas at the bottom of `PluginProcessor.cpp` (a TU
  the tests *do* reference) it would come along. **What I could not verify, and did not assert:** whether
  the split was *necessary* (would the test binary actually have broken?) or merely tidy. `8296f45`'s
  message frames it as enabling core reuse, not as fixing a break. Confirming this is a one-line answer
  from you and would let the doc state the motive rather than the mechanism.
  **Update 2026-07-26:** `PluginEntry.cpp` now carries a `/** */` block stating the linker-granularity
  mechanism, why the file must stay one function long, and that it is the template for the future
  per-section entry points — closing the "no comment explains why this file is separate" item that
  `PluginEntry.md`'s own Open questions had raised as a Chapter 3 candidate. It opens with "DO NOT move this
  back into `PluginProcessor.cpp`", since preventing that tidy-up is the whole point. **Necessity is still
  the only unasserted part**, in both the code and the doc.

- **`Graphics/Components/_module.md` had no `History & evolution` chapter — I wrote one, please sanity-check
  it (2026-07-26).** It was the only doc in the tree missing the section. I assembled it **entirely from
  facts already recorded elsewhere in the tree** (the 2025 inheritance-from-day-one start and the "bit of a
  mixed mess" period, the 2026-07-05 consolidation and its rejected composition-only proposal, the
  2026-07-04 colour-resolution change, the 2026-07-06 subfolder split) — **no new "why" was invented.** But
  it is the one section here assembled by relocation rather than sourced from you, so it is worth a read.

- **New Chapter 3 (code comments) item — `Constants.h`'s `componentScaleSteps` comment is stale
  (2026-07-26).** It still describes the ladder as being for "`BaseComponent`'s starved-fixed-axis scale
  steps… when a component's fixed axis doesn't fit **its allotted space**" — the per-component local
  mechanism deleted at `62b413a`. The rungs are still right; the described *trigger* is not. This is the
  same drift as the four stale `effectiveScaleStep()`/`selectScaleStep()` references in
  `GlobalScaleManager.h` and the one in `PluginEditor.cpp` that Chapter 3 already tracks — so it is a third
  site for that same checkbox, not a new problem. Recorded in `Core/Util/Constants.md`'s Open questions.

- **Eight stale counts corrected in the human docs (2026-07-26, informational — no action needed).** All
  were accurate when written and went wrong as the code moved: `PluginEditor.md` said `headerHeight`'s
  literal `28` appears "twice" in `resized()` (it is five times); `Tests/Main.md` said `printUsage()` lists
  "seven" invocations (six); `scripts/_module.md` said "three tiers" above a four-row table;
  `build_debug_tests.md` claimed `Addictive_Tests Debug/` was missing from `.gitignore` (it is listed);
  `PanelConfig.md` said `PanelType` has "six" `emplace()` call sites (nine); `ColorManager.md` put
  `cb3710c` at "22 files" (41, 25 of them touched by the `Colour`→`Color` rename); and — found during the
  readability pass, verifying Reference sections against `ConfigKeys.h` — **`ConfigKeys.md` documented
  `PanelType` as 6 entries (actually 9) and `StateColorType` as 61 (actually 76)**, the latter also stale
  in `ConfigFactory.md`.
  - **Worth knowing as a pattern:** every one is a quantity that drifts silently as the interface grows,
    and none is checkable by any test or link check. Counts in the docs now carry an as-of date, or are
    phrased as "every X" where the exact number does not matter. **Treat a bare number in these docs as
    decaying by default.**

- **⚠ `CordicTests` is almost certainly RED right now, and has been all along (found 2026-07-26 during
  §2.2(a)).** The `Cordic::cos()` quadrant-sign bug is real and already recorded — but the claim attached
  to it in two docs, that the test suite *"does not catch"* it, was **wrong**, and this pass corrected both.
  `CordicTests.cpp` sweeps `[0, 2π)` in **32 steps at a `0.001` tolerance**, which lands squarely in
  quadrants II and IV: at `2π·9/32 ≈ 1.767 rad`, `Cordic::cos()` returns `+0.195` where `std::cos` gives
  `−0.195`. So the suite *does* catch it — **nothing runs the suite**. There is no `run_unit_tests.py`
  wrapper (already a Known-issues-adjacent gap noted in `src/Tests/_module.md`), so `unittest` is invoked
  by hand and effectively never. **Derived by reading the reduction logic and the test's angle sweep, not
  by executing it** — confirm with a run before acting. **Three ways out, and it is the developer's call
  which:** (1) delete `Cordic` now, which the removal plan already wants and which takes the test with it;
  (2) fix `reduceAngleForCordic()` to return separate sine/cosine signs; (3) leave both and accept a known
  red test until deletion. **The real finding is the second-order one:** a red unit test stayed invisible
  for weeks because the one testing system without a wrapper script is the one nobody runs — which is a
  concrete argument for `run_unit_tests.py` beyond symmetry with the other three.
