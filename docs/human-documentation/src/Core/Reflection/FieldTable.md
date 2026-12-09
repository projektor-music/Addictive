# FieldTable

## Related docs

- [`FieldCodec`](docs/human-documentation/src/Core/Reflection/FieldCodec.md), which every entry parses and prints through.

## Role

One named, validated text read and write per config field, which each config lists in its `describeFields()`.

## Design reasoning

- **Bounds are optional:** a write must parse as the field's type and *may* be bounded, as settled when the command window was grilled on 2026-09-30, so only size-like fields carry `FieldBounds::nonNegative()`.
- **A failed write leaves the config untouched:** the value is parsed and bound-checked before the setter runs.
- **`accessor()` beside `member()`:** a value that is not one data member, like a state colour held in a map, is still addressable by name.

## History & evolution

- 2026-09-30: created for the command window.

## Reference

- `FieldBounds` — an inclusive `min`/`max`; `nonNegative()` is 0 to 100000.
- `FieldDescriptor<Config>` — `name`, `typeName`, `format` and `parse`.
- `FieldTable<Config>` — a vector of descriptors in declaration order.
- `Fields::member()` — an entry over a data-member pointer.
- `Fields::accessor()` — an entry over a getter and a setter.
- `Fields::find()` — the entry of a name, or nullptr.
- `Fields::boundedNumber()` — the number a bound checks, for arithmetic types and optionals of them.

## Source files

**Documents this file:**
- [`src/Core/Reflection/FieldTable.h`](src/Core/Reflection/FieldTable.h)

**Related — source for files this doc refers to:**
- [`src/Core/Reflection/FieldCodec.h`](src/Core/Reflection/FieldCodec.h)

## Where the tables are defined (2026-12-09)

Each config defines its `describeFields()` in its own `.cpp`, because inline tables made every file including `ConfigFactory.h` instantiate all of them, and the macOS CI build ran past six hours.
