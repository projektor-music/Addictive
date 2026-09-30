# EnumNames

## Related docs

- [`docs/plugin-vision.md`](docs/plugin-vision.md), §14.1, where the command window's config editing was grilled.

## Role

Name ↔ value lookups for every enum a config field can hold, so a key, a colour role or a font can be written as text.

## Design reasoning

- **Generated, not written or macro-built:** a Python script run by a CMake custom command reads the enum declarations themselves, as settled when the command window was grilled on 2026-09-30.
- **No primary template:** asking for the names of an enum the script does not read is a compile error rather than an empty table.
- **Names are exact and case-sensitive**, so every enum has one spelling.

## History & evolution

- 2026-09-30: created for the command window; `ColorManager`'s hand-written skin-name map was replaced by it the same day.

## Reference

- `EnumName<Enum>` — one enumerator and its source spelling.
- `EnumNameTable<Enum>` — declared only; the generated header specialises it with `typeName` and `entries`.
- `ReflectedEnum` — an enum with a generated table.
- `EnumNames::toString()` — a value's spelling, or empty outside the table.
- `EnumNames::fromString()` — the enumerator spelled exactly so, or `std::nullopt`.
- `EnumNames::allNames()` — every name in declaration order.
- `EnumNames::typeName()` — the table's type name, e.g. `EdgeType`.

## Source files

**Documents this file:**
- [`src/Core/Reflection/EnumNames.h`](src/Core/Reflection/EnumNames.h)

**Related — source for files this doc refers to:**
- [`src/Core/Managers/ColorManager.cpp`](src/Core/Managers/ColorManager.cpp)
- [`src/Graphics/Configs/ConfigKeys.h`](src/Graphics/Configs/ConfigKeys.h)
- [`src/Core/Managers/FontManager.h`](src/Core/Managers/FontManager.h)
