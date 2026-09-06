# HarmonicInsertType

## Related docs
- [`docs/human-documentation/src/Generate/Overtone/Inserts/_module.md`](docs/human-documentation/src/Generate/Overtone/Inserts/_module.md) — the folder's shared reasoning
- [`docs/human-documentation/src/Generate/Overtone/Inserts/HarmonicInsert.md`](docs/human-documentation/src/Generate/Overtone/Inserts/HarmonicInsert.md) — the interface everything here constructs
- [`docs/human-documentation/src/Generate/Overtone/Inserts/InsertLibrary.md`](docs/human-documentation/src/Generate/Overtone/Inserts/InsertLibrary.md) — the interface it implements
- [`docs/human-documentation/src/Core/Parameters/DomainStateConfigs.md`](docs/human-documentation/src/Core/Parameters/DomainStateConfigs.md) — the occupant entry whose range this must fit inside
- [`docs/glossary.md#chain-occupant--chain-order`](docs/glossary.md#chain-occupant--chain-order)

## Role
The library of harmonic effects: which exist, what each one is, and how one is constructed — plus the
`InsertLibrary` implementation that presents all of it to the UI.

## Design reasoning

**One file so adding an effect is one enumerator, one display name and one factory case** — rather
than a search for every switch that would otherwise have to learn about it. The picker, the slot face
and the engine all read this, and none of them names a concrete effect type.

**`None` is 0 and is not an effect.** It is what an empty block holds, so one stored value carries
both "is anything here" and "what is here" — with no separate occupied flag that could fall out of
sync with it. The consequence for the enum is that every real effect starts at 1.

**Enumerator values are permanent once shipped.** The integer is written into every saved preset, so
reordering the enumerators silently reinterprets what a user placed. Stated in the header because it
is the kind of thing a later tidy-up would do without noticing.

**`libraryCount` is authored beside the enum rather than derived.** An enum cannot be counted
portably, and a sentinel `Count` member would have to be excluded from every switch. It is one line,
and the `static_assert` below it is what keeps it honest. It is also the width of the engine's
per-block instance array, so an enumerator added without bumping it would be constructed for no block
and never selected — a silently absent effect rather than a compile error.

**The `static_assert` against the occupant entry's declared range is load-bearing, not decorative.**
The domain-state registry clamps every value to its entry's range, so a type above the ceiling would
be silently rewritten on load — presenting as an effect the user placed and cannot get back. The
ceiling itself is authored wide in the parameter tier rather than derived from here, because deriving
it would mean `Core/` including a header from `Generate/` and inverting the layering. So the check has
to run from this side.

**`isInLibrary()` exists because a preset from a later build is a normal input.** It can name a type
this build does not have, and the honest answer is an empty slot rather than an out-of-range lookup.
Every reader of the occupant entry goes through it.

**`describe()` is where an effect's type-level facts are authored**, and `ShippingInsertLibrary` is a
thin adaptor onto it. The adaptor is a separate class rather than virtual methods on the info class
because the info class is a named scope with no objects — it is deleted, not instantiable — and
`shipping()` returns a function-local static so it cannot be read before it is constructed.

**`create()` allocates and is message-thread only.** The engine builds every instance it will ever
need in its constructor and never calls this from the audio thread, which is what keeps an effect's
lifetime out of the cook entirely.

**`create()` takes the registry and the block, and that is not a convenience argument.** An effect
whose state is too large for the automatable tier — a curve, a table — keeps it in a per-block
domain-state entry, and an instance has to resolve its own handle at construction because `resolve()`
hashes a string and can never run on the audio thread. An effect with no such state ignores both. The
alternative, handing an insert the registry at `apply()` time, would have put the resolve on the audio
thread or a second lookup table between the two.

## History & evolution

**Created 2026-09-05**, alongside the insert interface. It has no prior form.

**The remap joined it on 2026-09-06**, as `Type::Remap = 1` — the first and, for now, only effect the
plugin ships. `create()` gained the registry and block arguments in the same change, because the remap
resolves its own per-block curve entry.

**It shipped empty for a day, and that was a decision rather than an oversight.** The planning session proposed
adding one small parameter-free effect (`Scatter`, per-harmonic phase randomization) so that a slot
could be seen occupied a plan earlier than otherwise. The developer rejected it outright: **the remap
insert is the effect that ships with the demo**, stated in the plugin vision twice and designed in
detail in the same grilling session that produced this chain. Adding a second effect type to shorten a
feedback gap was not a trade to make. The accepted cost is that the slot face and the chain walk are
verified against a test-only stub, and the first placeable effect appears later.

## Open questions / friction with Plugin-vision

- **`createEditor()` is the one method defined out of line**, in `HarmonicInsertType.cpp`. It
  constructs a real UI component, and `OvertoneEngine` includes this header — so an inline definition
  would put the whole widget library behind the audio engine. Any future effect with an editor lands
  in that `.cpp` rather than here.
- **`create()` returns instances the engine holds one of per block.** If an effect ever wants to be
  shared across blocks — because it is stateless and large — that is a change here and in the engine's
  instance array, not in the interface.

## Reference

- `HarmonicInsertTypeInfo()` — deleted; the class is a named scope, not an object.
- `Type` — the enum stored in the occupant entry. `None = 0` means empty; effects start at 1.
- `libraryCount` — how many real effects exist, `None` excluded. One today: the remap.
- `isInLibrary(int)` — whether an occupant value names a real effect in this build.
- `displayName(Type)` — what an effect is called on the picker and on a slot header.
- `describe(Type)` — the type's name, targets, editor flag and parameter names.
- `create(Type, const DomainStateRegistry&, int)` — constructs one instance for one block, which is where an effect resolves its own per-block entries. Allocates; message thread only.
- `shipping()` — the shipping library as an `InsertLibrary`. A shared, stateless function-local static.

`ShippingInsertLibrary`
- `availableTypes()` — every occupant value the library holds, in enum order.
- `describe(int)` — forwards to the info class, answering an unknown type with an empty description.

## Source files

**Documents this file:**
- [`src/Generate/Overtone/Inserts/HarmonicInsertType.h`](src/Generate/Overtone/Inserts/HarmonicInsertType.h)
- [`src/Generate/Overtone/Inserts/HarmonicInsertType.cpp`](src/Generate/Overtone/Inserts/HarmonicInsertType.cpp) *(one method: the editor factory, out of line so the engine does not pull in the widget library)*

**Related — source for files this doc refers to:**
- [`src/Generate/Overtone/Inserts/HarmonicInsert.h`](src/Generate/Overtone/Inserts/HarmonicInsert.h)
- [`src/Generate/Overtone/Inserts/InsertLibrary.h`](src/Generate/Overtone/Inserts/InsertLibrary.h)
- [`src/Core/Parameters/DomainStateConfigs.h`](src/Core/Parameters/DomainStateConfigs.h)
- [`src/Generate/Overtone/OvertoneEngine.cpp`](src/Generate/Overtone/OvertoneEngine.cpp)
- [`src/Generate/Overtone/Inserts/RemapInsert.h`](src/Generate/Overtone/Inserts/RemapInsert.h)
- [`src/Generate/Overtone/Units/RemapEditorComponent.h`](src/Generate/Overtone/Units/RemapEditorComponent.h)
