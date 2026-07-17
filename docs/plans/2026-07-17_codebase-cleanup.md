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
yet in any other chapter. **Chapter 1 is now underway** — three of six checkboxes done: (1) `structure.md`
drift check (`src/`/`res/` matched exactly, three drifted entries fixed), (2) `conventions.md` read +
rule spot-check (all code-bound rules hold; one stale `ButtonComponent` example flagged for the
Chapter 5 rename, not fixed), and (3) `glossary.md` coherency check (all terms match code, no edits
needed). Next step in Chapter 1 is the `plugin-vision.md` end-to-end read — the one remaining coherency
item that may warrant a grilling session for section expansion (per the checkbox's own note). The
developer is still manually testing and expects to find more UI bugs — new findings should extend
Chapter 6 with additional sub-sections rather than opening a new chapter.

---

## Files to be touched

Several chapters here are audit/documentation passes across most of the codebase, so an exhaustive file
list isn't meaningful up front — see each chapter's own detail for what it's expected to touch. Known
concrete targets so far:

- `docs/structure.md`, `docs/conventions.md`, `docs/glossary.md`, `docs/plugin-vision.md` — Chapter 1.
- `docs/human documentation/src/**` — Chapter 2, extending into `Core/`, `Generators/`, `Tests/`, and the
  root plugin files (`PluginEditor.*`, `PluginEntry.cpp`, `PluginProcessor.*`) not yet covered.
- `docs/human documentation/_process.md` — Chapter 2, updating its "Root & mirroring" status line and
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
- `src/Generators/OvertoneGenerator/Units/HarmonicEditor.h/.cpp` — Chapter 6.1.
- `src/Graphics/Units/TuningComponent.cpp`, `src/Graphics/Configs/Units/TuningConfig.h`,
  `src/Graphics/Components/Interactive/TextLabelDraggableComponent.cpp`,
  `src/Graphics/Configs/Components/TextLabelDraggableConfig.h`, `src/Graphics/Configs/ConfigKeys.h` —
  Chapter 6.2.
- `src/Graphics/Configs/ConfigFactory.cpp` (`HeaderButton_*` entries) — Chapter 6.3.
- `src/Graphics/Units/PresetBrowserComponent.cpp`, `src/Graphics/Components/Interactive/
  MenuDropdownComponent.cpp`, `src/Core/Serialization/PresetSerializer.h/.cpp`, `tests/presets/**` —
  Chapter 6.4.
- `lib/JUCE/modules/juce_audio_plugin_client/juce_audio_plugin_client_VST3.cpp` (vendored JUCE — read
  only, not modified unless option (b) is chosen) — Chapter 6.5.
- `src/Graphics/Components/Interactive/TextLabelDraggableComponent.h/.cpp` — Chapter 6.6.
- Chapter 5's files are not yet known.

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
  exists (it's `ButtonTextComponent`/`ButtonIconComponent`) — deferred because the intended name ties into
  the pending `ButtonComponent → LabelButtonComponent` rename (Chapter 5 / `TODO.txt`).)*
- [x] `docs/glossary.md`: same coherency check — confirm every existing term still matches current usage,
  and that recently-added terms (e.g. the pitch-modulation plan's five: `activeHarmonicCount`,
  `PitchUpdateStrategy`, read-cost/apply-cost, etc.) are properly integrated rather than just appended.
  *(Done 2026-07-17: all terms match code. Pitch-mod five verified against `ParameterConfigs.h`
  (`PitchUpdateStrategy { SampleAccurate, Periodic }`, `pitchRetunePeriodSamples = 64`) and
  `OvertoneEngine.h` (`activeHarmonicCount`, `phaseAccumulator`, `lastSample`/`secondLastSample`,
  `retuneHarmonics`, `readSample`, `frequencyOffsetAliasingEnabled`) — all present with the described
  names/shapes, integrated as a thematic DSP cluster (not loosely appended). Older graphics terms
  re-confirmed during the `conventions.md` check. No edits needed.)*
- [ ] `docs/plugin-vision.md`: read end-to-end. Identify sections thin or uncertain enough to warrant a
  dedicated grilling session for more detail — candidates already visible from other docs: the Effects
  Patcher (explicitly marked **OPEN**), Mixer Matrix exact dimensions ("settled by testing"), and whichever
  oscillator-engine sections the developer flags as most in need of depth. Run the grilling session(s) for
  whichever sections the developer confirms are worth expanding.
- [ ] Cross-check `plugin-vision.md` against `docs/conventions.md` and recent plans for anything that has
  actually shipped and should graduate from "vision" to "locked convention" (the pitch-modulation plan's
  flat-inline-switch pattern already did this — confirm nothing else is overdue for the same move).
- [ ] Commit (likely one commit per doc file, or grouped if changes are small — see the commit-size note
  in `CLAUDE.md`'s plan-structure guidance).

---

## Chapter 2 — Human Documentation: finish Graphics, then the rest of `src/`

`docs/human documentation/` currently covers only `src/Graphics/` (marked complete as of 2026-07-04 in
`_process.md`). `src/Core/`, `src/Generators/`, `src/Tests/`, and the root plugin files
(`PluginEditor.h/.cpp`, `PluginEntry.cpp`, `PluginProcessor.h/.cpp`) have no mirrored docs at all yet. Per
the developer's own read, grilling sessions are the main tool here (per `_process.md`'s own "How reasoning
gets sourced" process — draft from code/git history first, then ask targeted questions to fill the actual
reasoning gaps), with `git log -p` mined for original intent where it isn't obvious from the code alone —
`src/Generators/OvertoneGenerator/` in particular has an unusually rich recent history to mine, given the
pitch-modulation plan's five-bug, three-round debugging arc.

- [ ] Confirm `src/Graphics/` is still actually complete (spot-check for any file added there since
  2026-07-04 that doesn't have a mirrored doc yet) before moving on — `_process.md`'s own status line
  should be trusted but verified, not assumed.
- [ ] Document `src/Core/` (`FileHandling/`, `Managers/`, `Parameters/`, `Serialization/`, `Util/` — 9
  `.h`/`.cpp` pairs plus `Constants.h`/`ParameterConfigs.h`) — grilling session(s) per `_process.md`'s
  template, `_module.md` first per subsystem where one is warranted.
- [ ] Document `src/Generators/OvertoneGenerator/` (`OvertoneComponent`, `OvertoneEngine`,
  `TuningPanelComponent`, `Units/HarmonicEditor`) — grilling session(s), leaning heavily on
  `git log -p` against the pitch-modulation plan's commits for `OvertoneEngine`'s design reasoning in
  particular.
- [ ] Decide how `src/Tests/` should be handled before documenting it — genuinely open whether the same
  per-file design-reasoning template applies to individual `*Tests.cpp` `UnitTest` subclasses (likely
  low-value, mechanical) versus the test *runners*/harness shape (`NullTestRunner`, `ScreenshotTestRunner`,
  `Main.cpp` — likely high-value, non-obvious design reasoning) — don't default to "document everything
  identically" without checking this first.
- [ ] Document the root plugin files (`PluginEditor.h/.cpp`, `PluginEntry.cpp`, `PluginProcessor.h/.cpp`) —
  decide their mirrored path under the existing "mirror the repo root, including the `src/` segment"
  rule (likely `docs/human documentation/src/PluginEditor.md` etc., directly at that mirror root since
  they have no subfolder).
- [ ] Update `_process.md`'s "Root & mirroring" status line and "Ordering of work" section as each folder
  above is completed, the same way it already tracks `src/Graphics/`'s completion.
- [ ] Commit per completed subsystem/folder (matches how `src/Graphics/` was originally built up
  incrementally, and keeps each commit reviewable).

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

- [ ] Re-run the plan/doc-reference grep (`docs/plans|docs/overviews|docs/human documentation|
  docs/plugin-vision|TODO\.txt` across `src/`) to catch anything added since this plan was written, then
  rewrite each hit so the comment is self-contained. (No grilling needed for this part — purely mechanical.)
- [ ] **Grilling session**: settle both halves of the convention above (Doxygen block coverage/content
  per class kind, including `Core/` and `OvertoneEngine` explicitly; single-line `//` comment placement
  and when one is warranted at all) and record the outcome in `docs/conventions.md`.
- [ ] Produce a per-top-level-folder checklist of classes/methods currently missing a `/** */` block per
  the now-settled standard, starting from the 51-header/15-documented baseline taken during planning —
  `src/Core/` and `src/Generators/OvertoneGenerator/` (`OvertoneEngine` especially) are the developer's
  named priorities, so checklist those first regardless of which folder order Chapter 2 ends up using.
- [ ] Cross-check existing `/** */` blocks against current code behavior for staleness — expect heavy
  overlap with whatever Chapter 2's per-file grilling turns up, so do this alongside/after Chapter 2
  rather than as a fully separate investigation from scratch.
- [ ] Fill the gaps found, prioritizing whichever files Chapter 2 already touched (the design-reasoning
  interview naturally surfaces the same "why" a code comment wants).
- [ ] Commit per top-level folder, matching Chapter 2's granularity.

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

- [ ] Audit every parameter in `ParameterRegistry.cpp` for properties currently relying on a JUCE
  constructor default rather than an explicit `ParameterConfigs.h` constant — step size/interval is the
  confirmed example (`coarsePitch`), but check for others too (skew factor on any future logarithmic-range
  parameter, string-vs-integer display formatting, `AudioParameterBool`'s on/off label strings).
  - [ ] Produce a short table (parameter name → which properties are explicit today vs. implicit) before
    deciding the field-naming/shape for the fix below.
- [ ] Decide the field-naming convention for the new properties (e.g. `coarsePitchStep` alongside
  `coarsePitchMin`/`coarsePitchMax`/`coarsePitchDefault`) — follow the existing flat-inline-constant style,
  not a new struct/grouping mechanism.
- [ ] Add the new constants to `ParameterConfigs.h` and wire `ParameterRegistry.cpp`'s construction sites
  to read them explicitly.
- [ ] **Verify**: `python scripts/run_null_tests.py tests/audio/overtone_tests.json --details` — both
  baselines still bit-identical (this is a refactor of where a value comes from, not a change to any
  value itself).

### 4.2 — General `Constants.h` extraction pass

- [ ] Grep `src/` for numeric/string literals that look like magic numbers or repeated hardcoded values
  not yet in `Constants.h` or `ParameterConfigs.h`, per `docs/conventions.md`'s existing "one source of
  truth for shared limits/constants" rule.
- [ ] Centralize whatever's found; note anything genuinely ambiguous (is this a `Constants.h`-level
  engine limit, or a `ParameterConfigs.h`-level per-parameter property, or a Graphics config field per
  4.3 below?) as its own line rather than guessing which bucket it belongs in.

### 4.3 — Graphics config-extraction audit

- [ ] Audit `src/Graphics/Components/` and `src/Graphics/Units/` source (`paint()`/`resized()`/layout
  methods primarily) for hardcoded style/layout values that should instead be config fields, following
  the existing `ConfigFactory`/`*Config` pattern rather than ad-hoc constructor arguments or in-file magic
  numbers.
- [ ] For each candidate found, move it into its component's existing `*Config` class (new field, not a
  new config) unless it's shared across many configs, in which case flag it against
  `docs/conventions.md`'s "Standardized behavioral config fields" note (already tracking `textHeight`-style
  fields as a similar future-unification candidate) rather than doing an ad-hoc fix independently.

