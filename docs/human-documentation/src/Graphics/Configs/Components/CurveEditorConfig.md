# RemapEditorConfig

## Related docs
- [`docs/human-documentation/src/Graphics/Components/CurveEditorComponent.md`](docs/human-documentation/src/Graphics/Components/CurveEditorComponent.md) — the component it styles
- [`docs/human-documentation/src/Modulation/Ahdsr/AhdsrGraphConfig.md`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrGraphConfig.md) — the config it deliberately mirrors
- [`docs/human-documentation/src/Graphics/Configs/ConfigFactory.md`](docs/human-documentation/src/Graphics/Configs/ConfigFactory.md) — where its one instance is registered

## Role
Colours, strokes, radii and curve resolution for the remap curve editor.

## Design reasoning

**Co-located with its component rather than in `Graphics/Configs/Components/`**, the same way
`AhdsrGraphConfig` sits beside its graph and `HarmonicEditorConfig` beside the harmonic editor. All
three configure a section-specific Unit rather than a reusable widget, so they belong with the section
that owns them.

**Every stroke, radius and grab radius is the envelope graph's own number, deliberately.** The two are
the same kind of object — a bent curve with draggable points and mid-segment bend handles — and a
curve editor that drew its handles a pixel larger for no reason would read as a different control.
The palette mirrors it role for role for the same reason: white for the primary handles so they
out-contrast the curve they sit on, `Color_1` for the curve and the secondary bend handles,
`Foreground_2` for the border.

**Two numbers are NOT shared, and each is a real difference rather than an oversight:**

- **10 px of padding rather than 8.** A remap's two endpoints are pinned exactly to the axis ends, so
  a handle is always drawn on the plotting rectangle's left and right edges. An envelope's first node
  is not pinned that way, so it never needed as much room.
- **`curveResolution` has no envelope-graph counterpart at all.** That graph samples per stage, across
  a piecewise axis; this one samples across a single continuous axis and needs to be told how finely.
  It is a **count** rather than a pixel step so a paint costs the same however wide the floating
  window is dragged.

**`grabRadius` is larger than either drawn radius on purpose.** A handle that can only be grabbed
where it is visible is hard to hit — the same call the envelope graph made, with the same number.

**Carries no fixed size.** The editor lives in a window the user resizes, and being able to make it
wider is the entire reason that window exists, so there is nothing here for a
`getFixedWidth()`/`getFixedHeight()` override to forward.

**`operator==` is defaulted**, for the config round-trip tests. Comparing getter by getter meant
naming every field, and a field added later than the assertion was written went unchecked.

## History & evolution

**Moved out of `Generate/Overtone/Units/` on 2026-09-13**, when its component became a reusable
widget: the co-location rule it was written under applies to a config for one section's Unit, and
this one now styles a curve editor any section can draw with.

The same commit added the snap grid's colour, width and opacity, the pixel height of the grid-control
strip, and the two child keys the strip's controls are built from. The grid's lines share the
reference grid's colour key and are told apart by opacity alone, so a skin that recoloured one gets
the other with it.

**Created 2026-09-06**, alongside its component. It has no prior form.

Its numbers are first drafts for the interface-approval gate rather than settled values, exactly as
the envelope graph's were — with the difference that here "first draft" means "copied from a control
that has already been through the gate", which is a better starting point than a guess.

## Open questions / friction with Plugin-vision

- **The grid colour is `Foreground_1`, dimmer than the border's `Foreground_2`.** The intent is a
  reading aid behind the curve rather than a second boundary; whether it disappears entirely on some
  themes is a thing only eyes can answer.
- **Nothing here describes the three neutral-level lines separately from the octave gridlines.** They
  share one colour and one width because they are both background rule. If they ever need to be told
  apart, that is a key here, not a literal in `paint()`.

## Reference

- `RemapEditorConfig(...)` — six colour keys, four stroke/opacity numbers, three radii, a curve
  resolution, and optional margin and padding keys.
- `getBackgroundKey()`, `getOutlineKey()`, `getGridKey()`, `getCurveKey()`, `getHandleKey()`,
  `getBendHandleKey()`
- `getOutlineWidth()`, `getGridWidth()`, `getCurveThickness()`, `getCurveFillOpacity()`
- `getHandleRadius()`, `getBendHandleRadius()`, `getGrabRadius()`, `getCurveResolution()`
- `getMarginKey()`, `getPaddingKey()`
- `operator==` — defaulted, field by field.

## Source files

**Documents this file:**
- [`src/Graphics/Configs/Components/CurveEditorConfig.h`](src/Graphics/Configs/Components/CurveEditorConfig.h) *(header-only; no `.cpp`)*

**Related — source for files this doc refers to:**
- [`src/Generate/Overtone/Units/RemapEditorComponent.h`](src/Generate/Overtone/Units/RemapEditorComponent.h)
- [`src/Modulation/Ahdsr/AhdsrGraphConfig.h`](src/Modulation/Ahdsr/AhdsrGraphConfig.h)
- [`src/Graphics/Configs/ConfigFactory.cpp`](src/Graphics/Configs/ConfigFactory.cpp)
