# LfoConfig

## Related docs

- [`docs/human-documentation/src/Modulation/_module.md`](docs/human-documentation/src/Modulation/_module.md)
- [`docs/human-documentation/src/Modulation/Lfo/LfoComponent.md`](docs/human-documentation/src/Modulation/Lfo/LfoComponent.md)
- [`docs/human-documentation/src/Modulation/Ahdsr/AhdsrConfig.md`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrConfig.md)
- [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md)
- [`docs/human-documentation/src/Graphics/Configs/ConfigFactory.md`](docs/human-documentation/src/Graphics/Configs/ConfigFactory.md)
- [`docs/human-documentation/src/Graphics/Configs/ConfigKeys.md`](docs/human-documentation/src/Graphics/Configs/ConfigKeys.md)
- [`docs/glossary.md#type-accent`](docs/glossary.md#type-accent)
- [`docs/glossary.md#co-located`](docs/glossary.md#co-located)
- [`docs/conventions.md`](docs/conventions.md)

## Role

Layout data for [`LfoComponent`](docs/human-documentation/src/Modulation/Lfo/LfoComponent.md): the
card's panel key, its four child keys, the split between the editor and the control row, and its
fixed size.

## Design reasoning

**Co-located with its component rather than sitting in `Graphics/Configs/`**, exactly as
[`AhdsrConfig`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrConfig.md) is: it configures one
section's own card, not a widget several sections reuse. The general key-plus-factory pattern is
[`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md)'s
story and is not restated here.

**It holds its children's keys, not their configs.** That is what keeps this file free of any
`ConfigFactory` include, and so free of the circular dependency that would follow — the factory
includes every config, so a config that included the factory would close the loop. The panel key
rides along for the same reason the envelope card's does: the card takes one key rather than two.

**No colours of its own, and the type accent is why that is worth stating.** The instinct on a card
whose identity *is* a colour is to give the config an accent field. It does not have one: the card's
outline colour is a role on its `PanelConfig`, and that role is the LFO's **type accent** key
itself — shared outright rather than copied, so the accent cannot end up different on the card and on
whatever else marks the LFO later. This is the same mechanism the anchor envelope's protection cue
uses, pointed at a different question.

**One dropdown key for both dropdowns.** The trigger and the timebase sit in one row of one card and
differ only in what they list. Two keys that could diverge would be two things to keep in step for
nothing; `conventions.md`'s rule that two colours merely matching today is not a reason to share a
key does not apply, because these two are the same control in the same place.

**The pop-out window's title is deliberately NOT a field here.** An early draft carried one. It would
have been a second copy of the name the card's own header already draws, and the two could then
disagree — so the component reads the header config's name instead, through the established route of
a parent resolving a child's style as input.

**Proportions are a ratio, spacing is the box model.** `editorHeightRatio` decides how the card
divides, so the split survives the card being given a different size; how far things sit apart is an
`EdgeType` key, not a number here. The three widths are pixels because each is what one control needs
to read — the longest word a dropdown lists, `40.00 Hz` on the rate field, a square for the button.

**The card is 209 tall, not 214 (2026-09-22).** It tracks the anchor card's height rather than having
one of its own: the two sit on the same top edge in the dock, so aligned bottoms are only true while
the heights match — which is now asserted in `EditorLayoutTests` rather than left to agreement.

### The control row is authored in pixels, the graph takes the slack

`editorHeightRatio` gave the editor a 0.74 share of the card's content height and left the control
row the remainder. At 175px of content that remainder was 45px, while the factory comment beside the
ratio said the row was 22 — a number that had stopped being true without anything noticing, because a
ratio states a share and a comment states a consequence, and only one of them is checked by being
wrong on screen.

Two authored pixel fields replaced it: `controlRowHeight` and `controlRowGap`. **A row of type does
not scale with a ratio** — its height is decided by what the widgets in it need to read, which is a
pixel fact, not a proportion. That is the same rule `HarmonicGlobalsConfig`'s two row heights already
followed. The graph is the one thing in the card that can absorb an arbitrary height, so it is the
one thing sized by subtraction.

**Why the gap is one number rather than two.** It is used between the row and the graph above it and
between the row's own three controls, and those reading as the same gap is what makes the bottom of
the card look deliberate rather than assembled. A second number could only ever make them disagree.

### The label band is a config field, not a constant

`labelKey` and `labelHeight` were appended for the bottom row's three descriptors. The key is the
locked slot's label style verbatim — same font, same size, same centred justification, same margin —
because two label styles in one plugin read as two kinds of label, and this row is doing the same job
the locked slot's row does.

Both are appended last with defaults, so the entry is the only call site that had to change.

## History & evolution

Created 2026-09-13, as chapter 4 of the modulation plan set's fourth plan, alongside the component it
configures.

The card is authored at **320 × 214**. The height is the anchor envelope card's, unchanged, so the
dock's own arithmetic does not have to move; the width is what a sixteen-step grid needs before its
lines start touching. `EditorLayoutTests` asserts that the rack is wide enough to hold one of these
at the reference window size.

The only shape that changed between the plan and the code is the dropped `popOutTitle` field,
described above.

## Open questions / friction with Plugin-vision

The fixed size is the same kind of placeholder the anchor card's is: once the two-tier modulator
strip owns where cards sit, a card's size becomes the strip's to derive, and a fixed pair here
becomes something the strip has to either honour or override.

## Reference

Exhaustive.

- `LfoConfig(panelKey, editorKey, menuKey, rateFieldKey, popOutButtonKey, editorHeightRatio,
  menuWidth, rateFieldWidth, popOutButtonWidth, fixedWidth, fixedHeight, paddingKey)`
- `getPanelKey()` — the card's own panel shell, whose outline carries the type accent.
- `getEditorKey()` — the curve editor filling the face, and the one the pop-out builds too.
- `getMenuKey()` — shared by the trigger and timebase dropdowns.
- `getRateFieldKey()` — the rate readout.
- `getPopOutButtonKey()` — the button that opens the floating window.
- `getEditorHeightRatio()` — the editor's share of the content height; the control row takes the rest.
- `getMenuWidth()` — pixel width of each dropdown.
- `getRateFieldWidth()` — pixel width of the rate readout.
- `getPopOutButtonWidth()` — pixel width of the pop-out button, which is square.
- `getFixedWidth()` / `getFixedHeight()` — the card's authored size.
- `getPaddingKey()` — the band inside the border the two rows are laid out within.
- `operator==` — defaulted, field-by-field, for the factory's round-trip test.

## Source files

**Documents this file:**

- [`src/Modulation/Lfo/LfoConfig.h`](src/Modulation/Lfo/LfoConfig.h)

**Related — source for files this doc refers to:**

- [`src/Modulation/Lfo/LfoComponent.h`](src/Modulation/Lfo/LfoComponent.h)
- [`src/Modulation/Ahdsr/AhdsrConfig.h`](src/Modulation/Ahdsr/AhdsrConfig.h)
- [`src/Graphics/Configs/ConfigKeys.h`](src/Graphics/Configs/ConfigKeys.h)
- [`src/Graphics/Configs/ConfigFactory.h`](src/Graphics/Configs/ConfigFactory.h)
- [`src/Graphics/Configs/ConfigFactory.cpp`](src/Graphics/Configs/ConfigFactory.cpp)
- [`src/Graphics/Configs/Components/PanelConfig.h`](src/Graphics/Configs/Components/PanelConfig.h)
- [`src/Tests/UnitTests/EditorLayoutTests.cpp`](src/Tests/UnitTests/EditorLayoutTests.cpp)

## Labels are 22px (2026-09-30)

`labelHeight` rose to 22 with no vertical margin, and the card's vertical padding fell to 4, so the type doubles while the card stays 209 tall.

## The LFO row divides itself (2026-09-30)

`menuWidth` and `rateFieldWidth` are gone: the three controls take equal thirds of what the square pop-out button leaves, so they line up with the grid strip above.


## controlRowGap (2026-10-04)

`controlRowGap` now also insets the pop-out button from the graph's corner.

The pop-out button key and width are gone, because the header now carries the pop-out.
