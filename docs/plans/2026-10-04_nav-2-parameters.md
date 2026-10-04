# Keyboard navigation 2 — Parameter leaves

Makes every value control a leaf that Page Down enters and arrows adjust, at a step matched to that control's own drag.

## Status

- FINISHED 2026-10-04; all five chapters committed.
- Order: nav-1-substrate → **nav-2-parameters** → nav-3-menus → nav-4-surfaces → nav-5-graphs → nav-6-accessibility-and-help.
- Next: nav-3-menus.
- Drift: none found (re-validated 2026-10-04 before starting).

## Decisions

- (D) One arrow press moves a continuous value as far as `Constants::navigationKeyStepPixels` of that control's own drag would; Ctrl divides that by `Constants::ctrlFineDragRatio`.
- (D) A value whose range steps in whole intervals of at least one (an int, an enum, the zoom slider) moves exactly one interval per press, Ctrl or not.
- (D) Shift+arrow in adjust mode moves a modulation depth exactly as a Shift or armed drag does: the armed modulator's entry (created on the first press), else the focused modulator's existing entry, else nothing, consumed.
- Up and Right increase, Down and Left decrease.
- Enter and Alt+Enter on a parameter leaf both raise the parameter popup, since a parameter has no click action and a right click raises the popup.
- `navigationKeyStepPixels` is 2, so a knob (150 px per range) moves 1/75 and a field (0.005 per px) 1/100 per press.
- A key step is one complete host gesture, so automation records each press.
- A spring-back wheel holds its gesture open for the whole of adjust mode and springs back when adjust mode ends.
- `Modulatable` takes the step in pixels from its caller, because `Modulation/` must not depend on `Graphics/`.

## Files to be touched

| File | Change |
|---|---|
| `src/Graphics/Navigation/NavigationStep.h` | New: the shared step arithmetic |
| `src/Core/Util/Constants.h` | `navigationKeyStepPixels` |
| `src/Tests/UnitTests/NavigationTests.cpp` | Step cases |
| `src/Graphics/Components/BaseInteractiveSliderComponent.h` / `.cpp` | Derives `Navigable`; declines keys |
| `src/Graphics/Components/InteractiveSlider/KnobComponent.h` / `.cpp` | Adjust, popup, modulation |
| `src/Graphics/Components/InteractiveSlider/BoxSliderVerticalComponent.h` / `.cpp` | Adjust, popup |
| `src/Graphics/Components/InteractiveSlider/BoxSliderHorizontalComponent.h` / `.cpp` | Adjust |
| `src/Graphics/Components/Interactive/TextLabelDraggableComponent.h` / `.cpp` | Leaf; adjust, popup, modulation |
| `src/Keyboard/WheelComponent.h` / `.cpp` | Leaf; adjust, spring-back |
| `src/Modulation/Modulatable.h` / `.cpp` | `nudgeModulationDepth()` |
| `docs/structure.md` | `NavigationStep` |
| `docs/human-documentation/src/` | `Graphics/Navigation/NavigationStep.md` (new); the docs of every other file above |

## 1. Step arithmetic, test first

- [x] Add to `NavigationTests.cpp`, before writing the header, cases: `NavigationStep::pixels(false)` is `navigationKeyStepPixels` and `pixels(true)` is that divided by `ctrlFineDragRatio`; `isDiscrete` is true for interval 1 and false for 0 and 0.01; `discreteStep` on a 0..10 interval-1 range moves 0.5 to 0.6 for +1 and clamps 1.0 at 1.0 for +1.
- [x] Add to `Constants`, after `modulationDragPixels`:

```cpp
    /** Drag pixels one arrow press stands for when a navigation key adjusts a value, on every control. */
    static constexpr int navigationKeyStepPixels = 2;
```

- [x] Create `src/Graphics/Navigation/NavigationStep.h` (header only, like `Relayout.h`):

```cpp
#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/EditableParameter.h"
#include "Core/Util/Constants.h"

/** The arithmetic every navigation leaf shares to turn one arrow press into a value step. */
class NavigationStep
{
public:
    NavigationStep() = delete;

    /** Drag pixels one press stands for; fine divides by Constants::ctrlFineDragRatio. */
    [[nodiscard]] static float pixels(bool fine) noexcept
    {
        return (float) Constants::navigationKeyStepPixels / (fine ? (float) Constants::ctrlFineDragRatio : 1.0f);
    }

    /** Whether `range` moves in whole intervals of at least one, so a press is exactly one value. */
    [[nodiscard]] static bool isDiscrete(const juce::NormalisableRange<float>& range) noexcept
    {
        return range.interval >= 1.0f;
    }

    /** `normalised` moved `steps` whole intervals of `range`, clamped to it, as a normalised value. */
    [[nodiscard]] static float discreteStep(const juce::NormalisableRange<float>& range, float normalised, int steps)
    {
        const float plain = juce::jlimit(range.start, range.end,
                                         range.convertFrom0to1(normalised) + (float) steps * range.interval);
        return range.convertTo0to1(range.snapToLegalValue(plain));
    }

    /** Writes `normalised` to `parameter` as one complete gesture when it differs; returns whether it did. */
    static bool write(EditableParameter& parameter, float normalised)
    {
        if (juce::approximatelyEqual(parameter.getValue(), normalised))
            return false;

        parameter.beginChangeGesture();
        parameter.setValueNotifyingHost(normalised);
        parameter.endChangeGesture();
        return true;
    }
};
```

