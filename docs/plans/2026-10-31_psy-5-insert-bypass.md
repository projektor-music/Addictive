# psy-5: Insert bypass

⛔ Do not start until psy-4 is finished; order: psy-1 to psy-8.

Gives every occupied insert slot a bypass that keeps its settings.

## Status

- FINISHED: all three chapters.
- Drift: the render case for "a bypassed block equals an empty one" lives in `OvertoneCookTests.cpp`, which has the note-render helpers.
- Drift: no screenshot key shows an occupied slot, so the bypass button is verified by `LayoutLintTests` and by eye only.

## Files to be touched

| File | Change |
|---|---|
| `src/Core/Parameters/DomainStateConfigs.h` | `chainBypassID`. |
| `src/Generate/Overtone/Inserts/HarmonicChainState.h/.cpp` | Bypass accessors, reset on remove. |
| `src/Generate/Overtone/OvertoneEngine.h/.cpp` | Reads it. |
| `src/Generate/Overtone/Units/InsertSlotComponent.h/.cpp` | Header button. |
| `src/Manual/ManualAnchors.h`, `res/manual/insert-slot.md` | Entry. |
| `src/Tests/UnitTests/EffectsStripStateTests.cpp` | Cases. |

## Layout spec

| Element | Box | Margin | Padding | Font | Text |
|---|---|---|---|---|---|
| Bypass button | header height square | first accessory, left of pop-out | as header buttons | as `EffectFaceBypassButton` | `iconPower` |

- Sum across the header: three 20 buttons leave 122 of 182, which holds "Disperser".
- A bypassed slot's preview and depth row draw at 0.4 alpha, with the lit button stating it.

## Chapter 1: State and engine

```cpp
// DomainStateConfigs, public
/** Whether each insert block is bypassed, as chainSlotCount elements. */
static inline juce::String chainBypassID = "osc1_chain_bypass";

// HarmonicChainState, public
/** Whether `block` is bypassed; false out of range. */
[[nodiscard]] bool isBypassed(int block) const;

/** Bypasses `block` or brings it back, keeping every setting; out of range does nothing. */
void setBypassed(int block, bool bypassed);
```

- [x] Test first: bypass survives a reorder, `remove()` clears it, and a bypassed block's cook output equals an empty block's.
- [x] Declare the entry as `Kind::Bool` with `alwaysZero`, per generator, beside `chainPhaseCyclesID`.
- [x] Add `chainBypassHandle` and `bypassVersion` to `ChainInputs`, and return null from `liveInsertFor()` when bypassed.

## Chapter 2: Slot

- [x] Add `bypassButton` as a `ButtonTextComponent` on `EffectFaceBypassButton` titled "Bypass", first in the accessories of every occupied slot.
- [x] Watch `chainBypassID` and refresh the toggle and the alphas from state.
- [x] Add `ManualAnchors::insertSlotBypass` and its manual entry, and run `ManualCoverageTests`.

## Chapter 3: Close

- [x] Run `LayoutLintTests`, every unit test and null tests, run the screenshot suite once, and check the images against the design standard.
- [x] Append human docs without reading them, run `check_comments.py`, and commit `feat(generate): insert bypass`.
