# InsertSlotConfig

## Related docs
- [`docs/human-documentation/src/Generate/Overtone/Units/InsertSlotComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/InsertSlotComponent.md) — the component it styles
- [`docs/human-documentation/src/Generate/Overtone/Units/HarmonicGlobalsComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicGlobalsComponent.md) — the locked slot, whose row heights this matches (its own config has no doc yet)
- [`docs/human-documentation/src/Graphics/Configs/ConfigFactory.md`](docs/human-documentation/src/Graphics/Configs/ConfigFactory.md) — where it is registered
- [`docs/conventions.md`](docs/conventions.md) — the config-per-component rule and the co-location rule

## Role
Layout data for an insert slot: the panel it is drawn as, the widget keys its face is built
from, the picker its empty state opens, and the sizes both of its states are drawn with.

## Design reasoning

**It lives beside its component rather than in `Graphics/Configs/Units/`**, which is the rule for a
config whose component is specific to one generator. An insert slot belongs to the Overtone chain and
no other oscillator type can hold one — the same placement, for the same reason, as the locked slot's.

**It holds the panel key as a child key**, so the component takes one key rather than two.

**No fixed-size fields, and that is a contract rather than an omission.** Every slot in the chain is
sized by the strip, which divides what is left of the bar after its gutters. A slot declaring its own
width would put two owners on one number.

**The row heights and the gap are the locked slot's, deliberately duplicated rather than shared.** The
two kinds of slot sit side by side in one bar, so their rows have to line up across it — but they are
separate configs so one could later move without dragging the other with it, which is the same call
the output volume and the envelope sustain made about their identical ranges.

**`disabledKey` and `dummyKey` are colours the component draws with, not widget styles.** Both name
things that are painted rather than built: the dim label of a target the effect cannot reach, and the
empty state's "+". Neither is interactive, which is why both resolve single-state colours — a hover or
select colour on either would be a key nothing can reach.

**`dummyPlusSize` is the empty state's only authored dimension**, because the empty state is one glyph
centred in the slot and has nothing else to place.

**The picker is a `MenuDropdownType`**, which is the config `MenuListComponent` reads; only its list
half is used, since the slot itself is the trigger. That is the same arrangement the waveform display's
options menu uses.

## History & evolution

**Created 2026-09-05**, alongside its component. It has no prior form.

**Its four size values were copied from `HarmonicGlobalsConfig` rather than chosen**, on the grounds
that the two slots share a bar and must share a pitch. They inherit that config's own status as feel
values authored before anything was on screen, so retuning one means retuning both.

## Open questions / friction with Plugin-vision

- **Five feel values, untuned**: `accessoryWidth` 28, `depthHeight` 18, `previewMinHeight` 24,
  `columnGap` 4 and `dummyPlusSize` 12. `depthHeight` and `columnGap` are the locked slot's;
  `dummyPlusSize` matches the placeholder glyph the strip drew before real slots existed;
  `accessoryWidth` and `previewMinHeight` arrived with the preview band on 2026-09-10.
- **No round-trip test covers this config**, matching `HarmonicGlobalsConfig`, which has none either.
  `operator==` exists for one, so adding it later needs no change here.

## Reference

- `InsertSlotConfig(panelKey, pickerKey, toggleKey, depthKey, disabledKey, dummyKey,
  accessoryWidth, depthHeight, previewMinHeight, columnGap, dummyPlusSize, dummySquareSize,
  paddingKey)` — every field, with padding optional.
- `getPanelKey()` — the PanelConfig the slot is drawn as; its header key draws the effect's name.
- `getPickerKey()` — the menu an empty slot opens.
- `getToggleKey()` — shared style for all three target toggles.
- `getDepthKey()` — shared style for all three depth fields.
- `getDisabledKey()` — colour of a target the occupying effect cannot reach.
- `getDummyKey()` — colour of the empty state's "+".
- `getAccessoryWidth()`, `getDepthHeight()`, `getPreviewMinHeight()`, `getColumnGap()`,
  `getDummyPlusSize()` — pixels.
- `getPaddingKey()` — the band inside the slot's border that the face is laid out within.
- `operator==` — field-by-field, so a whole config compares in one expression.

## Source files

**Documents this file:**
- [`src/Generate/Overtone/Units/InsertSlotConfig.h`](src/Generate/Overtone/Units/InsertSlotConfig.h) *(header-only class; no `.cpp`)*

**Related — source for files this doc refers to:**
- [`src/Generate/Overtone/Units/InsertSlotComponent.h`](src/Generate/Overtone/Units/InsertSlotComponent.h)
- [`src/Generate/Overtone/Units/HarmonicGlobalsConfig.h`](src/Generate/Overtone/Units/HarmonicGlobalsConfig.h)
- [`src/Graphics/Configs/ConfigFactory.cpp`](src/Graphics/Configs/ConfigFactory.cpp)
- [`src/Graphics/Configs/ConfigKeys.h`](src/Graphics/Configs/ConfigKeys.h)

## 2026-09-10 — `toggleHeight` became `accessoryWidth`, and a preview floor arrived

The toggles moved into the header strip, where what matters about one is how WIDE it is rather than
how tall — the strip's height decides that. So the field was renamed rather than reused: it now says
28, and it is wider than the strip is tall because a toggle carries a word where the header's own
buttons carry a glyph.

`previewMinHeight` is a floor, not a height. The band takes whatever is left between the header and
the depth row, and this is the point below which a squashed picture is worse than none — below it,
the depth row is what gives way. At 24 it sits under the 30 px the band gets at the generator's
minimum height, so it does not bind at any size the layout actually produces.



## popOutButtonKey and popOutButtonSize (2026-10-04)

The two fields style and size the pop-out button in the preview band's corner.

**Fields for the new face (2026-10-29).** `accessoryWidth` became `toggleWidth`, `popOutButtonSize` went now that the pop-out is a header accessory, and `previewGap` and `menuButtonKey` were added.
