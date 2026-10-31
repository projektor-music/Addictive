# ScopePresetTarget

Source: [`src/Core/Presets/ScopePresetTarget.h`](src/Core/Presets/ScopePresetTarget.h)

## Design reasoning

- A dock preset holds modulators only, never assignments, yet the dock's Init still clears assignments, so the exclusion applies to save and load but not to reset.

## Counts as an edit (2026-10-24)

- 2026-10-24: `readOwnedValues()` skips values that do not count as an edit, so view state and the wheels still save and load but never mark the preset modified (developer).

**2026-10-31:** `toStoredId` saves every generator under generator 1's names, so a generator preset loads into any slot.
