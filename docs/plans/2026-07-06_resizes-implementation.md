# Resizes Implementation

Grilled 2026-07-06, in one pass covering every chapter below. This plan wires the `isResizable()`/
`layoutRow()` mechanism built in `docs_old/plans/2026-07-05_component-manager-pattern-consolidation.md`
onto real, currently-broken components — closing out that plan's two most concrete Known Issues
(`layoutRow()` has no production consumer; `TuningComponent`/`PresetBrowserComponent` are Units,
out of scope until a Units migration happens) by discovering, mid-grilling, that they were never
actually two separate follow-ups — they're the same piece of work.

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
  unbuilt) exists alongside `HarmonicEditor`. Chapter 5 below adds one line to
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

**Fully grilled, ready for implementation.** Nothing below is an open design question within this
plan's scope — remaining open items are named future work (see "Known issues / what's next").

- **Last completed**: N/A — implementation not yet started.
- **Next**: Chapter 1 (`TuningComponent`/`PresetBrowserComponent` → `BaseComponent`, `BaseComponent`'s
  new fixed-size-application helper, config field additions).
- **Drift/blockers**: None.

---

## Files to be touched

**New files:**
- A new headerless `PanelComponent` subclass wrapping `TuningComponent` + a placeholder slot for the
  future scale/key-lock component — working name `TuningPanelComponent`
  (`src/Generators/OvertoneGenerator/TuningPanelComponent.h`/`.cpp`; adjust the name/path if a better
  one turns up during implementation).
- `src/Core/Importers/UserSettingsExporter.h`/`.cpp` (or equivalent — the first save-to-disk
  mechanism for `UserSettings`; exact shape decided in Chapter 4).

**Modified in place:**
- `src/Graphics/Components/BaseComponent.h`/`.cpp` — new fixed-size-application helper; doc comment
  no longer anticipates `BaseUnit`.
- `src/Graphics/Units/TuningComponent.h`/`.cpp` — `: public BaseComponent`; `isResizable()`/
  `getFixedWidth()`/`getFixedHeight()` overrides.
- `src/Graphics/Units/PresetBrowserComponent.h`/`.cpp` — same migration.
- `src/Graphics/Configs/Units/TuningConfig.h` — new explicit fixed-width/fixed-height fields
  (replacing `TuningComponent.h`'s currently-unused `defaultWidth`/`defaultHeight` constants).
- `src/Graphics/Configs/Units/PresetBrowserConfig.h` — new explicit `getFixedHeight()` field
  (already has `width`; missing `height` was a known, documented inconsistency).
- `src/Graphics/Configs/ConfigFactory.cpp` — new `PanelConfig` entry for the new wrapping panel;
  updated `TuningConfig`/`PresetBrowserConfig` constructions with the new fixed-size values.
- `src/Generators/OvertoneGenerator/OvertoneComponent.h`/`.cpp` — owns the new wrapping panel instead
  of `tuningComponent` directly; `resized()` calls `layoutRow()` instead of hand-written fraction math.
- `src/Generators/OvertoneGenerator/Units/HarmonicEditor.h`/`.cpp` — `: public BaseComponent`;
  `isResizable()` returns `true`.
- `src/Core/Settings/UserSettings.h` — new `editorWidth`/`editorHeight` fields.
- `src/Core/Managers/UserSettingsManager.h`/`.cpp` — new `setEditorWidth()`/`setEditorHeight()`
  setters.
- `src/PluginEditor.h`/`.cpp` — real `UserSettingsImporter::load()` call at startup; `setSize()` uses
  the loaded values instead of always `Constants::width`/`height`; a save hook on resize.
- `docs/overviews/2026-07-04_future-architecture-snapshot.md` — one line recording per-child
  `layoutRow()` weighting as a future option (per the developer's request, not this plan's own Known
  Issues).
- `docs/conventions.md` — `layoutRow()`'s entry updated once a real consumer exists (currently
  written entirely in the abstract, against synthetic test children).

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

---

## 1. `TuningComponent`/`PresetBrowserComponent` → `BaseComponent`, and `BaseComponent`'s new fixed-size helper