- [x] Run `python scripts/run_unit_tests.py --filter Navigation`.
- [x] Commit `feat(navigation): the shared key-step arithmetic`; tick; update Status.

## 2. Modulation depth by key

Not testable: the depth arithmetic restates `applyDrag()`'s, which no test asserts either.

- [x] Add to `Modulatable`'s public section:

```cpp
    /**
        Moves a modulation depth on this target by `steps` key presses of `pixelsPerStep` drag pixels each,
        exactly as a drag would: the armed modulator's entry, created on the first press, else the
        focused modulator's existing entry, else nothing.

        Returns false only when this control is not wired for modulation; a press with nothing to move is
        consumed, matching the Shift drag.
    */
    bool nudgeModulationDepth(int steps, float pixelsPerStep);
```

- [x] Implement it: return false when `state == nullptr || target == ModTarget::None`; with `armed != None` start from `findAssignment(armed, target)`'s depth and bipolar flag (0 and false when absent); otherwise use `focusedAssignmentFor(target)` and return true when it is empty; `depth = jlimit(-1, 1, start + steps * pixelsPerStep / Constants::modulationDragPixels)`; `getRouter().assign(source, target, depth, bipolar)`; repaint the component; return true.
- [x] Commit `feat(modulation): a modulation depth moves by key`; tick; update Status.

## 3. The slider family

Not testable: step sizes are drag feel (testing rule 2).

- [x] `BaseInteractiveSliderComponent` derives `public Navigable` after `LayoutParticipant`; its constructor calls `setWantsKeyboardFocus(true)`; add:

```cpp
    [[nodiscard]] juce::Component& asNavigableComponent() override { return *this; }
    [[nodiscard]] Role getNavigationRole() const override { return Role::Leaf; }
    [[nodiscard]] bool canAdjust() const override { return true; }

    /** Declines every key, so juce::Slider's own arrow handling never runs and navigation keys reach the editor. */
    bool keyPressed(const juce::KeyPress&) override { return false; }
```

- [x] `KnobComponent` overrides `adjust`, `adjustModulation`, `activate` and `activateAlternative`:
  - `adjust`: `steps = dx + dy`, false when 0; discrete ranges use `discreteStep`, else `current + steps * pixels(fine) / config.getDragSensitivity()` clamped to 0..1; `NavigationStep::write(editable, value)`; `repaint()`.
  - `adjustModulation`: `return nudgeModulationDepth(steps, NavigationStep::pixels(fine));`
  - `activate` and `activateAlternative`: `return raiseParameterPopup();`
- [x] `BoxSliderVerticalComponent` and `BoxSliderHorizontalComponent` override `adjust`: `steps = dx + dy`, false when 0; call `onDragStart` if set; `getInterval() >= 1.0` sets `getValue() + steps * getInterval()`, else the proportion `valueToProportionOfLength(getValue()) + steps * pixels(fine) / config.getDragSensitivity()` clamped to 0..1 through `proportionOfLengthToValue`, with `juce::sendNotificationSync`; call `onDragEnd` if set; `repaint()`; return true.
- [x] `BoxSliderVerticalComponent` also overrides `activate` and `activateAlternative` as `return raiseParameterPopup();`.
- [x] Commit `feat(navigation): knobs and box sliders adjust by key`; tick; update Status.

## 4. Fields and wheels

Not testable: step sizes are drag feel (testing rule 2).

- [x] `TextLabelDraggableComponent`'s constructor calls `setNavigationRole(Role::Leaf)`; it overrides `canAdjust` (true), `adjust`, `adjustModulation`, `activate`, `activateAlternative`:
  - `adjust`: discrete ranges use `discreteStep`; otherwise the drag's own skew arithmetic with `dy * sensitivity` replaced by `steps * NavigationStep::pixels(fine) * config.getSensitivity()`; `NavigationStep::write(parameter, value)`; `repaint()`.
  - The other three match `KnobComponent`'s.
- [x] `WheelComponent`'s constructor calls `setNavigationRole(Role::Leaf)`; it overrides `canAdjust` (true), `adjust` and `navigationAdjustEnded`:
  - `adjust`: `steps = dx + dy`, false when 0; when `! dragging` set it and `parameter.beginChangeGesture()`; `travel` as in `mouseDrag`; `setValueNotifyingHost(jlimit(0, 1, getValue() + steps * NavigationStep::pixels(fine) / travel))`; return true.
  - `navigationAdjustEnded`: when `dragging`, spring back if `springsBack`, `endChangeGesture()`, clear `dragging`, `repaint()`.
- [x] Commit `feat(navigation): fields and wheels adjust by key`; tick; update Status.

## 5. Documentation

- [x] Add `NavigationStep.h` to `docs/structure.md`.
- [x] Write `docs/human-documentation/src/Graphics/Navigation/NavigationStep.md`; update the docs of every other file in the table.
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`; fix every finding.
- [x] Commit `docs: parameter leaves for keyboard navigation`; tick; set Status to finished and nav-3-menus as next.
