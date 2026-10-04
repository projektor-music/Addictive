# Manual 3 — Anchors and chrome

Gives every on-screen element a stable manual anchor and marks the view-changing chrome that keeps working in manual mode (design: `docs/plugin-vision.md` §9 "Implementation design").

## Status

- **Finished** 2026-10-04; manual-4 is now the active plan of the set.
- Last completed: chapter 5.
- Next: nothing.
- Drift: `scripts/check_comments.py` bans the words "chapter", "plan" and ".md" in comments, so every comment this plan quotes is reworded around them (for example "manual file", "contents file", "Markdown page").

## Files to be touched

| File | Change |
|---|---|
| `src/Manual/ManualAnchor.h/.cpp` | new |
| `src/Manual/ManualAnchors.h/.cpp` | new |
| `src/Core/Parameters/EditableParameter.h` | `getStorageId()` |
| `src/Core/Parameters/ApvtsEditableParameter.h/.cpp` | implements it |
| `src/Core/Parameters/DomainStateEditableParameter.h/.cpp` | implements it |
| `src/Core/Parameters/DomainStateRegistry.h/.cpp` | `getId(Handle)` |
| `src/PluginEditor.cpp` | anchors and chrome on the editor's own children; the two manual-2 literals |
| `src/Graphics/Units/PresetBrowserComponent.cpp`, `TuningComponent.cpp`, `MusicalScaleComponent.cpp`, `OutputSectionComponent.cpp`, `ParameterPopupComponent.cpp`, `ModulationRowComponent.cpp` | anchors |
| `src/Graphics/Components/General/HeaderComponent.cpp`, `FloatingWindowComponent.cpp` | anchors, chrome |
| `src/Graphics/Components/CurveEditorComponent.cpp` | default anchors |
| `src/Generate/Overtone/OvertoneComponent.cpp`, `Units/HarmonicEditor.cpp`, `Units/WaveformDisplayComponent.cpp`, `Units/EffectsStripComponent.cpp`, `Units/HarmonicGlobalsComponent.cpp`, `Units/InsertSlotComponent.cpp`, `Units/RemapEditorComponent.cpp` | anchors |
| `src/Modulation/ModulationBarComponent.cpp`, `Ahdsr/AhdsrComponent.cpp`, `Ahdsr/AhdsrGraphComponent.cpp`, `Lfo/LfoComponent.cpp`, `ModWheel/ModWheelComponent.cpp` | anchors, chrome |
| `src/Keyboard/KeyboardStripComponent.cpp`, `VoiceSectionComponent.cpp`, `KeyboardScaleComponent.cpp` | anchors |
| `src/Console/ConsoleComponent.cpp` | anchors |
| `src/Manual/ManualViewerComponent.cpp` | chrome |
| `src/Tests/UnitTests/ManualCoverageTests.cpp` | the live-tree section |
| `docs/structure.md`, `docs/glossary.md`, `docs/conventions.md` | updated |

## Shared rules for every chapter

- Create files with `python scripts/new_file.py --name <Name> --type cpp --dest src/Manual`.
- Run `python scripts/check_comments.py` before each commit; it must report 0 findings.
- Each new `src/` file gets a mirrored doc and a `docs/structure.md` line in the same commit.
- An anchor is set with `ManualAnchor::set(*child, ...)` right after the child is constructed, never later in `resized()`.
- A chapter component sets its own anchor in its own constructor; only the editor's plain panels (`mainPanel`, `generatePanel`, `mixPanel`, `effectPanel`, `matrixPanel`, `modulatorPanel`) are anchored by the editor.
- Never set an anchor on a widget whose parameter or domain-state ID already names it, unless the table below says to override.

---

## 1. Anchor helpers and the anchor list

One helper resolves any component to its anchor, and one header owns every hand-written anchor string.

- [x] Add to `EditableParameter.h`, after `getDefaultValue()`:

```cpp
/**
    The stable ID of the stored value -- a parameter ID or a domain-state entry ID -- or empty when it has none.

    Every element of one domain-state array answers the same ID, so a whole array is one manual entry.
*/
[[nodiscard]] virtual juce::String getStorageId() const { return {}; }
```

- [x] `ApvtsEditableParameter` overrides it to return `parameter.getParameterID()`.
- [x] Add `[[nodiscard]] juce::String getId(Handle handle) const;` to `DomainStateRegistry` ("The ID `handle` was resolved from, or empty for an invalid handle."), implemented through `entryFor(handle)`.
- [x] `DomainStateEditableParameter` overrides `getStorageId()` to return `registry.getId(handle)`.
- [x] Create `src/Manual/ManualAnchor.h`:

