# PresetLibrary

Source: [`src/Core/Presets/PresetLibrary.h`](src/Core/Presets/PresetLibrary.h)

## Design reasoning

- Files are packed binary XML, the same container a host session uses, because presets are machine-persisted (format follows the consumer).
- A delete goes to the OS trash so it is recoverable.
