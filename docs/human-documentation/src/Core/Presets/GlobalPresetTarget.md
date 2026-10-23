# GlobalPresetTarget

Source: [`src/Core/Presets/GlobalPresetTarget.h`](src/Core/Presets/GlobalPresetTarget.h)

## Design reasoning

- A global preset is the APVTS tree plus the domain-state node, since the section-partitioned tree was scrapped on 2026-10-23.
- Host save and load go through this target, so a global preset and a host session are the same tree.
