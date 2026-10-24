# Fix 2 — square assign bar, centred chips, delay labels follow the time mode

Second of four sequenced fix plans (fix-1 → fix-2 → fix-3 → fix-4); this one is **finished**.

## Status

- **Last completed:** chapter 2 — plan finished.
- **Next:** nothing; fix-3 is active.
- **Drift:** none; validated against `1ea0c0a`.

## Settled decisions

- The assign bar loses its rounding; the chips keep theirs (developer, 2026-10-24).
- Chips become 14px tall, centred, 2px clear of the bar's outline above and below; the bar's own size does not change (developer, 2026-10-24).
- The chip's 3px bottom margin, which pushed every chip to the top, goes to zero.
- Changing the delay's time mode redraws its Time fields at once (developer, 2026-10-24).

## Files to be touched

| File | Change |
|---|---|
| `src/Graphics/Configs/ConfigFactory.cpp` | bar rounding 0, chip height 14, chip margin 0, comment |
| `src/Modulation/ModulationBarComponent.cpp` | chips centred on the cross axis |
| `src/Effects/Delay/DelayEditorComponent.cpp` | option watch repaints the cells |
| `docs/human-documentation/src/...` | mirrors of the three files (write-only) |

---

## 1. Assign bar and chips

Today the bar paints its 20px content band, and each chip's 17px border sits flush at that band's top with 3px below.

- [x] `ConfigFactory.cpp`:
  - `ModulationBarConfig(ModulationChip, ModulationBar_Background, ModulationBar_Outline, 84, 6, 1.0f, 3.0f, ModulationBar_Padding)` → rounding `0.0f`.
  - `ModulationChipConfig(..., std::nullopt, 20, ModulationChip_Margin)` → fixed height `14`.
  - `edgeConfigs.emplace(ModulationChip_Margin, EdgeConfig(0, 0, 3, 0));` → `EdgeConfig(0)`.
  - The comment above `modulationChipConfigs` (starting "20px of chip inside a 26px strip") becomes "14px of chip centred in the bar's 20px band, 2px clear of its 1px outline above and below; the bar's own corners are square because only the chips are cards."
- [x] `ModulationBarComponent::resized()`: `layoutRow(chipRow, slot);` → `layoutRow(chipRow, slot, juce::FlexBox::Direction::row, juce::FlexItem::AlignSelf::center);`.
- [x] Not testable: positions and corners are verified by eye (testing rule 2); the existing chip-stack case in `EditorLayoutTests` still guards the fit.
- [x] Run `python scripts/run_unit_tests.py --filter "Editor layout"`.
- [x] Docs: history lines in `docs/human-documentation/src/Modulation/ModulationBarComponent.md` and `.../ModulationChipComponent.md`.
- [x] Commit `fix(modulation): square assign bar with centred chips`.

## 2. Delay time labels

The Time and Time 2 fields format through the time mode when they paint, but nothing repaints them when only the mode changes.

- [x] `DelayEditorComponent.cpp`, replace the two-id watch loop with:
  ```cpp
  context.watcher.watch(this, context.domainState.resolve(EffectConfigs::modeID), watchDivisor,
                        [this] { refreshMenusFromState(); });

  context.watcher.watch(this, context.domainState.resolve(EffectConfigs::optionID), watchDivisor, [this]
  {
      refreshMenusFromState();

      // The Time fields print through the time mode, so a mode change alone has to redraw them.
      for (auto& cell : cells)
          cell->repaint();
  });
  ```
- [x] Not testable: a repaint has no observable value to assert (testing rule 2).
- [x] Docs: history line in `docs/human-documentation/src/Effects/Delay/DelayEditorComponent.md`.
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`.
- [x] Commit `fix(delay): time labels follow a time-mode change`; set this plan's Status to finished and fix-3's to active.
