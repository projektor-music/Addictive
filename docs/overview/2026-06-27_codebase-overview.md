# Addictive — Codebase Overview

_Generated: 2026-06-27 (evening). Companion to [`2026-06-26_codebase-overview.md`](2026-06-26_codebase-overview.md). Revisit after each major feature sprint._

This overview covers the work done **today (2026-06-27)** after the previous snapshot was written. The earlier overview already documented the morning's commits (convention standardisation `cb3710c`, TuningComponent + tuning-parameter registration `00dbac6`). This document focuses on:

1. The **Header / Panel / Config refactor** currently sitting uncommitted in the working tree.
2. The **new tooling and workflow changes** introduced today (Python scripts, clang-tidy pipeline, lessons log, docs reorg).
3. A status check on **point 9 ("What's Next")** from the previous overview.
4. What is **left to wire TuningComponent into the engine**.
5. **Recommendations** and the next TODO items to tackle.

---

## 1 — What changed today

### 1.1 — Commits landed earlier today
| Commit | Summary |
|--------|---------|
| `cb3710c` | Standardise code conventions and file structure across all 36 source files |
| `00dbac6` | Add TuningComponent, DraggableTextLabel drag interaction, register the 5 tuning parameters |
| `10dcbb7` | Improve `new_file` script (fix prompts, rename `class`→`cpp` type, add separators) |

### 1.2 — Uncommitted working-tree changes (the config refactor)
The bulk of today's afternoon/evening work is **the Header/Panel/Config separation** described in [`docs/plans/2026-06-27_header-panel-config.md`](../plans/2026-06-27_header-panel-config.md). Status against that plan:

| Plan step | Description | Status |
|-----------|-------------|--------|
| Step 1 | `HeaderConfig` — real constructor + getters, store `ColorManager::Type` + flags | ✅ Done |
| Step 2 | `PanelConfig` — real constructor + getters, embed `std::optional<HeaderConfig>` | ✅ Done |
| Step 3 | `HeaderComponent` — full header drawing extracted out of `PanelComponent` | ✅ Done (component complete) |
| Step 4 | `PanelComponent` — take `const PanelConfig&`, **own a `HeaderComponent` child** | ⚠️ **Partial** — config wired, header child **not** yet created |
| Step 5 | `ConfigFactory` singleton owning all configs | ❌ Stub only (empty class) |

So the **data layer is done** (configs are typed value objects, constructors implemented, getters in place) and the **header drawing code is fully migrated** into `HeaderComponent`. The **wiring is not finished** — see §3.

Other uncommitted edits:
- `PanelComponent` constructor collapsed from **15 parameters → 1** (`const PanelConfig&`). The old 15-arg constructor is commented out, not deleted.
- `OvertoneComponent` constructor collapsed from **15 params → 2** (`const PanelConfig&, ParameterRegistry&`).
- `HarmonicEditor` now holds two `PanelConfig` members (`borderPanelConfig`, `contentPanelConfig`) constructed in its initializer list and passed to its child panels — a local, self-contained application of the same pattern.
- `PluginEditor` now declares a `unique_ptr<PanelConfig>` **before** each `unique_ptr<PanelComponent>`, with an explanatory comment about reverse-order member destruction (the lifetime rule from `CLAUDE.md`). Configs are constructed inline in the constructor (pending `ConfigFactory`).
- `CMakeLists.txt` — added `set(CMAKE_EXPORT_COMPILE_COMMANDS ON)` so Ninja builds emit `compile_commands.json` for clang-tidy.
- `TODO.txt` — reworded; the completed "parameter string registry" item removed, four forward-looking items added (configurable constants, logging window, config classes for all components, preset/manual buttons).

---

## 2 — New tools & workflow changes (today)

This was a heavy tooling day. The developer environment matured considerably:

### 2.1 — Scripts migrated PowerShell → Python
All `.ps1` scripts were deleted and rewritten as Python 3 (`scripts/*.py`). Motivation captured in [`docs/lessons.md`](../lessons.md): PowerShell 5.1 treats `class` as a reserved word even in argument position, and `Read-Host` prompts are invisible when launched from JetBrains external tools. Python sidesteps both. The five scripts are now:
`new_file.py`, `manage_lessons.py`, `launch_host_debug.py`, `launch_standalone_debug.py` (new — standalone target), `build_release_vst3.py`.

