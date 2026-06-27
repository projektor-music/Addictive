# Addictive — Codebase Overview
_Generated: 2026-06-26. Last updated: 2026-06-27. Revisit after each major feature sprint._

---

## 1 — Project Snapshot

**Addictive** is an additive synthesis VST3 / Standalone plugin built with JUCE 8 and CMake, targeting Windows (MSVC / VS2022), compiled as C++20. The synthesis engine generates audio by summing up to 512 harmonics per voice using a second-order digital resonator; each harmonic has an independent volume (0–1) and phase (0–1) parameter. That yields 1024 APVTS parameters for harmonics alone, plus 5 tuning parameters, for a total of 1029 at the time of writing.

**Build layout:**
```
Addictive/
  src/          — all C++ source (CMake globs recursively, CONFIGURE_DEPENDS)
  res/          — fonts (.otf) and skins (.json), embedded as BinaryData at build time
  lib/JUCE/     — JUCE 8 as a git submodule
  scripts/      — PowerShell workflow scripts
  docs/         — dated developer notes (this file)
  cmake-build-debug-visual-studio/   — CLion Debug output (gitignored)
```

Skins are loaded from `BinaryData::Default_json` at startup via `GraphicsImporter::loadFromString()`, so the plugin has no runtime file dependency after build.

---

## 2 — Conventions Assessment

| Convention | Status | Notes |
|-----------|--------|-------|
| `#pragma once` | ✅ Everywhere | Consistent across all files |
| Split `.h` / `.cpp` | ✅ Consistent | Header-only exceptions: `Constants.h`, `ParameterConfigs.h` (appropriate) |
| `JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR` | ✅ Present | On all JUCE `Component` subclasses |
| camelCase methods | ✅ Consistent | — |
| File structure | ✅ **Fixed** | All 36 `.cpp` and `.h` files now follow a uniform structure. **`.cpp`:** file header block → `#include`s → `//====` → first function (no further separators). **`.h`:** file header block → `#pragma once` → `#include`s → `//====` / `/*` / `*/` → class/namespace. Removed: all mid-file `//====` section separators, empty Projucer `/**/` class-comment blocks, corrupted en-dash decorator lines, JUCE template boilerplate comments, and WHAT-style labels (`// Constructor`, `// Singleton accessor`, etc.). Only WHY comments are kept (non-obvious ordering constraints, dangerous patterns, algorithm context). |
| American "Color" spelling | ✅ **Fixed** | Renamed `ColourManager` → `ColorManager` (+ `Colour_1` → `Color_1`, `colourMap` → `colorMap`) across all 22 files. Note: JUCE's own `juce::Colour` type keeps British spelling — only our code is standardised. |
| `getAudioProcessorValueTreeState()` | ✅ **Fixed** | Typo "Proscessor" corrected in `ParameterRegistry.h/.cpp`, `HarmonicEditor.cpp`, `TuningComponent.cpp`. |
| `frequencyOffsetID` | ✅ **Fixed** | Was `FrequencyOffsetID` (PascalCase). Renamed to camelCase in `ParameterConfigs.h` and `TuningComponent.cpp`. |
| `testGenerator` | ℹ️ Intentional | `PluginEditor.h` — kept deliberately; will be renamed once the full plugin structure is built out. |
| `recurrenceCoefficients` | ✅ **Fixed** | Typo `reccuranceCoefficients` corrected in `OvertoneEngine.h/.cpp`. |

---

## 3 — Architecture & Structure

### Layer diagram
```
PluginProcessor ──► ParameterRegistry ──► APVTS (1024+ params)
     │                    │
     └──► OvertoneEngine  └──► ParameterConfigs (IDs / defaults)

PluginEditor ──► OvertoneComponent ──► HarmonicEditor    (✅ implemented)
                                   ──► TuningComponent   (⚠️  stub)
                                   ──► WaveformDisplay   (❌ not yet created)
                                   ──► OutputPanel       (❌ not yet created)

Singletons: ColorManager, FontManager
Resources:  BinaryData (fonts + skins embedded by CMake)
```

### What works well
- The `ParameterRegistry` / `ParameterConfigs` separation is clean — IDs and defaults are defined once and referenced everywhere rather than sprinkled as string literals.
- `BinaryData` embedding removes any runtime file path dependency; skin and fonts always load.
- The `CONFIGURE_DEPENDS` CMake glob means adding a source file just requires dropping it in `src/` — no `CMakeLists.txt` edit needed.
- `HarmonicEditor` correctly separates the APVTS listener (parameter→UI direction) from the `onValueChange` lambda (UI→APVTS direction), avoiding feedback loops.

