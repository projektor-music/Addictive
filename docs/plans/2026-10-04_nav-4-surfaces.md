# Keyboard navigation 4 — Every surface's levels

Declares which panels and sections are levels, so the editor's tree has the shape the developer navigates rather than one flat list per region.

## Status

- FINISHED 2026-10-04; all three chapters committed.
- Order: nav-1-substrate → nav-2-parameters → nav-3-menus → **nav-4-surfaces** → nav-5-graphs → nav-6-accessibility-and-help.
- Next: nav-5-graphs.
- Drift: none found (re-validated 2026-10-04 before starting).

## Decisions

- (D) The keyboard strip's piano keys are not navigable; playing from the computer keyboard stays the QWERTY toggle's job.
- A level is a bordered panel or card; the groups inside one are flattened into it, so no level holds a single child.
- The resulting tree, with everything not named flattened into its nearest level:
  - Plugin header (region): four tab buttons, preset Back, Forward, preset dropdown, menu button.
  - Tab content (region) → `OvertoneComponent` → its header's stops, `TuningPanelComponent`, `HarmonicEditor`, `WaveformDisplayComponent`, `OutputSectionComponent`, `EffectsStripComponent` → `HarmonicGlobalsComponent` and five `InsertSlotComponent`s.
  - Modulation dock (`modulatorPanel`) → its header's stops, the chips, `AhdsrComponent`, `LfoComponent`, `ModWheelComponent`.
  - Keyboard strip (`KeyboardStripComponent`): the voice section's fields and toggles, both wheels, both bend fields, both scale menus.
  - Every `FloatingWindowComponent` and the `ParameterPopupComponent` are levels, which makes each a root of its own.
- An insert slot's Enter does what its click does (the picker when empty, the expanded editor over an effect that has one); its Alt+Enter opens the move menu, as a right click on its header does.
- The effects strip declares its slots in on-screen order, because a drag reorders the slots without reordering the components.

## Files to be touched

| File | Change |
|---|---|
| `src/Generate/Overtone/OvertoneComponent.cpp` | Level |
| `src/Generate/Overtone/TuningPanelComponent.cpp` | Level |
| `src/Generate/Overtone/Units/HarmonicEditor.cpp` | Level |
| `src/Generate/Overtone/Units/WaveformDisplayComponent.cpp` | Level |
| `src/Graphics/Units/OutputSectionComponent.cpp` | Level |
| `src/Generate/Overtone/Units/EffectsStripComponent.h` / `.cpp` | Level; on-screen order |
| `src/Generate/Overtone/Units/HarmonicGlobalsComponent.cpp` | Level |
| `src/Generate/Overtone/Units/InsertSlotComponent.h` / `.cpp` | Level; `activate()`, `activateAlternative()` |
| `src/Modulation/Ahdsr/AhdsrComponent.cpp` | Level |
| `src/Modulation/Lfo/LfoComponent.cpp` | Level |
| `src/Modulation/ModWheel/ModWheelComponent.cpp` | Level |
| `src/Keyboard/KeyboardStripComponent.cpp` | Level |
| `src/Graphics/Components/General/FloatingWindowComponent.cpp` | Level |
| `src/Graphics/Units/ParameterPopupComponent.cpp` | Level |
| `docs/human-documentation/src/` | The docs of every source file above |

## 1. The generator

Not testable: which component is a level is structure verified by navigating it (testing rule 2).

- [x] Add `setNavigationLevel(true);` to the constructors of `OvertoneComponent`, `TuningPanelComponent`, `WaveformDisplayComponent`, `OutputSectionComponent`, `HarmonicGlobalsComponent` and `InsertSlotComponent`, each with the comment `// A navigation level: a bordered section the keyboard steps into.`
- [x] Add `setNavigationRole(Role::Level);` to the constructors of `HarmonicEditor` and `EffectsStripComponent`, with the same comment.
- [x] `EffectsStripComponent` overrides `getNavigationChildren()`, documented `The locked slot and the insert slots in on-screen order, since a reorder moves slots without reordering components.`, returning `lockedSlot` then the visible `insertSlots` sorted by `getX()`.
- [x] `InsertSlotComponent` adds, documented one line each as in the Decisions:

```cpp
    bool activate() override;
    bool activateAlternative() override;
```

  `activate`: empty calls `openPicker()` and returns true; otherwise with `description.hasExpandedEditor && layer != nullptr` calls `openExpandedEditor()` and returns true; else false. `activateAlternative`: `openMoveMenu(); return true;`.
- [x] Commit `feat(navigation): the generator's sections are levels`; tick; update Status.

## 2. The dock, the strip, windows and the popup

Not testable, for chapter 1's reason.

- [x] Add `setNavigationLevel(true);` with chapter 1's comment to the constructors of `AhdsrComponent`, `LfoComponent`, `ModWheelComponent` and `FloatingWindowComponent`.
- [x] Add `setNavigationRole(Role::Level);` with chapter 1's comment to the constructors of `KeyboardStripComponent` and `ParameterPopupComponent`.
- [x] Confirm `PianoKeysComponent` still sets no role, so the strip skips it.
- [x] Commit `feat(navigation): the dock cards, the keyboard strip, windows and the popup are levels`; tick; update Status.

## 3. Documentation

- [x] Update the docs of every source file in the table under `docs/human-documentation/src/`.
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`; fix every finding.
- [x] Commit `docs: the keyboard-navigation tree`; tick; set Status to finished and nav-5-graphs as next.
