# fxr-1 — Effects display fixes

Five small display fixes from the 2026-10-18 effects-testing notes: stepper arrows, node colours, the modulation band's opacity, the reverb tail's grey, and curves that leave the visualizer.

## Status

- **Finished** 2026-10-18; fxr-2 is active.
- Last completed: chapter 4.
- Next: none.
- Drift: `EffectFaceConfig.h` has no human doc, so its sentence went to `Effects/Canvas/EffectVisualizerComponent.md`; `EffectFace_NodeOutput` was `Text_alt`, not `Foreground_2`.

## Settled decisions

- The output node takes the skin's light grey `Text_main`, because the skin has one and white is only the fallback the developer named.
- "25 % transparency" means the band draws at 75 % opacity, because the developer asked for it to show up stronger.
- The reverb tail draws in `Foreground_2`, a darker grey than the text and still lighter than the grid.

## Files to be touched

| File | Change |
|---|---|
| `src/Graphics/Units/MenuStepperComponent.h/.cpp` | Back arrow left of the dropdown, forward arrow right of it |
| `src/Graphics/Configs/ConfigKeys.h` | `EffectVisualizer_Tail` |
| `src/Graphics/Configs/ConfigFactory.cpp` | Output node colour, the tail colour, the face config's new argument |
| `src/Effects/Canvas/EffectFaceConfig.h` | `visualizerTailKey` |
| `src/Effects/Canvas/EffectVisualizerComponent.h/.cpp` | `tailColour()` |
| `src/Effects/Reverb/ReverbVisualizerComponent.h/.cpp` | Tail ticks in `tailColour()` |
| `src/Modulation/Modulatable.h` | `bandOpacity` 0.75 |
| `src/Effects/Filter/FilterVisualizerComponent.cpp` | Curve clipped to the area instead of clamped |
| `src/Effects/Eq/EqVisualizerComponent.cpp` | Curve clipped to the area instead of clamped |
| `docs/conventions.md`, `docs/structure.md`, `docs/human-documentation/src/...` | Docs |

## 1. Stepper arrows on either side

The developer wants the back and forward arrows on either side of the menu instead of both on its left.

- [x] In `MenuStepperComponent::resized()`, carve the forward button off the right instead of the left:
  ```cpp
  auto bounds = getContentBounds();
  const int side = bounds.getHeight();

  backButton->setBounds(bounds.removeFromLeft(side + backButton->getTotalMarginWidth()));
  forwardButton->setBounds(bounds.removeFromRight(side + forwardButton->getTotalMarginWidth()));
  dropdown->setBounds(bounds);
  ```
- [x] Rewrite the body comment above it as "Square arrows of the content height, back on the left and forward on the right, each widened by its own margin so the margin spaces it rather than shrinking it; the dropdown takes the middle."
- [x] Change the class comment in `MenuStepperComponent.h` to "A dropdown between a back arrow on its left and a forward arrow on its right, stepping through the dropdown's leaves in order and wrapping at both ends. Message thread."
- [x] Commit: `feat(ui): the menu stepper's arrows sit on either side of its dropdown`.

## 2. Colours

The output nodes need a stronger contrast with the inputs, the modulation band needs to show up more, and the reverb tail needs a darker grey.

- [x] In `ConfigFactory.cpp`, change `EffectFace_NodeOutput` to `StateColorConfig(ColorManager::Text_main)`; `EffectFace_NodeInput` stays `Foreground_2`.
- [x] In `Modulatable.h`, set `static constexpr float bandOpacity = 0.75f;`.
- [x] In `ConfigKeys.h`, add `EffectVisualizer_Tail,` after `EffectVisualizer_Text` with the comment `// A reverb Visualizer's tail ticks`.
- [x] In `ConfigFactory.cpp`, after the `EffectVisualizer_Text` entry, add `stateColorConfigs.emplace(EffectVisualizer_Tail, StateColorConfig(ColorManager::Foreground_2));`.
- [x] In `EffectFaceConfig.h`, add the constructor parameter `ConfigKeys::StateColorType visualizerTailKey` after `visualizerTextKey`, with its initialiser, the field after `visualizerTextKey`, `Fields::member("visualizerTailKey", &EffectFaceConfig::visualizerTailKey)` after the text entry, and the getter:
  ```cpp
  /** The reverb Visualizer's tail ticks. */
  [[nodiscard]] ConfigKeys::StateColorType getVisualizerTailKey() const { return visualizerTailKey; }
  ```