### Structural concerns

**Parameter registration mismatch (breaking):**  
`ParameterRegistry::createParameterLayout()` only adds harmonic volume and phase parameters. The tuning parameters (`octave`, `semitone`, `cent`, `coarsePitch`, `frequencyOffset`) are defined in `ParameterConfigs.h` but are **never added to the APVTS layout**. `TuningComponent` has a `jassert` that will fire immediately when it tries to look them up. This must be fixed before `TuningComponent` is wired into the editor.

**Singleton coupling:**  
`ColorManager` and `FontManager` are accessed via global `getInstance()` calls throughout every UI file. This works fine for a single-editor plugin but makes unit testing any component in isolation impossible. Not urgent, but worth keeping in mind if a test harness is ever added.

**PanelComponent responsibility creep:**  
`PanelComponent` has an 11-parameter constructor and contains header rendering, gradient bar decorations, close/minimize button logic, a floating drag bar (incomplete), and child layout. It is the heaviest component in the codebase. Future refactor candidate: split header/decoration into a dedicated `HeaderComponent`.

---

## 4 — Bug Inventory

Ordered by severity. Fix items 1–3 before implementing TuningComponent; fix 4–5 before shipping.

| # | Severity | File | Description |
|---|----------|------|-------------|
| 1 | ~~**CRASH**~~ ✅ **FIXED** | `ParameterRegistry.cpp` | Tuning params now registered: `AudioParameterInt` for `octave`/`semitone`/`cent`/`frequencyOffset`, `AudioParameterFloat` for `coarsePitch`. |
| 2 | **BUG** | `ButtonComponent.cpp:90` | `false;` is a bare expression statement — hover state never clears on `mouseExit`. Should be `hovering = false;`. |
| 3 | ~~**MISSING**~~ ✅ **FIXED** | `TuningComponent.cpp` | All 5 `DraggableTextLabel` children visible and laid out. `resized()` places them in the top half with 6px gaps; widths weighted (octave 4, semitone 4, cent 4, coarsePitch 6, frequencyOffset takes remainder from totalWeight 25). |
| 4 | **UNSAFE** | `OvertoneEngine` | `activeNotes` vector is accessed from both the audio thread (`readSample`) and the MIDI/message thread (`noteOn`, `noteOff`, `clear`) with no synchronization (no lock, no lock-free queue). A note event arriving during audio processing is undefined behaviour. |
| 5 | **LEAK** | `OvertoneEngine` | Inactive notes (`isActive = false`) are never removed from the `activeNotes` vector. After enough note-off events, the vector silently grows and `readSample` iterates dead entries every audio callback. |
| 6 | **STUB** | `PluginProcessor.cpp` | `getStateInformation()` and `setStateInformation()` are empty. Plugin state (harmonic volumes/phases, tuning) will not persist between DAW sessions. |
| 7 | ~~**STUB**~~ ✅ **FIXED** | `DraggableTextLabel.cpp` | All mouse handlers implemented: `mouseDown` captures start Y + normalised value; `mouseDrag` maps vertical delta via `Constants::draggableTextLabelSensitivity` (0.0005f); `mouseUp` ends gesture; `mouseDoubleClick` resets to default. |
| 8 | **DEAD** | `GraphicsImporter.cpp` | `save()` always returns `true` and does nothing. Either implement or remove. |
| 9 | **DEAD** | `BoxSliderLookAndFeel.h/.cpp` | `slopeAmount` field has a getter/setter but is never read inside `drawLinearSlider()`. |
| 10 | **DEAD** | `BoxSliderComponent.h/.cpp` | `modulatable` and `reverseValue` member fields are declared and stored but never used in `paint()` or any other method. |
| 11 | **UB** | `BoxSliderComponent`, `ButtonComponent`, `BoxSliderLookAndFeel` | Default constructors leave `ColorManager::Type` enum members uninitialised. Calling `paint()` on a default-constructed instance reads garbage. |
| 12 | **THREADING** | `FontManager.cpp` | Lazy font loading in `get()` is not synchronized. Two threads calling `get()` simultaneously before fonts are loaded will race. |
| 13 | **DEAD** | `DraggableTextLabel.cpp:63` | Leftover `DBG()` call in `paint()` used to diagnose italic font issue. Remove before shipping. |
| 14 | **BUG** | `TuningComponent.cpp:63` | Comment says `"4+4+4+6+6 = 24"` but `totalWeight` is 25 and the actual weights are 4/4/4/6/7 — comment is wrong. |

