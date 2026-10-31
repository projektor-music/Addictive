# ScrollBarHorizontalConfig

## Related docs
- The component it styles: [`docs/human-documentation/src/Graphics/Components/Interactive/ScrollBarHorizontalComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/ScrollBarHorizontalComponent.md).
- The config pattern itself (key + `ConfigFactory`): [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md).
- The same drawn-vs-grabbable split, made for handles rather than a bar: [`docs/human-documentation/src/Modulation/Ahdsr/AhdsrGraphConfig.md`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrGraphConfig.md).
- [`docs/conventions.md`](docs/conventions.md) — the `ConfigKeys` naming rules and the `StateColorType` role convention.

## Role
Style data for a `ScrollBarHorizontalComponent`: two colour roles, the drawn bar's thickness and corner radius, and the floor on the thumb's width.

## Design reasoning

**It lives in the shared `Graphics/Configs/Components/` tree, not beside its first caller.** The rule that separates the two locations is *reusability, not file type* — a config for a widget any section might use belongs in the shared tree, and one for a Unit a single section owns belongs with that section. This bar knows nothing about envelopes: its three view numbers are in whatever units the caller uses. `AhdsrGraphConfig` went the other way on the same day, for exactly the opposite reason.

**`barThickness` is the drawn height and is deliberately *not* the component's height.** The component is as tall as its owner makes it and treats all of that as a hit target. Keeping the two separate is what lets a 4 px bar be grabbed in a 10 px band — a bar wide enough to sit unobtrusively under a graph and one wide enough to land a pointer on are different sizes. The same split, with the same justification, is already made by `AhdsrGraphConfig::grabRadius` for the graph's handles.

There is deliberately **no** `grabHeight` field to go with it. The grab area is not a style choice the config should own: it is however tall the owner's layout made the component, and a config field claiming otherwise would be a number nothing honours.

**`minThumbWidth` is a reachability floor, not a cosmetic minimum.** Zoom far enough into the content and the thumb's proportional width falls below a pixel — the control vanishes exactly when it becomes most useful. The component clamps this against the track's own width too, so a very narrow bar cannot hang its thumb off the end of its groove.

**Two colour roles, and only the thumb needs all three states.** The track is a static groove, so it reads its role's base colour and nothing else. The thumb carries hover *and* select, because at four drawn pixels there is no room to change shape — colour is the only feedback the control can give that it is interactive at all.

## History & evolution

**Created 2026-08-23**, as the twentieth `ConfigFactory` family, alongside `ScrollBarHorizontalComponent`.

**Its one authored entry, `AhdsrScrollBarHorizontal`, is a first draft in every value** — 4 px drawn thickness, 2 px corner radius, 12 px thumb floor. The 4 is the one number with a constraint behind it rather than a preference: it is what fits the band between the envelope graph and the knob row.

**The track shares the graph's own background colour** (`Background_1`) rather than declaring a new grey, so the bar reads as a continuation of the plotting area above it rather than as a separate strip laid underneath. That is a deliberate use of the shared-role rule, the same reasoning `AhdsrPanel` uses to share `ModulationPanel_*`.

## Open questions / friction with Plugin-vision

- **No vertical counterpart yet.** A `ScrollBarVerticalConfig` would duplicate every field here; whether the two should share one config with an axis flag, or stay separate the way the two box sliders do, is undecided and should be settled when the second one is actually needed rather than guessed at now.
- **Nothing enforces that the thumb is distinguishable from the track.** Both resolve through `ColorManager`, so a future skin could set them to the same colour and the bar would silently disappear — the screenshot baseline would change, but a reviewer approving it would have to notice. The same gap `AhdsrGraphConfig` records for the graph's handle colours.

## Reference

Constructor parameters, in declaration order: `trackKey`, `thumbKey`, `barThickness`, `cornerRadius`, `minThumbWidth`, `fixedWidth`, `fixedHeight`, `marginKey`, `paddingKey`. Each has a `get…()` accessor of the matching name, plus:

- `bool operator==(const ScrollBarHorizontalConfig&) const = default` — field-by-field equality, so the round-trip test can compare a whole object rather than naming fields one at a time.

## Source files

**Documents this file:**
- [`src/Graphics/Configs/Components/ScrollBarHorizontalConfig.h`](src/Graphics/Configs/Components/ScrollBarHorizontalConfig.h)

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/Interactive/ScrollBarHorizontalComponent.h`](src/Graphics/Components/Interactive/ScrollBarHorizontalComponent.h)
- [`src/Graphics/Configs/ConfigKeys.h`](src/Graphics/Configs/ConfigKeys.h)
- [`src/Graphics/Configs/ConfigFactory.cpp`](src/Graphics/Configs/ConfigFactory.cpp)

`zoomHandleWidth` (2026-10-31) is 0 for a bar that only scrolls, which is what the modulator rack uses.
