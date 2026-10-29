# ModMatrixStripComponent

## Design reasoning

- One strip per modulated parameter, because every assignment gesture starts from a parameter (§4.4 I7).
- Close-all confirms, because it is destructive and the developer settled every destructive action on the confirm popup.
- The name does not navigate to its control, by the developer's choice over jump-and-glow.

## Source files

**Documents this file:**
- [`src/Modulation/Matrix/ModMatrixStripComponent.h`](src/Modulation/Matrix/ModMatrixStripComponent.h)
- [`src/Modulation/Matrix/ModMatrixStripComponent.cpp`](src/Modulation/Matrix/ModMatrixStripComponent.cpp)

## Blocks and analyzer (2026-10-24)

2026-10-24: the strip holds its assignment blocks and the analyzer.

## Chip drag onto a strip (2026-10-24)

2026-10-24: a chip drags onto a Mod Matrix strip to add its modulator at zero depth, as the developer settled for adding from the tab.

**Hover hands the analyzer a range source (2026-10-29).** A block's hover passes the analyzer a function reading `rangeOf(index)` rather than the range itself, so the bar follows polarity and depth while hovered.

**The '+' adds copies (2026-10-29).** The card's '+' lists every modulator under the four-copy cap and always appends a new copy, while a chip drop and an armed Enter still add nothing for a modulator already on the card (developer).

**Card names from the target path (2026-10-29).** A card's name is `ModTargetPath::cardLabel()`, one level per line at Main 11 in a 48 px box of up to four lines, because the developer wants a name to show where its target sits ("Overtone Generator 1" / "Insert 5" / "Phase Depth").