---

## 5 — Code Duplication

Three sites to consolidate when convenient (not urgent, but each is a maintenance hazard):

### 5.1 Harmonic decay formula
`0.67f / (index + 1)` appears in:
- `ParameterConfigs::harmonicVolumeDefault()` (as the default parameter value)
- `HarmonicEditor::calculateSlopedSliderValue()` line ~293 (as the "default" used for slope math)

The two must stay in sync. The second site should call `ParameterConfigs::harmonicVolumeDefault(harmonicIndex)` instead of re-computing.

### 5.2 Slider fill painting
`BoxSliderComponent::paint()` and `BoxSliderLookAndFeel::drawLinearSlider()` both implement the same "fill from bottom (vertical) / fill from left (horizontal)" box-fill logic. The two implementations need to stay manually in sync. Preferred fix: `BoxSliderComponent::paint()` calls `BoxSliderLookAndFeel::drawLinearSlider()`, or both delegate to a free function.

### 5.3 Snap constant
`0.03f` (snap threshold) appears in:
- `HarmonicEditor.h` — `Layout::snapAmount` (used correctly)
- `OvertoneComponent.cpp` — a local `static constexpr` that is never referenced
- Hard-coded inside the `onValueChange` lambda comparisons in `HarmonicEditor.cpp`

The lambda uses the Layout member, so those are fine. The OvertoneComponent copy is dead code and should be removed.

---

## 6 — Magic Numbers Reference

A catalogue for future extraction to named constants. Do not extract prematurely — wait until a constant needs to change or be reused.

**Why the `k` prefix?**  
The `k` prefix (from the German/Greek _Konstante_) is a long-standing C++ convention for named constants — popularised by Google's C++ style guide and common in audio/DSP codebases. It visually separates constants from variables at a glance (`kSnapThreshold` is obviously not mutable; `snapThreshold` could be either), and avoids collisions with types or enum values that often use PascalCase. It's one letter with high signal: if you see `k` at the start of an identifier you immediately know it's a compile-time or file-scope constant.

| Value | File / Location | Suggested name |
|-------|----------------|----------------|
| `0.67f` | `ParameterConfigs.h`, `HarmonicEditor.cpp` | `kHarmonicDecayBase` |
| `0.03f` | `HarmonicEditor.h` (snapAmount) | `kSnapThreshold` |
| `150.0f` | `HorizontalViewport.cpp` (scroll speed) | `kScrollSpeed` |
| `7`, `8` | `PanelComponent.cpp` (header character width estimates) | `kCharWidthEstimate`, `kBarWidthEstimate` |
| `1300`, `700` | `PluginEditor.cpp` (initial window size) | `kDefaultWindowWidth`, `kDefaultWindowHeight` |
| `0.6f` | `PluginEditor.cpp` (modulator panel split) | `kModulatorDivider` |
| `28` | `PluginEditor.cpp` (header bar height) | `kHeaderHeight` |
| `32` | `PluginProcessor.cpp` (max polyphony) | `kMaxPolyphony` |

---

## 7 — OvertoneEngine (description only — algorithm changes deferred)

> **Note:** No changes will be made to the synthesis algorithm until external feedback on vectorization is received. This section is purely descriptive.

### Algorithm
The engine implements a **second-order digital resonator** (also called a recursive sinusoidal oscillator). For each active MIDI note:

1. On `noteOn`, 512 harmonic recurrence coefficients are pre-computed:  
   `coeff[k] = 2 × cos(2π × noteFreq × (k+1) / sampleRate)`
2. Per audio sample (`readSample`), for each active note and each harmonic k:  
   `y = coeff[k] × y_prev - y_prev2`  
   The output `y` is scaled by the harmonic's volume parameter and summed.
3. A Nyquist guard skips harmonics whose frequency exceeds `sampleRate / 2`.
4. All active note outputs are summed to mono.

Each `ActiveNote` stores two `std::array<double, 512>` for the two-sample history (`lastSample`, `secondLastSample`) plus one for coefficients, and two `std::array<float, 512>` for volumes and phases read from the APVTS — approximately 10 KB per voice.

### Performance notes (observation only)
At 48 kHz, 512 harmonics, 4 simultaneous voices: ~100 million multiply-add operations per second. This is the dominant CPU cost of the plugin and the primary candidate for SIMD once the algorithm decision is made.

