# ConfigRegistry

## Related docs

- [`FieldTable`](docs/human-documentation/src/Core/Reflection/FieldTable.md), which every config family reads its fields through.
- [`EnumNames`](docs/human-documentation/src/Core/Reflection/EnumNames.md), which spells every key.
- [`docs/plugin-vision.md`](docs/plugin-vision.md), §14.1, where the command window's config editing was grilled.

## Role

The one place a dot-path is resolved to a config field or a palette colour, read, written or completed.

## Design reasoning

- **Holds no values:** every read and write goes to `ConfigFactory` or `ColorManager`, so a write restyles every component using that key, in every open instance.
- **The palette is a family:** colours are addressed as `Color.<Name>` through the same parse, get, set and completion as every config, as settled on 2026-09-30.
- **`Transparent` is not addressable**, because it means "don't draw" rather than a colour.
- **A write edits a copy:** the field is parsed into a copy of the config and only a valid result reaches the factory's setter.
- **No logging and no repaint:** callers decide both.

## History & evolution

- 2026-09-30: created for the command window.

## Reference

- `ConfigPath` — `family`, `key`, `field`; `toString()` joins them with dots.
- `ConfigPathParse` — a parsed path or an error.
- `ConfigSetOutcome` — `ok`, `error`, `oldValue`, `newValue`.
- `ConfigPathCompletion` — `candidates` and whether they are `leaf` paths.
- `ConfigFamily` — the interface one family implements: name, keys, fields, type name, get, set.
- `ConfigRegistry::getInstance()` — the singleton.
- `parsePath()` — parses a path, naming the first wrong segment.
- `get()`, `set()`, `getTypeName()` — read, validated write, and field type at a path.
- `getAllPaths()` — every addressable path, family by family.
- `complete()` — completes the last segment one level at a time.
- `findFamily()`, `findMutableFamily()` — a family by name.
- `addFamily()` — registers one config family over its factory getter and setter.
- `families` — every family in registration order, the palette last.
- The `.cpp`'s `ConfigFamilyOf<Config, Key>` — one config type over its key enum.
- The `.cpp`'s `PaletteFamily` — the palette minus `Transparent`.
- The `.cpp`'s `splitPath()` and `failure()` — segment splitting that keeps empty segments, and a failed outcome.

## Source files

**Documents this file:**
- [`src/Graphics/Configs/ConfigRegistry.h`](src/Graphics/Configs/ConfigRegistry.h)
- [`src/Graphics/Configs/ConfigRegistry.cpp`](src/Graphics/Configs/ConfigRegistry.cpp)

**Related — source for files this doc refers to:**
- [`src/Graphics/Configs/ConfigFactory.h`](src/Graphics/Configs/ConfigFactory.h)
- [`src/Core/Managers/ColorManager.h`](src/Core/Managers/ColorManager.h)
- [`src/Core/Reflection/FieldTable.h`](src/Core/Reflection/FieldTable.h)
- [`src/Core/Reflection/EnumNames.h`](src/Core/Reflection/EnumNames.h)
