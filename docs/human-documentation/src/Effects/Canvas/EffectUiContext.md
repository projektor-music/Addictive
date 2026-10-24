# EffectUiContext

## Related docs

- [`EffectsCanvasComponent`](docs/human-documentation/src/Effects/Canvas/EffectsCanvasComponent.md)

## Role

What every effects surface reads, in one struct.

## Design reasoning

- One struct handed to every surface, so a new shared dependency is one field rather than a constructor change on every component.
- Modulation and the floating layer may be null, for a screenshot entry or a surface that may not open windows.

## History & evolution

- Created 2026-10-16 by the effects set's canvas plan.

## Reference

- `parameters`, `domainState`, `watcher`, `patch`, `tempo`, `modulation`, `floatingLayer`.

## The effect manual button (2026-10-24)

- 2026-10-24: `openManual` carries the editor's scoped manual opener, because the developer wanted it to open the effect's own manual section the way the generator's and the dock's do.

## Source files

**Documents this file:**
- [`src/Effects/Canvas/EffectUiContext.h`](src/Effects/Canvas/EffectUiContext.h)

- 2026-10-23: `presetSession` is null in a screenshot entry, where no effect window offers presets.
