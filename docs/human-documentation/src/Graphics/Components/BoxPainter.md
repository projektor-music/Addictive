# BoxPainter

## Related docs

- [`docs/human-documentation/src/Graphics/Components/_module.md`](docs/human-documentation/src/Graphics/Components/_module.md)
- [`docs/design-standard.md`](docs/design-standard.md)

## Role

Paints a box's fill and outline as one shape, for every box-shaped widget.

## Design reasoning

- The outline is stroked wholly inside the box, because `drawRoundedRectangle` centres its stroke on the path and so leaked half of it past the box.
- The fill takes the outline's outer rounding, because a square fill under a rounded outline showed background colour outside the corners.
- Free functions in a namespace rather than a class, because painting a box holds no state.

## History & evolution

- 2026-10-28: created by the design-quality pass, replacing seven widgets' own fill-and-stroke pairs that each got the corner bleed or the half-outside stroke wrong in a different way.

## Reference

- `paint(g, box, fill, outline, outlineWidth, rounding)` — fills the box, square or rounded, then calls `paintOutline()`.
- `paintOutline(g, box, outline, outlineWidth, rounding)` — strokes the outline inside the box; draws nothing at a width of 0.

## Source files

**Documents this file:**
- [`src/Graphics/Components/BoxPainter.h`](src/Graphics/Components/BoxPainter.h)
- [`src/Graphics/Components/BoxPainter.cpp`](src/Graphics/Components/BoxPainter.cpp)

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/Interactive/ButtonTextComponent.cpp`](src/Graphics/Components/Interactive/ButtonTextComponent.cpp)
- [`src/Graphics/Components/Interactive/ButtonIconComponent.cpp`](src/Graphics/Components/Interactive/ButtonIconComponent.cpp)
- [`src/Graphics/Components/Interactive/MenuDropdownComponent.cpp`](src/Graphics/Components/Interactive/MenuDropdownComponent.cpp)
- [`src/Graphics/Components/Interactive/TextLabelDraggableComponent.cpp`](src/Graphics/Components/Interactive/TextLabelDraggableComponent.cpp)
- [`src/Modulation/ModulationChipComponent.cpp`](src/Modulation/ModulationChipComponent.cpp)
- [`src/Modulation/ModulationBarComponent.cpp`](src/Modulation/ModulationBarComponent.cpp)
- [`src/Keyboard/VoiceSectionComponent.cpp`](src/Keyboard/VoiceSectionComponent.cpp)
