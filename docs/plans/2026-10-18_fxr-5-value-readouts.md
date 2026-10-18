# fxr-5 — Value readouts in the effect editors

> ⛔ **Do not start this plan yet.** Order: fxr-1 → fxr-2 → fxr-3 → fxr-4 → **fxr-5**. Start it only once fxr-4 is finished and this banner has been replaced by an Active status.

Every knob in an effect editor window gets a draggable value field, because the windows have no value readouts (2026-10-18 effects-testing notes).

## Status

- Not started.
- Drift: none; validated against the code on 2026-10-18.

## Settled decisions

- Readouts go in the eight editor windows only; the canvas cards keep their size (developer, 2026-10-18).
- One shared `EffectKnobCellComponent` holds a knob, its name and its value field, so the nine knob sites cannot drift apart.
- The cell stacks knob, name, then value, as the amp envelope's stage columns do.
- The knob and its field share one modulation target and one manual anchor, as the amp envelope's pair does.
- A cell is 72 x 80, the old 64 px cell plus a 16 px value row, and every editor's preferred size grows with it, so the windows still open with every parameter in view.

## Files to be touched

| File | Change |
|---|---|
| `src/Effects/Canvas/EffectKnobCellComponent.h/.cpp` | New |
| `src/Graphics/Configs/ConfigKeys.h` | `EffectEditorValueField` |
| `src/Graphics/Configs/ConfigFactory.cpp` | Its config |
| `src/Effects/Canvas/GenericEffectEditorComponent.h/.cpp` | Cells |
| `src/Effects/Chorus/ChorusEditorComponent.h/.cpp` | Cells |
| `src/Effects/Compressor/CompressorEditorComponent.h/.cpp` | Cells; height takes the taller of graph and grid |
| `src/Effects/Delay/DelayEditorComponent.h/.cpp` | Cells |
| `src/Effects/Distortion/DistortionEditorComponent.h/.cpp` | Cells |
| `src/Effects/Filter/FilterEditorComponent.h/.cpp` | Cells |
| `src/Effects/Reverb/ReverbEditorComponent.h/.cpp` | Cells |
| `src/Effects/Eq/EqEditorComponent.h/.cpp` | Cells for Output and Gain Scale |
| `src/Effects/Eq/EqBandStripComponent.h/.cpp` | Cells for Freq, Gain and Q |
| `docs/structure.md`, `docs/glossary.md`, `docs/human-documentation/src/...` | Docs |

## 1. The cell

Not testable: the chapter is layout and wiring whose values are read off the implementation (testing rule 2).

- [ ] Create the pair with `python scripts/new_file.py --name EffectKnobCellComponent --type component --dest src/Effects/Canvas`.
- [ ] In `ConfigKeys.h`, add `EffectEditorValueField,` at the end of `TextLabelDraggableType`, with the comment `// An effect editor window's value field under each knob`.
- [ ] In `ConfigFactory.cpp`, after the `AhdsrTextLabelDraggable_Sustain` entry, add:
  ```cpp
  textLabelDraggableConfigs.emplace(EffectEditorValueField,
      TextLabelDraggableConfig(AhdsrTextLabelDraggable_Background, AhdsrTextLabelDraggable_Outline,
                               AhdsrTextLabelDraggable_ValueDisplay, FontManager::Main, 14, 1.0f, 0.0025f,
                               std::nullopt, std::nullopt, AhdsrTextLabelDraggable_Margin));
  ```
- [ ] Write `EffectKnobCellComponent.h`:
  ```cpp
  #pragma once

  #include <JuceHeader.h>

  #include "Core/Parameters/ApvtsEditableParameter.h"
  #include "Effects/Canvas/EffectUiContext.h"
  #include "Graphics/Components/BaseComponent.h"
  #include "Graphics/Components/General/TextLabelStaticComponent.h"
  #include "Graphics/Components/Interactive/TextLabelDraggableComponent.h"
  #include "Graphics/Components/InteractiveSlider/KnobComponent.h"

  #include <memory>

  //==============================================================================
  /** One effect parameter in an editor window: its knob, its name below it and a draggable value field below that, both controls on one modulation target. Message thread. */
  class EffectKnobCellComponent final : public BaseComponent
  {
  public:
      /** Builds the three for table row `index` of `slot`, labelled `name`; `parameter` and `context` must outlive it. */
      EffectKnobCellComponent(int slot, int index, juce::RangedAudioParameter& parameter, const juce::String& name,
                              EffectUiContext& context);

      /** The value row off the bottom, the name above it, and the knob centred in the rest. */
      void resized() override;

      static constexpr int nameHeight = 14, valueHeight = 16;

      /** The height every editor gives a cell: the 64 px knob-and-name cell plus the value row. */
      static constexpr int cellHeight = 64 + valueHeight;

  private:
      // First, so it outlives the field listening to it; members are destroyed in reverse declaration order.
      std::unique_ptr<ApvtsEditableParameter> editable;

      std::unique_ptr<KnobComponent> knob;
      std::unique_ptr<TextLabelStaticComponent> nameLabel;
      std::unique_ptr<TextLabelDraggableComponent> valueField;
  };
  ```
