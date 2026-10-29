# InsertLibrary

## Related docs
- [`docs/human-documentation/src/Generate/Overtone/Inserts/_module.md`](docs/human-documentation/src/Generate/Overtone/Inserts/_module.md) — the folder's shared reasoning
- [`docs/human-documentation/src/Generate/Overtone/Inserts/HarmonicInsert.md`](docs/human-documentation/src/Generate/Overtone/Inserts/HarmonicInsert.md) — the transform half, which this deliberately excludes
- [`docs/human-documentation/src/Generate/Overtone/Inserts/HarmonicInsertType.md`](docs/human-documentation/src/Generate/Overtone/Inserts/HarmonicInsertType.md) — the shipping implementation

## Role
What the UI is allowed to know about effect types: which ones exist, and what each one is — without
ever holding an insert instance.

## Design reasoning

**Every field of `InsertDescription` is a property of the TYPE, and that is the whole point.** The
engine owns each insert instance privately and runs it on the audio thread. A slot face that had to
ask an instance "which targets do you support?" could not be written at all — there is no instance it
can legally reach, and there is none to reach before an effect is placed. Moving name, targets,
editor-or-not and parameter names onto the type is what makes the compact face possible.

**`InsertLibrary` is an interface, and it looks like indirection for its own sake.** It is not, for
two independent reasons:

- **The shipping library is empty until the remap insert.** A slot written directly against it could
  never be shown occupied, so the toggles, the greying, the remove button and the picker's own
  rendering would all go unverified until two plans from now. With the interface, a test library
  supplies types and the face is exercised now.
- **A slot should depend on "a library", not on "the library".** It has no business knowing how effect
  types are enumerated, and nothing about a slot changes when that changes.

**`describe()` answers an unknown type with an empty description rather than failing.** A preset
written by a later build naming a type this one does not have is a normal input, not an error — the
same rule `HarmonicInsertTypeInfo::isInLibrary()` exists for. An empty description reads as an empty
slot, which is the honest rendering of "there is supposed to be something here and this build does not
have it".

**`availableTypes()` returns occupant values rather than enum values**, because that is what the
occupant entry stores and what the picker has to write back. It never contains zero: zero is the
absence of an effect, not one of them.

**`createEditor()` takes a registry, a watcher and a BLOCK, not just a type.** An effect's bulk state
-- a curve, a table -- lives in a per-block domain-state entry, and an editor edits the entry belonging
to the block it was opened from. Handing it the type alone would have left all five slots editing one
curve. The block is on the library rather than on a placed instance for the same reason everything else
here is: there is no instance the UI can legally reach.

**`hasExpandedEditor` is on the description rather than inferred from `parameterNames` being
non-empty.** An effect could have generic parameters that fit on the compact face, or an editor that
draws something other than parameters — a curve, for instance, which is exactly what the remap needs.
Inferring one from the other would tie two unrelated decisions together.

**Message thread only, because every method allocates** — a `std::vector`, a `juce::String`, a
`juce::StringArray`. That is fine for what reads them and is stated so nothing tries to describe a
type from the cook.

## History & evolution

**Created 2026-09-05**, while building the slot face, from metadata that had lived on `HarmonicInsert`
for exactly one chapter.

**The version it replaced put `supportedTargets()` and `parameterNames()` on the insert itself.** That
is the natural object-oriented shape and it was written first. It does not work here: the face is on
the message thread and the instances are private and audio-thread-owned, so there is nothing on screen
that can hold one to ask. The failure is a layering one rather than a threading bug — the code would
have compiled and simply had no way to reach an answer.

**A `std::function` describer callback was considered instead of an interface** and rejected: the slot
needs two related answers (enumerate, describe), and two callbacks passed separately can disagree
about which library they came from, where one object cannot.

## Open questions / friction with Plugin-vision

- **The shipping library enumerated nothing until 2026-09-06**, when the remap became its first type.
  `availableTypes()` returning an empty vector is still what would make an empty slot's picker empty
  rather than absent, which is the honest rendering of a build with no effects in it.
- **`§4.3`'s patcher will want the same shape for its own effect catalogue**, over an unbounded set;
  the interface generalises, the enum-backed implementation does not.

## Reference

`InsertDescription`
- `name` — what the effect is called on the picker and a slot header.
- `targets` — which of the three targets it can reach; the rest grey out.
- `hasExpandedEditor` — whether a click in the slot's preview band opens anything at all.
- `parameterNames` — display names for whichever generic parameters the effect uses.

`InsertLibrary`
- `~InsertLibrary()` — virtual; a slot holds a library through this base.
- `availableTypes()` — the occupant values a picker may offer. Never contains zero.
- `createEditor(int, DomainStateRegistry&, DomainStateWatcher&, int)` — one block's expanded editor,
  or nullptr for a type that has none. Returns nullptr exactly when `hasExpandedEditor` is false.
- `describe(int)` — what a type is, or an empty description for one this library does not have.
- `InsertLibrary()` — protected; only ever constructed as the base of a real library.

## Source files

**Documents this file:**
- [`src/Generate/Overtone/Inserts/InsertLibrary.h`](src/Generate/Overtone/Inserts/InsertLibrary.h) *(header-only; no `.cpp`)*

**Related — source for files this doc refers to:**
- [`src/Generate/Overtone/Inserts/HarmonicInsert.h`](src/Generate/Overtone/Inserts/HarmonicInsert.h)
- [`src/Generate/Overtone/Inserts/HarmonicInsertType.h`](src/Generate/Overtone/Inserts/HarmonicInsertType.h)

## 2026-09-10 — A description carries a painter and a function returning its watch IDs

The compact face is generic and a preview is effect-specific, so the effect had to supply the
drawing. `InsertDescription` gained two fields for it.

They are raw function pointers rather than `std::function`, and the narrower type is the point:
every other field here is a fact about the TYPE, and `std::function` would admit a capturing lambda
— which would imply per-instance state that this struct's whole design says does not exist.

The watch IDs are a **function of the block**, not a list. `describe()` is static and type-level
while the entries an effect reads are per-block, so a plain `StringArray` field could not express
which entry a given slot should watch. That is the shape this nearly shipped as.

An effect with no painter shows an empty band rather than a different layout, which is what keeps
one face rather than two.


**`hasPhaseCycles` (2026-10-29).** An effect declares whether it honours the Phase Cycles toggle, which decides whether the slot menu offers it.
