# KnobConfig

## Related docs
- Parent module doc for the config pattern (key + `ConfigFactory`): [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md).
- The component it styles: [`docs/human-documentation/src/Graphics/Components/InteractiveSlider/KnobComponent.md`](docs/human-documentation/src/Graphics/Components/InteractiveSlider/KnobComponent.md).
- The sibling config whose field set and getter style it mirrors: [`docs/human-documentation/src/Graphics/Configs/Components/BoxSliderVerticalConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/BoxSliderVerticalConfig.md).
- [`docs/conventions.md`](docs/conventions.md) — the `ConfigKeys` naming rules and the `StateColorType` role convention.

## Role
Visual style data for a `KnobComponent`: three colour-role keys, two stroke widths, the track's two angles, the bipolar flag, drag sensitivity, and the shared box-model fields.

## Design reasoning

**It mirrors [`BoxSliderVerticalConfig`](docs/human-documentation/src/Graphics/Configs/Components/BoxSliderVerticalConfig.md) exactly wherever it can**, and adds only what a rotary control genuinely needs. Same three `StateColorType` roles, same `outlineWidth`, same `modulatable`, same `dragSensitivity`, same two fixed-size optionals, same two edge keys, same defaulted `operator==` for the round-trip test. A reader who knows one config knows most of this one, which is the point of keeping the family shapes aligned.

**`arcThickness` is separate from `outlineWidth` rather than reusing it.** They are different kinds of line: the outline is a *boundary* and the arc is a *readout*. A design wanting a hairline dial with a bold value arc is ordinary, and one number could not express it. This is the same reasoning that keeps the harmonic volume and phase ranges separate despite sharing values today — two quantities that happen to coincide are still two quantities.

**Angles are stored as start and end rather than as a start plus a sweep.** Both forms carry the same information. Start/end was chosen because it is what `juce::Path::addCentredArc` takes directly, so the config reads the way the paint call is written and nothing has to be derived at the point of use. The cost is that the invariant "end is greater than start" has to be stated rather than being structural — a knob does not wrap, and JUCE draws anti-clockwise when the end is the smaller of the two.

**The angle convention is JUCE's, not mathematics'.** Radians measured *clockwise from twelve o'clock*, matching `addCentredArc` and `addPieSegment`, so a value below `pi` points into the right half of the dial. This is stated on the class because it is exactly the sort of thing a reader assumes rather than checks, and getting it wrong produces a mirrored knob rather than a compile error.

**`bipolar` is present with no current user.** All five AHDSR knobs are unipolar. It exists because bipolar controls are already specified for the mixer matrix, and because the arc's fill origin is the one thing a bipolar control changes about *rendering* — retrofitting it later would mean touching the paint path rather than adding a field. Its effect is a one-line change of where the fill starts, which is cheap enough to build now.

**`modulatable` is carried and unread.** Copied from the box-slider configs for family consistency. The field comment says so at the declaration, so a reader does not go hunting for the consumer — the modulation-assignment system that will read it is not built.

## History & evolution

**Created 2026-08-23**, alongside `KnobComponent`, as the eighteenth `ConfigFactory` family.

**The one authored entry, `AhdsrKnob`, is a first draft.** `Background_2` / `Foreground_2` / `Color_1` (matching the box sliders' role assignment), a 1 px outline, a 3 px arc, `1.2*pi` to `2.8*pi`, unipolar, sensitivity 150, 44 px square with a 4 px margin. The angles are JUCE's own rotary defaults. Every one of those numbers is meant to be judged at the interface-approval gate rather than treated as settled.

## Open questions / friction with Plugin-vision

- **One key styles all five AHDSR stage knobs.** That is correct today — they are permanently co-located and identical in appearance — but a future design that colours a knob by what it modulates would need per-knob keys, since a `StateColorType` names one role for one owner.
- **Nothing enforces `endAngleRadians > startAngleRadians`.** It is stated as a contract on the constructor and nowhere checked. A reversed pair draws the arc the long way round rather than failing, which is a silent visual bug rather than a loud one.

## Reference

Constructor parameters, in declaration order: `backgroundKey`, `outlineKey`, `valueDisplayKey`, `outlineWidth`, `arcThickness`, `startAngleRadians`, `endAngleRadians`, `bipolar`, `modulatable`, `dragSensitivity`, `fixedWidth`, `fixedHeight`, `marginKey`, `paddingKey`. Each has a getter following the family's naming (`isBipolar()`/`isModulatable()` for the two bools, `get…()` for the rest), plus:

- `bool operator==(const KnobConfig&) const = default` — field-by-field equality, so the round-trip test can compare a whole object rather than naming fields one at a time.

## Source files

**Documents this file:**
- [`src/Graphics/Configs/Components/KnobConfig.h`](src/Graphics/Configs/Components/KnobConfig.h)

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/InteractiveSlider/KnobComponent.h`](src/Graphics/Components/InteractiveSlider/KnobComponent.h)
- [`src/Graphics/Configs/Components/BoxSliderVerticalConfig.h`](src/Graphics/Configs/Components/BoxSliderVerticalConfig.h)
- [`src/Graphics/Configs/ConfigKeys.h`](src/Graphics/Configs/ConfigKeys.h)
- [`src/Graphics/Configs/ConfigFactory.cpp`](src/Graphics/Configs/ConfigFactory.cpp)
