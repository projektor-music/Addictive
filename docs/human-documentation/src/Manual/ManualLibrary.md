# ManualLibrary

Source: [`ManualLibrary.h`](src/Manual/ManualLibrary.h), [`ManualLibrary.cpp`](src/Manual/ManualLibrary.cpp)

## Why chapter order comes from contents.md

The offline PDF script cannot see the live component tree and numeric filename prefixes were rejected, so an authored `contents.md` orders chapters for the viewer and the PDF alike.

## Scope (2026-10-05)

- Scoping walks the contents nesting, so a segment's scope follows `contents.md` with no second list.
