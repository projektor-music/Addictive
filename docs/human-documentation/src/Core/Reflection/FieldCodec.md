# FieldCodec

## Related docs

- [`EnumNames`](docs/human-documentation/src/Core/Reflection/EnumNames.md), which the enum codec reads.
- [`FieldTable`](docs/human-documentation/src/Core/Reflection/FieldTable.md), the one consumer.

## Role

Text ↔ value for every type a config field holds, the one validator the console and skins share.

## Design reasoning

- **`std::to_chars` / `std::from_chars`:** they give the shortest text that reads back to exactly the same value, so writing a field's own printed value back never changes it.
- **Whole-text parsing:** a number must consume all of its trimmed text, so `12px` is refused rather than read as 12.
- **No primary template:** a field of an unsupported type fails to compile instead of being silently unaddressable.

## History & evolution

- 2026-09-30: created for the command window.

## Reference

- `FieldCodec<T>` — declared only; each specialisation has `typeName()`, `format()` and `parse()`.
- `NumberCodec` — the shared `to_chars`/`from_chars` pair.
- Specialisations — `int`, `float`, `double`, `bool`, `juce::String`, `juce::Colour`, `juce::Justification`, `std::vector<double>`, every reflected enum, and `std::optional` of any of them.

## Source files

**Documents this file:**
- [`src/Core/Reflection/FieldCodec.h`](src/Core/Reflection/FieldCodec.h)

**Related — source for files this doc refers to:**
- [`src/Core/Reflection/EnumNames.h`](src/Core/Reflection/EnumNames.h)
- [`src/Core/Reflection/FieldTable.h`](src/Core/Reflection/FieldTable.h)

## 2026-12-05: a stream fallback for Apple's libc++

- Apple's libc++ has no floating-point `std::from_chars`, and its `to_chars` needs macOS 13.3 against the plugin's 11.0, so on Apple, or wherever `__cpp_lib_to_chars` is missing, `NumberCodec` formats and parses floats through classic-locale streams instead.
- The stream path writes the fewest `%g` digits that read back exactly, which can differ in spelling from `to_chars` (`0.0001` against `1e-04`) but always gives back the same value.
- It refuses a leading `+` or space as `from_chars` does, and the unit tests run it on Windows as well.