**Candidates found during an initial pass (2026-07-17) — starting list, not exhaustive; the developer
still needs to decide which of these are actually worth centralizing vs. left as-is:**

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

### 4.4 — Standardized margin/padding config fields (new, proposed by the developer 2026-07-17)

The developer's own framing, prompted by Chapter 6.7's outline bugs: several of Chapter 6's UI bugs trace
back to hardcoded, ad-hoc spacing/inset literals scattered per-file (`HarmonicEditor.cpp`'s `.reduced(1)`
duplicating `PanelComponent`'s hardcoded outline width; `TuningComponent.cpp`'s local `gap`/`middleGap`
constants; `PresetBrowserComponent.cpp`'s local `gap`) rather than a shared, config-driven concept —
proposing a standardized margin/padding field (or field pair) the way `fixedWidth`/`fixedHeight` already
standardized per-axis sizing (`docs/conventions.md`'s "Per-axis fixed size" entry). This is a genuine
config-architecture decision spanning potentially every config, not a one-off bug fix, so the field
shape itself needs deciding before writing implementation checkboxes — flagged as a candidate for a
proper design pass (grilling session) rather than guessed at here, per `CLAUDE.md`'s guidance for
genuinely large design decisions. `docs/conventions.md` already has a live thread this slots into: its
"Standardized behavioral config fields" note names `textHeight`-style fields (font size vs. layout box)
as "the next concrete candidate" for this treatment — margin/padding is a second, closely-related
candidate surfaced the same way.

**What this would fix, confirmed:**
- 6.7's `.reduced(1)` duplication and the border-vs-content-panel structural issue — a shared inset
  concept is exactly what's missing there.
- 6.2's coarsePitch/frequencyOffset text clipping — *if* the fix is reframed as "derive the rendered
  font height from the box's own height minus a config-driven padding" rather than a flat hardcoded
  `textHeight` constant, a padding field makes the box self-consistently sized for its text regardless of
  future box-height changes, rather than needing the two numbers kept in sync by hand. This would
  supersede 6.2's simpler "add a flat `textHeight` field" fix if 4.4 lands first — worth sequencing 4.4
  before revisiting 6.2's implementation, not after.

**What this would *not* fix, to be direct about scope**: 6.1's Zoom/Slope label truncation is a
**width-allocation** problem (a fixed proportional fraction of the control bar's width with no
measured-text floor) — padding/margin doesn't create more room for a box that's already sized too small
in the first place; that bug needs its own fix (measured-text-based minimum width) regardless of whether
4.4 happens.

- [ ] Scope the actual field(s) with the developer (a grilling session is likely the right tool, given
  this affects the general config pattern): single `padding` (uniform on all sides) vs. per-side
  (`paddingTop`/`Right`/`Bottom`/`Left`) vs. axis-pair (`paddingHorizontal`/`Vertical`, mirroring the
  existing `fixedWidth`/`fixedHeight` axis-pair precedent); whether it's a universal field on every
  config (like `fixedWidth`/`fixedHeight`) or opt-in per config; naming and getter shape consistent with
  the existing bool-getter/field-naming conventions.
- [ ] Decide whether this also subsumes "margin" (space *outside* a component, between it and its
  siblings/parent) as a distinct concept from "padding" (space *inside*, between a component's own bounds
  and its content) or whether one field/concept covers both for this codebase's actual needs so far.
- [ ] Once scoped: add the field(s) to `PanelConfig` first (directly motivated by 6.7), then decide which
  other configs need it based on Chapter 4.3's candidate list (`TuningConfig`, `TextLabelDraggableConfig`,
  `PresetBrowserConfig` are the clearest next candidates, all already flagged there for unrelated hardcoded
  spacing).
- [ ] Revisit 6.2's implementation once this lands, per the "supersedes" note above.

### Chapter 4 wrap-up

- [ ] Commit (likely one commit per sub-section — 4.1/4.2/4.3/4.4 are independently reviewable units).

---

## Chapter 5 — General codebase cleanup (scope pending)

Still an intentionally under-scoped placeholder. Chapters 1–4 above absorbed most of what the developer
had described so far (documentation currency, code comments, constants/config centralization) — this
chapter is for whatever's left over once those are underway: naming drift, dead code, or anything from
`TODO.txt` not already covered (e.g. the `ButtonComponent` → `LabelButtonComponent` rename flagged in
`docs/overviews/2026-07-04_future-architecture-snapshot.md` §1.2). Don't invent checkboxes here without
the developer's confirmation — guessing scope is exactly what `CLAUDE.md` asks to avoid.

- [ ] Scope this chapter with the developer once Chapters 1–4 are further along and it's clearer what, if
  anything, is still left uncovered.

---

## Chapter 6 — Interface changes

The developer found six concrete UI bugs during manual testing (framed as general cleanup, not feature
work), listed below with root causes already traced during planning — the developer is still testing and
expects to find more, so this chapter should stay open to new sub-sections. Per `CLAUDE.md`, capture a
fresh screenshot baseline (`python scripts/run_screenshot_tests.py --details`) before starting any of
these if one doesn't already look current, since this whole chapter is UI/UX component work.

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

- [ ] Stop wasting half of `controlBar`'s width — slice only two zones from its actual full width, not a
  width computed for four.
- [ ] Give each label a width floor from measured text (`juce::Font::getStringWidth("Zoom:")`-based),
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

- [ ] Lower `HarmonicEditor::layout.maxZoom` from `40` (`HarmonicEditor.h:55`) — the developer's own
  suggested fix ("make the max slightly smaller"); pick a value where `harmonicTextScale * maxZoom`
  fits inside `labelHeight + 6` with margin (e.g. `maxZoom ≈ 32` gives an 18px font in a 20px box).
- [ ] **Verify**: confirm with the developer that "zoom" here does mean this control (not
  `GlobalScaleManager`'s separate 0.5–1.0 UI-scale ladder, which doesn't touch this component at all per
  this bug's own investigation) before landing the fix.
- [ ] **Verify — manual**: drag the zoom slider to its new max and confirm harmonic-number labels no
  longer visually overlap the phase-slider row below them.

### 6.2 — `TuningComponent`: coarsePitch/frequencyOffset clipping + missing background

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

- [ ] Add a text-height field to `TextLabelDraggableConfig` (per this plan's Chapter 4.3 candidate list)
  and have `TextLabelDraggableComponent::paint()` read it instead of the hardcoded `18.0f`.
- [ ] Decide the actual value(s): likely needs to differ between the left half (16px boxes) and right
  half (11px boxes) unless `TuningComponent::drawRightComponent()`'s box-height formula
  (`TuningComponent.cpp:104-106`) is widened instead — either fixes the clip, but they're different levers
  (font down vs. box up); pick one deliberately rather than both by accident.

**(b) No background is painted at all.** `TuningComponent::paint()` (`TuningComponent.cpp:56-61`) only
draws an outline (`g.drawRect`), never a fill — and `TuningConfig`
(`src/Graphics/Configs/Units/TuningConfig.h:42-81`) has no `backgroundKey`/`StateColorType` field to draw
from in the first place (confirmed via grep: no `TuningComponent_Background` key exists anywhere in
`ConfigKeys.h`). This is a missing field, not an unused one.

- [ ] Add a `backgroundKey` (`ConfigKeys::StateColorType`) field to `TuningConfig`, a matching
  `TuningComponent_Background` key in `ConfigKeys.h`/`ConfigFactory.cpp`, and a `g.fillAll(...)` call in
  `TuningComponent::paint()` before the existing outline draw.
- [ ] **Verify**: `python scripts/run_screenshot_tests.py --details` — confirm the new background renders
  and doesn't regress the existing outline.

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

- [ ] Repoint `HeaderButton_Background` (`ConfigFactory.cpp:67-68`) to the
  `Background_2`/`Background_3`/`Selected` triple (matching preset browser's background ramp).
- [ ] Repoint `HeaderButton_Text` (`ConfigFactory.cpp:71-72`) to `Text_alt`/`Text_header`/`White`
  (matching preset browser's text/icon ramp).
- [ ] Leave `HeaderButton_Outline` as-is — already close enough to preset browser's outline values.
- [ ] **Verify — manual**: side-by-side visual check of the header close/minimize buttons against the
  preset browser buttons; confirm they now read as the same visual family.
- [ ] **Verify**: `python scripts/run_screenshot_tests.py --details` — this is a deliberate visual change,
  so re-approve the affected baselines rather than treating a diff as a regression.

### 6.4 — Preset browser: background fill + folder/subfolder support

Two related findings, but of very different sizes — flagged separately so the second doesn't get
underestimated.

**(a) Background doesn't span full width — small fix.**
`PresetBrowserComponent::paint()` (`PresetBrowserComponent.cpp:53-55`) is empty — there is no
component-level background fill at all today. What currently reads as "the background" is actually each
child (the back/forward/menu `ButtonIconComponent`s, and the `MenuDropdownComponent` trigger box) painting
its own bounds independently; `resized()` (`PresetBrowserComponent.cpp:57-72`) deliberately carves the
dropdown's rect out of the middle, excluding button widths + gaps on each side, so the dropdown's own fill
only ever spans that middle strip, not the browser's full width.

- [ ] Add a `g.fillAll(...)` in `PresetBrowserComponent::paint()` over `getLocalBounds()` for a unified
  full-width background behind the buttons + dropdown (needs its own config field/key, following the same
  pattern as 6.2(b) above — check whether `PresetBrowserConfig` already has anything suitable before
  adding a new one).
- [ ] **Verify**: `python scripts/run_screenshot_tests.py --details`.

**(b) Folder/subfolder test data — this is bigger than "author some test presets."** Confirmed while
investigating: **no preset folder/subfolder browsing exists anywhere in the codebase yet.**
`presetDropdown`'s contents are a hardcoded 3-item list (`PresetBrowserComponent.cpp:41-42`,
`{"Default", "Preset 1", "Preset 2"}`) — there is no directory-scanning code, no hierarchy concept in
`PresetSerializer` (a pure APVTS↔XML/binary serializer, no folder awareness), and no nested-menu UI
(`MenuFolderComponent`, needed for a folder row that opens a submenu, is listed in
`docs/overviews/2026-07-04_future-architecture-snapshot.md` §1.2 as **not yet built**). Separately,
`MenuDropdownComponent::ListHolder::rebuildRows` (`MenuDropdownComponent.cpp:30-42`) creates one live
`MenuItemComponent` child per item eagerly, with no virtualization — hundreds of presets in one folder
would mean hundreds of real child components and a proportionally huge list height, a genuine
perf/memory concern the developer's own stress-test scenario would immediately expose, not just a visual
one.

- [ ] **Flag to the developer before proceeding**: this item as described needs (1) folder/subfolder
  scanning code, (2) a nested/folder-aware menu UI (`MenuFolderComponent` or equivalent), and (3) likely
  virtualized/lazy row rendering in the dropdown list before "hundreds of presets in one folder" is safe
  to test at all — three real pieces of unbuilt functionality, not a data-authoring task. Confirm whether
  this belongs in *this* cleanup plan at all, or should be split into its own plan given its size relative
  to everything else here.
- [ ] If it stays here: scope the minimum folder-browsing implementation needed just to unblock the
  test-data authoring (scanning `tests/presets/<Folder>/<Subfolder>/*.xml`, a bare-minimum nested menu),
  separately from a proper `MenuFolderComponent` production feature.
- [ ] Once browsing exists in some form: author the actual test fixtures — a couple of folders with a
  few subfolders/presets each, plus 1–2 folders with a few hundred flat presets for the stress test.
- [ ] **Verify**: exercise the dropdown with the large-count folder open and watch for actual UI
  hitching/frame drops, not just "it doesn't crash" — this is exactly the scenario the missing
  virtualization would make slow.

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

- [ ] Independently confirm empirically: automate one **continuous** tuning parameter (`coarsePitch` is
  cleanest — a continuous `AudioParameterFloat`, unlike the stepped `octave`/`semitone`/`cent`/
  `frequencyOffset`) across a sustained held note, export a WAV, and run `analyze_pitch_steps.py`
  (stdlib-only Python diagnostic written 2026-07-17, currently in the session scratchpad — move
  somewhere durable if this proves useful beyond one-off diagnosis) to measure the sample-distance
  between detected frequency steps. A tight cluster around the DAW's actual buffer-size setting confirms
  the mechanism from an independent, empirical angle.
- [ ] **Decide what to do about this** (needs the developer's direction, not a default pick):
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
- [ ] `docs/lessons.md`: capture this regardless of which path is chosen — "a `PitchUpdateStrategy`'s
  cadence is capped by JUCE's VST3Wrapper collapsing a block's automation queue to its last point,
  applied once before the block renders" is exactly the non-obvious-discovery shape `lessons.md` exists
  for.
- [ ] If (a) is chosen: add a note to `docs/conventions.md`'s existing `PitchUpdateStrategy` entry that
  both strategies are host-automation-equivalent today, pending a genuine internal (non-host-driven)
  modulation source.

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

- [ ] Have `TextLabelDraggableComponent` implement `juce::AudioProcessorParameter::Listener`; call
  `parameter.addListener(this)` in its constructor and `parameter.removeListener(this)` in its destructor.
- [ ] In `parameterValueChanged(int, float)`, dispatch `juce::MessageManager::callAsync` (matching
  `HarmonicEditor`'s own pattern) to call `repaint()` on the message thread — guard the lambda with a
  `juce::Component::SafePointer<TextLabelDraggableComponent>`, since the async hop can outlive the
  component; worth checking whether `HarmonicEditor::parameterChanged`'s existing `[this, i, newValue]`
  capture has the same latent risk while this is fresh in mind.
- [ ] `parameterGestureChanged(int, bool)` needs no real implementation — an empty override satisfying
  the interface's other pure virtual.
- [ ] **Verify**: `python scripts/run_screenshot_tests.py --details` — no visual change expected (this is
  a live-behavior fix; screenshot tests only cover the static/idle render).
- [ ] **Verify — manual**: automate `coarsePitch` (or any tuning field) from a DAW/host and confirm the
  on-screen value now updates continuously, instead of staying frozen at whatever it showed at plugin-open
  or last manual drag.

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

- [ ] Restructure so `harmonic_border_panel` spans `HarmonicEditor`'s **full** bounds (control bar
  included), with the viewport and the control bar both laid out as its children/content — rather than
  slicing the control bar off *before* the border panel gets a rectangle at all.
- [ ] Stop giving `harmonic_content_panel` its own background+outline — it's scrollable content, not a
  bordered element in its own right; either use a plain `juce::Component` for it, or give
  `PanelConfig`/`ConfigKeys::HarmonicContentPanel` a transparent/no-outline styling so nothing gets drawn
  there redundantly.
- [ ] **Verify**: `python scripts/run_screenshot_tests.py --details` for the idle-state layout, then a
  manual scroll-drag check that the (now single, outer) border stays visually continuous throughout.

**Connection to the developer's proposed margin/padding config system**: the `.reduced(1)` inset
(`HarmonicEditor.cpp:256`) is a hardcoded literal duplicating `PanelComponent`'s own hardcoded outline
width (`PanelComponent.cpp:51`, also flagged in Chapter 4.3's candidate list) rather than being derived
from one shared value — exactly the kind of magic-number duplication a real padding/margin concept would
centralize. See Chapter 4.4 below, which is where the actual field design for that system now lives
(moved out of Chapter 6 since it's a config-architecture decision, not a one-off UI fix).

### Chapter 6 wrap-up

- [ ] Commit per sub-section (6.1–6.7 are each independently reviewable and testable).
- [ ] The developer expects to find more bugs during further testing — extend this chapter with new
  sub-sections (6.8, 6.9, ...) as they come in, rather than opening a new chapter for each.

---

## Known issues / follow-ups (for whatever plan comes next)

*(none yet — this plan hasn't started producing findings of its own)*