### 2.2 — clang-tidy pipeline (`check_warnings.py` + `.clang-tidy`)
A new **automated warning-review pipeline**:
- `.clang-tidy` — curated check set tuned for JUCE/MSVC/C++20 (`bugprone-*`, selected `modernize`/`cppcoreguidelines`/`performance`/`readability` checks; magic-number and trailing-return noise suppressed; `HeaderFilterRegex` limits reporting to `src/`).
- `check_warnings.py` — runs clang-tidy on files changed since `main`, then calls the `claude` CLI (`--print`) to **judge each warning** (real vs. noise) and writes a dated fix plan.
- Output lands in `docs/clang-tidy-check/` — first report generated today: [`2026-06-27_warning-fix-plan.md`](../clang-tidy-check/2026-06-27_warning-fix-plan.md).

### 2.3 — Lessons log (`docs/lessons.md` + `manage_lessons.py`)
A running, greppable log of discoveries (one entry = date · tags · files + one-line description). Managed non-interactively by `manage_lessons.py`. Already seeded with CMake/JUCE/git/PowerShell/architecture lessons.

### 2.4 — Editor & convention enforcement
- `.editorconfig` — enforces 4-space indent, spaces only, for `*.h`/`*.cpp`.
- `CLAUDE.md` — formalised working instructions, conventions, architecture rules (config lifetime rule, naming, separators), tool/dependency table.

### 2.5 — Docs reorganisation
`docs/` now has a clear layout: `overview/` (this file), `plans/` (implementation plans), `clang-tidy-check/` (warning fix plans), plus `structure.md` and `lessons.md`. The previous overview was moved into `overview/`. `structure.md` is now the single source of truth for the file tree and is already up to date with `HeaderComponent`, `ConfigFactory`, `HeaderConfig`, and `PanelConfig`.

---

## 3 — Status of "What's Next" (point 9 from the 06-26 overview)

| # | Item | Then | Now |
|---|------|------|-----|
| 9.1 | Register tuning parameters | ✅ Done | ✅ Still done |
| 9.2 | TuningComponent (labels, layout, mouse) | ✅ Done | ✅ Still done — UI is complete |
| 9.3 | Move `decimalPlaces` into `ParameterConfigs` | ❌ Pending | ❌ **Still pending** — `decimalPlaces` is still hardcoded at the `makeLabel` call sites in `TuningComponent.cpp` (0/0/0/2/0) |
| 9.4 | Config-driven UI layout | ❌ Future | 🟡 **Started** — the *style/config object* layer (PanelConfig/HeaderConfig) now exists; structural layout constants (split ratios, resize priority) are still scattered in `PluginEditor.cpp` |
| 9.5 | HeaderComponent (split header out of PanelComponent) | ❌ Future | 🟡 **Mostly done** — `HeaderComponent` fully written; **not yet owned by `PanelComponent`** (see §4) |
| 9.6 | Waveform display | ❌ Future | ❌ Not started (`waveformViewer->setBounds` still commented out in `OvertoneComponent::resized`) |
| 9.7 | Output panel | ❌ Future | ❌ Not started |

**Headline:** the biggest leap today was on **9.5** (HeaderComponent) and the foundation for **9.4** (typed configs). The header-extraction is ~80% there — the drawing code, buttons, and callbacks all live in `HeaderComponent` now; only the parent ownership wiring and the `ConfigFactory` remain.

---

## 4 — What's left before TuningComponent can drive the engine

This is the question that matters most for "finishing" the tuning feature. The important finding: **the TuningComponent UI is complete and writes correctly to the APVTS, but the engine never reads the tuning parameters.** Wiring tuning is therefore an **engine-side** task, not a UI task.

### 4.1 — The gap, precisely
In `OvertoneEngine::noteOn()` ([OvertoneEngine.cpp:77](../../src/Generators/OvertoneGenerator/OvertoneEngine.cpp)):