```cpp
#pragma once
#include <JuceHeader.h>

/** How a component names its manual entry, and whether manual mode leaves it working. */
namespace ManualAnchor
{
    /** Gives `component` the anchor `anchor`, stored as its componentID. */
    void set(juce::Component& component, const juce::String& anchor);

    /** `component`'s componentID, else its edited value's storage ID when it is a ParameterEditable, else empty. */
    [[nodiscard]] juce::String of(juce::Component& component);

    /** Marks `component` and everything inside it as chrome, which manual mode never intercepts. */
    void markChrome(juce::Component& component);

    /** Whether `component` or any ancestor is marked chrome, or is a juce::ScrollBar. */
    [[nodiscard]] bool isWithinChrome(const juce::Component* component);
}
```

- [x] Implement it with the property name `"manualChrome"` in `component.getProperties()`; `isWithinChrome` walks `getParentComponent()` up to null.
- [x] Create `src/Manual/ManualAnchors.h` declaring, inside `namespace ManualAnchors`, one `inline const juce::String` per anchor below (C++ name = the part after the last dot, prefixed by its chapter where needed to stay unique, e.g. `headerTabMix`; `interface` is named `interfaceChapter` because `interface` is a Windows macro), plus `/** Every hand-written anchor, chapters included, for the coverage test. */ [[nodiscard]] juce::StringArray all();` implemented in `ManualAnchors.cpp` from the same constants:

| Anchor | Kind | Placed on |
|---|---|---|
| `interface` | chapter | the editor's `mainPanel` |
| `manual` | chapter, document only | — |
| `keyboardNavigation` | chapter, document only | — |
| `header` | chapter, document only | — |
| `header.tabGenerate` / `header.tabMix` / `header.tabEffect` / `header.tabAssign` | entries | the four tab buttons; `header.tabMix`, `header.tabEffect` and `header.tabAssign` also on `mixPanel`, `effectPanel`, `matrixPanel` |
| `header.manualMode` | entry | the manual-mode button (manual-4) |
| `presetBrowser` | chapter | every `PresetBrowserComponent`, in its constructor |
| `presetBrowser.previous` / `.next` / `.preset` / `.menu` | entries | back button, forward button, preset dropdown, menu button |
| `panel` | chapter, document only | — |
| `panel.close` / `panel.minimize` / `panel.popOut` | entries | `HeaderComponent`'s close, minimize and pop-out buttons |
| `generate` | chapter | the editor's `generatePanel` |
| `overtone` | chapter | `OvertoneComponent` |
| `tuning` | chapter | `TuningComponent` |
| `musicalScale` | chapter | `MusicalScaleComponent` |
| `harmonicEditor` | chapter | `HarmonicEditor` |
| `harmonicEditor.zoom` / `harmonicEditor.slope` | entries | `zoomSlider`, `slopeSlider` |
| `waveform` | chapter | `WaveformDisplayComponent` |
| `waveform.viewComputed` / `.viewMeasured` / `.viewSpectrum` | entries | `viewButtons[0..2]` |
| `waveform.scale` / `waveform.time` | entries | `scaleMenu`, `timeMenu` |
| `output` | chapter | `OutputSectionComponent` |
| `effectsStrip` | chapter | `EffectsStripComponent` |
| `harmonicGlobals` | chapter | `HarmonicGlobalsComponent` |
| `insertSlot` | chapter | every `InsertSlotComponent` |
| `insertSlot.targetVolume` / `.targetPhase` / `.targetRatio` | entries | `toggles[0..2]`, set when built in `rebuildFace()` |
| `insertSlot.depthVolume` / `.depthPhase` / `.depthRatio` | entries | `depths[0..2]`, overriding the block's parameter ID |
| `insertSlot.popOut` | entry | `popOutButton` |
| `remap` | chapter | `RemapEditorComponent`, in its constructor, overriding the curve default |
| `modulation` | chapter | the editor's `modulatorPanel` |
| `modulation.chip` | entry | every `ModulationChipComponent`, in `ModulationBarComponent` |
| `ampEnv` | chapter | `AhdsrComponent` |
| `ampEnv.graph` / `ampEnv.fit` / `ampEnv.scroll` | entries | `graph`, the graph's `fitButton`, `scrollBar` |
| `lfo` | chapter | `LfoComponent` |
| `lfo.popOut` | entry | `popOutButton` |
| `modWheelCard` | chapter | `ModWheelComponent` |
| `parameterPopup` | chapter | `ParameterPopupComponent` |
| `parameterPopup.value` | entry | `valueField` |
| `modulationRow` | chapter | `ModulationRowComponent` |
| `modulationRow.depth` / `.bipolar` / `.remove` | entries | `depthField` (overriding), `bipolarToggle`, `removeButton` |
| `keyboard` | chapter | `KeyboardStripComponent` |
| `keyboard.keys` | entry | `keys` |
| `voices` | chapter | `VoiceSectionComponent` |
| `voices.qwerty` | entry | `keyboardButton` |
| `keyboardScale` | chapter | `KeyboardScaleComponent` |
| `console` | chapter | `ConsoleComponent` |
| `console.menu` / `.terminal` / `.entry` / `.send` | entries | `menuButton`, `terminal`, `entry`, `sendButton` |