- [x] Pass `EffectVisualizer_Tail` after `EffectVisualizer_Text` in the `EffectFace` entry in `ConfigFactory.cpp`.
- [x] In `EffectVisualizerComponent.h`, after `textColour()`, add:
  ```cpp
  /** The reverb tail's colour, a darker grey than the text. */
  [[nodiscard]] juce::Colour tailColour() const;
  ```
  and implement it in the .cpp as `return colourOf(config.getVisualizerTailKey());`.
- [x] In `ReverbVisualizerComponent::paintVisualization`, set the tail loop's colour with `g.setColour(tailColour());` instead of `textColour()`.
- [x] Commit: `feat(effects): lighter output nodes, a stronger modulation band and a darker reverb tail`.

## 3. Curves leave the visualizer instead of riding its edge

The developer wants the EQ and Filter lines to stop at the frame where they leave it instead of running along the top or bottom.

- [x] In `FilterVisualizerComponent.cpp`, add `constexpr double overshootDb = 120.0;` to the anonymous namespace, and clamp `dbToY`'s input to `minDb - overshootDb .. maxDb + overshootDb` instead of `minDb .. maxDb`.
- [x] In `FilterVisualizerComponent::paintVisualization`, open `juce::Graphics::ScopedSaveState state(g);` and call `g.reduceClipRegion(area.toNearestInt());` before the first `drawCurve`, so the stroke is cut at the frame.
- [x] In `EqVisualizerComponent.cpp`, add `float curveYFor(juce::Rectangle<float> area, double db)` to the anonymous namespace: `yFor`'s mapping with the input clamped to `±(4 × rangeDb)`, with the comment "/** yFor() without the clamp to the frame, so a curve leaves the area instead of riding its edge. */".
- [x] In `EqVisualizerComponent::paintCurve`, build the path with `curveYFor`, and stroke it inside a `juce::Graphics::ScopedSaveState` after `g.reduceClipRegion(area.toNearestInt());`; the band dots keep `yFor`.
- [x] Commit: `fix(effects): EQ and Filter curves stop at the visualizer's frame`.

## 4. Docs and verification

Not testable: every change in this plan is a position or a colour (testing rule 2).

- [x] In `docs/conventions.md` → "Modulation display colours", change "draws in its accent at 50 %" to "draws in its accent at 75 % (raised from 50 % on 2026-10-18)" and "accent at 50 % while it is off" to "accent at 75 % while it is off".
- [x] In `docs/structure.md`, change the `MenuStepperComponent` line to "A dropdown between a back and a forward arrow, stepping through its leaves in order and wrapping at both ends; every effect editor's mode and option menus".
- [x] Append one dated sentence each to the human docs of `Graphics/Units/MenuStepperComponent`, `Modulation/Modulatable`, `Effects/Canvas/EffectVisualizerComponent`, `Effects/Reverb/ReverbVisualizerComponent`, `Effects/Filter/FilterVisualizerComponent` and `Effects/Eq/EqVisualizerComponent`, naming the change and "(TODO 2026-10-18)".
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`; both report TOTAL 0.
- [x] Run `python scripts/run_unit_tests.py`.
- [x] Run `python scripts/run_screenshot_tests.py --details` once; approve each changed key after checking that only the arrows, node colours, bands and curves moved.
- [x] Commit: `docs(effects): display-fix conventions, structure and design notes; fxr-1 finished`, with this plan ticked, Status set to finished, and fxr-2 activated.
