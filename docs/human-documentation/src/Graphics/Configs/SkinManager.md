# SkinManager

Source: [`src/Graphics/Configs/SkinManager.h`](src/Graphics/Configs/SkinManager.h)

Loads and saves skins: one JSON file holding the palette and every config family's values that differ from the built-in defaults.

## Decisions

- **A skin is a diff, not a full dump**, so a skin file stays valid as new config fields are added; the rejected alternative, saving every value, would freeze every field at the moment of saving and override later default changes.
- **A load resets to the defaults first**, so a value the file does not mention returns to its default instead of keeping the previous skin's.
- **The defaults are a snapshot taken after Default.json and before any user skin**, so the embedded default skin counts as the baseline rather than as a difference.
- **Every value goes through `ConfigRegistry::set()`**, so a skin file is validated by the same codecs as a console write, and a bad entry is reported rather than fatal.
- **One file holds the palette and every config family**, in the existing `Default.json` shape with a `Configs` object beside `Colours`.
- **`initialiseOnce()` runs only on the first editor of a process**, so opening a second editor does not reset what the first one edited live.
- **`settings.json` remembers the active skin**, and a skin that can no longer be read is dropped from it with a warning instead of failing startup.

## Why a reference skin is installed

A saved skin holds only differences, so the developer wanted the full defaults installed as a file to read and copy from.
