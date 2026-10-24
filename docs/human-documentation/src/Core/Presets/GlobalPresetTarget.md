# GlobalPresetTarget

Source: [`src/Core/Presets/GlobalPresetTarget.h`](src/Core/Presets/GlobalPresetTarget.h)

## Design reasoning

- A global preset is the APVTS tree plus the domain-state node, since the section-partitioned tree was scrapped on 2026-10-23.
- Host save and load go through this target, so a global preset and a host session are the same tree.

## Counts as an edit (2026-10-24)

- 2026-10-24: `readOwnedValues()` skips values that do not count as an edit, so view state and the wheels still save and load but never mark the preset modified (developer).
