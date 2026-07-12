# Resizes Implementation

Grilled 2026-07-06, in one pass covering every chapter below. This plan wires the `isResizable()`/
`layoutRow()` mechanism built in `docs_old/plans/2026-07-05_component-manager-pattern-consolidation.md`
onto real, currently-broken components — closing out that plan's two most concrete Known Issues
(`layoutRow()` has no production consumer; `TuningComponent`/`PresetBrowserComponent` are Units,
out of scope until a Units migration happens) by discovering, mid-grilling, that they were never
actually two separate follow-ups — they're the same piece of work.

**Re-grilled 2026-07-07**, second pass: folded in the "Independent research findings" section an AFK
session had appended (all 8 items resolved, now incorporated into Chapters 1–3 and Known Issues
below rather than living in their own section), and added an entirely new Manager-merge chapter (now Chapter 5) at the
developer's request — merging `UserSettingsManager`/`UserSettingsImporter` and
`ColorManager`/`GraphicsImporter` back into single Manager classes responsible for their own file
loading (and, for `UserSettingsManager`, saving), reverting the Manager/Importer split the
immediately-preceding plan had just established. See that chapter's own reasoning paragraph for why.
This pushed the original persist-editor-size chapter and the doc touch-ups chapter each one slot down.

**Amended 2026-07-09**, after Chapters 1–3 shipped: implementing Chapter 3 exposed two visual
defects in the live mechanism (see the new Chapter 4), so a starvation/shrink-behavior chapter was
inserted as Chapter 4 — pending its own grill session — pushing the Manager merge to Chapter 5,
persist-editor-size to Chapter 6, doc touch-ups to Chapter 7, and the macro-considerations research
pass to Chapter 8 (its §-references updated to §8.x throughout).

**Grilled a third time 2026-07-10**, scoped to Chapter 4 only: the pending starvation/shrink grill
session happened. Both candidate systems are in — B (per-axis resizes) and A (authored downscale
steps), in that order, after the standalone visibility fix — while candidate C was discovered to
already exist in code (`setResizeLimits` at `PluginEditor.cpp:79`), leaving only a
restored-window-size clamp, which moved to Chapter 6 as a new checkbox. Chapter 4 is rewritten from
"GRILL SESSION PENDING" into implementation sub-chapters §4.1–4.3 with a full decisions record at
its top.

**This is also the next item on the project's own documented priority stack.** `plugin-vision.md`
§16's Development Priority Stack has five items; priorities 1–4 (logging window, preset
serialization, null testing, configurable constants) are already fully built in this codebase.
Priority 5, quoted directly, is *"`resizes` + `floating` implementation... do while component count
is still low."* `plugin-vision.md` line 114 is more specific still: *"Aspect-ratio locking
considered fallback if free resize creates layout problems; the `resizes` flag system is the
preferred solution."* This plan is the `resizes` half of that priority-5 item, deliberately split
from the `floating`/`minimizeDirection`/detach half (see "What changed during grilling" and Known
Issues below).

## What changed during grilling

- **No `BaseUnit` class.** The original Known Issues text (from the just-closed plan) assumed
  `TuningComponent`/`PresetBrowserComponent` would migrate onto a new `BaseUnit : public BaseComponent`
  class, mirroring `BaseComponent.h`'s own doc comment ("...every `Graphics/Units/` widget once
  `BaseUnit` exists"). Overruled during grilling: `Units/` classes keep the `Component` suffix
  (`TuningComponent`, not `TuningUnit`) — a whole intermediate class named `BaseUnit` would both
  contradict that naming convention and add nothing beyond what `BaseComponent` already provides,
  once the scope was narrowed (see next point). Both components now derive `BaseComponent` directly,
  exactly like `PanelComponent`/`HeaderComponent` already do. `BaseComponent.h`'s doc comment needs
  correcting as part of this plan (Chapter 1) — it currently anticipates a class that will now never
  exist.
- **The composition-vs-inheritance question for `Units/` is explicitly out of scope.**
  `docs/overviews/2026-07-04_future-architecture-snapshot.md` (line ~1539) flags, as its own
  unresolved item, that `PanelComponent` extends via inheritance while `Units/` achieves reuse via
  composition, and that this split "was never deliberately decided" — calling it "a design decision
  before it's plan-ready, not a mechanical fix." Confirmed during grilling: this plan does **not**
  resolve that broader question. `BaseComponent` migration here only gives `TuningComponent`/
  `PresetBrowserComponent` the shared `isResizable()`/fixed-size contract — it says nothing about how
  either component builds its own internal children (both keep composing their own child components
  as private members, exactly as today). Flagged as a Known Issue for a future plan, unchanged in
  scope from how the just-closed plan already flagged it.
- **`floating`/`minimizeDirection`/detach are entirely out of scope.** These are bundled with
  `resizes` under `plugin-vision.md`'s single priority-5 bullet, but are a materially different
  system (drag gestures, snap points, per-panel minimize semantics) with no code overlap with
  `layoutRow()`. `minimizeDirection` specifically — `PanelComponent::minimize()` always anchors to
  the header and shrinks height, confirmed wrong for `ModulationPanel` (it should collapse and snap
  to the bottom of its assigned space instead) — is flagged as a Known Issue, not attempted here.
- **`TuningComponent` is not itself a direct `layoutRow()` participant.** The developer's own worked
  example (3 panels in a row, middle one fixed) assumed `TuningComponent` would sit directly in
  `OvertoneComponent`'s row. Corrected during grilling: `TuningComponent` currently occupies only the
  *top half* of its layout slice — deliberately, because a future scale/key-lock component (locking
  oscillators to certain keys/scales/modes, not yet built) is planned for the bottom half. Rather than
  let `layoutRow()`'s default cross-axis centering silently change that split, a **new headerless
  `PanelComponent` subclass** wraps `TuningComponent` (top half) + the future scale/key-lock slot
  (bottom half), doing the 50/50 split itself via ordinary hand-written `resized()` code (not
  `layoutRow()` — this is a fixed internal split, not a resizable/fixed distribution problem). *This
  wrapping panel* — not `TuningComponent` itself — is the thing that's `resizable = false` and
  participates in `OvertoneComponent`'s `layoutRow()` call. `TuningComponent` still migrates onto
  `BaseComponent` directly regardless (per the no-`BaseUnit` decision above) — inert in this specific
  composition, but available for whatever future placement doesn't have a wrapping panel to hide
  behind.
- **Per-child weighting for `layoutRow()` is confirmed unnecessary for this plan** and is **not**
  going in this plan's own Known Issues — the developer asked for it to be noted instead in a
  longer-term document. Once `TuningComponent` + the future scale slot are pulled into their own
  wrapping panel, `OvertoneComponent`'s real current row becomes exactly two children — the wrapping
  panel (fixed) and `HarmonicEditor` (resizable) — with only one resizable sibling, nothing to split
  unevenly. Unequal weighting only becomes relevant once a waveform viewer (today commented out,
  unbuilt) exists alongside `HarmonicEditor`. Chapter 7 below adds one line to
  `docs/overviews/2026-07-04_future-architecture-snapshot.md` recording this as a future option.
- **A new feature, added early per the developer's own catch**: persisting the editor's last window
  size in `UserSettings`, instead of always resetting to `Constants::width`/`height` on reopen. Real
  scope, discovered during grilling: `UserSettingsManager`/`UserSettingsImporter` (built in the
  just-closed plan's Chapter 7) is currently used **only** by the test harness
  (`NullTestRunner.cpp`) — `PluginEditor.cpp` has zero references to either class, and no save-to-disk
  mechanism exists anywhere in this codebase yet (`GraphicsImporter::save()` itself is an
  unimplemented stub that just `return`s `true`). This feature is therefore also the first real
  wiring of `UserSettings` into production plugin startup, not just two new fields.
  **Explicit design principle this feature demands** (the developer's own catch): every
  `resizable = false` component's fixed-size values must be absolute pixel constants, authored
  against the 1300×700 default ("100%") reference — **never** derived from the window's actual
  current size at construction time. This has to hold whether the editor opens at the hardcoded
  default or a restored persisted size, or persisting window size would silently reintroduce the
  exact proportional-scaling bug this whole plan exists to fix, just triggered a different way.
  Chapter 1's config-field design already satisfies this (explicit constants, not runtime-derived
  proportions) — this note exists so a future session doesn't accidentally regress it.

---

## Status

**All implementation chapters (1–7) complete as of 2026-07-12.** Chapter 8 is a research pass with
no checkboxes of its own. Nothing below is an open design question within this plan's scope —
remaining open items are named future work (see "Known issues / what's next"), plus one outstanding
manual check on Chapter 6 (see below).

- **All 7 chapters' checkboxes complete since 2026-07-12** (see the earlier bullet this replaces,
  now folded in below). One manual check on Chapter 6 remains outstanding — the developer's own
  `launch_standalone_debug.py` pass confirming a resized-then-reopened editor restores its saved
  size via `%APPDATA%\Addictive\settings.json`. Not blocking, matching this plan's own §4.2/§4.3
  precedent.
