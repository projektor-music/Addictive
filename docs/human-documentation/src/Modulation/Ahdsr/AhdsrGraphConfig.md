# AhdsrGraphConfig

## Related docs
- The component it styles: [`docs/human-documentation/src/Modulation/Ahdsr/AhdsrGraphComponent.md`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrGraphComponent.md).
- The co-location precedent it follows: [`docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditorConfig.md`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditorConfig.md).
- The config pattern itself (key + `ConfigFactory`): [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md).
- [`docs/conventions.md`](docs/conventions.md) — the `ConfigKeys` naming rules and the `StateColorType` role convention.

## Role
Style and interaction-tuning data for an `AhdsrGraphComponent`: five colour roles, a child button key, stroke widths and radii, and the handful of values that tune its time axis.

## Design reasoning

**It lives beside its component rather than in `Graphics/Configs/Components/`,** following [`HarmonicEditorConfig`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditorConfig.md)'s precedent. The rule that separates the two locations is *reusability, not file type*: a config for a widget any section might use belongs in the shared tree, and a config for a Unit that only one section owns belongs with that section. `KnobConfig` went to `Graphics/Configs/Components/` on the same day for exactly the opposite reason.

**It carries no fixed size,** because the graph flexes on both axes by design — so there is deliberately nothing here for a `getFixedWidth()`/`getFixedHeight()` override to forward. That is also why its round-trip test flips `sustainPlateauWidth` instead: the family has no fixed-size field to toggle, the way most of the other seventeen do.

**Two of its numbers describe the horizontal axis, and telling them apart matters, because they are in different units.**

- `sustainPlateauWidth` is how wide the sustain segment is drawn, in **pixels**. It is **not a duration** — sustain has none — so it is excluded from the time axis entirely. Anyone reading it as "how long sustain lasts" has misread the whole axis model.
- `defaultVisibleMs` is how much time the axis spans before the user zooms, in **milliseconds**. The graph has exactly one axis model — an authored zoom — and this is where that zoom starts.

**`defaultVisibleMs` is a time span rather than a millisecond-per-pixel, and that is the load-bearing part.** A ms-per-pixel depends on the widget's width, so a stored one silently changes meaning the moment the card is resized — the same number would mean a different picture. A visible time span does not; the component derives `visibleMs / timeWidthPx` wherever it needs a scale. Same reasoning as `ampEnvTimeCentreMs`: state the musical fact, not its arithmetic consequence.

**`arcThickness` and `curveThickness` are separate from `outlineWidth`** for the same reason `KnobConfig` splits its two: a boundary and a readout are different kinds of line, and a design wanting a hairline frame with a bold curve is ordinary. One number could not express it.

**`grabRadius` is larger than either drawn handle radius, on purpose.** A handle that is only grabbable where it is visible is hard to hit, especially the 3 px bend handles. Separating the hit target from the drawn size is what lets the graph stay visually light without becoming fiddly — and it is a single authored number rather than a per-handle one, so the two handle kinds cannot drift into different grab behaviour.

**`zoomStepRatio` is a multiplier per wheel notch rather than an absolute step,** because the axis it scales is itself multiplicative: a fixed millisecond step would feel enormous when zoomed in and negligible when zoomed out. Ctrl divides the ratio's *excess above 1* rather than the ratio itself — dividing the ratio would invert the zoom rather than refine it.

**`panStepFraction` is a fraction of the visible span for the same reason**, one step further along. Shift+wheel moving a fixed number of milliseconds would crawl across a zoomed-out axis and fly across a zoomed-in one; a fraction moves the same *visible distance* at every zoom level. Ctrl divides it directly here — unlike the zoom ratio, a pan step has no "1 means no change" identity to work around.

**The colour roles are five, not three.** The curve, the node handles and the bend handles each get their own, because all three are drawn on top of one another and the node handles in particular have to out-contrast the curve they sit on. That was learned by looking: `Foreground_1` was tried for the node handles first and is a dark slate that all but disappears against the curve's cyan.

**`minEnvelopeWidthFraction` bounds the zoom out (2026-09-22).** It is a fraction of the time axis
rather than a millisecond ceiling, because how far out is "too far" depends on the envelope's own
length and a ceiling authored for one duration is wrong for every other. Authored at 0.5, so the wheel
stops with the envelope still filling half the graph.

## History & evolution

**Created 2026-08-23**, alongside `AhdsrGraphComponent`, as the nineteenth `ConfigFactory` family.

**Its one authored entry, `AhdsrGraph`, started as a first draft in every value.** 1 px outline, 2 px curve, 0.18 fill opacity, 4 px node handles, 3 px bend handles, 9 px grab radius, 1.25 zoom step, 18 px button. All of it was meant to be reacted to at the interface-approval gate rather than defended, and two of them since have been.