### Code style issues (safe to fix independently of algorithm)
- ~~`reccuranceCoefficients`~~ — ✅ Fixed: renamed to `recurrenceCoefficients` in `OvertoneEngine.h/.cpp`
- Missing space: `for (int harmonicIndex = 0;harmonicIndex < ...)` line 124
- Threading: see Bug #4 and #5 in the bug inventory above

---

## 8 — CMakeLists.txt Assessment

| Item | Status | Notes |
|------|--------|-------|
| CMake minimum version | ✅ 3.22 | Reasonable; not bleeding-edge |
| C++ standard | ✅ C++20 | Enabled with `REQUIRED` |
| JUCE as submodule | ✅ | Pinned via git; reproducible |
| `CONFIGURE_DEPENDS` on globs | ✅ | Auto-reconfigures on file add/remove |
| PRIVATE/PUBLIC linking | ✅ | Correctly scoped |
| JUCE recommended flags | ✅ | Warnings, LTO, config flags all included |
| Hardcoded paths in scripts | ✅ **Fixed** | `launch_host_debug.ps1` now falls back to CLion's bundled cmake (`C:\Program Files\JetBrains\...\cmake.exe`) when cmake is not on PATH, searched dynamically so it survives CLion version upgrades. AudioPluginHost path corrected to `C:\Users\Projektor\JUCE\extras\AudioPluginHost\...` (was wrongly pointing into `lib/JUCE/`). |
| Missing `.gitignore` entries | Minor | `compile_commands.json` (CLion/clangd artefact) not listed |

---

## 9 — What's Next

Implementation order for upcoming features:

### 9.1 — Register tuning parameters ✅ DONE
`AudioParameterInt` for `octave`/`semitone`/`cent`/`frequencyOffset` and `AudioParameterFloat` for `coarsePitch` are registered in `ParameterRegistry::createParameterLayout()`.

### 9.2 — TuningComponent ✅ DONE
All 5 labels visible, laid out in `resized()`, mouse handlers fully implemented. `TuningComponent` exposes `defaultWidth = 200 / defaultHeight = 120` for parent-level scaling via `setTransform`.

### 9.3 — Move `decimalPlaces` into `ParameterConfigs`
Currently hardcoded per-parameter in `TuningComponent.cpp` when constructing each `DraggableTextLabel`. Should live in `ParameterConfigs.h` alongside the ID and range, so any component that displays a parameter can look it up in one place rather than duplicating the knowledge.

### 9.4 — Config-driven UI layout
Currently panel layout (which panels shrink on resize, split ratios, tab bar height, modulator divider) is scattered as magic numbers and booleans across `PluginEditor.cpp`, `OvertoneComponent.cpp`, and `PanelComponent` constructor arguments. Goal: one central UI config namespace/struct (alongside `Constants.h` or its own `UIConfig.h`) that holds:
- Default plugin dimensions and resize limits
- Panel split ratios and resize priority (fixed vs. stretchy)
- Tab bar and header heights
- Any other structural layout constants

Each component's `resized()` reads from this config rather than embedding literals. This also reduces the `PanelComponent` 11-parameter constructor — layout decisions move into the config, not the constructor call-site. Note: this shifts the problem rather than eliminating it, so design the config structure carefully before implementing.

### 9.5 — HeaderComponent
Split the header strip (title label, close/minimize buttons, gradient bar decoration, drag handle) out of `PanelComponent` into a dedicated `HeaderComponent`. `PanelComponent` then owns one `HeaderComponent` child and delegates all header rendering to it. This is a prerequisite for cleanly reducing `PanelComponent`'s constructor arity (see 9.4).

### 9.6 — Waveform display
New component. Needs a mechanism to receive audio data from the engine without blocking the audio thread. Recommended approach: a lock-free ring buffer in `PluginProcessor` filled during `processBlock`, read by the display component on a timer. Alternatively, snapshot the harmonic parameters and render a synthetic waveform in the UI thread (cheaper, slightly inaccurate for real output).

### 9.7 — Output panel (right of HarmonicEditor)
New component. `OvertoneComponent::resized()` already has layout fraction comments (`1/7 tuning, 2/7 waveform, 4/7 harmonic`) — adjust to accommodate a right-side output strip. Content: level meter (peak/RMS from processBlock), possibly waveform display if not placed in the main area.

---

_End of overview. Correct any inaccuracies directly in this file and re-date the heading._
