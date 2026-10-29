# ModulationRowComponent

## Related docs

- [`docs/human-documentation/src/Graphics/Units/_module.md`](docs/human-documentation/src/Graphics/Units/_module.md)
- [`docs/human-documentation/src/Graphics/Units/ParameterPopupComponent.md`](docs/human-documentation/src/Graphics/Units/ParameterPopupComponent.md)
- [`docs/human-documentation/src/Modulation/Modulatable.md`](docs/human-documentation/src/Modulation/Modulatable.md)
- [`docs/human-documentation/src/Modulation/ModulationUiState.md`](docs/human-documentation/src/Modulation/ModulationUiState.md)
- [`docs/human-documentation/src/Modulation/ModulationRouter.md`](docs/human-documentation/src/Modulation/ModulationRouter.md)
- [`docs/human-documentation/src/Core/Parameters/DomainStateEditableParameter.md`](docs/human-documentation/src/Core/Parameters/DomainStateEditableParameter.md)
- [`docs/conventions.md`](docs/conventions.md)
- [`docs/glossary.md#armed-drag`](docs/glossary.md#armed-drag)
- [`docs/glossary.md#type-accent`](docs/glossary.md#type-accent)

## Role

One assignment's row inside
[`ParameterPopupComponent`](docs/human-documentation/src/Graphics/Units/ParameterPopupComponent.md):
whose it is, how deep, which way, and a way out.

## Design reasoning

**Removal lives here and only here, and that is the file's central decision.** No gesture on a
control removes an assignment — the [armed drag](docs/glossary.md#armed-drag) creates and adjusts,
Shift+drag only adjusts, and neither ever deletes. A depth dragged to exactly zero is a legitimate
state that stays: the modulator keeps its row and is one drag from audible again. *Why it is
concentrated here:* removal is the only irreversible action in the whole gesture set, and a mistimed
modifier must not be able to reach it. *Rejected: a depth reaching zero removing itself* — it makes
the one destructive action a side effect of an ordinary drag, and it makes "off" unreachable without
deleting.

**It is the precise editor to the armed drag's fast path.** The drag sets a depth by feel and this
row sets it by number, and both land on the same assignment's depth lane — so the two surfaces cannot
disagree about what an assignment is. That is the same argument that put the typed-value popup on
every control rather than building a second way to enter numbers.

**It addresses its assignment by (source, target), never by index.** An index shifts whenever another
assignment is removed, so a row holding one would edit its neighbour after any removal anywhere. The
one place an index IS used is the depth adapter, which addresses an entry ELEMENT and cannot be
anything else — which is exactly why the popup rebuilds its whole row list rather than refreshing
rows in place.

**The depth field has two readings and neither is a second number.** A percentage says how much of
the control's travel the modulator covers; the native reading says the same thing in the target's own
units, and comes from `ModulationRouter::nativeDepthText()` because a span in semitones is not
something this class can produce from a number alone. The native span is measured from the CURRENT
base rather than from the middle of the range, because a skewed range makes the same depth a
different span depending on where the control sits — which is the true answer rather than an
inconvenience.

**The reading switches on a click on the row's own background, not on a unit label.** The depth
field's own clicks are all spent already — a drag adjusts, a double-click resets, a right-click
raises the popup — so the switch cannot live on the number it switches. The source-name label is set
non-intercepting so its band reaches the row.

**The bipolar toggle re-assigns rather than writing the bipolar lane.** Flipping polarity goes
through the one call that knows what an assignment is, which is what stops a second write path
existing for half of one.

**Its own watch reseeds the toggle; the popup's watch rebuilds the list.** Two watches on the same
entry, and they answer different questions: the popup's is "did the SET change", this one's is "did
MY assignment change". An armed drag elsewhere that flips polarity moves this toggle without the list
being torn down.

## History & evolution

Created 2026-09-13, as chapter 1 of the modulation plan set's sixth and last plan — the section
[`ParameterPopupComponent`](docs/human-documentation/src/Graphics/Units/ParameterPopupComponent.md)
was named for when right-click was spent on it in 2026-08-25, and was built empty until now.

Three shapes changed between the plan and the code, all in this session and all recorded in the
plan's Status:

- [`DomainStateEditableParameter`](docs/human-documentation/src/Core/Parameters/DomainStateEditableParameter.md)
  gained a LANE and a `setDisplayRange()`. The depth field edits one lane of a strided entry whose
  single declared range is as wide as the largest target number — a field offered that range would
  travel four thousand units to cross two.
- `ModulationRouter` gained `nativeDepthText()` and kept the parameter pointer on each binding, for
  the native reading.
- The reading switch moved off a unit label onto the row's background, described above.

## Open questions / friction with Plugin-vision

**`setRemovable(false)` is called by nothing.** It exists for the anchor envelope's protected
routing — §6.1's "never removable to a VCA-less state" — which is not reachable yet: the envelope's
output still goes through the VCA seam rather than through an assignment, so there is no assignment
to protect.

**A row has no bypass.** The assignment entry carries an `enabled` lane and the router honours it,
but nothing writes it — a user who wants a modulator temporarily off drags its depth to zero, which
works and is not the same thing.

## Reference

Exhaustive.

**Public:**

- `ModulationRowComponent(key, state, source, target)` — builds the four controls and registers a watch.
- `~ModulationRowComponent()` — drops the watch.
- `paint(g)` — the type-accent strip down the left edge.
- `resized()` — the delete icon off the right, then the toggle, then the depth field; the name keeps the rest.
- `mouseDown(event)` — the accent strip focuses; anywhere else switches the depth reading.
- `setRemovable(canRemove)` — hides the delete icon.
- `getSource()` — which modulator this row edits.
- `isRemovable()` — whether the delete icon is shown.
- `getFixedHeight()`, `getPaddingKey()` — forwarded from the config.

**Private:**

- `reloadFromState()` — reseeds the toggle; what the watch fires.
- `removeAssignment()` — resolves the index at the click and removes.
- `getAccentBounds()` — the strip, in this row's coordinates.
- `depthText(depth)` — whichever of the two readings is current.
- `config` — held by reference, so a later style edit is tracked rather than snapshotted.
- `state`, `source`, `target`.
- `depthEditable` — declared before the field that borrows it.
- `sourceName`, `depthField`, `bipolarToggle`, `removeButton`.
- `showNativeDepth` — per row, so two modulators on one control can read differently.
- `removable`.

File-local to the `.cpp`: `iconCross`, `watchRateDivisor`, `depthDecimals`, `depthExtent`,
`percentScale`.

## Source files

**Documents this file:**

- [`src/Graphics/Units/ModulationRowComponent.h`](src/Graphics/Units/ModulationRowComponent.h)
- [`src/Graphics/Units/ModulationRowComponent.cpp`](src/Graphics/Units/ModulationRowComponent.cpp)

**Related — source for files this doc refers to:**

- [`src/Graphics/Configs/Components/ModulationRowConfig.h`](src/Graphics/Configs/Components/ModulationRowConfig.h)
- [`src/Graphics/Units/ParameterPopupComponent.h`](src/Graphics/Units/ParameterPopupComponent.h)
- [`src/Modulation/Modulatable.h`](src/Modulation/Modulatable.h)
- [`src/Modulation/ModulationUiState.h`](src/Modulation/ModulationUiState.h)
- [`src/Modulation/ModulationRouter.h`](src/Modulation/ModulationRouter.h)
- [`src/Core/Parameters/DomainStateEditableParameter.h`](src/Core/Parameters/DomainStateEditableParameter.h)
- [`src/Tests/UnitTests/ParameterPopupModulationTests.cpp`](src/Tests/UnitTests/ParameterPopupModulationTests.cpp)

## Keyboard navigation (2026-10-04)

- The remove button carries a Title Case title, since it shows only an icon.

## Widths (2026-10-05)

- The popup was widened to 190 and the depth, bipolar and remove widths cut to 56, 24 and 18 because "Mod Wheel" did not fit.

**Bound to its occurrence (2026-10-29).** A row takes the occurrence it edits, names a later copy " #n", and flips polarity through `setAssignmentBipolar()` so it never touches another copy.