**The plateau was widened 40 px → 80 px at the approval gate (2026-08-23)**, the first number here to stop being a draft. The developer's reason is not a matter of taste: sustain is where a held note actually lives, so it is the only stage that *is* the sound rather than a transition into or out of it — drawing it as the narrowest thing on the graph inverts its importance. **A fixed pixel width remains the right shape for it.** Sustain has no duration, so it cannot be given a share of a time axis without inventing one; widening the fixed block is the entire available lever, by design rather than as a limitation being worked around. **That change alone did not fix the complaint that produced it** — while the time axis auto-fitted, four 0.1 ms stages still stretched to fill whatever the plateau left over, however short they really were.

**`minStageWidth` was deleted and `defaultVisibleMs` added in its place (2026-08-23)**, which is what did fix it. The graph's two view modes collapsed into one authored-zoom axis, so the fit-mode floor `minStageWidth` existed for has nothing left to floor — see [`AhdsrGraphComponent.md`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrGraphComponent.md) for the full reasoning, which belongs with the component rather than here. What belongs here is the shape of the replacement: one authored number, in milliseconds, that the whole axis derives from.

**`panStepFraction` and a larger `fitButtonSize` arrived together on 2026-08-23**, with the origin-anchored zoom. The button went 18 px → 27 px (1.5×) because at 18 it read as an ornament rather than as something to press — and it is now the only control on the graph that is not a handle, so it has to look pressable. `panStepFraction` is the pan gesture that the new anchoring rule made necessary: see [`AhdsrGraphComponent.md`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrGraphComponent.md).

**2000 ms was chosen by eye, not derived.** The brief was "long enough that an ordinary envelope does not fill the graph, short enough that one is not a sliver". At 2000 the posed baseline envelope (570 ms) fills roughly the left 43% of the graph. 1000 ms (~68%) and 4000 ms (~31%) were put beside it; 2000 was kept.

**`toggleButtonKey`/`toggleButtonSize` were renamed to `fitButtonKey`/`fitButtonSize` in the same change.** The button stopped being a toggle when fit became an action, and a config field describing a control as something it is not is exactly the kind of staleness that outlives whoever knows better. The `ConfigKeys` key itself, `AhdsrGraphButtonIcon`, was already generic and did not move.

## Open questions / friction with Plugin-vision

- **Nothing enforces that the graph's colours are distinguishable from one another.** The node-handle contrast problem was a real bug found by eye, and a future skin could reintroduce it without anything failing — the screenshot baseline would change, but a reviewer approving it would have to notice.
- **One key styles the only graph there is.** When the generic AHDSR modulators of the modulator panel arrive they will want their own key, since a modulator's type colour is supposed to follow it everywhere — at which point the colour roles here become per-modulator rather than shared.

## Reference

Constructor parameters, in declaration order: `backgroundKey`, `outlineKey`, `curveKey`, `handleKey`, `tensionHandleKey`, `fitButtonKey`, `outlineWidth`, `curveThickness`, `curveFillOpacity`, `handleRadius`, `tensionHandleRadius`, `grabRadius`, `sustainPlateauWidth`, `defaultVisibleMs`, `zoomStepRatio`, `panStepFraction`, `fitButtonSize`, `marginKey`, `paddingKey`. Each has a `get…()` accessor of the matching name, plus:

- `bool operator==(const AhdsrGraphConfig&) const = default` — field-by-field equality, so the round-trip test can compare a whole object rather than naming fields one at a time.

## Source files

**Documents this file:**
- [`src/Modulation/Ahdsr/AhdsrGraphConfig.h`](src/Modulation/Ahdsr/AhdsrGraphConfig.h)

**Related — source for files this doc refers to:**
- [`src/Modulation/Ahdsr/AhdsrGraphComponent.h`](src/Modulation/Ahdsr/AhdsrGraphComponent.h)
- [`src/Generate/Overtone/Units/HarmonicEditorConfig.h`](src/Generate/Overtone/Units/HarmonicEditorConfig.h)
- [`src/Graphics/Configs/ConfigKeys.h`](src/Graphics/Configs/ConfigKeys.h)
- [`src/Graphics/Configs/ConfigFactory.cpp`](src/Graphics/Configs/ConfigFactory.cpp)

**`minTensionStageWidth` (2026-10-29).** 5 px, about 37 ms at the default zoom, inside the developer's chosen 30-40 ms for hiding a steep stage's tension handle.

`zoomStepRatio` and `panStepFraction` left this config on 2026-10-31 with the graph's wheel gestures.