- [ ] Write the constructor: `setNavigationRole(Role::Transparent)`; build the knob with `ConfigKeys::EffectFaceKnob, parameter, &context.tempo`, the name with `ConfigKeys::EffectFaceTextLabelStatic`, `editable` from `parameter`, and the field with `ConfigKeys::EffectEditorValueField, *editable, &context.tempo`; when `context.modulation != nullptr`, wire both to `ModulationTargets::effectParamTarget(slot, index)`; set both anchors to `EffectUi::manualAnchor(EffectConfigs::typeOfSlot(slot), index)`; make all three visible.
- [ ] Write `resized()`: take `valueHeight` off the bottom for the field, then `nameHeight` for the name, and centre the knob in the rest at `EffectFaceKnob`'s fixed size (`value_or(40)` on each axis), as the editors do now.
- [ ] Commit: `feat(effects): a shared knob cell with a draggable value field`.

## 2. Every editor uses the cell

- [ ] In each of `GenericEffectEditorComponent`, `ChorusEditorComponent`, `CompressorEditorComponent`, `DelayEditorComponent`, `DistortionEditorComponent`, `FilterEditorComponent` and `ReverbEditorComponent`:
  - replace the `knobs` and `labels` vectors with `std::vector<std::unique_ptr<EffectKnobCellComponent>> cells;`;
  - in the constructor's parameter loop, keep the parameter lookup and replace the knob, wiring, anchor and label code with `cells.push_back(std::make_unique<EffectKnobCellComponent>(slot, index, *parameter, table[(size_t) index].name, context));` and `addAndMakeVisible(cells.back().get());`;
  - in `resized()`, set each cell's bounds to the whole `cellWidth x cellHeight` rectangle it already computes, and drop the knob-size lookup;
  - set `cellHeight` to `EffectKnobCellComponent::cellHeight` and drop `labelHeight` where nothing else reads it;
  - drop the `KnobComponent.h` include, and `TextLabelStaticComponent.h` where nothing else uses it.
- [ ] In `ReverbEditorComponent`, keep the `nullptr` placeholders in `cells`, and show or hide the Shimmer row's cell instead of its knob and label.
- [ ] In `CompressorEditorComponent::getPreferredBounds()`, make the height `menuRowHeight + juce::jmax(graphSize, rows * cellHeight) + 2 * padding`, with `rows = ((int) cells.size() + gridColumns - 1) / gridColumns`, and update its comment to say so.
- [ ] In `EqBandStripComponent`, replace `Column::knobs` and `Column::labels` with `std::array<std::unique_ptr<EffectKnobCellComponent>, 3> cells;`, built with `knobNames[row]` as the name, set `cellHeight = EffectKnobCellComponent::cellHeight`, drop `labelHeight`, and lay each cell out on its whole `cellHeight` row.
- [ ] In `EqEditorComponent`, replace `globals` and `globalLabels` with `std::array<std::unique_ptr<EffectKnobCellComponent>, 2> globalCells;` and lay each out on a whole `EqBandStripComponent::cellHeight` row.
- [ ] Update every class or method comment that names a 64 px cell or "knob above, name below" to the 80 px cell and "knob, name, value".
- [ ] Commit: `feat(effects): every effect editor knob shows its value in a draggable field`.

## 3. Docs and verification

- [ ] In `docs/structure.md`, add `EffectKnobCellComponent` under `src/Effects/Canvas/`: "One editor-window parameter: knob, name and draggable value field on one modulation target".
- [ ] In `docs/glossary.md`, add "Knob cell" *(settled 2026-10-18)*: "An effect editor window's knob with its name and draggable value field below it."
- [ ] Create `docs/human-documentation/src/Effects/Canvas/EffectKnobCellComponent.md` with a `Source:` link `src/Effects/Canvas/EffectKnobCellComponent.h` and two sentences: why it exists (the windows had no value readouts, TODO 2026-10-18) and that it is shared so the nine knob sites cannot drift apart.
- [ ] Append one dated sentence each to the human docs of the nine changed editor and strip files, naming the readouts and "(TODO 2026-10-18)".
- [ ] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`; both report TOTAL 0.
- [ ] Run `python scripts/run_unit_tests.py`.
- [ ] Run `python scripts/run_screenshot_tests.py --details` once; approve each changed key after checking that only the editor windows grew value fields.
- [ ] Commit: `docs(effects): knob-cell structure, glossary and design notes; fxr-5 finished`, with this plan ticked and Status set to finished.