This chapter does the mechanical base-class migration both components need regardless of how they're
actually laid out (Chapters 2–3), plus one small addition to `BaseComponent` itself that closes the
loop on Chapter 6 of the just-closed plan: `getFixedWidth()`/`getFixedHeight()` default to memoizing
*whatever size a component is first observed at* — which only equals the intended constant if
something sets that size explicitly, before the first `layoutRow()` call ever reads it.

- [ ] Add a small helper to `BaseComponent` — e.g. `void applyFixedSizeFromConfig()` — that calls
  `setSize(getFixedWidth(), getFixedHeight())` if `!isResizable()`. **Must be called from each
  concrete class's own constructor body** (not from `BaseComponent`'s constructor) — calling a
  virtual method from a base class's own constructor dispatches to the base's implementation only,
  not a not-yet-constructed derived override, so this only works safely once the derived class's own
  constructor body is executing.
- [ ] Update `BaseComponent.h`'s doc comment — it currently reads "...every `Graphics/Units/` widget
  once `BaseUnit` exists"; there is no `BaseUnit`, update to reflect `Units/` classes deriving
  `BaseComponent` directly.
- [ ] `TuningConfig` — add `getFixedWidth()`/`getFixedHeight()` (int), replacing
  `TuningComponent.h`'s currently-unused `static constexpr int defaultWidth = 200`/`defaultHeight = 60`
  constants as the actual source of these values. Per the design principle above: these are absolute
  pixel constants, not derived from anything at runtime.
- [ ] `PresetBrowserConfig` — add `getFixedHeight()` (int) alongside the existing `getWidth()` (keep
  `getWidth()`'s name as-is rather than renaming to `getFixedWidth()` — deciding whether to rename
  for consistency with the new `isResizable()`-paired naming convention, or leave it, is a small
  judgment call during implementation, not prescribed here).
- [ ] `TuningComponent : public BaseComponent` (was `public juce::Component`). Override
  `isResizable()` (forwards to `config.isResizable()`, already `false`) and
  `getFixedWidth()`/`getFixedHeight()` (forward to the new config fields). Call
  `applyFixedSizeFromConfig()` at the end of the constructor.
- [ ] `PresetBrowserComponent : public BaseComponent` (was `public juce::Component`). Same pattern.
- [ ] Verify via screenshot regression (`python scripts/run_screenshot_tests.py --details`) — this
  chapter alone should be visually inert (no layout code changed yet, just base classes + inert
  fixed-size overrides).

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

- [ ] Create the new subclass (working name `TuningPanelComponent`; adjust if a better name turns up)
  in `src/Generators/OvertoneGenerator/` — `: public PanelComponent`, headerless (matching
  `OvertoneComponent`'s own `TabPanel`-style headerless config precedent). Owns a
  `std::unique_ptr<TuningComponent> tuningComponent` and reserves the bottom half of its own bounds
  for the not-yet-built scale/key-lock component (a placeholder — literally empty space is fine for
  now, per "attempt it this sprint, allowed to land partial" precedent from the just-closed plan).
  `resized()` replicates today's exact 50/50 split verbatim (`getLocalBounds()` top half → tuning,
  bottom half → reserved).
- [ ] Override `isResizable()` on the new panel — `false` — and add fixed-size fields to its own new
  `PanelConfig` entry in `ConfigFactory.cpp` (width/height large enough to comfortably fit both
  `TuningComponent` and the future scale slot — concrete numbers decided during implementation, not
  prescribed here).
