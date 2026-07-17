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
3. Code documentation-comment (Doxygen) pass, including making comments standalone (no plan/doc refs).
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
candidate list for the graphics config-extraction audit (7 groups of hardcoded values found). Nothing
implemented yet in any chapter. Next step is picking which chapter to start with — Chapter 1 (root docs)
is recommended first per the dependency reasoning in Context, but nothing has been started, so any chapter
is a valid entry point. The developer is still manually testing and expects to find more UI bugs — new
findings should extend Chapter 6 with additional sub-sections rather than opening a new chapter.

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

- [ ] `docs/structure.md`: diff the documented tree against the actual current `src/`/`scripts/`/`docs/`
  layout; fix anything that's moved, been added, or been removed since the doc was last touched.
- [ ] `docs/conventions.md`: read end-to-end; spot-check a sample of its more specific rules (e.g. the
  `ConfigKeys.h`/`ConfigFactory.cpp` alphabetical-ordering rules, the Doxygen documentation-style rule for
  configs) against the current code to confirm they still hold, not just that the prose reads sensibly.
- [ ] `docs/glossary.md`: same coherency check — confirm every existing term still matches current usage,
  and that recently-added terms (e.g. the pitch-modulation plan's five: `activeHarmonicCount`,
  `PitchUpdateStrategy`, read-cost/apply-cost, etc.) are properly integrated rather than just appended.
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

## Chapter 3 — Code documentation-comment (Doxygen) pass

Separate from Chapter 2's markdown design-reasoning docs: this chapter is about the comments living in
the source files themselves. A rough baseline count taken while planning this chapter: **51 header files
under `src/`, only 15 contain any `/** */` block at all, 30 blocks total against 58 class/struct
declarations** — confirming the developer's own read that coverage is thin. `docs/conventions.md` already
mandates Doxygen `/** */` blocks (class + constructor, `@param` duplicated in both) for every `Config`
class specifically — this chapter checks that existing rule is actually being followed, and decides
whether/how far to extend a similar standard to non-Config classes (Components, Managers, engine classes).

The developer separately flagged that code comments should be **standalone** — a comment that only makes
sense by opening a cited plan or doc file isn't documentation, it's a pointer. A full grep during planning
found **7 files** with comments citing a `docs/plans/`/`docs/overviews/` path (listed in "Files to be
touched" above) — each needs the actual reasoning restated inline, with the citation kept only as
provenance (e.g. "(see `docs/plans/...` for the full discussion)"), never as the sole carrier of the
comment's meaning.

- [ ] Re-run the plan/doc-reference grep (`docs/plans|docs/overviews|docs/human documentation|
  docs/plugin-vision|TODO\.txt` across `src/`) to catch anything added since this plan was written, then
  rewrite each hit so the comment is self-contained.
- [ ] Produce a per-top-level-folder checklist of classes/methods currently missing a `/** */` block,
  starting from the 51-header/15-documented baseline above.
- [ ] Cross-check existing `/** */` blocks against current code behavior for staleness — expect heavy
  overlap with whatever Chapter 2's per-file grilling turns up, so do this alongside/after Chapter 2
  rather than as a fully separate investigation from scratch.
- [ ] Decide (and record in `docs/conventions.md`) whether the Config class's two-spot `@param`
  duplication rule extends to non-Config classes, or whether a lighter single-block convention is enough
  for those.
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

### Chapter 4 wrap-up

- [ ] Commit (likely one commit per sub-section — 4.1/4.2/4.3 are independently reviewable units).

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

### Chapter 6 wrap-up

- [ ] Commit per sub-section (6.1–6.4 are each independently reviewable and testable).
- [ ] The developer expects to find more bugs during further testing — extend this chapter with new
  sub-sections (6.5, 6.6, ...) as they come in, rather than opening a new chapter for each.

---

## Known issues / follow-ups (for whatever plan comes next)

*(none yet — this plan hasn't started producing findings of its own)*