- [x] Commit: `feat(manual): manual anchors and the anchor list`.

Not testable on its own; chapter 2 tests what it is for.

## 2. The live-tree test

Every interactive element must resolve to an anchor, or manual mode has nothing to show for it.

- [x] Add `beginTest("every element in a built editor has an anchor")` to `ManualCoverageTests.cpp`: build a real processor and editor exactly as `EditorLayoutTests`' last case does (restoring the saved window size afterwards), walk every descendant of the editor including hidden ones, and `expect` that every `Navigable` whose role is `Leaf` gives a non-empty `ManualAnchor::of()`, naming the component's `getTitle()` and class name in the failure message.
- [x] Add `beginTest("hand-written anchors are unique")` asserting `ManualAnchors::all()` holds no duplicates.
- [x] Run `python scripts/run_unit_tests.py --filter ManualCoverage` and confirm the live-tree case fails, listing the unanchored leaves.
- [x] Commit: `test(manual): every element must have an anchor`.

## 3. Placing the anchors

The table's anchors, plus the IDs a widget without a `ParameterEditable` must be given by hand.

- [x] Place every anchor in chapter 1's table at the named component, including the two `PluginEditor.cpp` literals from manual-2 (`"overtone"`, `"modulation"`), which become `ManualAnchors::overtone` and `ManualAnchors::modulation`.
- [x] Give these widgets their stored value's ID as an explicit anchor, using the existing `ParameterConfigs`/`DomainStateConfigs` constants:

| Widget | Anchor constant |
|---|---|
| `MusicalScaleComponent` `keyMenu`, `scaleMenu`, `coarseToggle`, `frequencyToggle` | `oscScaleKeyID`, `oscScaleTypeID`, `oscScaleCoarseID`, `oscScaleFreqOffsetID` |
| `OutputSectionComponent` `muteToggle`, `invertToggle`, `hardClipToggle`, `softClipToggle` | `oscMuteID`, `oscPolarityID`, `oscHardClipID`, `oscSoftClipID` |
| `LfoComponent` `triggerMenu`, `timebaseMenu` | `lfo1TriggerID`, `lfo1TimebaseID` |
| `KeyboardStripComponent` `pitchWheel`, `modWheel` | `ParameterConfigs::pitchBendID`, `ParameterConfigs::modWheelID` |
| `VoiceSectionComponent` `legatoButton`, `scaledButton`, `overlapButton` | `legatoID`, `glideScaledID`, `glideOverlapID` |
| `KeyboardScaleComponent` `keyMenu`, `scaleMenu` | `keyboardScaleKeyID`, `keyboardScaleTypeID` |

- [x] In `CurveEditorComponent`'s constructor, set its own anchor to `domainState.getId(curveHandle)`, and the snap toggle's to `domainState.getId(grid->snapEnabled)` when a grid exists, so the LFO editor answers `lfo1Curve`/`lfo1Snap` and the mod wheel's answers `modWheelCurve`.
- [x] Run the filter until both chapter-2 cases pass.
- [x] Commit: `feat(manual): every element carries a manual anchor`.

## 4. Chrome

The view-changing controls stay live in manual mode, so they are marked once at construction.

- [x] `ManualAnchor::markChrome` on: the four tab buttons (editor); `HeaderComponent`'s `minimizeButton`; `AhdsrComponent`'s `scrollBar`; `FloatingWindowComponent`'s header and `resizeGrip`; `ManualViewerComponent` itself in its constructor.
- [x] Commit: `feat(manual): view-changing chrome is marked`.

Not testable: chrome only matters once manual-4's overlay reads it.

## 5. Documentation

- [x] `docs/glossary.md` **Manual anchor**: add that a hand-written anchor lives in `ManualAnchors.h`; add **Chrome (manual mode)** — a view-changing control that keeps working while manual mode is armed.
- [x] `docs/conventions.md` "Manual & preset system": add "Every new interactive element gets an anchor at construction; `ManualCoverageTests` fails until it does."
- [x] `docs/structure.md`: add `ManualAnchor` and `ManualAnchors`.
- [x] Tick every box, set Status to finished, set manual-4's Status to active and remove its ⛔ banner.
- [x] Commit: `docs(manual): record anchors and chrome`.