- [ ] `HarmonicEditor : public BaseComponent` (was `public juce::Component`) — the other
  `layoutRow()` participant in this same row. Override `isResizable()` to return `true`
  unconditionally (it's meant to flex and fill whatever space is left).
- [ ] `OvertoneComponent` — replace its `tuningComponent` member with a `tuningPanel` member
  (`std::unique_ptr<TuningPanelComponent>`), constructed and added as a child in place of today's
  direct `TuningComponent` construction.
- [ ] Verify via screenshot regression — this chapter should also still be visually inert (the new
  panel isn't wired into `OvertoneComponent::resized()`'s actual layout yet — that's Chapter 3).

---

## 3. Wire `OvertoneComponent::resized()` onto `layoutRow()`

This is the chapter that actually replaces hand-written fraction math with the real mechanism.

- [ ] Replace `OvertoneComponent::resized()`'s current fraction-based split
  (`tuningWidthFraction`/`waveformWidthFraction`, the commented-out waveform viewer line) with:
  ```cpp
  auto top = bounds.removeFromTop((bounds.getHeight() / 5) * 3);
  layoutRow({ tuningPanel.get(), harmonicEditor.get() }, top);
  ```
  Dropping `OvertoneLayout`'s `tuningWidthFraction`/`waveformWidthFraction` fields entirely — with
  only one resizable child (`HarmonicEditor`) in the real current row, `layoutRow()`'s even-split
  default already does the right thing (100% of the leftover space to the one resizable sibling).
  The commented-out waveform-viewer line stays commented out — not built yet, no change to that.
- [ ] Verify via screenshot regression — this chapter **will** change baselines (this is the intended
  fix): `TuningComponent`'s box should now render at a fixed size regardless of the render bounds
  used for the screenshot harness, rather than scaling with the panel. Update the approved baseline
  (`--approve`) once the new rendering is visually confirmed correct, not just different.
- [ ] **Genuinely optional stretch scope** (see the plan's own "Files to be touched" note): decide
  whether to also retrofit `PluginEditor.cpp`'s tab row and/or `HeaderComponent.cpp`'s header row to
  use a real `layoutRow()` call for `PresetBrowserComponent`, replacing their current independent
  hand-written `presetBrowserConfig.getWidth()` reads. Not required for this plan to be complete —
  `PresetBrowserComponent` already becoming a real `BaseComponent` (Chapter 1) is the actual ask;
  wiring its two real call sites onto the general mechanism is a nice-to-have, not a checkbox this
  plan is blocked on.

---

## 4. Persist the editor's last window size in `UserSettings`

Confirmed wanted during grilling, added early specifically because of the design principle it
demands (see "What changed during grilling" above): every `resizable = false` component's fixed
size must be an absolute pixel constant, never derived from the window's current actual size at
construction — otherwise this feature would silently reintroduce the exact bug Chapters 1–3 fix, just
triggered by reopening at a remembered size instead of a live drag. Chapter 1's config-field design
already satisfies this; this chapter doesn't need to re-derive it, only avoid violating it.

Real scope, discovered during grilling: `UserSettingsManager`/`UserSettingsImporter` currently has
**zero** production call sites — `PluginEditor.cpp` never references either class; only the test
harness (`NullTestRunner.cpp`) does. No save-to-disk mechanism exists anywhere in this codebase yet
(`GraphicsImporter::save()` itself is an unimplemented stub). This chapter is therefore the first
real wiring of `UserSettings` into actual plugin startup, not just two new fields.

- [ ] `UserSettings.h` — add `editorWidth`/`editorHeight` (int), defaulting to `Constants::width`/
  `Constants::height`.
- [ ] `UserSettingsManager` — add `setEditorWidth(int)`/`setEditorHeight(int)`, matching the
  per-field-setter convention the just-closed plan's Chapter 7 established.
- [ ] Build the first real save-to-disk mechanism for `UserSettings` — a new
  `UserSettingsExporter` (or equivalent name/shape decided during implementation) writing the
  current `UserSettings` out to the real settings file location as JSON (`juce::var`/
  `juce::DynamicObject` → `JSON::toString()` → file write). No existing precedent to follow in this
  codebase (`GraphicsImporter::save()` is unimplemented) — this is genuinely new infrastructure.
- [ ] Wire `UserSettingsImporter::load()` into `AddictiveAudioProcessorEditor`'s real constructor,
  reading from the real user-facing settings file path (exact path — e.g.
  `juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Addictive/settings.json")`
  — decided during implementation). `setSize()` uses the loaded `editorWidth`/`editorHeight` instead
  of always `Constants::width`/`Constants::height`.
- [ ] Add a save hook — `AddictiveAudioProcessorEditor::resized()` calls the new save mechanism
  with the editor's current size. **Decide during implementation**: JUCE's `resized()` fires
  continuously during a live drag (no clean "resize gesture ended" callback exists) — saving on every
  single `resized()` call means writing the settings file repeatedly mid-drag, which is probably fine
  performance-wise for a small JSON file but is a real design choice to make explicitly, not silently
  default into.
- [ ] Verify via a manual check (launch the plugin via `python scripts/launch_standalone_debug.py`,
  resize, close, reopen, confirm the size persisted) — this is real end-to-end I/O behavior a
  screenshot/unit test won't naturally exercise; a null-test/unit-test covering the save/load
  round-trip is also worth adding alongside the manual check, matching `UserSettingsManagerTests.cpp`'s
  existing shape.

---

## 5. Documentation touch-ups

Small, low-risk doc edits that fall out of the decisions above — grouped into their own chapter
since none of them depend on Chapters 1–4 landing first, and none warrant their own commit-sized
chapter individually.

- [ ] `docs/overviews/2026-07-04_future-architecture-snapshot.md` — add one line recording per-child
  `layoutRow()` weighting as a future option, per the developer's explicit request that this live in
  a longer-term document rather than this plan's own Known Issues section.
- [ ] `docs/conventions.md` — once Chapters 1–3 land, update `layoutRow()`'s entry (written during
  the just-closed plan entirely in the abstract, proven only against synthetic test children) to
  reference its first real production consumer.

---

## Known issues / what's next

- **`floating`/`minimizeDirection`/detach panel behavior** — the other half of `plugin-vision.md`
  §16 priority 5, deliberately out of scope for this plan (see "What changed during grilling").
  `minimizeDirection` specifically has a confirmed concrete bug already identified
  (`PanelComponent::minimize()` always anchors to the header and shrinks height — wrong for
  `ModulationPanel`, which should collapse and snap to the bottom of its assigned space instead) —
  ready to be a future plan's leading item.
- **The `Units/` composition-vs-inheritance question remains open**, exactly as flagged in
  `docs/overviews/2026-07-04_future-architecture-snapshot.md` (line ~1539) before this plan started —
  this plan's narrow `BaseComponent` migration for `TuningComponent`/`PresetBrowserComponent` doesn't
  touch or resolve it, only gives both components the shared `isResizable()`/fixed-size contract.
- **Per-child weighting for `layoutRow()`** — recorded in
  `docs/overviews/2026-07-04_future-architecture-snapshot.md` (Chapter 5 of this plan), not repeated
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

---

## Independent research findings (AFK session, not yet incorporated — grill on these)

Done solo while the developer was away, by reading the actual source this plan's chapters reference
rather than re-deriving from memory. Nothing below has been folded into the chapters/decisions above
yet — flagging for the next grilling pass, since a couple of these change what a chapter's checkboxes
should actually say.

1. **`TuningComponent::defaultWidth`/`defaultHeight` are not actually unused — correct the plan's own
   wording.** "What changed during grilling" and Chapter 1 both describe them as "currently unused."
   Confirmed false: `ScreenshotTestRunner.cpp:175` already reads
   `TuningComponent::defaultWidth`/`defaultHeight` directly as the render dimensions for
   `TuningComponent`'s own standalone screenshot-test entry. This is good news, not bad — it confirms
   200×60 is already the de facto reference size for `TuningComponent`, exactly what Chapter 1 intends
   to formalize into `TuningConfig`'s new fixed-size fields — the plan text just needs to stop calling
   them unused.

2. **The screenshot-test harness itself doesn't respect (and structurally can't prove) fixed-size
   behavior.** `ScreenshotTestRunner::renderEntry()` unconditionally calls
   `component->setSize(entry.width, entry.height)` after construction, for *every* registered entry —
   it doesn't consult `isResizable()` and never will unless changed itself. Harmless for
   `TuningComponent`'s existing entry (its declared dimensions already match), but worth knowing:
   screenshot regression can't be the thing that proves "I stay fixed regardless of what I'm handed" —
   that already only lives in `BaseComponentLayoutRowTests.cpp` plus this plan's own manual-check step
   (Chapter 4). Not a blocker, just a correction to what "verify via screenshot regression" can
   actually mean for this plan's chapters.

3. **Neither `OvertoneComponent` nor `HarmonicEditor` has any screenshot-test registry entry today**
   (confirmed: zero matches for either name in `ScreenshotTestRunner.cpp`). This means Chapter 3's
   actual core deliverable — "`TuningComponent`'s box stays fixed-size inside `OvertoneComponent`'s
   row instead of scaling with it" — currently has **zero automated visual coverage**, and Chapter 3's
   own text ("this chapter will change baselines") is wrong: there's no existing baseline to change.
   `TuningComponent`'s own standalone entry is unaffected by this change (it constructs
   `TuningComponent` directly, never through `OvertoneComponent`'s layout). **Worth grilling**: should
   Chapter 3 add a new screenshot-test entry (for `OvertoneComponent`, or at minimum the new
   `TuningPanelComponent`) so this plan's actual fix gets real automated coverage, instead of relying
   on manual verification alone for the one thing this whole plan exists to fix visually?

4. **`PanelConfig` has zero size fields today — Chapter 2's "add fixed-size fields to its own new
   `PanelConfig` entry" undersells the actual change.** Confirmed by reading `PanelConfig.h` in full:
   unlike `TuningConfig`/`PresetBrowserConfig` (each dedicated to one component type), `PanelConfig` is
   genuinely shared infrastructure — the exact same C++ class backs `MainPanel`, `TabPanel`,
   `OscillatorPanel`, `ModulationPanel`, and every other panel in the app, just with different data
   instances. Adding fixed-size fields to `PanelConfig` itself touches the shared class every existing
   panel's construction call site uses, not something scoped to just the one new wrapping panel.
   **Worth grilling**: does `PanelConfig` gain new optional fixed-size fields (every other panel just
   passes irrelevant defaults), or does the new `TuningPanelComponent` get its fixed dimensions some
   other way — e.g. hardcoded C++ constants directly on the class, mirroring `TuningComponent.h`'s own
   current `defaultWidth`/`defaultHeight` pattern, sidestepping `PanelConfig` entirely?

5. **Factual correction to Chapter 2**: it cites "matching `OvertoneComponent`'s own `TabPanel`-style
   headerless config precedent" — this is wrong. `OvertoneComponent` is constructed with
   `ConfigKeys::OscillatorPanel` (confirmed in `ConfigFactory.cpp`), which pairs with `OscillatorHeader`
   (has a header) and `resizable = true` — `OvertoneComponent` itself is neither headerless nor fixed.
   The headerless `TabPanel` config is a sibling, unrelated panel type (used for the four tab-content
   panels + the settings panel directly in `PluginEditor.cpp`), not anything `OvertoneComponent` uses.
   The new wrapping panel being headerless is still correct — it just needs the right citation (the
   `TabPanel` config entry itself, or the general `headerKey: std::nullopt` mechanism `PanelConfig`
   already supports), not a false attribution to `OvertoneComponent`.

6. **`TODO.txt` (a primary source, checked directly rather than only via the architecture snapshot's
   inference of it) uses more specific language than "`minimizeDirection`."** Line 15:
   *"minimizeToBottom on panelComponent (true for modulationPanel)"* — a boolean flag, not a general
   direction enum. The architecture snapshot's "`minimizeDirection`" wording is that document's own
   generalization, not `TODO.txt`'s actual phrasing. Doesn't change anything for *this* plan (still
   entirely deferred), but the Known Issues entry above should probably cite `TODO.txt`'s precise
   wording directly, so whichever future plan picks this up starts from the primary source's language
   rather than a paraphrase of a paraphrase.

7. **An unrelated loose end on the same component this plan migrates, worth a footnote, not a scope
   change**: `TODO.txt` line 17 — *"attach tuningComponent parameters to the actual overtoneEngine"* —
   a separate, already-known outstanding item (`TuningComponent`'s parameters aren't fully wired to a
   real overtone engine yet). Pure DSP/parameter-wiring, not layout — this plan doesn't touch it, but
   worth knowing it exists on the same class before poking around inside `TuningComponent` for Chapter 1.

8. **`docs/glossary.md`'s existing "Unit" definition already agrees with the no-`BaseUnit` decision,
   no correction needed.** It defines a Unit as built "by composing several `Graphics/Components/`
   widgets into one named UI section, rather than being a primitive itself" — consistent with this
   plan leaving `TuningComponent`/`PresetBrowserComponent`'s own internal composition untouched.
   Checked to make sure "no `BaseUnit`" wasn't quietly contradicting already-defined project
   vocabulary — it isn't.
