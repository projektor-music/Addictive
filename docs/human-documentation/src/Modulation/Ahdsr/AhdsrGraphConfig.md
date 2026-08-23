# AhdsrGraphConfig

## Related docs
- The component it styles: [`docs/human-documentation/src/Modulation/Ahdsr/AhdsrGraphComponent.md`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrGraphComponent.md).
- The co-location precedent it follows: [`docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditorConfig.md`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditorConfig.md).
- The config pattern itself (key + `ConfigFactory`): [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md).
- [`docs/conventions.md`](docs/conventions.md) — the `ConfigKeys` naming rules and the `StateColorType` role convention.

## Role
Style and interaction-tuning data for an `AhdsrGraphComponent`: five colour roles, a child button key, stroke widths and radii, and the handful of pixel and ratio values that tune its two view modes.

## Design reasoning

**It lives beside its component rather than in `Graphics/Configs/Components/`,** following [`HarmonicEditorConfig`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditorConfig.md)'s precedent. The rule that separates the two locations is *reusability, not file type*: a config for a widget any section might use belongs in the shared tree, and a config for a Unit that only one section owns belongs with that section. `KnobConfig` went to `Graphics/Configs/Components/` on the same day for exactly the opposite reason.

**It carries no fixed size,** because the graph flexes on both axes by design — so there is deliberately nothing here for a `getFixedWidth()`/`getFixedHeight()` override to forward. That is also why its round-trip test flips `sustainPlateauWidth` instead: the family has no fixed-size field to toggle, the way most of the other seventeen do.

**Two of its numbers are pixel quantities that exist for reachability rather than for looks, and telling them apart matters.**

- `sustainPlateauWidth` is how wide the sustain segment is drawn. It is **not a duration** — sustain has none — so it is excluded from the time axis entirely. Anyone reading it as "how long sustain lasts" has misread the whole axis model.
- `minStageWidth` is the floor a stage's width is given **in fit mode only**, so a zero-length stage still has something to grab. It is deliberately ignored in absolute mode, where a short stage being drawn narrow is the honesty that mode exists for.

**`arcThickness` and `curveThickness` are separate from `outlineWidth`** for the same reason `KnobConfig` splits its two: a boundary and a readout are different kinds of line, and a design wanting a hairline frame with a bold curve is ordinary. One number could not express it.

**`grabRadius` is larger than either drawn handle radius, on purpose.** A handle that is only grabbable where it is visible is hard to hit, especially the 3 px bend handles. Separating the hit target from the drawn size is what lets the graph stay visually light without becoming fiddly — and it is a single authored number rather than a per-handle one, so the two handle kinds cannot drift into different grab behaviour.

**`zoomStepRatio` is a multiplier per wheel notch rather than an absolute step,** because the axis it scales is itself multiplicative: a fixed millisecond step would feel enormous when zoomed in and negligible when zoomed out. Ctrl divides the ratio's *excess above 1* rather than the ratio itself — dividing the ratio would invert the zoom rather than refine it.

**The colour roles are five, not three.** The curve, the node handles and the bend handles each get their own, because all three are drawn on top of one another and the node handles in particular have to out-contrast the curve they sit on. That was learned by looking: `Foreground_1` was tried for the node handles first and is a dark slate that all but disappears against the curve's cyan.

## History & evolution

**Created 2026-08-23**, alongside `AhdsrGraphComponent`, as the nineteenth `ConfigFactory` family.

**Its one authored entry, `AhdsrGraph`, is a first draft in every value.** 1 px outline, 2 px curve, 0.18 fill opacity, 4 px node handles, 3 px bend handles, 9 px grab radius, 80 px sustain plateau, 12 px fit floor, 1.25 zoom step, 18 px toggle. All of it is meant to be reacted to at the interface-approval gate rather than defended.

**The plateau was widened 40 px → 80 px at the approval gate (2026-08-23)**, and it is the one number here that is no longer a draft. The developer's reason is not a matter of taste: sustain is where a held note actually lives, so it is the only stage that *is* the sound rather than a transition into or out of it — drawing it as the narrowest thing on the graph inverts its importance. **A fixed pixel width remains the right shape for it.** Sustain has no duration, so it cannot be given a share of a time axis without inventing one; widening the fixed block is the entire available lever, by design rather than as a limitation being worked around. **This change alone does not fix the complaint that produced it** — while the time axis auto-fits, four 0.1 ms stages still stretch to fill whatever the plateau leaves over, however short they really are. That is what the zoom-by-default rework addresses.

## Open questions / friction with Plugin-vision

- **Nothing enforces that the graph's colours are distinguishable from one another.** The node-handle contrast problem was a real bug found by eye, and a future skin could reintroduce it without anything failing — the screenshot baseline would change, but a reviewer approving it would have to notice.
- **One key styles the only graph there is.** When the generic AHDSR modulators of the modulator panel arrive they will want their own key, since a modulator's type colour is supposed to follow it everywhere — at which point the colour roles here become per-modulator rather than shared.

## Reference

Constructor parameters, in declaration order: `backgroundKey`, `outlineKey`, `curveKey`, `handleKey`, `tensionHandleKey`, `toggleButtonKey`, `outlineWidth`, `curveThickness`, `curveFillOpacity`, `handleRadius`, `tensionHandleRadius`, `grabRadius`, `sustainPlateauWidth`, `minStageWidth`, `zoomStepRatio`, `toggleButtonSize`, `marginKey`, `paddingKey`. Each has a `get…()` accessor of the matching name, plus:

- `bool operator==(const AhdsrGraphConfig&) const = default` — field-by-field equality, so the round-trip test can compare a whole object rather than naming fields one at a time.

## Source files

**Documents this file:**
- [`src/Modulation/Ahdsr/AhdsrGraphConfig.h`](src/Modulation/Ahdsr/AhdsrGraphConfig.h)

**Related — source for files this doc refers to:**
- [`src/Modulation/Ahdsr/AhdsrGraphComponent.h`](src/Modulation/Ahdsr/AhdsrGraphComponent.h)
- [`src/Generate/Overtone/Units/HarmonicEditorConfig.h`](src/Generate/Overtone/Units/HarmonicEditorConfig.h)
- [`src/Graphics/Configs/ConfigKeys.h`](src/Graphics/Configs/ConfigKeys.h)
- [`src/Graphics/Configs/ConfigFactory.cpp`](src/Graphics/Configs/ConfigFactory.cpp)
