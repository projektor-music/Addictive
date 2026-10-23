# ScopePresetTarget

Source: [`src/Core/Presets/ScopePresetTarget.h`](src/Core/Presets/ScopePresetTarget.h)

## Design reasoning

- A dock preset holds modulators only, never assignments, yet the dock's Init still clears assignments, so the exclusion applies to save and load but not to reset.