```cpp
note.frequency = juce::MidiMessage::getMidiNoteInHertz(noteNumber);
```

The base frequency is taken straight from the MIDI note. None of the five tuning parameters (`octave`, `semitone`, `cent`, `coarsePitch`, `frequencyOffset`) are ever read from `registry`. The UI moves the parameters; the audio does not respond.

### 4.2 — What needs to happen
1. **Read the tuning parameters** in the engine (via `registry.getParameterValue(...)`, the same way `noteOn` already reads harmonic volume/phase). Add a small helper, e.g. `double OvertoneEngine::getTunedFrequency(int midiNote) const`.
2. **Apply the pitch math.** Octave/semitone/cent/coarsePitch are all pitch offsets in semitone terms; `frequencyOffset` is a flat Hz shift. Suggested combination:
   ```cpp
   double semis = octave * 12.0 + semitone + coarsePitch + cent / 100.0;
   double freq  = baseFreq * std::pow(2.0, semis / 12.0) + frequencyOffset;
   ```
   (Confirm the intended role of `coarsePitch` vs `semitone` — both are semitone-scale; one may be meant as a fine/continuous control. The ranges in `ParameterConfigs.h` are `semitone` ±48 int, `coarsePitch` ±48 float.)
3. **Decide the update model.** Two options:
   - **Cheap / on-trigger:** apply tuning only at `noteOn`. Changing a knob retunes only *new* notes. Simplest, but held notes won't glide.
   - **Live:** re-derive frequency and recompute `recurrenceCoefficients` for all active notes whenever a tuning parameter changes. More correct, more work; the resonator's `recurrenceCoefficients`/history would need recomputing on the audio thread or via a parameter-change flag.
   Recommend starting with **on-trigger** to close the loop, then iterating.
4. **Mind the Nyquist guard.** `harmonicFrequency < sampleRate / 2.0` is computed from `note.frequency`; once tuning can push the fundamental up, the guard already handles it, but verify negative `frequencyOffset` can't drive frequency ≤ 0 (clamp to a small positive minimum).

### 4.3 — Pre-existing engine hazards still open (from 06-26, unchanged)
These don't block wiring tuning but should be on the radar when you touch the engine:
- **Bug #4 (UNSAFE):** `activeNotes` is shared between audio and message threads with no synchronisation.
- **Bug #5 (LEAK):** inactive notes are never removed from `activeNotes`; the vector grows unbounded.
- **Bug #6 (STUB):** `getStateInformation`/`setStateInformation` empty — tuning (and harmonic) state won't persist across DAW sessions.

---

## 5 — New issues introduced today (review findings)

Ordered by importance. Items 1–2 are the blockers for "finishing" the config sprint.

