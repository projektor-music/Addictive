# PresetTarget

Source: [`src/Core/Presets/PresetTarget.h`](src/Core/Presets/PresetTarget.h)

## Design reasoning

- Every browser, whatever tier it serves, talks to one interface, so the library and browser UI are written once.
- Tiers today are global and component (generator, dock, each effect instance); section presets come later.
