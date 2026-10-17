# LfoComponent

## Related docs

- [`docs/human-documentation/src/Modulation/_module.md`](docs/human-documentation/src/Modulation/_module.md)
- [`docs/human-documentation/src/Modulation/Lfo/LfoConfig.md`](docs/human-documentation/src/Modulation/Lfo/LfoConfig.md)
- [`docs/human-documentation/src/Modulation/Lfo/LfoOscillator.md`](docs/human-documentation/src/Modulation/Lfo/LfoOscillator.md)
- [`docs/human-documentation/src/Modulation/Lfo/LfoTiming.md`](docs/human-documentation/src/Modulation/Lfo/LfoTiming.md)
- [`docs/human-documentation/src/Modulation/Ahdsr/AhdsrComponent.md`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrComponent.md)
- [`docs/human-documentation/src/Graphics/Components/CurveEditorComponent.md`](docs/human-documentation/src/Graphics/Components/CurveEditorComponent.md)
- [`docs/human-documentation/src/Graphics/Components/General/PanelComponent.md`](docs/human-documentation/src/Graphics/Components/General/PanelComponent.md)
- [`docs/human-documentation/src/Core/Parameters/DomainStateEditableParameter.md`](docs/human-documentation/src/Core/Parameters/DomainStateEditableParameter.md)
- [`docs/human-documentation/src/Core/Parameters/ApvtsEditableParameter.md`](docs/human-documentation/src/Core/Parameters/ApvtsEditableParameter.md)
- [`docs/glossary.md#type-accent`](docs/glossary.md#type-accent)
- [`docs/glossary.md#timebase`](docs/glossary.md#timebase)
- [`docs/glossary.md#floating-layer`](docs/glossary.md#floating-layer)
- [`docs/conventions.md`](docs/conventions.md)

## Role

The drawable LFO's card in the modulator rack: a
[`CurveEditorComponent`](docs/human-documentation/src/Graphics/Components/CurveEditorComponent.md)
filling the face, one control row beneath it, and a button that opens the same editor in a floating
window.

## Design reasoning

**The pop-out hosts the same editor component rather than a second one.** Both instances bind the
same curve entry and both poll it through the same watcher, so there is nothing to sync and nothing
to get wrong — an edit in either is an edit to the entry, and the other redraws because its watch
fires. This is the shape the effects patcher's compact-face-plus-floating-window pair is specified
to use, applied here to the first device that needs it.

**It does NOT share the modulation panel's chrome roles, and that is the difference from the anchor
envelope.** [`AhdsrComponent`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrComponent.md)
borrows the panel's colours outright as a protection cue: it cannot be deleted or reordered, so it
has to read as part of the frame. This card is an ordinary modulator — reachable, editable, and
eventually removable — so borrowing that cue would say something untrue about it. Its interior is the
rack's own background and its outline is the LFO's **type accent**, which is what identifies the type
wherever it is referenced: on this outline today, on an assignment's chip once the assignment UI
exists.

**The rate field is REBUILT on a timebase change rather than repointed.**
`TextLabelDraggableComponent` binds a **borrowed** `EditableParameter&` — it does not own one — so
there is no setter that could aim it at the other adapter. Both adapters are therefore held for the
card's whole life and only the widget is destroyed and remade, which costs a widget rather than a
handle resolve and a watch registration. The old field is reset *before* the new one is built,
because two widgets alive over one adapter would both be subscribed to it.

**The division field shows a label, not its number.** The entry stores `4`; the control means `1/4`.
No `ParameterFormats::Unit` formats an index into a frozen table, so
[`DomainStateEditableParameter`](docs/human-documentation/src/Core/Parameters/DomainStateEditableParameter.md)
gained an optional text formatter and this card sets one from
[`LfoTiming`](docs/human-documentation/src/Modulation/Lfo/LfoTiming.md)'s own name table. Only the
display is overridden; the value, the range and the writes stay the entry's.

**The two dropdowns are watched rather than wired to each other.** A menu's `onSelect` writes the
entry and stops there; the watch on that entry is what moves the trigger and rebinds the rate field.
That means a preset load, an init, or anything else writing the same entry produces the same UI
update, with neither menu knowing this card exists — and `setSelectedId()` deliberately does not fire
`onSelect`, so pushing a value in cannot loop back into the write that produced it.

**The pop-out's window is asked for rather than remembered.** The card keeps no window id, so there
is nothing to invalidate when the user closes the window behind its back, and pressing the button
twice raises the one editor instead of spawning a second — the same arrangement `InsertSlotComponent`
uses, and for the same reason.

**Its destructor does two things that are both required.** The watcher stores a bare owner pointer,
so a watch left behind would call into freed memory on the next tick; and the floating layer holds a
window whose content points at entries this card resolved. That second one is why the card is
declared *after* the layer in `PluginEditor` — members die in reverse declaration order, so a card
declared above it would reach into a layer already gone.

### `resized()` places the row first and gives the graph what is left

The editor used to be sized from a ratio and the control row took the remainder; now the row's
authored height and gap come off the bottom and the editor takes the rest. The order is the whole
change: the fixed thing is placed against a known number, and the flexible thing absorbs the card's
actual height, whatever the global scale step has made it.

The three controls are separated by that same gap, taken between each pair and before the pop-out
button, rather than butted against one another. Butted, three bordered widgets read as one bar split
by its own outlines — the gap is what makes them read as three controls.

### The bottom row's three controls are named

None of the card's six controls was named. The three in the bottom row now carry a label band above
them, laid out with exactly the same removals and gaps the control row uses, so each label is the
width of the control beneath it and a column reads as a label above a control — the arrangement the
locked slot's three columns already use.

**The pop-out button's column is deliberately label-less.** It is an icon whose shape is its meaning,
and a label under it would name the one control in the row that does not need naming.

## History & evolution

Created 2026-09-13, as chapter 4 of the modulation plan set's fourth plan — the first card the
modulator rack has ever held. The rack itself was built empty in an earlier plan, deliberately, so
that the dock's three zones were established before anything had to fit into them.

Three shapes changed between the plan and the code, all in this session and all recorded in the
plan's Status:

- The plan spelled the config key enumerator `LfoComponent`, colliding with this class's own name
  wherever both are visible; it became `Lfo`, matching `AhdsrType`'s shape.
- The plan had the card carry the pop-out window's title on its config. It reads the title from its
  own header config instead, so the window and the card cannot name the LFO two different things.
- The text formatter on `DomainStateEditableParameter` did not exist and was added for the division
  field.

## Open questions / friction with Plugin-vision

**The playhead is not drawn yet.** [`LfoOscillator`](docs/human-documentation/src/Modulation/Lfo/LfoOscillator.md)
exposes `getPhase()` for it and the processor exposes the oscillator const for the same reason, but
nothing on this card reads either. A marker over the curve is what makes a trigger mode legible at a
glance, and it is the obvious next thing this component wants.

**The card is fixed at one position in the rack.** The vision's two-tier modulator strip owns where
cards sit, with a compact grab bar and horizontal scrolling; until it exists the card is placed by a
constant, exactly as the anchor envelope is.

## Reference

Exhaustive.

**Public:**

- `LfoComponent(key, registry, domainState, watcher, floatingLayer)` — resolves seven entries, builds
  the editor, the two dropdowns, the rate field and the pop-out button, and registers two watches.
- `~LfoComponent()` — unwatches, and closes the pop-out if one is open.
- `resized()` — editor by ratio, control row beneath; chains to the base last.
- `getFixedWidth()` / `getFixedHeight()` — from this card's own config, not the panel's.

**Private:**

- `togglePopOut()` — opens the pop-out, or raises the open one.
- `refreshRateBinding()` — rebuilds the rate field over whichever adapter the timebase names.
- `refreshMenuSelections()` — pushes both entries onto their dropdowns' triggers.
- `currentTimebase()` — the timebase entry's value, clamped into the declared four.
- `config` — held by reference, so a later style edit is tracked rather than snapshotted.
- `domainState`, `watcher`, `floatingLayer` — the three collaborators, all by reference.
- `curveEntry`, `timebaseEntry`, `triggerEntry`, `divisionEntry`, `gridXEntry`, `gridYEntry`,
  `snapEntry` — the seven handles.
- `editor` — the curve editor on the face.
- `triggerMenu`, `timebaseMenu` — the two dropdowns, built from one key.
- `rateEditable`, `divisionEditable` — both adapters, held for this card's life.
- `rateField` — the widget over whichever of the two is current.
- `popOutButton` — the button that fires `togglePopOut()`.
- `rateFieldIsHertz` — which adapter the field is built over; unset until the first refresh.

File-local to the `.cpp`: `iconExpand`, `watchRateDivisor`, `timebaseLabels`, `triggerLabels`,
`indexOfLabel()`.

## Source files

**Documents this file:**

- [`src/Modulation/Lfo/LfoComponent.h`](src/Modulation/Lfo/LfoComponent.h)
- [`src/Modulation/Lfo/LfoComponent.cpp`](src/Modulation/Lfo/LfoComponent.cpp)

**Related — source for files this doc refers to:**

- [`src/Modulation/Lfo/LfoConfig.h`](src/Modulation/Lfo/LfoConfig.h)
- [`src/Modulation/Lfo/LfoOscillator.h`](src/Modulation/Lfo/LfoOscillator.h)
- [`src/Modulation/Lfo/LfoTiming.h`](src/Modulation/Lfo/LfoTiming.h)
- [`src/Modulation/Ahdsr/AhdsrComponent.h`](src/Modulation/Ahdsr/AhdsrComponent.h)
- [`src/Graphics/Components/CurveEditorComponent.h`](src/Graphics/Components/CurveEditorComponent.h)
- [`src/Graphics/Components/General/PanelComponent.h`](src/Graphics/Components/General/PanelComponent.h)
- [`src/Graphics/Components/General/FloatingLayerComponent.h`](src/Graphics/Components/General/FloatingLayerComponent.h)
- [`src/Graphics/Components/Interactive/TextLabelDraggableComponent.h`](src/Graphics/Components/Interactive/TextLabelDraggableComponent.h)
- [`src/Graphics/Components/Interactive/MenuDropdownComponent.h`](src/Graphics/Components/Interactive/MenuDropdownComponent.h)
- [`src/Graphics/Components/Interactive/ButtonIconComponent.h`](src/Graphics/Components/Interactive/ButtonIconComponent.h)
- [`src/Core/Parameters/DomainStateEditableParameter.h`](src/Core/Parameters/DomainStateEditableParameter.h)
- [`src/Core/Parameters/ApvtsEditableParameter.h`](src/Core/Parameters/ApvtsEditableParameter.h)
- [`src/Generate/Overtone/Units/InsertSlotComponent.h`](src/Generate/Overtone/Units/InsertSlotComponent.h)
- [`src/PluginEditor.h`](src/PluginEditor.h)

## Larger type, same card (2026-09-30)

The labels render at 22px and the graph grew to 87px by reclaiming card and editor padding, because the card and the dock keep their heights.

## Equal thirds and an inset arrow (2026-09-30)

The bottom row divides into three equal columns and the pop-out arrow moved one gap in from the right edge, removing the 40px hole the authored widths left.

## Labels halved to 11px (2026-09-30)

At the developer's request both label bands went from 22 back to 11, the grid strip to 33, and the 22px freed goes to the graph.

## Why the card's outline is neutral

The developer reversed the accent-coloured outline, choosing to match the anchor card over also neutralising the header accent.

## Envelope in the trigger menu (2026-10-03)

The trigger menu gains "Envelope" as its fourth entry.

## Keyboard navigation (2026-10-04)

- A navigation level: a bordered section the keyboard steps into with Page Down, its groups flattened into it.
- The level carries a Title Case title, which a screen reader announces as the group's name.
- Both menus and the pop-out button carry Title Case titles for screen readers.


## The pop-out button on the graph (2026-10-04)

The pop-out button sits on the graph's top-right corner, and Trigger, Timebase and Rate line up under the grid strip's three columns.

The pop-out moved from the graph corner into the card's header, since it was the only pop-out outside a header.