| # | Severity | File | Description |
|---|----------|------|-------------|
| 1 | **INCOMPLETE / VISUAL REGRESSION** | `PanelComponent` | `PanelComponent` no longer renders any header — `drawHeader`/`drawHeaderBars` were removed, and it does **not** yet instantiate a `HeaderComponent` child. The panels that declare a `HeaderConfig` (GENERATE, MIX, EFFECT, MODULATORS, ASSIGN, SETTINGS) will currently draw **no title, bars, or separator line**. `HeaderComponent` is referenced nowhere outside its own files. Finish Step 4 of the plan: have `PanelComponent` own a `HeaderComponent` when `config.hasHeader()`, size it in `resized()`, and route its `onClose`/`onMinimize` callbacks. |
| 2 | **STUB** | `ConfigFactory.h/.cpp` | Still an empty class. Per the plan it should be a `getInstance()` singleton holding `std::map<Panel, PanelConfig>` / `std::map<Header, HeaderConfig>`, with `initialize()` moving the config literals out of `PluginEditor.cpp`. Until then, configs are constructed inline and the five identically-styled tab panels duplicate the same `HeaderConfig`/`PanelConfig` arguments. |
| 3 | **DOUBLE-COUNT** | `HeaderComponent.cpp:45,58` | `getHeaderHeight()` already adds `lowerOffset` (`textOffset + textHeight + lowerOffset`), then `paint()` computes `lowerY = getHeaderHeight() + lowerOffset` — `lowerOffset` is added twice. Also `getHeaderHeight()` is used **both** as the glyph height passed to `withHeight()` and as the strip/button size, conflating two distinct measurements. Verify the rendered header matches the pre-refactor look; likely the height should be `textOffset + textHeight` for the font and the offset applied once for the line. |
| 4 | **DEAD CODE** | `PanelComponent.h` | The old 15-argument constructor is left commented out rather than deleted. Remove once the refactor is confirmed working. |
| 5 | **BUG (carried over)** | `TuningComponent.cpp:63` | Comment still reads `// weights match max character widths: 4+4+4+6+6 = 24` while `totalWeight = 25` and the real weights are 4/4/4/6/7. (Bug #14 from 06-26 — still unfixed.) |
| 6 | **THEORETICAL** | `PanelComponent` | The 15-arg `OvertoneComponent`/`PanelComponent` paths are gone, but `PanelComponent` still keeps its own `closeButton`/`minimizeButton` + `mouseUp` logic that duplicates what `HeaderComponent` now provides via `onClick`. Once Step 4 is wired, delete the duplicated button ownership from `PanelComponent`. |

> Note: clang-tidy already flagged a separate batch of lower-level diagnostics (uninitialised members, value-param copies, a bound-but-unused `if (auto* ...)` in `HorizontalViewport.cpp:29`). Those are catalogued in [`docs/clang-tidy-check/2026-06-27_warning-fix-plan.md`](../clang-tidy-check/2026-06-27_warning-fix-plan.md) and are not repeated here.

---

## 6 — clang-tidy sweep ([2026-06-27_warning-fix-plan.md](../clang-tidy-check/2026-06-27_warning-fix-plan.md))

Today's first run of the `check_warnings.py` pipeline reviewed all 28 source pairs and produced a 29-item fix plan. Most of it is low-risk hygiene, but a handful of items need **direct attention** because they either break a clang build, are latent bugs, or use a deprecated API.

### Needs direct attention (do these first)
| Priority | Item | File | Why it matters |
|----------|------|------|----------------|
| 🔴 1 | **Stray `false;` dead statement** | `ButtonComponent.cpp:86` | This is Bug #2 from the 06-26 inventory, now independently confirmed by clang-tidy. The `mouseExit` handler's hover-clear was reduced to a dangling `false;` — hover state never resets. Restore `hovering = false;`. |
| 🔴 2 | **Conformance ERROR — CWG 1626** | `OvertoneComponent.h:56` | `static constexpr OvertoneLayout layout{}` with default member initialisers is **rejected by clang** (MSVC accepts it). This will break the moment the project is built with clang/clang-tidy. Fix: drop the in-struct defaults and list values explicitly — `static constexpr OvertoneLayout layout = { 1.0f/7.0f, 2.0f/7.0f };`. |
| 🔴 3 | **Conformance ERROR — CWG 1626** | `HarmonicEditor.h:54` | Identical issue on `Layout layout{}`. Same fix: explicit aggregate init `= { 18, 4, 2, 14, 12, 15, 5, 40 }`. |
| 🟠 4 | **Constructor initialiser order mismatch** | `DraggableTextLabel.cpp:17` | The init list doesn't match declaration order. Harmless today, but it's a silent-bug trap if any field ever depends on another. Reorder to match the header. |
| 🟠 5 | **Deprecated API** | `OvertoneEngine.cpp:40` | `juce::MidiBuffer::Iterator` is deprecated in JUCE 8. Replace with `for (const auto meta : midiMessages)`. Worth doing **while you're in `noteOn` wiring tuning** (§4) — same function neighbourhood. |
| 🟠 6 | **Missing `override`** | `BoxSliderComponent.h:27`, `PanelComponent.h:69` | `mouseDrag` / `mouseUp` override JUCE virtuals without the keyword. Add `override` so a signature drift becomes a compile error rather than a silently-unhooked handler. |

### Bulk cleanup (low risk, batch when convenient)
- **~45 narrowing conversions** (`int`/`double` → `float`) across `HeaderComponent` (~25 alone), `HarmonicEditor`, `BoxSliderLookAndFeel`, `PluginEditor`, `DraggableTextLabel`, `OvertoneEngine`, `ParameterConfigs`. Cleanest fix in `HeaderComponent` is to declare the layout locals (`x`, `y`, `width`, `height`, `lowerY`, `barrierX`) as `float` since they only feed `g.drawLine()`/`g.fillRect()`.
- **24 × redundant `ptr.get()->`** in `PluginEditor.cpp` (tab-switch lambda + `resized()`) — replace with `ptr->`.
- **Unused-parameter stubs** — add `juce::ignoreUnused(...)` to the JUCE-mandated empty overrides (`ButtonComponent` mouse handlers, `BoxSliderLookAndFeel::drawLinearSlider`, `HorizontalViewport::mouseWheelMove`, `OvertoneEngine::prepareToPlay`, three `PluginProcessor` program stubs, `GraphicsImporter::save`).
- **`getSlopeAmount()` can be `const`** (`BoxSliderLookAndFeel.cpp:28`); **`HeaderConfig.cpp:17`** copy-then-store → `name(std::move(name))`; **`GraphicsImporter.cpp:87`** pass `const juce::File&`.

### Two findings that overlap this overview's other sections
- **`TuningComponent.cpp:71` — `frequencyOffsetW` flagged unused.** This is a **false alarm in the current tree**: the variable *is* used at line 77 (`frequencyOffset->setBounds(area)` consumes the remainder). The plan was generated against an earlier state; no action needed beyond confirming.
- **`HorizontalViewport.cpp:29`** — bound-but-unused `if (auto* content = ...)`; collapse to `if (getViewedComponent() != nullptr)`.

### Dismissed noise (correctly)
The plan correctly discarded three tool artefacts: the `/MP` MSVC flag, the JUCE-internal `AudioProcessor` constructor diagnostic, and `#pragma once in main file` (clang-tidy processing headers as standalone TUs). The same standalone-TU effect produces the **false-positive "unused" flags on `Constants.h` `draggableTextLabelSensitivity` and `harmonicAmount`** — both are genuinely used; leave them.

> **Recommendation:** knock out 🔴 1–3 immediately (one is a real bug, two are clang build-breakers), fold 🟠 5–6 into the engine/header work you're already doing, then sweep the narrowing/`.get()`/`ignoreUnused` batch in a single dedicated "clang-tidy cleanup" commit so the diff is reviewable in isolation.

---

## 7 — Conventions & best-practice assessment

What today's work did well, and where to tighten up.

### Doing well
- **Config-as-value-object pattern is clean.** `PanelConfig` embedding `std::optional<HeaderConfig>` is exactly the "presence encodes intent" design from `CLAUDE.md` — no separate `hasHeader` bool. Getters are `[[nodiscard]]` and `const`. This reads well and matches the documented architecture.
- **Lifetime rule honoured.** `PluginEditor` declares every config `unique_ptr` before its panel, with a comment explaining reverse-order destruction. Good — this is the single most error-prone part of the const-reference approach and it's handled deliberately.
- **Constructor arity slashed.** 15→1 (PanelComponent) and 15→2 (OvertoneComponent) is a major readability win and removes whole classes of argument-order mistakes.
- **Tooling discipline.** The clang-tidy pipeline, lessons log, and `.editorconfig` show the project is investing in *repeatable* quality, not one-off cleanups. The Python migration is well-justified and documented in `lessons.md`.

### Recommendations
1. **Finish before starting.** The config sprint (items 1–2 in §5) is the highest-value cleanup: the plugin currently renders no panel headers. Close that out — wire `HeaderComponent` into `PanelComponent` and implement `ConfigFactory` — before opening the tuning-engine work, so you're not carrying a visibly-broken UI across feature branches.
2. **Delete, don't comment out.** The old 15-arg constructor and any `// TODO`-fenced dead paths should be removed; git history is the archive. Commented-out signatures rot.
3. **Centralise `decimalPlaces` (TODO 9.3) when you touch tuning.** It's a small change that belongs with the tuning-engine work — put `decimalPlaces` next to each parameter's ID/range in `ParameterConfigs.h` so the UI looks it up instead of hardcoding 0/0/0/2/0.
4. **Watch the singleton count.** `ColorManager`, `FontManager`, and now `ConfigFactory` are all `getInstance()` singletons. That's consistent with the documented "Managers" convention, but it's three global mutable-ish singletons feeding every component — fine for a single-editor plugin, a testability tax later. Keep new global state behind this same pattern rather than inventing a fourth.
5. **Encode the magic-number layout (TODO 9.4) next.** The style/config layer exists now; the *structural* layout constants (`headerHeight = 28`, `modulatorDividerPercentage = 0.6f`, split fractions) are still raw members in `PluginEditor.h`. A small `UIConfig.h` (or extending `Constants.h`) is the natural follow-on once `ConfigFactory` lands.
6. **`HeaderComponent` naming/measurement clarity.** Split the conflated `getHeaderHeight()` into distinct "font height" and "strip height" once you verify the visual (§5 item 3).

---

## 8 — Recommended next steps (priority order)

### Immediate — finish the config sprint (closes §5 items 1–4, completes 9.4/9.5)
1. **Wire `HeaderComponent` into `PanelComponent`** (plan Step 4). `PanelComponent` owns a `unique_ptr<HeaderComponent>` created when `config.hasHeader()`; lay it out across the top strip in `resized()`; connect `onClose`/`onMinimize` to the existing `close()`/`minimize()`. Remove `PanelComponent`'s own close/minimize buttons + `mouseUp`.
2. **Fix the `lowerOffset` double-count** in `HeaderComponent` and confirm the header renders as before.
3. **Implement `ConfigFactory`** (plan Step 5): `getInstance()` singleton with the two config maps and an `initialize()` that hoists the literals out of `PluginEditor.cpp`. Collapse the five identical tab-panel configs to one shared entry.
4. **Delete** the commented-out 15-arg constructor.
5. **Clear the clang-tidy red items** (§6): the `ButtonComponent.cpp:86` `false;` bug and the two CWG 1626 conformance errors in `OvertoneComponent.h:56` / `HarmonicEditor.h:54`. These are quick and one is a genuine bug.

### Then — finish the tuning feature (the user's stated goal)
5. **Attach tuning to the engine** (§4): read the 5 params in `OvertoneEngine`, apply the pitch/offset math, on-trigger first. Fix the Nyquist/positive-frequency clamp.
6. **Move `decimalPlaces` into `ParameterConfigs`** (TODO 9.3) and fix the stale weight comment (§5 item 5).

### Looking forward — from `TODO.txt` (project root)
The current `TODO.txt` lists four forward items. Recommended sequencing:
- **Configurable constants system** (first TODO). This is a strong next pick because it composes directly with the config/`ConfigFactory` work you're already in: a debug panel that edits constants live and can export a `.json` skin/config is the natural extension of the `GraphicsImporter`/skin pipeline that already exists. It also unblocks tuning/layout tweaking without rebuilds.
- **Logging system + in-plugin log window** (second TODO). High debugging value once the plugin runs in a DAW (where `DBG()` output is invisible). Pairs well with the constants console — same window can host both.
- **Config classes for all components** (third TODO). A continuation of today's pattern — extend `PanelConfig`/`HeaderConfig` to `BoxSlider`, `Button`, `TuningComponent`, etc., all vended by `ConfigFactory`.
- **Preset browser + manual/manual-mode buttons** (fourth/fifth TODO). Larger feature; depends on state serialisation (Bug #6) being solved first, since presets are just named parameter snapshots. Defer until `getStateInformation`/`setStateInformation` are implemented.

**Suggested order:** finish config sprint → wire tuning to engine → configurable-constants + logging window (they share a UI surface) → per-component configs → presets (after state persistence).

---

_End of overview. Correct any inaccuracies directly in this file and re-date the heading. The prior snapshot remains valid for engine internals and the full bug inventory; this file supersedes only the sections it touches._