- **Post-completion follow-up (2026-07-12, same day, driven by the developer manually exercising
  the finished mechanism live rather than a new plan chapter):** three real bugs found and fixed
  in quick succession, each caught by actually running the standalone build, not just by
  automated tests:
  1. **Multiple fixed-axis siblings sharing one row didn't account for each other's claim** —
     flagged as a known limitation when §4.3 shipped ("revisit if a future row ever has more than
     one fixed-axis child"), and hit for real the moment a second fixed-width sibling
     (`outputSectionPanel`, added as dummy test scaffolding alongside `waveformDisplayPanel` — see
     below) joined `tuningPanel` in `OvertoneComponent`'s row. Fixed by having each fixed child's
     `selectScaleStep()` check reduce its allotted rect by every *other* fixed sibling's own claim.
  2. **`TuningPanelComponent` propagated its own local starvation step outward through
     `getFixedWidth()`, which then compounded with its own parent's `layoutRow()` applying a
     *second* step on top of that already-shrunk value** — reported directly by the developer as
     "shrinks to ~0.2x, not the expected 0.5x floor." Root-caused to two independent transform
     application points multiplying together. Fixed by **removing the entire local
     (per-row/per-panel allotted-space) starvation mechanism** (`selectScaleStep()`/
     `effectiveScaleStep()`, and `layoutRow()`'s multi-sibling accounting from fix #1 above — moot
     once local checking doesn't exist at all) and keeping only the single, editor-wide
     `GlobalScaleManager` step introduced along the way (see next bullet), applied at exactly one
     point per component. `TuningPanelComponent` no longer computes any step of its own; whatever
     transform its own parent applies to it cascades to `TuningComponent` automatically.
  3. Along the way, added the **global (editor-wide) downscale step** itself — the developer's own
     explicit spec: `min(editorWidth/1300, editorHeight/700)`, snapped to the existing
     `Constants::componentScaleSteps` ladder, applied uniformly to every fixed-axis component
     regardless of its own local row's space. This was a deliberate simplification/course-correction
     from this plan's own original §4.3 design (which was purely local/compositional) — the
     developer confirmed during this follow-up that a single global trigger is what they actually
     want, at least until individually-locally-resizable elements exist that need their own
     separate reasoning.
  Also added, at the developer's own request, two outline-only **dummy placeholder panels**
  (`waveformDisplayPanel`, `outputSectionPanel`) in `OvertoneComponent`'s row specifically to
  exercise the resize system with more than the original two row members — this is what surfaced
  bugs #1 and #2 above; both dummies are explicitly throwaway visual scaffolding, not the real
  future widgets. Confirmed working live via `launch_standalone_debug.py` (both width and height
  now correctly crimp every fixed-axis component, no compounding) before this final round of
  fixes was committed. See `docs/conventions.md`'s "Global (editor-wide) downscale step" and "no
  local... starvation check anymore" entries, and three `docs/lessons.md` entries dated
  2026-07-12, for the full record.
- **Next**: the developer's own manual Chapter 6 check above; otherwise this plan is functionally
  done, including the follow-up work above. Ready to be marked closed and moved out of
  `docs/plans/` whenever the developer reviews it (per `CLAUDE.md`'s plan-lifecycle rules).
- **Drift/blockers**: none currently known.

---

## Files to be touched

**New files:**
- A new headerless `PanelComponent` subclass wrapping `TuningComponent` + a placeholder slot for the
  future scale/key-lock component — working name `TuningPanelComponent`
  (`src/Generators/OvertoneGenerator/TuningPanelComponent.h`/`.cpp`; adjust the name/path if a better
  one turns up during implementation).
- `src/Core/FileHandling/JsonFileLoader.h`/`.cpp` — new shared stateless JSON-file-parsing helper
  (Chapter 5), used internally by both merged Managers' `load()`.

**Deleted files (Chapter 5, Manager merge):**
- `src/Core/Importers/GraphicsImporter.h`/`.cpp` — absorbed into `ColorManager`.
- `src/Core/Importers/UserSettingsImporter.h`/`.cpp` — absorbed into `UserSettingsManager`.
- `src/Core/Settings/UserSettings.h` — dissolved into `UserSettingsManager`'s own private fields.
- `src/Core/Importers/` and `src/Core/Settings/` — both folders removed entirely once empty.

**Modified in place:**
- `src/Graphics/Components/BaseComponent.h`/`.cpp` — new fixed-size-application helper; doc comment
  no longer anticipates `BaseUnit`.
- `src/Graphics/Units/TuningComponent.h`/`.cpp` — `: public BaseComponent`; `isResizable()`/
  `getFixedWidth()`/`getFixedHeight()` overrides.
- `src/Graphics/Units/PresetBrowserComponent.h`/`.cpp` — same migration.
- `src/Graphics/Configs/Units/TuningConfig.h` — new explicit fixed-width/fixed-height fields,
  replacing `TuningComponent.h`'s `defaultWidth`/`defaultHeight` constants as the source of truth
  (those constants are read by `ScreenshotTestRunner.cpp:175` today — not unused, see Chapter 1).
- `src/Graphics/Configs/Units/PresetBrowserConfig.h` — new explicit `getFixedHeight()` field
  (already has `width`; missing `height` was a known, documented inconsistency).
- `src/Graphics/Configs/Components/PanelConfig.h` — new optional trailing `fixedWidth`/`fixedHeight`
  fields (`std::optional<int>`, default `std::nullopt`) for the new wrapping panel; no existing call
  site needs changing (all 6 today pass `resizes=true`).
- `src/Graphics/Configs/ConfigFactory.cpp` — new `PanelConfig` entry for the new wrapping panel
  (passing its fixed-size values); updated `TuningConfig`/`PresetBrowserConfig` constructions with
  the new fixed-size values.
- `src/Generators/OvertoneGenerator/OvertoneComponent.h`/`.cpp` — owns the new wrapping panel instead
  of `tuningComponent` directly; `resized()` calls `layoutRow()` instead of hand-written fraction math.
- `src/Generators/OvertoneGenerator/Units/HarmonicEditor.h`/`.cpp` — `: public BaseComponent`;
  `isResizable()` returns `true`.
- `src/Tests/ScreenshotTestRunner.cpp` — `TuningComponent` entry reads `TuningConfig`'s new
  `getFixedWidth()`/`getFixedHeight()` instead of the removed static constants (Chapter 1); new
  `TuningPanelComponent` registry entry (Chapter 3); `#include "Core/Importers/GraphicsImporter.h"`
  → `"Core/Managers/ColorManager.h"` (Chapter 5).
- `src/Core/Managers/ColorManager.h`/`.cpp` — absorbs `GraphicsImporter`'s `load()`/`loadFromString()`/
  `save()` as instance methods, using the new `JsonFileLoader` helper internally (Chapter 5).
- `src/Core/Managers/UserSettingsManager.h`/`.cpp` — absorbs `UserSettingsImporter`'s `load()` and
  `UserSettings.h`'s fields (dissolved into private fields + one getter/setter pair per field,
  matching `ColorManager::get(Type)`/`set(Type)`'s shape); gains `save()`; gains
  `getEditorWidth()`/`setEditorWidth()`/`getEditorHeight()`/`setEditorHeight()` (Chapter 6).
- `src/Tests/NullTestRunner.cpp` — `UserSettingsImporter::load(...)` →
  `UserSettingsManager::getInstance().load(...)` (Chapter 5).
- `src/Tests/UnitTests/UserSettingsManagerTests.cpp` — same call-site swap; `getSettings().oversamplingFactor`
  → `getOversamplingFactor()` (Chapter 5).
- `src/PluginEditor.h`/`.cpp` — `GraphicsImporter::loadFromString(...)` →
  `ColorManager::getInstance().loadFromString(...)` (Chapter 5); real
  `UserSettingsManager::getInstance().load()` call at startup; `setSize()` uses the loaded values
  instead of always `Constants::width`/`height`; a save hook on resize (Chapter 6).
- `docs/overviews/2026-07-04_future-architecture-snapshot.md` — one line recording per-child
  `layoutRow()` weighting as a future option (per the developer's request, not this plan's own Known
  Issues).
- `docs/conventions.md` — `layoutRow()`'s entry updated once a real consumer exists (currently
  written entirely in the abstract, against synthetic test children); the "A Manager owns and vends;
  it never parses a file itself" entry rewritten to the opposite rule (Chapter 5).
- `docs/structure.md` — updated at each restpoint as `src/Core/FileHandling/` is created and
  `src/Core/Importers/`/`src/Core/Settings/` are removed, per the normal workflow, not edited
  speculatively now.

**Added by Chapter 4's grill outcome (2026-07-10):**
- `src/Core/Util/Constants.h` — the authored scale-step ladder (§4.3).
- `src/Graphics/Components/BaseComponent.h`/`.cpp` — scope grows well beyond the earlier entry:
  per-axis optional getters, derived non-virtual `isResizable()`, memoizing default deleted,
  `layoutRow()` per-axis rewrite + alignment parameter + step application, step-selection helper
  (§4.2–4.3).
- All 13 config headers under `src/Graphics/Configs/` — `bool resizes` deleted, per-axis
  `std::optional<int>` fixed fields (§4.2).
- `src/Graphics/Configs/ConfigFactory.cpp` — every construction updated; the `TuningPanel` entry
  becomes `fixedWidth=200, fixedHeight=std::nullopt` (§4.2).
- `src/Graphics/Components/PanelComponent.h`/`.cpp` — §4.1's self-hidden-children bookkeeping;
  optional-forwarding overrides (§4.2).
- `src/Generators/OvertoneGenerator/Units/HarmonicEditor.h` — `isResizable()` override deleted
  (§4.2).
- `src/Generators/OvertoneGenerator/TuningPanelComponent.cpp` — internal split anchored at the
  tuning constant; interim starve-protection via the shared helper (§4.2–4.3).
- `src/Tests/UnitTests/BaseComponentLayoutRowTests.cpp` — rewritten for the per-axis API; new
  step-selection coverage (§4.2–4.3).
- `src/Tests/ScreenshotTestRunner.cpp` — `TuningPanelComponent` baseline re-approval; new
  starved-slot entries; optional-dereference on config size reads (§4.2–4.3).
- `src/PluginEditor.cpp` and `src/Graphics/Components/General/HeaderComponent.cpp` — their
  hand-written `presetBrowserConfig.getFixedWidth()` reads dereference the new optional (§4.2).
- **Not originally listed here (a gap in this plan, found during §4.2 implementation):**
  `src/Tests/UnitTests/ConfigFactoryTests.cpp` — all 13 non-`StateColorConfig` round-trip blocks
  rewritten to flip `fixedWidth` instead of the now-deleted `isResizable()` (§4.2). Also, 7 more
  `BaseComponent`-hierarchy classes beyond the ones named in this plan needed their `isResizable()`
  override deleted outright once the virtual went non-virtual: `HeaderComponent`,
  `TextLabelStaticComponent`, `ButtonIconComponent`, `ButtonTextComponent`, `MenuDropdownComponent`,
  `TextLabelDraggableComponent`, `MenuItemComponent` — plus `ScreenshotTestRunner.cpp`'s own
  `FixedSizeHarness` (§4.2). And `BoxSliderHorizontalComponent`/`BoxSliderVerticalComponent`/
  `ViewportHorizontalComponent` (outside the `BaseComponent` hierarchy, so unaffected by that
  virtual removal) needed their `isResizable()` override body rewritten to duplicate the
  derivation locally, since `config.isResizable()` no longer exists (§4.2).

**Possibly touched (see Chapter 3's own note — decide during implementation, not prescribed here):**
- `src/PluginEditor.cpp` (tab row) and `src/Graphics/Components/General/HeaderComponent.cpp`
  (header row) both currently read `presetBrowserConfig.getWidth()` by hand as their own
  fixed-width trick. Once `PresetBrowserComponent` is a real `BaseComponent`, both *could* switch to
  a real `layoutRow()` call — genuinely optional stretch scope, not requested by name during
  grilling. Flagged here so the choice is visible, not decided in advance.

**Not touched by this plan (deliberately deferred — see Known issues):**
- `floating`/`minimizeDirection`/detach panel behavior (the other half of vision-doc priority 5).
- The `Units/` composition-vs-inheritance architecture question
  (`docs/overviews/2026-07-04_future-architecture-snapshot.md` line ~1539).
- Per-child weighting for `layoutRow()` (recorded in the architecture snapshot instead, per above).
- `FontManager` — already loads its own data (embedded `BinaryData` typefaces, not an external user
  file) with no separate Importer to begin with; already matches Chapter 5's target shape, needs no
  change.
- `PresetSerializer` (`src/Core/Serialization/`) — a different, unrelated save/load pattern for preset
  content, not a Manager/Importer pair; out of scope for Chapter 5.

---

## 1. `TuningComponent`/`PresetBrowserComponent` → `BaseComponent`, and `BaseComponent`'s new fixed-size helper

This chapter does the mechanical base-class migration both components need regardless of how they're
actually laid out (Chapters 2–3), plus one small addition to `BaseComponent` itself that closes the
loop on Chapter 6 of the just-closed plan: `getFixedWidth()`/`getFixedHeight()` default to memoizing
*whatever size a component is first observed at* — which only equals the intended constant if
something sets that size explicitly, before the first `layoutRow()` call ever reads it.

- [x] Add a small helper to `BaseComponent` — e.g. `void applyFixedSizeFromConfig()` — that calls
  `setSize(getFixedWidth(), getFixedHeight())` if `!isResizable()`. **Must be called from each
  concrete class's own constructor body** (not from `BaseComponent`'s constructor) — calling a
  virtual method from a base class's own constructor dispatches to the base's implementation only,
  not a not-yet-constructed derived override, so this only works safely once the derived class's own
  constructor body is executing.
- [x] Update `BaseComponent.h`'s doc comment — it currently reads "...every `Graphics/Units/` widget
  once `BaseUnit` exists"; there is no `BaseUnit`, update to reflect `Units/` classes deriving
  `BaseComponent` directly. (Also fixed `docs/conventions.md`'s two stale `BaseUnit` references in
  the same pass, and documented `applyFixedSizeFromConfig()` under the `layoutRow()` entry there.)
- [x] `TuningConfig` — add `getFixedWidth()`/`getFixedHeight()` (int), replacing
  `TuningComponent.h`'s `static constexpr int defaultWidth = 200`/`defaultHeight = 60` constants as
  the actual source of these values. Per the design principle above: these are absolute pixel
  constants, not derived from anything at runtime. **Note**: these constants are not actually unused
  today — `ScreenshotTestRunner.cpp:175` reads `TuningComponent::defaultWidth`/`defaultHeight`
  directly to size `TuningComponent`'s own standalone screenshot-test entry — see the next checkbox.
- [x] `src/Tests/ScreenshotTestRunner.cpp:175` — update the `TuningComponent` registry entry to read
  `factory.getTuningConfig(ConfigKeys::TuningComponent).getFixedWidth()`/`getFixedHeight()` instead
  of the now-removed static constants, matching the `PresetBrowserComponent` entries just above it
  (lines 168–173) which already read their size from the factory.
- [x] `PresetBrowserConfig` — add `getFixedHeight()` (int) alongside the existing `getWidth()` (keep
  `getWidth()`'s name as-is rather than renaming to `getFixedWidth()` — deciding whether to rename
  for consistency with the new `isResizable()`-paired naming convention, or leave it, is a small
  judgment call during implementation, not prescribed here). **Decided: renamed to `getFixedWidth()`**
  (uniform with `TuningConfig`/`BaseComponent`'s `getFixed*` naming and the overrides the next
  checkboxes add; only 6 call sites). `fixedHeight = 28` at both factory entries — the value the
  screenshot harness had been hardcoding per-entry, and the nominal height of both real host rows.
  Constructor order: sizes before `verticalOffset`/`resizes`. Mirrored human-doc updated.
- [x] `TuningComponent : public BaseComponent` (was `public juce::Component`). Override
  `isResizable()` (forwards to `config.isResizable()`, already `false`) and
  `getFixedWidth()`/`getFixedHeight()` (forward to the new config fields). Call
  `applyFixedSizeFromConfig()` at the end of the constructor. (Overrides defined inline in the
  header, matching `PanelComponent`'s idiom; mirrored human-doc updated.)
- [x] `PresetBrowserComponent : public BaseComponent` (was `public juce::Component`). Same pattern.
  (Mirrored human-doc updated; its two host call sites keep their hand-written `getFixedWidth()`
  reads — the optional stretch scope stays optional, per Chapter 3's note.)
- [x] Verify via screenshot regression (`python scripts/run_screenshot_tests.py --details`) — this
  chapter alone should be visually inert (no layout code changed yet, just base classes + inert
  fixed-size overrides). **Confirmed 2026-07-09: run after every step of this chapter, 24/24 at
  0.00% diff each time.** **Note**: `ScreenshotTestRunner::renderEntry()` unconditionally calls
  `setSize(entry.width, entry.height)` for every entry regardless of `isResizable()`, so screenshot
  regression can confirm this chapter didn't change anything, but structurally can't prove
  fixed-size *behavior* on its own — that's what `BaseComponentLayoutRowTests.cpp` and Chapter 3's
  manual/automated checks are for.

---

## 2. A wrapping panel for `TuningComponent` + a future scale/key-lock slot

`OvertoneComponent` currently gives `TuningComponent` only the top half of its layout slice
(`tuningArea.removeFromTop(tuningArea.getHeight() / 2)`) — deliberately, since a future component
locking oscillators to specific keys/scales/modes is planned for the bottom half. Rather than let
`layoutRow()`'s default cross-axis centering silently change that split once `TuningComponent`
participates in a row layout, this chapter introduces a dedicated wrapping panel that owns the
top/bottom split itself, via ordinary hand-written `resized()` — the same shape `PanelComponent`
subclasses already use for their own layout, not `layoutRow()` (this is a fixed internal split, not
a resizable/fixed distribution problem).

- [x] Create the new subclass (working name `TuningPanelComponent`; adjust if a better name turns up)
  in `src/Generators/OvertoneGenerator/` — `: public PanelComponent`, headerless (matching the
  `TabPanel` config entry's headerless precedent — `OvertoneComponent` itself is a poor citation
  here: it's constructed with `ConfigKeys::OscillatorPanel`, which has a header and is resizable, so
  it's neither headerless nor fixed). Owns a `std::unique_ptr<TuningComponent> tuningComponent` and
  reserves the bottom half of its own bounds for the not-yet-built scale/key-lock component (a
  placeholder — literally empty space is fine for now, per "attempt it this sprint, allowed to land
  partial" precedent from the just-closed plan). `resized()` replicates today's exact 50/50 split
  verbatim (`getLocalBounds()` top half → tuning, bottom half → reserved).
- [x] Override `isResizable()` on the new panel — `false` — and pass explicit `fixedWidth`/
  `fixedHeight` values to its own new `PanelConfig` entry in `ConfigFactory.cpp`, using the new
  optional trailing fields added to `PanelConfig` itself (width/height large enough to comfortably
  fit both `TuningComponent` and the future scale slot — concrete numbers decided during
  implementation, not prescribed here). These fields are new to `PanelConfig` — today it has zero
  size fields, and all 6 existing panel entries pass `resizes=true`, so `TuningPanelComponent` is the
  first fixed-size panel and no existing call site needs updating.
  **Implementation notes (2026-07-09):** no override needed on the subclass at all —
  `PanelComponent::isResizable()` already forwards to the config (which passes `resizes=false`),
  and the `getFixedWidth()`/`getFixedHeight()` overrides went on `PanelComponent` itself
  (config value when present, `BaseComponent`'s memoizing default otherwise), so any future fixed
  panel only needs a config entry. Fixed size chosen: **200×120** (`TuningComponent`'s 200×60 top
  half + equal reserved bottom half). New `ConfigKeys::TuningPanel` key plus five `TuningPanel_*`
  StateColorType roles — Background/OutlineMain point at `ColorManager::Transparent` (pure layout
  wrapper: parent's background shows through, `PanelComponent::paint()` skips the border), the
  other three mirror the sibling panels' standard roles. Reuses existing `ColorManager::Type`
  values only, so no `ColorManager`/skin-JSON surface was touched.
- [x] `HarmonicEditor : public BaseComponent` (was `public juce::Component`) — the other
  `layoutRow()` participant in this same row. Override `isResizable()` to return `true`
  unconditionally (it's meant to flex and fill whatever space is left).
- [x] `OvertoneComponent` — replace its `tuningComponent` member with a `tuningPanel` member
  (`std::unique_ptr<TuningPanelComponent>`), constructed and added as a child in place of today's
  direct `TuningComponent` construction. (`resized()` now hands the panel the **full** tuning
  slice — the panel does the 50/50 split internally, so `TuningComponent` lands in the same
  top-half rect as before; the fraction math itself is untouched until Chapter 3.)
- [x] Verify via screenshot regression — this chapter should also still be visually inert (the new
  panel isn't wired into `OvertoneComponent::resized()`'s actual layout yet — that's Chapter 3).
  **Confirmed 2026-07-09: 24/24 at 0.00% diff; `ConfigFactory`/`BaseComponent` unit suites pass;
  both null tests pass at 0.000000 RMS diff (Chapter 2 touched `OvertoneComponent`, which sits in
  the audio path's editor).**

---

## 3. Wire `OvertoneComponent::resized()` onto `layoutRow()`

This is the chapter that actually replaces hand-written fraction math with the real mechanism.

- [x] Replace `OvertoneComponent::resized()`'s current fraction-based split
  (`tuningWidthFraction`/`waveformWidthFraction`, the commented-out waveform viewer line) with:
  ```cpp
  auto top = bounds.removeFromTop((bounds.getHeight() / 5) * 3);
  layoutRow({ tuningPanel.get(), harmonicEditor.get() }, top);
  ```
  Dropping `OvertoneLayout`'s `tuningWidthFraction`/`waveformWidthFraction` fields entirely — with
  only one resizable child (`HarmonicEditor`) in the real current row, `layoutRow()`'s even-split
  default already does the right thing (100% of the leftover space to the one resizable sibling).
  The commented-out waveform-viewer line stays commented out — not built yet, no change to that.
- [x] Add a new `ScreenshotTestRunner.cpp` registry entry for `TuningPanelComponent` (standalone,
  sized larger than its fixed size so the test actually exercises the fixed-size behavior — e.g.
  render it inside bounds double its configured width/height). Neither `OvertoneComponent` nor
  `HarmonicEditor` has any registry entry today, and `TuningComponent`'s own existing standalone
  entry is unaffected by this chapter (it constructs `TuningComponent` directly, never through
  `OvertoneComponent`'s layout) — without this new entry, this chapter's actual fix (`TuningComponent`
  staying fixed-size inside a resizable row instead of scaling with it) would have zero automated
  visual coverage. **Implementation note (2026-07-09):** since `renderEntry()` force-`setSize()`s
  every entry, the entry wraps the panel in a small `FixedSizeHarness` (anonymous namespace in
  `ScreenshotTestRunner.cpp`): a resizable `BaseComponent` whose `resized()` runs a real
  `layoutRow()` pass, so the panel genuinely keeps its 200×120 inside the 400×240 canvas rather
  than being stretched by the runner.
- [x] Verify via screenshot regression — this chapter creates a **new** baseline (for the
  `TuningPanelComponent` entry just added), it does not change an existing one — there was no prior
  baseline covering this behavior. Approve the new baseline (`--approve`) once the rendering is
  visually confirmed correct. **Done 2026-07-09: render visually confirmed (panel frozen at
  200×120 inside 400×240, left-aligned/cross-axis-centered, tuning box in the top half, reserved
  slot empty below), baseline approved, full suite 25/25; `BaseComponent` unit tests and both null
  tests pass.**
- [x] **Genuinely optional stretch scope** (see the plan's own "Files to be touched" note): decide
  whether to also retrofit `PluginEditor.cpp`'s tab row and/or `HeaderComponent.cpp`'s header row to
  use a real `layoutRow()` call for `PresetBrowserComponent`, replacing their current independent
  hand-written `presetBrowserConfig.getWidth()` reads. Not required for this plan to be complete —
  `PresetBrowserComponent` already becoming a real `BaseComponent` (Chapter 1) is the actual ask;
  wiring its two real call sites onto the general mechanism is a nice-to-have, not a checkbox this
  plan is blocked on. **Decided 2026-07-09: skipped.** Both rows mix `BaseComponent` children with
  non-`BaseComponent` ones (tab buttons, header close/minimize buttons), so a real `layoutRow()`
  retrofit isn't a drop-in swap there; stays covered by the existing Known Issues bullet.

---

## 4. Fixed-size starvation & shrink behavior — grilled 2026-07-10

**Inserted 2026-07-09 immediately after Chapters 1–3 shipped; grilled 2026-07-10 — now
implementable.** Outcome in one line: **build both candidate systems** — B (per-axis resizes,
§4.2) then A (authored downscale steps, §4.3) — after the standalone visibility bug fix (§4.1).
Candidate C turned out to **already exist**: `PluginEditor.cpp:79` has called
`setResizeLimits(650, 350, 2600, 1400)` (via `Constants.h:22-25`, 50%–200% of the 1300×700
reference) all along — this chapter's original C bullet just didn't know it. The one genuinely
missing C piece: a *programmatic* `setSize()` bypasses the resize constrainer (vendored
`juce_AudioProcessorEditor.h:164`: "A direct call to setBounds() will bypass any constraint
checks"), so Chapter 6's restored persisted size needs an explicit clamp — that checkbox moved to
Chapter 6. The 50%/200% values themselves stay untouched: the floor is a UX choice, not a
no-starvation guarantee (deriving it from component fixed sizes would couple `Constants.h` to
component internals — and would make A dead code for window-driven resizes).

**Decisions record (2026-07-10 grill, decision tree walked one branch at a time):**

- **Scope**: A and B both implemented, in this chapter; C's remaining clamp → Chapter 6.
- **`resizes` bool**: deleted from all 13 config classes. Two `std::optional<int>` fields
  (`fixedWidth`/`fixedHeight`) become the single source of truth per axis: value = fixed at that
  many px (authored against the 1300×700 reference, per the plan-wide absolute-constants
  principle), `std::nullopt` = that axis flexes. Both set = today's fully-fixed; both `nullopt` =
  fully resizable. The bool was speculative scaffolding for exactly this pass
  (`ViewportHorizontalConfig.h:19` says so verbatim: "ready for the fixed-vs-flexible layout
  pass").
- **`BaseComponent` API**: optional-returning virtuals (`virtual std::optional<int>
  getFixedWidth() const`, same for height; default `std::nullopt`); `isResizable()` becomes a
  derived **non-virtual** convenience (`!getFixedWidth() && !getFixedHeight()`); the memoizing
  `frozenWidth`/`frozenHeight` mechanism is deleted — "fixed but size unspecified" is no longer
  representable (that loophole is what `applyFixedSizeFromConfig()` existed to paper over).
- **Cross-axis rule**: fixed-cross-axis children anchor `flexStart` (top in a row, left in a
  column), replacing `withAlignSelf(center)` — starvation can then only clip the far edge, never
  push a child up into the header zone, so symptom 2's geometric trigger becomes unreachable
  through `layoutRow()`. A per-call alignment parameter is added now (developer's call,
  growth-room over minimal): trailing `juce::FlexItem::AlignSelf fixedChildAlignment =
  juce::FlexItem::AlignSelf::flexStart`, applied only to fixed-cross-axis children (a resizable
  cross axis always stretches; aligning a stretching child is meaningless).
- **`TuningPanelComponent` internal split**: `TuningComponent` anchors at its authored 200×60 at
  the panel top (interim: hand-written `removeFromTop()` reading the config constant, not a
  literal). Endgame once the scale/key-lock component is built: a **column-direction
  `layoutRow()`** of [tuning (fixed) → scale (fixed) → invisible resizable spacer] — both real
  components keep authored sizes, the spacer absorbs surplus height. The spacer is a natural
  future reusable class (`SpacerComponent : BaseComponent`, resizable, paints nothing) — noted in
  Known Issues, not built now.
- **A's trigger**: allotted space (local and compositional — a component starved inside a small
  row of a large window scales correctly; window-size breakpoints can't see that case), recomputed
  statelessly on every layout pass, no hysteresis.
- **A's ladder**: one global authored list in `Constants.h` — `{0.5f, 0.6f, 0.7f, 0.8f, 0.9f,
  1.0f}` — shared by every fixed component (lockstep degradation of starved siblings, zero
  per-component authoring cost). Downscale only: the developer's 1.5/2.0 values are **reserved for
  a future, separate global-zoom list** and deliberately not authored here (auto-upscale under an
  allotted-space rule is circular — flex siblings would shrink to feed fixed ones). A per-config
  ladder override is noted as a future seam, not built.
- **Below the ladder**: clamp at 0.5 and clip at the far edge. Near-unreachable but real: fixed
  siblings eat constant pixels, so flexible remainders shrink faster than the window — at the
  350px floor the overtone area is ≈294/644 ≈ 45.6% of its reference allotment, already below
  0.5. Never auto-hide (disappearing UI reads as a bug — symptom 2's lesson).
- **A's owner**: `layoutRow()` computes the step and applies it (`setTransform` + logical
  bounds); the step-selection math is a small shared `BaseComponent` helper so hand-written
  `resized()` code can starve-protect its own children too (`TuningPanelComponent`'s interim split
  is the first consumer). Rendering route: uniform `AffineTransform::scale(s)` — the component
  keeps its logical authored size; text and child layout scale with it.
- **A×B contract**: the uniform step is chosen by **starved fixed axes only** (flex axes never
  trigger a step — absorbing is their job); a flex axis then gets compensated logical size
  (allotted ÷ s) so the transformed footprint still fills its slot exactly. Honest consequence:
  with B in place, today's UI barely triggers A (the tuning panel's flex height is what used to
  starve) — A is spec'd and tested against synthetic starvation, and protects panel-internal
  fixed children and future rows.
- **`plugin-vision.md` line 114's aspect-ratio-locking fallback**: no interaction — A+B *is* the
  "preferred solution" that note hoped the `resizes` flag system would be; the fallback stays
  unused.

**Original defect diagnosis (kept for context — still the motivating evidence):**

Wiring `layoutRow()`'s first production consumer (Chapter 3) exposed two visual defects the same
day, both reproduced by resizing the standalone build's window height:

1. **Drift (height above spawn): the tuning panel floats to the vertical center of its row.**
   Root cause confirmed: `layoutRow()` gives every non-resizable child `withAlignSelf(center)` on
   the cross axis — the documented default ("centered on the cross axis rather than stretched").
   So this is intentional *at the mechanism level* but unexamined at this call site — the plan
   wrapped `TuningComponent` in `TuningPanelComponent` specifically to protect it from cross-axis
   centering, and the wrapper itself is still subject to it. A counterweight component in the
   bottom half would **not** fix this: the bottom half is inside the panel; it's the whole panel
   being centered within the row.
2. **Disappearance (height below spawn): the tuning panel vanishes and never returns.** Two
   interacting causes, both confirmed in code:
   - When the row's height drops below the panel's fixed 120, FlexBox centering splits the
     overflow both ways — the panel's top edge lands *above* `getContentTop()`.
   - `PanelComponent::updateChildVisibility()` then hides it as "inside the header," and the
     routine (non-force) pass deliberately skips already-hidden children
     (`if (!force && !child->isVisible()) continue;`) — so no later resize ever re-shows it, even
     after the geometry becomes valid again. This second cause is a **latent bug independent of
     `layoutRow()`**: any child that ever transiently lands above the content top is permanently
     swallowed.

**Commit sizing** (per the favor-smaller-commits rule): §4.1 is one commit. §4.2 is realistically
one larger commit — retyping the `BaseComponent` virtuals ripples through every override, config,
and `ConfigFactory` call site atomically; a smaller split doesn't compile. §4.3 splits into two
(ladder + helper + unit tests, then the `layoutRow()` application + screenshot coverage).

### 4.1 The no-fork visibility fix

Independent of everything above — a latent `PanelComponent` bug any caller can trigger, not a
`layoutRow()` design question. It goes first because it also makes §4.2's manual verification
trustworthy: without it, a single transient starvation during a live drag permanently swallows the
panel and masks whether B's geometry is actually correct.

- [x] Fix `PanelComponent::updateChildVisibility()`'s one-way hide: children hidden *by the panel's
  own visibility pass* must be re-evaluated (and re-shown) on later passes when their bounds become
  valid again, without resurrecting children hidden externally (the original reason for the
  `!force && !isVisible()` guard — e.g. inactive tab panels). Likely shape: the panel tracks which
  children it hid itself (a small set), rather than inferring from current visibility.
  **Done 2026-07-10:** added `std::set<juce::Component*> childrenHiddenBySelf` to `PanelComponent`;
  `updateChildVisibility()` now re-evaluates a child whenever it's in that set, regardless of the
  `force` guard, and keeps the set in sync (`erase` on show, `insert` on hide).
- [x] Verify: unit-test the hide→re-show round trip if practical within the existing unit-test
  surface; otherwise a manual check via `launch_standalone_debug.py` (shrink below spawn height,
  grow back — the panel must return) plus the standard screenshot suite (idle states — should be
  visually inert). **Done 2026-07-10:** new `src/Tests/UnitTests/PanelComponentTests.cpp` — two
  cases (self-hidden child round-trips visible→hidden→visible on a routine, non-forced resize;
  externally-hidden child stays hidden through a routine resize). `--filter PanelComponent` green;
  full `unittest` run green apart from the pre-existing, already-documented `Cordic::cos` sign bug
  (see Known Issues below — unrelated, not caused by this change). Screenshot suite 25/25 at 0.00%
  diff. Manual `launch_standalone_debug.py` pass confirmed by the developer: the panel returns once
  height allows it again.

### 4.2 B — per-axis resizes

Fixedness becomes a per-axis property derived from which optional fixed-size fields a config sets.
This is the structurally correct fix for the tuning row: the wrapping panel genuinely wants
fixed-width/flex-height semantics — a flex-height child stretches on the cross axis, so both
symptom 1 (centering drift) and symptom 2 (starvation overflow) vanish at this call site with no
special-casing. Design pattern: the same config-driven contract as before (config carries the
declaration, component forwards it, parent layout consults it), with the config field and the
component virtual sharing one type (`std::optional<int>`) end-to-end so illegal states ("fixed but
no size") are unrepresentable.

- [x] `BaseComponent` API rework:
  - `getFixedWidth()`/`getFixedHeight()` → `virtual std::optional<int> ... const`; default
    implementation returns `std::nullopt` (axis flexes). Delete the `frozenWidth`/`frozenHeight`
    members and the memoizing bodies.
  - `isResizable()` → **non-virtual**, derived:
    `!getFixedWidth().has_value() && !getFixedHeight().has_value()`. Every existing override
    (components forwarding config `resizable`) is deleted — the compiler finds them all once the
    virtual disappears.
  - `applyFixedSizeFromConfig()` → per-axis:
    `setSize(getFixedWidth().value_or(getWidth()), getFixedHeight().value_or(getHeight()))`.
  - Rewrite the header doc comments: the memoizing-default paragraph and
    `applyFixedSizeFromConfig()`'s rationale both describe machinery this step removes (the
    virtual-dispatch warning about base-constructor calls stays true and stays).
  - **Done 2026-07-10.** One nuance beyond the checkbox text: `BaseViewportComponent`/
    `BaseInteractiveSliderComponent` (the two sibling bases outside the `BaseComponent`
    hierarchy) each still declare their own `isResizable()` pure virtual, untouched by this
    rework — so `ViewportHorizontalComponent`/`BoxSliderHorizontalComponent`/
    `BoxSliderVerticalComponent`'s own overrides (which forwarded `config.isResizable()`) needed
    a manual fix, not an automatic one: rewritten to duplicate the one-line derivation locally
    (`!config.getFixedWidth().has_value() && !config.getFixedHeight().has_value()`), matching the
    existing "each duplicates a small amount of bookkeeping" pattern for these two families.
- [x] `layoutRow()` rewrite — per-axis `FlexItem` construction, four cases (row direction shown;
  column direction mirrors width↔height):

  | main axis | cross axis | FlexItem |
  |---|---|---|
  | flex | flex | `withFlex(1,1)` (unchanged) |
  | fixed | flex | `withFlex(0,0).withWidth(w)` — cross axis stretches (FlexBox default) |
  | flex | fixed | `withFlex(1,1).withHeight(h).withAlignSelf(fixedChildAlignment)` |
  | fixed | fixed | `withFlex(0,0).withWidth(w).withHeight(h).withAlignSelf(fixedChildAlignment)` |

  New trailing parameter:
  `juce::FlexItem::AlignSelf fixedChildAlignment = juce::FlexItem::AlignSelf::flexStart`.
  **Done 2026-07-10** — implemented as one per-axis computation (main/cross fixed-or-flex) rather
  than four literal branches; verified against all four table rows in
  `BaseComponentLayoutRowTests.cpp`.
- [x] All 13 configs: delete `bool resizes`/the `resizable` member and add/retype the two
  optionals:
  - Retype existing fields: `TuningConfig` (`int` → `std::optional<int>`, values stay 200/60),
    `PresetBrowserConfig` (same, stays effectively fully fixed), `PanelConfig` (already
    `std::optional<int>` — just loses the bool).
  - The other 10 (`BoxSliderVerticalConfig`, `BoxSliderHorizontalConfig`, `ButtonTextConfig`,
    `ButtonIconConfig`, `ViewportHorizontalConfig`, `TextLabelDraggableConfig`,
    `TextLabelStaticConfig`, `MenuDropdownConfig`, `HeaderConfig`, `MenuItemConfig`): drop the
    bool; add trailing `std::optional<int> fixedWidth = std::nullopt, fixedHeight = std::nullopt`
    so today's `resizes=true` call sites just drop an argument.
  - Bespoke size fields (`HeaderConfig::height`, `MenuItemConfig::rowHeight`, …) are **left
    alone** this pass — candidates for later unification onto `fixedHeight`, noted in Known
    Issues, not churned here.
  - **Done 2026-07-10.** The config classes' own `isResizable()` accessor was deleted entirely
    (not just the field) — the two optionals are the sole source of truth, nothing besides that
    accessor ever consumed it outside component overrides that are also deleted this chapter.
    `TextLabelDraggableConfig`'s `resizes` param sat mid-list (before `sensitivity`, not last) —
    removed from the middle rather than the end, with the two new optionals appended after
    `sensitivity`.
- [x] `ConfigFactory.cpp` audit: every construction updated. Map each current `resizes=false` call
  site onto explicit optionals; `resizes=true` sites drop the argument. Known mappings:
  `TuningConfig` → both set (200/60); `PresetBrowserConfig` → both set; the `TuningPanel`
  `PanelConfig` entry → `fixedWidth=200`, `fixedHeight=std::nullopt` — **this one line is the
  behavior change the whole of B exists for.** **Done 2026-07-10**, all 24 constructions updated
  (verified by full rebuild).
- [x] Component cleanup: `TuningComponent`/`PresetBrowserComponent`/`PanelComponent` forward the
  config optionals from their `getFixedWidth()`/`getFixedHeight()` overrides; `HarmonicEditor`'s
  `isResizable()` override is deleted outright (the all-`nullopt` default already means fully
  resizable). Hand-written config-size reads (`PluginEditor.cpp` tab row, `HeaderComponent.cpp`
  header row, `ScreenshotTestRunner.cpp`'s factory reads) dereference the now-optional getters
  explicitly (`*`/`.value()` — the values are known set at those sites). **Done 2026-07-10** — also
  had to delete the now-illegal `isResizable()` overrides on 7 more `BaseComponent`-hierarchy
  classes that weren't named by this bullet but were mechanically forced by the virtual becoming
  non-virtual (`HeaderComponent`, `TextLabelStaticComponent`, `ButtonIconComponent`,
  `ButtonTextComponent`, `MenuDropdownComponent`, `TextLabelDraggableComponent`,
  `MenuItemComponent`, plus `ScreenshotTestRunner.cpp`'s `FixedSizeHarness`) — none of these ever
  had a real `layoutRow()` consumer, so falling back to the fully-resizable default is behaviorally
  inert. `ConfigFactoryTests.cpp` (not originally in this plan's "Files to be touched" list — a
  gap in the plan, not a scope decision) needed a full rewrite of its 13 non-`StateColorConfig`
  round-trip blocks: each now flips `fixedWidth` between `std::nullopt` and a sentinel `999`
  instead of flipping `isResizable()`, since that accessor no longer exists.
- [x] `TuningPanelComponent::resized()`: replace the 50/50 split with
  `bounds.removeFromTop(<tuning config fixedHeight>)` for `TuningComponent`, remainder reserved
  for the future scale slot (see the decisions record for the eventual three-member column).
  **Done 2026-07-10** — reads `*tuningComponent->getFixedHeight()` (not a `ConfigFactory` lookup),
  since the component itself already forwards the config value.
- [x] Verify: `BaseComponentLayoutRowTests.cpp` rewritten for the new API (the four table cases,
  the alignment parameter, derived `isResizable()`); screenshot suite — the `TuningPanelComponent`
  entry's baseline **changes deliberately** (flex height now stretches to the harness's 240;
  re-approve after visual confirmation), everything else inert; null tests 0.000000 RMS; manual
  `launch_standalone_debug.py` pass — resize through and below spawn height, the tuning panel must
  neither drift nor vanish. **Done 2026-07-10:** full `unittest` run green apart from the
  pre-existing Cordic bug (`BaseComponent::layoutRow` 5/5, `ConfigFactory` 14/14, `PanelComponent`
  2/2); screenshot suite 25/25 — `TuningPanelComponent` re-approved after visual confirmation
  (200 wide × stretched to the full 240 harness height, `TuningComponent` anchored at its fixed 60
  at the top, everything else 0.00% diff); both null tests 0.000000 RMS. **Manual standalone pass
  still outstanding** — needs the developer to run `launch_standalone_debug.py` and confirm live.
- [x] Docs: `docs/conventions.md` — rewrite the `resizes`-flag and `layoutRow()` entries onto the
  per-axis model (including the alignment parameter); `docs/glossary.md` — "per-axis fixedness";
  mirrored human docs for `BaseComponent` and the config family; `docs/structure.md` unaffected
  (no files added/removed by §4.2). **Done 2026-07-10** — no `BaseComponent.md` exists yet (the
  human-doc process hasn't reached it; not created speculatively here), so its own design
  reasoning stays in `conventions.md` only. Updated the 13 config docs' Reference sections, plus
  `PanelComponent.md`/`TuningComponent.md`/`PresetBrowserComponent.md`/
  `ViewportHorizontalComponent.md`/`BoxSliderHorizontalComponent.md`/`StateColorConfig.md`/
  `Components/_module.md` wherever they referenced the old `resizable`/`isResizable()` field.

### 4.3 A — authored downscale scale steps

Graceful degradation for the cases B can't absorb: a component's *fixed* axis starved by its
allotted space (panel-internal fixed children behind hand-written splits; future nested rows; any
fully-fixed child in a shrinking row). A starved fixed component steps down to the largest
authored scale that fits, rendered via a uniform `setTransform` scale so text and internal
proportions shrink coherently. Steps are authored constants — a rendered size is always
`config constant × authored step`, never a live proportion — preserving the plan's
absolute-constants principle in its strongest form.

- [x] `Constants.h`: the authored ladder — e.g.
  `constexpr std::array<float, 6> componentScaleSteps { 0.5f, 0.6f, 0.7f, 0.8f, 0.9f, 1.0f };`
  The doc comment must state: downscale-only; a future user-facing global-zoom feature gets its
  **own separate list** (the 1.5/2.0 values live there, deliberately not here) that would set the
  *base* scale A steps down from. **Done 2026-07-10** — added exactly as specced, plus a doc
  comment covering the auto-upscale-is-circular reasoning.
- [x] Verify `setTransform` semantics against the vendored
  `lib/JUCE/modules/juce_gui_basics/components/juce_Component.h` doc block **before** writing the
  application code (anchor point, bounds-vs-transform interaction, mouse-coordinate handling) —
  per CLAUDE.md's "read the header, don't recall" rule. Record what's found as an implementation
  note here. **Done 2026-07-10 — findings:** `Component::setTransform()`'s doc block
  (`juce_Component.h:606-623`) confirms: the transform "warps" the component's position *relative
  to the component's parent's top-left origin*, and is applied to whatever rectangle `setBounds()`
  holds — i.e. `AffineTransform::scale(s)` (a pure scale about the origin, no translation) maps a
  component's logical `(x, y, w, h)` to an on-screen footprint of `(x·s, y·s, w·s, h·s)`. This
  means both position *and* size scale together, not just size — so to land a scaled child's
  on-screen footprint exactly on a target rect `R` (the slot flexbox/hand-written code intends for
  it), the logical bounds passed to `setBounds()` must be `R` **divided by `s` on all four
  components** (`x/s, y/s, w/s, h/s`), not `R` itself. This is the "logical bounds sized so the
  transformed footprint occupies the layout slot" mechanism the next two checkboxes implement.
  Coordinate-conversion warning also noted (`getLocalPoint`/`getLocalArea` must be used near a
  transformed component, never manual coordinate arithmetic) — not directly exercised by this
  chapter's layout-only code, but relevant if mouse-handling code is ever added inside a scaled
  component.
- [x] Step-selection helper on `BaseComponent` (small, `protected static`, unit-testable): given a
  child's authored fixed size(s) and an allotted rectangle, return the largest ladder step `s`
  such that every **fixed** axis fits (`s × fixed ≤ allotted`); flex axes never constrain the
  choice; clamp at the smallest step when nothing fits (the child then clips at the far edge —
  never auto-hide). **Done 2026-07-10** — `BaseComponent::selectScaleStep(std::optional<int>
  fixedWidth, std::optional<int> fixedHeight, juce::Rectangle<int> allotted)`, iterates
  `Constants::componentScaleSteps` from the largest step down, returns the first step where every
  present fixed axis fits within `allotted`'s corresponding dimension; falls through to the
  smallest step (ladder floor) if none fit. A component with no fixed axis at all trivially always
  returns `1.0f` (nothing to constrain the choice).
- [x] `layoutRow()` applies the step: for a child with `s < 1.0`,
  `setTransform(AffineTransform::scale(s))` + logical bounds sized so the transformed footprint
  occupies the layout slot — fixed axes at their authored constants, flex axes compensated
  (allotted ÷ s). Children back at `s = 1.0` get their transform reset. Stateless: recomputed
  every pass, no hysteresis. **Done 2026-07-10** — one `steps` vector computed alongside the
  existing per-child `FlexItem` construction loop (each fixed axis's requested size multiplied by
  its own child's step *before* handing it to `FlexBox`, so siblings see the correctly-reduced
  footprint, not the unscaled authored size); a second pass after `performLayout()` reads back
  each child's actual assigned bounds (its footprint) and, for any step `< 1.0`, rewrites it to the
  compensated logical bounds described above before calling `setTransform()`. A step `>= 1.0`
  explicitly clears the transform (`AffineTransform()`) every pass, so a child that stops being
  starved recovers automatically with no leftover state.
- [x] Hand-written consumer: `TuningPanelComponent`'s interim split starve-protects
  `TuningComponent` via the same helper when the panel's height drops below the tuning constant.
  **Done 2026-07-10** — `TuningPanelComponent::resized()` now calls `selectScaleStep()` against its
  own `getLocalBounds()` before deciding how to place `tuningComponent`: at `step >= 1.0` it's the
  original `bounds.removeFromTop(*fixedHeight)` (transform explicitly cleared); below that, there's
  no room left over for the future scale/key-lock slot anyway, so `tuningComponent` is given the
  panel's full area at its authored 200×60 logical size, scaled down uniformly.
- [x] Verify: unit tests for the step-selection helper (fits-at-1.0, mid-ladder, below-ladder
  clamp, flex-axis-never-constrains); new screenshot entries rendering a starved slot through a
  real `layoutRow()` pass (`FixedSizeHarness`-style) so a mid-ladder step (e.g. 0.7) has a visual
  baseline; null tests; manual standalone pass. **Done 2026-07-10**, apart from the manual pass:
  6 new `selectScaleStep()` unit tests (commit 1) plus 4 new `layoutRow()`-application tests
  (fits-at-1.0 clears transform, starved-both-axes-fixed scales+compensates position, no-hysteresis
  recovery, starved-partially-fixed flex-axis compensation) — `unittest --filter BaseComponent`
  green. New screenshot entry `TuningComponent::TuningComponent_Starved` (140×100 canvas via
  `FixedSizeHarness`, pins the step at exactly 0.7 since `0.7 × 200 == 140`) — visually confirmed
  (same internal layout as the normal `TuningComponent` baseline, uniformly scaled down,
  anchored top-left) and approved; full suite 26/26 at 0.00% diff. Both null tests 0.000000 RMS.
  **Manual `launch_standalone_debug.py` pass still outstanding** — needs the developer to confirm
  live (today's real UI barely triggers A per the decisions record, so this is mostly a sanity
  check that nothing regressed, not a scenario expected to visibly exercise a scale step).
- [x] Docs: `docs/conventions.md` — new scale-step entry (trigger, ladder location, owner, the A×B
  contract); `docs/glossary.md` — "scale step"/"ladder"; mirrored human docs updated. **Done
  2026-07-10** — added under the `layoutRow()` entry in `conventions.md` (its natural home, since
  the step mechanism only activates through `layoutRow()` or an equivalent hand-written consumer);
  new glossary entry cross-linking "Per-axis fixedness". No `BaseComponent.md`/
  `TuningPanelComponent.md`/`Constants.md` mirrored human docs exist yet (the human-doc process
  hasn't reached any of them) — consistent with §4.2's own precedent, not created speculatively
  here.

---

## 5. Merge `Manager`/`Importer`/`Settings` — Managers own their own file loading

**Reverses a deliberate, documented convention** (`docs/conventions.md`: "A Manager owns and vends;
it never parses a file itself"), established by the immediately-preceding plan
(`docs_old/plans/2026-07-05_component-manager-pattern-consolidation.md`, Chapter 7) specifically to
stop `UserSettingsManager` from "breaking the general rule" `ColorManager`/`GraphicsImporter` already
followed. That split wasn't fixing a concrete bug — `UserSettingsManager` originally had its own
`load()` method with its own `juce::JSON`/file-reading body, and splitting it out was a consistency
move. The developer has since changed their mind on the tradeoff: with a fourth file
(`UserSettingsExporter`, this plan's original Chapter 4) about to join the pair, the number of
distinct files a new setting/colour/font key touches was growing rather than shrinking, and the
`ColorManager::Type` enum's own doc comment (`// remember to add it to .cpp and GraphicsImporter :)`)
is a standing admission that today's split doesn't actually make a new key cheap to add. This chapter
merges each Manager/Importer pair back into one class, and folds `UserSettings.h` directly into
`UserSettingsManager` too, while keeping the one piece of the old split genuinely worth keeping —
the shared JSON-parsing boilerplate — as its own small helper rather than duplicating it per Manager.

This chapter has **no dependency on Chapters 1–3** (the `BaseComponent`/`layoutRow()` work) — it's
placed here, immediately before Chapter 6, specifically because Chapter 6 (persist editor size) was
about to build a brand-new `UserSettingsExporter` from scratch; after this chapter, Chapter 6 instead
extends `UserSettingsManager::save()`, built here.

**Scope**: applies to all three existing Managers (`ColorManager`, `FontManager`,
`UserSettingsManager`) for consistency, per the developer's explicit direction — though `FontManager`
turns out to need no change at all (see below).

- [x] Create `src/Core/FileHandling/JsonFileLoader.h`/`.cpp` — a small stateless static helper, no
  `getInstance()`, no held state, doing only the generic "read → parse → validate it's a JSON object"
  boilerplate that today is near-identically duplicated between `GraphicsImporter::load()`/
  `loadFromString()` and `UserSettingsImporter::load()`:
  ```cpp
  class JsonFileLoader
  {
  public:
      // std::nullopt if the file doesn't exist, is empty, or doesn't parse to a JSON object.
      static std::optional<juce::var> loadObject(const juce::File& file);
      // std::nullopt if jsonText doesn't parse to a JSON object.
      static std::optional<juce::var> parseObject(const juce::String& jsonText);
  };
  ```
  Each Manager's own `load()` calls this, then does its own field-populating logic and its own
  failure logging (log-message wording stays Manager-specific — e.g. `"ColorManager: ..."` vs.
  `"UserSettingsManager: ..."` — so the helper itself doesn't log). **Done 2026-07-12** — implemented
  exactly as specced.
- [x] `ColorManager` — add instance methods `load(const juce::File&)`, `loadFromString(const
  juce::String&)`, `save(const juce::File&)`, absorbing `GraphicsImporter`'s current bodies verbatim
  (the `stringToColourType` map moves into `ColorManager.cpp`), calling `JsonFileLoader::loadObject()`/
  `parseObject()` instead of hand-rolling the file/parse checks. `save()`'s signature normalizes to
  `juce::File` (was `juce::String filePath` on `GraphicsImporter::save()`), matching `load()` — it
  stays an unimplemented stub (`return true`) exactly as today; implementing real skin-saving is not
  in scope here. **Done 2026-07-12** — `load()`/`loadFromString()` share their Graphics/Colours
  parsing body via a small private `applyGraphicsObject(const juce::var&)` helper (not prescribed
  verbatim by this checkbox, but keeps the two entry points from duplicating the colour-map-building
  loop); the `Type` enum's stale "remember to add it to .cpp and GraphicsImporter :)" comment updated
  to point at the constructor + `loadFromString()`'s map instead.
- [x] Delete `src/Core/Importers/GraphicsImporter.h`/`.cpp`. **Done 2026-07-12.**
- [x] `UserSettingsManager` — fold in `UserSettings.h`'s field(s) as private members directly (no
  nested/relocated struct — dissolves into `ColorManager`'s own per-key shape). For today's one field:
  delete `UserSettings settings;` and `getSettings()`; add `int oversamplingFactor = 1;` plus
  `getOversamplingFactor() const`/`setOversamplingFactor(int)`. Add an instance method
  `load(const juce::File&)` absorbing `UserSettingsImporter::load()`'s body (via `JsonFileLoader`),
  and a new `save(const juce::File&) const` — the first real save-to-disk mechanism for user
  settings, writing every field out as JSON (`juce::DynamicObject` → `JSON::toString()` → file write).
  No existing precedent to follow (`GraphicsImporter::save()` was, and remains, an unimplemented
  stub) — this is genuinely new infrastructure, now built once on the Manager rather than as a
  separate Exporter class. **Done 2026-07-12** — `save()` builds a `juce::DynamicObject`, sets
  `oversamplingFactor` on it, and writes `JSON::toString()` via `file.replaceWithText()`.
- [x] Delete `src/Core/Importers/UserSettingsImporter.h`/`.cpp` and `src/Core/Settings/UserSettings.h`.
  **Done 2026-07-12.**
- [x] Delete the now-empty `src/Core/Importers/` and `src/Core/Settings/` folders. **Done
  2026-07-12** — both folders were empty once their last file was `git rm`'d, so no extra step was
  needed.
- [x] `FontManager` — confirm no change needed: it already loads its own data (`loadFonts()`, reading
  embedded `BinaryData` typefaces, not an external user file) directly on the Manager, with no
  separate Importer to begin with. Already matches this chapter's target shape. **Confirmed
  2026-07-12** — untouched.
- [x] Update call sites:
  - `src/PluginEditor.h`/`.cpp` — `GraphicsImporter::loadFromString(...)` →
    `ColorManager::getInstance().loadFromString(...)`; drop the `#include "Core/Importers/GraphicsImporter.h"`.
  - `src/Tests/ScreenshotTestRunner.cpp` — same include/call-site swap.
  - `src/Tests/NullTestRunner.cpp` — `UserSettingsImporter::load(testCase.settings)` →
    `UserSettingsManager::getInstance().load(testCase.settings)`; drop the
    `#include "Core/Importers/UserSettingsImporter.h"`.
  - `src/Tests/UnitTests/UserSettingsManagerTests.cpp` — same call-site swap; both
    `getSettings().oversamplingFactor` reads become `getOversamplingFactor()`; drop the Importer
    include.
  **Done 2026-07-12** — all four updated; verified via grep that no `GraphicsImporter`/
  `UserSettingsImporter`/`Core/Settings/UserSettings.h`/`getSettings()` references remain anywhere
  under `src/`. `PluginEditor.h`'s dropped include isn't replaced with a direct `ColorManager.h`
  include — `ColorManager::getInstance()` already compiled there before this chapter via the existing
  transitive chain (`PluginEditor.h` → `PanelComponent.h` → `Core/Managers/ColorManager.h`), matching
  that file's own pre-existing reliance on the same chain one line above.
- [x] `docs/conventions.md` — rewrite "A Manager owns and vends; it never parses a file itself" to the
  opposite: a Manager owns, vends, **and** loads/saves its own file format, optionally via the shared
  `Core/FileHandling/JsonFileLoader` helper for the generic parse-boilerplate. Note this as the
  current rule for any *future* file-backed Manager too (superseding the "e.g. a future `IconManager`"
  framing the old rule used, if that example is still present). **Done 2026-07-12.**
- [x] `docs/structure.md` — reflect `src/Core/FileHandling/` (new) and the removal of
  `src/Core/Importers/`/`src/Core/Settings/`. **Done 2026-07-12** — also fixed two stray
  `UserSettingsImporter` mentions elsewhere in the file (the `UserSettingsManager` bullet's own
  description, and the `tests/settings/` fixture-folder comment).
- [x] Verify: rebuild, `Addictive_Tests.exe unittest --filter "ColorManager"` and `--filter
  "UserSettingsManager"` pass; `python scripts/run_screenshot_tests.py --details` (should be visually
  inert — purely structural); `python scripts/run_null_tests.py tests/audio/overtone_tests.json
  --details` (exercises `UserSettingsManager::load()` through `NullTestRunner.cpp`). **Done
  2026-07-12** — full rebuild clean; screenshot suite 26/26 at 0.00% diff; both null tests 0.000000
  RMS diff; `--filter "ColorManager"` and `--filter "UserSettingsManager"` both green.

---

## 6. Persist the editor's last window size in `UserSettingsManager`

Confirmed wanted during grilling, added early specifically because of the design principle it
demands (see "What changed during grilling" above): every `resizable = false` component's fixed
size must be an absolute pixel constant, never derived from the window's current actual size at
construction — otherwise this feature would silently reintroduce the exact bug Chapters 1–3 fix, just
triggered by reopening at a remembered size instead of a live drag. Chapter 1's config-field design
already satisfies this; this chapter doesn't need to re-derive it, only avoid violating it.

Real scope, discovered during the first grilling pass: `UserSettingsManager` currently has **zero**
production call sites — `PluginEditor.cpp` never references it; only the test harness
(`NullTestRunner.cpp`) does. This chapter is therefore the first real wiring of user settings into
actual plugin startup, not just two new fields. Chapter 5 already built `UserSettingsManager::load()`/
`save()` as general mechanisms — this chapter only adds the two new fields and calls them.

- [x] `UserSettingsManager` — add `editorWidth`/`editorHeight` (int) private fields, defaulting to
  `Constants::width`/`Constants::height`, plus `getEditorWidth()`/`setEditorWidth(int)`/
  `getEditorHeight()`/`setEditorHeight(int)`, matching the per-field getter/setter shape Chapter 5
  established. **Done 2026-07-12** — `load()`/`save()` extended to read/write both fields
  alongside `oversamplingFactor`.
- [x] Wire `UserSettingsManager::getInstance().load(file)` into `AddictiveAudioProcessorEditor`'s real
  constructor, reading from the real user-facing settings file path (exact path — e.g.
  `juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Addictive/settings.json")`
  — decided during implementation). `setSize()` uses the loaded `getEditorWidth()`/`getEditorHeight()`
  instead of always `Constants::width`/`Constants::height`. **Done 2026-07-12** — path decided as
  `juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Addictive").getChildFile("settings.json")`
  (`%APPDATA%\Addictive\settings.json` on Windows) rather than the plan's own Documents-based
  example — the vendored `juce_File.h` doc comment for `userApplicationDataDirectory` explicitly
  names it as where apps should store persistent settings; recorded as a new
  `docs/conventions.md` entry since this is the first real file-persistence call site in the
  codebase and future file-backed Managers should resolve their path the same way. Centralized in
  a new private static `AddictiveAudioProcessorEditor::getSettingsFile()`, shared by the
  constructor's `load()` and `resized()`'s `save()`. `UserSettingsManager::save()` also creates its
  parent folder if missing (`file.getParentDirectory().createDirectory()`) — needed because
  `juce::File::replaceWithText()` doesn't create missing parent directories itself, discovered
  while implementing this checkbox (a fresh install has no `Addictive/` folder under
  `%APPDATA%` yet).
- [x] Clamp the restored size before applying it (added 2026-07-10, out of Chapter 4's grill — this
  was candidate C's only genuinely missing piece): a programmatic `setSize()` **bypasses** the
  resize constrainer (vendored `juce_AudioProcessorEditor.h:164` — only user drags are
  constrained), so a hand-edited/corrupted `settings.json`, or a size saved on a larger monitor,
  would otherwise open the editor outside `Constants::minWidth/minHeight`–`maxWidth/maxHeight`.
  Clamp explicitly against those constants (or route through `setBoundsConstrained()`). **Done
  2026-07-12** — explicit `juce::jlimit(min, max, value)` per axis (this codebase's established
  clamping idiom throughout — `HarmonicEditor.cpp`, the `BoxSlider*` family, etc. — rather than
  `setBoundsConstrained()`, which operates on a full `Rectangle<int>` including position and would
  have added position-handling complexity this editor doesn't otherwise need).
- [x] Add a save hook — `AddictiveAudioProcessorEditor::resized()` calls
  `UserSettingsManager::getInstance().save(file)` with the editor's current size stored first via the
  setters above. **Decide during implementation**: JUCE's `resized()` fires continuously during a live
  drag (no clean "resize gesture ended" callback exists) — saving on every single `resized()` call
  means writing the settings file repeatedly mid-drag, which is probably fine performance-wise for a
  small JSON file but is a real design choice to make explicitly, not silently default into. **Done
  2026-07-12 — decided: save on every `resized()` call**, unconditionally, no debounce. Rationale
  (in a code comment at the call site): `settings.json` is tiny, and never losing the latest size
  even if the host/app is killed mid-drag was judged worth the repeated small writes. Flagged there
  for revisiting with a debounce if this turns out to be a real cost in practice.
- [x] Verify via a manual check (launch the plugin via `python scripts/launch_standalone_debug.py`,
  resize, close, reopen, confirm the size persisted) — this is real end-to-end I/O behavior a
  screenshot/unit test won't naturally exercise; a null-test/unit-test covering the save/load
  round-trip is also worth adding alongside the manual check, matching `UserSettingsManagerTests.cpp`'s
  existing shape. **Unit test done 2026-07-12** — new `UserSettingsManagerTests.cpp` case
  ("save() then load() round-trips every field, including editor size") round-trips
  `oversamplingFactor`/`editorWidth`/`editorHeight` through a real `save()` + `load()`; green,
  alongside the two pre-existing cases. Full rebuild clean (pre-existing float→int warnings only,
  unrelated to this chapter); screenshot suite 26/26 at 0.00% diff (`AddictiveAudioProcessorEditor`
  itself has no screenshot/null-test coverage — neither harness constructs it — so this chapter's
  actual editor-construction/resize wiring is inert to both suites, expected). **Manual
  `launch_standalone_debug.py` pass still outstanding** — needs the developer to resize, close,
  reopen, and confirm the size persisted; this is the only check that exercises the real
  `%APPDATA%\Addictive\settings.json` path end-to-end.

---

## 7. Documentation touch-ups

Small, low-risk doc edits that fall out of the decisions above — grouped into their own chapter
since none of them depend on Chapters 1–6 landing first, and none warrant their own commit-sized
chapter individually.

- [x] `docs/overviews/2026-07-04_future-architecture-snapshot.md` — add one line recording per-child
  `layoutRow()` weighting as a future option, per the developer's explicit request that this live in
  a longer-term document rather than this plan's own Known Issues section. **Done 2026-07-12.**
- [x] `docs/overviews/2026-07-04_future-architecture-snapshot.md` — also record the accumulating
  per-instance-optional `PanelConfig` field pattern (§8.3: `fixedWidth`/`fixedHeight` apply to 1 of 7
  panel instances; `floating`, `minimizeToBottom`, and the modulation-arc overlay's "questionable
  fit" `resizable` are heading the same way) as a watch-item, per the developer's annotation asking
  for it in a longer-term document. **Done 2026-07-12** — both new bullets appended to the end of
  §5, with a short provenance note distinguishing them from that section's original 2026-07-04
  grilling session (§5's own title names that session specifically) since the developer asked for
  these two to live here despite coming from this plan's later grilling instead.
- [x] `docs/conventions.md` — once Chapters 1–3 land, update `layoutRow()`'s entry (written during
  the just-closed plan entirely in the abstract, proven only against synthetic test children) to
  reference its first real production consumer. **Already done** — this fell out of §4.2's own
  "Docs" checkbox (2026-07-10), which rewrote the whole `layoutRow()` entry onto the per-axis model
  and already added a "First production consumer: `OvertoneComponent`'s `[tuningPanel,
  harmonicEditor]` row" bullet in the same pass. Verified current and accurate — no further edit
  needed.

---

## Known issues / what's next

- **The full `unittest` run (no `--filter`) is permanently red**: the known, pre-existing
  `Cordic::cos()` sign bug (14 failures; `Cordic` is unused production-side — see the 2026-07-08
  overtone-engine plan, Chapter 1) means "run all unit tests" can't serve as a green/red
  verification signal. Until Cordic is fixed or its suite is excluded, per-suite `--filter` runs are
  the reliable check — noticed 2026-07-09 while verifying Chapter 1.
- **`floating`/`minimizeToBottom`/detach panel behavior** — the other half of `plugin-vision.md` §16
  priority 5, deliberately out of scope for this plan (see "What changed during grilling"). Has a
  confirmed concrete bug already identified: `PanelComponent::minimize()` always anchors to the header
  and shrinks height — wrong for `ModulationPanel`. `TODO.txt` line 15 names this precisely —
  *"minimizeToBottom on panelComponent (true for modulationPanel)"*, a boolean flag, not a general
  direction enum — cite that primary-source wording directly rather than
  `future-architecture-snapshot.md`'s own "`minimizeDirection`" paraphrase when this becomes a future
  plan's leading item.
- **The `Units/` composition-vs-inheritance question remains open**, exactly as flagged in
  `docs/overviews/2026-07-04_future-architecture-snapshot.md` (line ~1539) before this plan started —
  this plan's narrow `BaseComponent` migration for `TuningComponent`/`PresetBrowserComponent` doesn't
  touch or resolve it, only gives both components the shared `isResizable()`/fixed-size contract.
- **Per-child weighting for `layoutRow()`** — recorded in
  `docs/overviews/2026-07-04_future-architecture-snapshot.md` (Chapter 7 of this plan), not repeated
  here, per the developer's own request. Relevant once a waveform viewer is built alongside
  `HarmonicEditor` in `OvertoneComponent`'s row.
- **`layoutRow()`'s `docs/conventions.md` entry still describes a mechanism proven only against
  synthetic test children.** Update it once this plan's real consumers land, since "no production
  consumer yet" will no longer be true.
- **`PresetBrowserComponent`'s two real call sites (`PluginEditor.cpp`'s tab row,
  `HeaderComponent.cpp`'s header row)** may or may not get retrofitted onto a real `layoutRow()` call
  during Chapter 3 (see that chapter's own "genuinely optional stretch scope" note) — if not done
  here, worth revisiting once resizing behavior across the whole top-level header row is looked at
  again.
- **`TuningComponent`'s parameters aren't fully wired to a real overtone engine yet** (`TODO.txt` line
  17: *"attach tuningComponent parameters to the actual overtoneEngine"*) — a separate, already-known,
  pure DSP/parameter-wiring gap on the same class Chapter 1 migrates. Not layout, not touched by this
  plan, just worth knowing before poking around inside `TuningComponent`. (Since designed — not
  implemented — in its own reference document,
  `docs/plans/2026-07-08_overtone-engine-performance-and-pitch-modulation.md`.)
- **`ScreenshotTestRunner` can't directly assert fixed-size behavior** (from §8.3, incorporated per
  the developer's annotation there): `renderEntry()` force-`setSize()`s every registered entry
  regardless of `isResizable()`, so Chapter 3's coverage is indirect (render inside oversized bounds,
  rely on the visual diff). A future testing-infrastructure step should make the runner
  `isResizable()`-aware — e.g. render fixed-size entries inside larger bounds through a real
  `layoutRow()` pass so mis-sizing fails as a direct assertion, not just a pixel diff. Together with
  the untested-nesting gap (next bullet), these are the two biggest current blind spots in the
  screenshot harness.
- **Bespoke config size fields (`HeaderConfig::height`, `MenuItemConfig::rowHeight`) overlap
  conceptually with §4.2's per-axis `fixedHeight`** but were deliberately left untouched in that
  pass — candidates for unification onto the optional fixed fields whenever those components'
  layout is next worked on.
- **`SpacerComponent`** — an invisible, fully-resizable `BaseComponent` used as layout slack —
  becomes worth building as a small reusable class the moment `TuningPanelComponent`'s internal
  column converts to `layoutRow()` (tuning fixed → scale fixed → spacer), per Chapter 4's
  decisions record. Any future "fixed children + slack" column wants the same thing.
- **`layoutRow()` nesting is unproven, and the wrap-in-a-`PanelComponent` pattern deserves its own
  grill session before it's repeated** (from §8.2/§8.3, incorporated per the developer's annotations
  there). Nothing exercises "a `layoutRow()`'d row whose own child is itself `layoutRow()`'d" — likely
  works mechanically (a wrapping panel is just another `BaseComponent*`, and FlexBox itself nests
  fine), but the untested seams are: a nested child whose own fixed size exceeds the space its parent
  row allots it (clip? overflow? undefined today), and `PanelComponent`'s "call the base `resized()`
  last" convention interacting with a nested `layoutRow()` call inside the derived `resized()`.
  Future cases that will plausibly need nesting are already named in the vision doc (oscillator lanes
  — each a row — stacked inside a scrolling column; modulator cards composing internal sub-rows).
  Once a second wrapper of the `TuningPanelComponent` shape appears, grill whether `layoutRow()`
  should learn "opaque row member with internal layout" as a first-class concept instead of spawning
  a new panel subclass per case.

---

## 8. Macro considerations — where this plan leaves the UI architecture, and what still needs deciding

**Not an implementation chapter — no checkboxes below.** This is a research pass requested
2026-07-07, answering a fixed set of architectural questions before more UI surface area gets built
on top of Chapters 1–7. Sources consulted: `docs/plugin-vision.md` (full), `docs/conventions.md`
(full), `docs/glossary.md` (full), `TODO.txt` (full), `docs/overviews/2026-07-04_future-architecture-snapshot.md`
§§2, 3, 5 and the Patcher (§1.5)/modulation-display (§1.8) component inventories, the current
`BaseComponent.h`/`PanelComponent.h` source, and the pinned `lib/JUCE` (JUCE 8) submodule directly —
confirmed by grep, not recalled from training memory, which parts of JUCE 8 the project already
uses (`FlexBox`, nothing else) versus what's available but unused (`WebBrowserComponent`/
`WebSliderRelay` family, `ComponentAnimator`, `AccessibilityHandler`, `juce_opengl`, `Grid`).

### 8.1 Does this plan fully implement `resizes`? If not, what state does it leave it in?

**No — this plan gives `resizes` exactly one real production consumer, not a rollout.** Before this
plan, `isResizable()`/`layoutRow()` existed only as a mechanism proven against synthetic test
children (`BaseComponentLayoutRowTests.cpp`) with zero production call sites — a documented Known
Issue of the just-closed consolidation plan. After this plan, exactly one row
(`TuningPanelComponent` + `HarmonicEditor` inside `OvertoneComponent`) is real, wired, and
screenshot-tested. Everything else that currently exists (`PluginEditor.cpp`'s top-level
header/tab-content/modulator-panel stack, `HeaderComponent`'s internal button layout, the tab row
and header row's independent `presetBrowserConfig.getWidth()` reads) still uses hand-written
fraction/fixed-width math, not `layoutRow()` — Chapter 3's own "genuinely optional stretch scope"
note is explicit that retrofitting even the two easiest, already-identified `PresetBrowserComponent`
call sites is not required for this plan to be complete.

More importantly, **`layoutRow()` only solves one of at least five distinct positioning problems the
vision doc's UI actually needs**, and this plan doesn't claim to touch the other four:

| Positioning need | Where it's needed | Mechanism today |
|---|---|---|
| 1D row/column, mixed fixed+resizable siblings | `OvertoneComponent`'s tuning/harmonic-editor row (this plan); the app's own outer header/content/modulator-panel stack | `layoutRow()` — built, one real consumer after this plan |
| 2D grid | Mixer Matrix (§2, rows=oscillators × columns=buses), Mod Matrix (§6.4) | **None.** `juce::Grid` exists in the pinned JUCE 8 and is entirely unused in `src/` today. |
| Freeform pan/zoom canvas | Effects Patcher (§6.3) — nodes at arbitrary positions, cables between them | **None.** Confirmed in the architecture snapshot: JUCE's own `AudioPluginHost` reference (`GraphEditorPanel.h`) doesn't even have pan/zoom; the "always keyboard-targetable regardless of zoom" requirement is called out as genuinely new work with no existing primitive. |
| Reorderable, horizontally-scrolling strip | Modulator panel (§6.5) — drag-to-reorder cards, horizontal scroll when full | **None.** `ViewportHorizontalComponent` remaps 1D scroll but has no reorder/drag-drop logic. |
| Floating/draggable/detachable window | Panel `floating`/detach (the *other* half of vision §16 priority 5, explicitly out of scope here) | **None** — see §8.6 below. |

So the honest state after this plan: `resizes` is proven correct, has a real (if singular) production
example, and the *pattern* for wiring a new row onto it is now demonstrated end-to-end (config field →
`isResizable()` override → `layoutRow()` call → screenshot coverage) for anyone extending it later.
But four of the five layout paradigms the vision doc's own component inventory requires have no
building block yet, and nothing about this plan starts them. This is consistent with — not a
shortfall of — vision §16 priority 5's own framing ("do while component count is still low"): the
intent was always to prove the mechanism early and cheaply, not to finish the whole layout system in
one pass.

### 8.2 Expected workflow from a designer/programmer perspective — benefits and limitations

**Today's actual workflow is code-and-recompile, not visual layout.** A programmer adding a row picks
`resizable = true`/`false` per child in that child's config constructor call
(`ConfigFactory.cpp`), authors any fixed child's exact pixel size as an absolute constant (a config
field, per Chapter 1's new pattern, or the default "whatever size I set myself at construction"
memoization), and writes one `layoutRow({...}, bounds)` call in the parent's `resized()`. There is no
visual editor anywhere in this codebase — every layout decision is a C++ value, compiled in.

This matters for who this project's "designer" role actually is. Per `plugin-vision.md` §9, the skin
system's stated ambition is to expose "the **full** config surface — not just colors, but all config
fields (sizes, padding, fonts, layout flags, icon sets)" through both a skin JSON file and the live
command window — meaning `resizable`/fixed-size fields are *conceptually* headed toward being
skin/command-editable too, at which point a non-recompiling "designer" pass over layout becomes
possible. That surface isn't built yet (§10's command system is still `plugin-vision.md`-stage), so
today, "designer" and "programmer" are the same person doing the same recompile-to-see-it loop for
every layout tweak — worth naming plainly since it shapes how much this system currently buys a
one-person team versus a hypothetical team with a dedicated UI person.

**Benefits:**
- Small, uniform surface (`isResizable()` + `layoutRow()`) that composes with the project's existing
  "single owning collection"/base-class philosophy — a new `BaseComponent` descendant participates in
  a row automatically, no bespoke per-pair layout code.
- "A base class exposes a query; it doesn't act on its own" (already a settled convention) keeps
  exactly one source of truth for a component's bounds — its parent's `resized()` — avoiding the
  classic JUCE failure mode of a child fighting its parent over its own size.
- Built on `juce::FlexBox` rather than hand-rolled distribution math, inheriting FlexBox's
  correctness for edge cases (empty row, all-fixed, all-resizable) essentially for free.
- Provably correct independent of any real UI (`BaseComponentLayoutRowTests.cpp` predates any
  production consumer) — decouples "does the algorithm work" from "does this specific panel look
  right," a good separation for a solo developer without a design team to eyeball every change.

**Limitations** (beyond the five-paradigm gap in §8.1):
- **No per-child weighting** — every resizable sibling gets an equal split, no proportional-share
  field yet (already a named Known Issue, deferred to the architecture snapshot per the developer's
  own request).
- **`layoutRow()` only accepts `BaseComponent*` children** — `BaseInteractiveSliderComponent`/
  `BaseViewportComponent` descendants (sliders, viewports) can't sit directly in a row; they'd need
  the same wrapping-panel trick this plan already uses for `TuningComponent` (see §8.3).
- **No fractional/percentage-based fixed sizing.** (IMPORTANT!!!) A fixed child's size is an absolute pixel constant
  "authored against the 1300×700 default (100%) reference" — a deliberate, well-reasoned
  anti-scaling-bug decision (see "What changed during grilling" above), but it means a
  `resizable=false` component shrinks *relative to* the rest of the UI as the window grows well past
  1300×700, and stays literally oversized relative to everything else well below it — no
  clamp-to-a-fraction-of-parent escape valve exists. Untested at extreme aspect ratios (screenshot
  tests render at fixed declared sizes, not across the actual free-resize range).
- **Nesting is unproven.** *(Developer's question here — future cases? what bugs? — answered in the
  Known Issues bullet this got incorporated into, 2026-07-09.)* `TuningPanelComponent` (Chapter 2) is a row member 
  that does its *own* hand-written internal top/bottom split rather than a nested `layoutRow()` call — so even
  this plan doesn't exercise "a `layoutRow()`'d row whose own child is itself `layoutRow()`'d." Likely works
  mechanically (a wrapping panel is just another `BaseComponent*`), but nobody has built that case yet.

### 8.3 Are there parts of the plan that make implementation in the current codebase awkward?

- **The `TuningPanelComponent` wrapper is a workaround, not a clean fit.** *(Marked as a future grill
  session in Known Issues, 2026-07-09.)* `layoutRow()` has no
  concept of "let this child keep an internal split while still being one opaque row member" — so
  the plan has to invent an entirely new `PanelComponent` subclass, a new `PanelConfig` fixed-size
  field pair, a new `ConfigFactory` entry, and a new screenshot-test entry, purely to give
  `TuningComponent` a stable identity inside one row. Every future component needing "fixed internal
  sub-layout + row participation" will repeat this same wrap-in-a-`PanelComponent` pattern — not
  wrong, but a signal that `layoutRow()` composes only by spawning new panel subclasses, not by
  nesting.
- **`PanelConfig` picks up fields most of its instances don't use.** The new `fixedWidth`/
  `fixedHeight` optional fields (Chapter 2) apply to 1 of the 7 panel instances that will exist after
  this plan; the other 6 pass `std::nullopt`. Consistent with existing precedent (`resizable` itself
  already ships on every config, and configs deliberately accept per-config duplication over a shared
  base per `conventions.md`), but it's an accumulating pattern — `floating`, `minimizeDirection`, and
  the modulation-arc overlay's own already-flagged "questionable fit" `resizable` field (architecture
  snapshot §1.8) are all heading toward the same shape. Worth watching, not blocking. *(Now a
  Chapter 7 checkbox — gets recorded in the architecture snapshot alongside the weighting note,
  2026-07-09.)*
- **The screenshot harness can't directly assert fixed-size behavior.** (this together with no test of nested components is a big limitation currently, take note) `ScreenshotTestRunner`
  force-`setSize()`s every registered entry regardless of `isResizable()` (confirmed this session).
  Chapter 3 works around this by rendering `TuningPanelComponent` inside bounds larger than its fixed
  size, so a mis-sizing bug would show up as a visual diff — an indirect proof, not a direct
  assertion the way `BaseComponentLayoutRowTests.cpp` already is. A more direct test would need
  `ScreenshotTestRunner` itself to grow `isResizable()`-aware rendering — a real testing-infrastructure
  gap this plan runs into, not one it fixes. *(Added to Known Issues, 2026-07-09.)*
- **Chapter 5 is scope-adjacent, not scope-related.** The Manager/Importer merge is architecturally
  unrelated to resizing — it's in this plan purely because it blocks Chapter 6's persistence feature.
  Bundling a moderately large, unrelated refactor (reverting a convention the immediately-preceding
  plan had just established) into a plan named and vision-justified around `resizes` is a real
  scope-cohesion cost: anyone (including a future context-reset session) resuming this plan cold has
  to hold two largely independent stories in mind at once. (the former plan is largely irrelevant, unless documentation still specifies the old system and needs updating, in which case they will get access to docs_old)

### 8.4 The macro question — is JUCE-hand-rolled the right long-term UI foundation, or should this change while it's still cheap to?

**This is the question worth the most weight, and the honest answer is: worth a dedicated prototype
before the component count grows much further — not decidable from documentation alone, and not
decided here.**

The current approach is a large, ongoing bespoke investment: every widget ships with its own paired
Config class, `ConfigFactory` entry, key enum, and (per this plan's own precedent) its own screenshot
test — essentially hand-building a small design-system layer on top of raw JUCE to get
live-restylable, skinnable UI that JUCE doesn't hand you natively. `plugin-vision.md`'s own component
inventory (`future-architecture-snapshot.md` §1) names roughly 70 more component types across the
patcher, mod matrix, modulator cards, and built-in keyboard alone. That's 70 more instances of this
same per-widget overhead under the current architecture, mitigated but not eliminated by
`scripts/new_file.py`'s scaffolding.

**Three alternatives, weighed against what's actually confirmed present in the pinned JUCE 8:**

1. **JUCE 8's own WebView-based UI** (`juce_gui_extra/misc/juce_WebBrowserComponent.h`,
   `juce_WebControlRelays.h` — confirmed present and real, not speculative: `WebBrowserComponent`
   plus `WebSliderRelay`/`WebToggleButtonRelay`/`WebComboBoxRelay` bind ordinary JS-side controls
   directly to `AudioProcessorParameter`s). This is JUCE's own official answer to "I want HTML/CSS/JS
   UI with real parameter automation," not a hack or a fork.
   - **In favor:** CSS Grid/Flexbox and the JS component ecosystem (React/Vue/Svelte, D3 or
     Konva/Fabric.js for canvas-and-cables) already solve most of what §1's component inventory needs
     from scratch today — responsive layout, theming via CSS variables (literally what §9's skin
     system wants), drag-and-drop, animation, and accessibility via standard ARIA/keyboard-nav
     conventions, all mature and battle-tested rather than hand-painted per widget. It would also put
     the *by far* largest part of this project (UI — plugin-vision's own framing is "UX, not DSP" is
     the differentiator) in the developer's strongest language (JavaScript, ahead of C++ per the
     developer's own stated background), while C++ narrows to what it's actually needed for: DSP,
     JUCE's `AudioProcessor` plumbing, the parameter registry.
   - **Against:** Windows WebView requires explicit opt-in (`JUCE_USE_WIN_WEBVIEW2` +
     `NEEDS_WEBVIEW2` CMake option) and the WebView2 runtime as a real deployment dependency — not
     guaranteed present on every host machine, a new category of build/deployment risk for a
     project whose CMake/build-system experience is still developing. It is also a full UI rewrite,
     not an incremental migration — none of `BaseComponent`/`layoutRow()`/the Config system (including
     this entire plan) would carry forward conceptually. And critically, the parameter-relay classes
     cleanly cover *ordinary* controls (sliders, toggles, combo boxes) but not this plugin's actually
     hardest UI problems — the patcher canvas, drag-and-drop modulation assignment, floating panels,
     and the live modulation-arc overlay all need a custom native↔JS bridge either way (JUCE does
     expose `NativeFunction`/event-emit hooks for this), so web UI mainly de-risks the *volume* of
     ordinary-widget work, not the hardest handful of systems. Live, high-frequency visual feedback
     (a control-rate modulation indicator dot, an analyzer display) crossing a native↔JS boundary
     smoothly is also an unproven performance question in this project specifically.
2. **Lean further into stock JUCE** (drop the bespoke Config/Manager layer in favor of JUCE's own
   `LookAndFeel` for live-restylable theming, and `juce::Grid` — confirmed present, unused today —
   for the 2D-layout gap `layoutRow()` doesn't cover).
   - **In favor:** smaller, more idiomatic C++ codebase; no bespoke per-widget test/config scaffolding
     to maintain; `Grid` is a direct, already-available answer to the mixer-matrix/mod-matrix gap
     without inventing new machinery. Worth being honest that `LookAndFeel` is JUCE's *own* intended
     mechanism for exactly the "edit style, restyle live" goal §9 wants from the custom Config system
     — the existing architecture isn't filling a gap JUCE has no answer for, it's trading JUCE's own
     idiom for a more explicit, strongly-typed, per-field alternative that happens to fit this
     developer's own conventions (`docs/conventions.md`'s elaborate config rule set) well.
   - **Against:** loses the value that config rule set already provides today (the strict, spelled-out
     key-naming/field conventions this project has invested real effort establishing) — this is a
     workflow-fit tradeoff, not a strictly-better option.
3. **A different framework entirely** (dropping JUCE). **Not recommended.** JUCE's audio/plugin-format
   side — `AudioProcessorValueTreeState`, `ParameterRegistry`, the VST3 SDK integration, the
   null-testing binary — is working and unchallenged by anything found in this research pass; only the
   UI layer is where the bespoke-infrastructure cost is visible. A full framework swap would throw
   away that working, unrelated investment for no identified benefit.

**Recommendation**: this deserves its own short, time-boxed prototype — not a documentation-only
decision — built against one genuinely hard case (the patcher canvas, or the modulation-arc overlay)
before that work starts, while the component count is still low enough that a pivot stays cheap
(the same "still low" window vision §16 priority 5 already named for `resizes` applies here with even
more force, since UI-framework choice is far more expensive to reverse later than a layout mechanism
is). Not something to decide inside this plan. (pick up basic patcher as a first step demo of the interface on it's own page, a single entry called "effect" (with 4 macro parameters on the patcher window itself & a small section with either an icon or analyzer, not sure yet.), inputs & outputs, cables, zoom ability, keyboard targeting)

### 8.5 Does the current UI design introduce long-term issues? Is it performant? Flexible enough?

**Performance — untested, and the future workload looks materially different from today's.** Every
component in this codebase renders via immediate-mode `juce::Graphics::paint()`, full software
rendering — confirmed by search: zero use of `setBufferedToImage()`, `juce::OpenGLContext`
(`juce_opengl` module is present in the pinned JUCE 8 but linked by nothing), or `ComponentAnimator`
anywhere in `src/`. For today's component count (a handful of panels/buttons/sliders) this is a
complete non-issue. The vision doc's eventual UI is a different order of workload: up to 8 oscillator
lanes, 32 modulator cards, 64 effect nodes on a patcher canvas recomputing bezier cable paths on
every drag frame, per-parameter modulation arcs on potentially dozens of simultaneously-visible
controls each wanting a live control-rate indicator, and timer-driven analyzer displays. Nothing in
this plan or the architecture snapshot has measured this — it's an open risk to check (via
`setBufferedToImage()` on static regions and/or `OpenGLContext`, both already available in the
pinned JUCE, neither adopted) before the patcher/mod-matrix/modulation-arc work begins in earnest,
not a confirmed problem today. `layoutRow()`/`FlexBox` itself is pure layout math and not a
performance concern on its own.

**Flexibility** — see §8.1's five-paradigm table: `layoutRow()` covers one of at least five distinct
positioning needs the vision doc's own component inventory requires. The Config/Manager/Factory
system underneath it (not `layoutRow()` specifically) has scaled cleanly to every *ordinary* widget
built so far — the open flexibility question is entirely about the exotic, non-panel-shaped UIs
(patcher, matrices) that don't resemble "a panel with some children" at all, and none of those have
a designed mechanism yet.

**A concrete cross-cutting gap worth flagging on its own**: the modulation-arc overlay
(`future-architecture-snapshot.md` §1.8) is explicitly specified as a shared mixin, not a standalone
component, because it must paint on top of *any* host control regardless of which `BaseComponent`
family that control belongs to. That's architecturally the right instinct (avoids a fourth component
family), but *how* it gets invoked from each family's own `paint()` override is undecided — either
every future parameter-control's `paint()` must remember to call something like
`ModulationArcOverlay::paintOnto(*this, g)` at the end (a manual convention, the same shape
`PanelComponent::resized()`'s "call the base last" rule already requires and depends on human memory
to uphold), or `BaseComponent` needs a new shared virtual hook. This cuts across all three existing
component families simultaneously and deserves its own design pass before Mod Matrix/on-control-arc
work starts — architecture-snapshot §1.8 already named the shared-mixin *shape*, not the wiring
*mechanism*.

**Long-term issues**:
- Authoring overhead scales linearly with component count (config + factory entry + key enum +
  screenshot test per widget, ~70 more component types named in the vision inventory) — a real,
  compounding cost of the current architecture regardless of which way §8.4 resolves.
- **No accessibility/keyboard-focus implementation exists anywhere** — confirmed zero
  `setWantsKeyboardFocus`/`AccessibilityHandler` usage in `src/`, and `BaseComponent.h`'s own doc
  comment states this is deliberately deferred. Vision §14 requires this as a hard constraint ("all
  parameter controls and panels keyboard-targetable," the patcher's "every node must always be
  keyboard-targetable regardless of zoom"), not a nice-to-have. The longer this stays deferred, the
  more of the ~15 components already built need retrofitting rather than being born with it.

### 8.6 Macro level — how does the current design accommodate floating, minimizeDirection, detach, keyboard-selection highlight, and modulation indication?

- **`floating`.** `PanelComponent::floating` already exists as component state per the established
  config-vs-state convention (state that varies per-instance lives on the component, pushed down via
  a setter — `setFloating()` → `HeaderComponent`). The actual drag-anywhere behavior is unbuilt.
  Implementing it surfaces a real interaction this plan's mechanism doesn't account for: a
  `layoutRow()`-managed child and a user-dragged floating panel are mutually exclusive at the same
  time — the parent's `resized()` would fight the drag on every layout pass — so a floating panel
  needs to be pulled out of its parent's row-managed child list while floating and reinserted on
  un-float. Z-order (a floating panel must paint above siblings) is not a new problem —
  `Component::toFront()` handles it natively. (assert, when a component is floating, it will be resizeable.)
- **`minimizeDirection`** (`TODO.txt`'s own precise wording: *"minimizeToBottom on panelComponent
  (true for modulationPanel)"*). Already a confirmed concrete bug (`PanelComponent::minimize()`
  always anchors to the header and shrinks height — wrong for `ModulationPanel`). Mechanically
  straightforward in the current architecture: a new `PanelConfig` boolean field, read by
  `minimize()`/`resized()`, following exactly the shape `resizable` already established (config
  carries the behavioral flag, component consults it). Already this plan's own leading Known Issue
  for a future plan.
- **detach** (into its own OS window). JUCE supports this natively and well —
  `Component::addToDesktop()` or wrapping in a `DocumentWindow`/`ResizableWindow`, not a hack, matching
  `TODO.txt`'s own "no strange hacks" ask. The current `BaseComponent`/config architecture doesn't
  need to change to support it; a panel is already a `juce::Component`, so re-parenting it to its own
  top-level window is additive. The one already-flagged unknown (architecture snapshot §5):
  `PanelComponent::close()`'s existing "avoid the host's window chrome" branch already assumes
  something about host windowing that needs revisiting once detach is actually designed.
- **Highlight (keyboard-selection ring).** Nothing exists yet — this is the accessibility gap named
  in §8.5. In JUCE terms this is normally `Component::hasKeyboardFocus()` plus a ring drawn in
  `paint()`, or a `FocusTraverser`-driven outline. Every existing interactive family already funnels
  color resolution through `BaseInteractiveComponent::resolveColor()`/`currentState()` (hover/press),
  so a keyboard-focus indicator is architecturally the same *shape* of problem — but
  `StateColorConfig::State` today only has `Hover`/`Select`, and a control can be simultaneously
  hovered *and* keyboard-focused, so this likely needs to be an independent ring rather than a third
  `State` value slotted into the existing enum. It also needs to live above the family split
  entirely — non-interactive `BaseComponent` descendants (plain panels, e.g. future patcher nodes)
  need a focus ring too, even though they aren't part of the interactive family at all today.
- **Modulation indication visuals.** The most already-designed item on paper (§1.8's
  `ModulationArcOverlay`/`ModulationDepthPopupComponent`/`ModRangeVisualizerComponent`) but, per
  §8.5, the wiring mechanism into every family's `paint()` is the single biggest cross-cutting gap
  among everything asked in this question — every other item above is scoped to one family or is a
  new field on one config; this one has to reach into all of them at once.

**Other input systems the plugin will need, beyond what's built today** (mouse click/hover/drag
already covers most existing widgets): MIDI note on/off and CC (mod wheel default CC1, pitch bend,
future MPE) into the built-in keyboard strip and the arpeggillator's trigger modes; DAW-driven
automation reaching the same controls mouse/keyboard drive (already the `AudioProcessorValueTreeState`
attachment mechanism generally, but at the §12 pre-allocation scale — up to 8×32×64 slots — a large
number of attachments to manage cleanly); scroll-wheel zoom on the patcher canvas and vertical scroll
through oscillator lanes; drag-and-drop specifically as a *modulation-assignment* gesture (dragging a
modulator card onto a parameter control, §6.5) distinct from ordinary value-drag gestures
(`TextLabelDraggableComponent`'s existing pattern) — JUCE's `DragAndDropContainer`/
`DragAndDropTarget` is the relevant native mechanism, unused anywhere in `src/` today; and text input
for the command window, the math-expression remap modulator, and the patcher's node-search filter.
Touch input is not mentioned anywhere in `plugin-vision.md` and nothing in this research turned up a
need for it — worth an explicit, deliberate "out of scope" note somewhere central (this plan's own
Known Issues, or `plugin-vision.md` itself) rather than leaving it as a silent gap.
