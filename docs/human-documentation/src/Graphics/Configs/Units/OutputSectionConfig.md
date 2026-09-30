# OutputSectionConfig.h

## Related docs
- Parent module doc: [`docs/human-documentation/src/Generate/Overtone/_module.md`](docs/human-documentation/src/Generate/Overtone/_module.md).
- The component it configures: [`docs/human-documentation/src/Graphics/Units/OutputSectionComponent.md`](docs/human-documentation/src/Graphics/Units/OutputSectionComponent.md).
- The co-located config it follows: [`docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditorConfig.md`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditorConfig.md).
- The child-key pattern it copies: [`docs/human-documentation/src/Generate/Overtone/OvertoneConfig.md`](docs/human-documentation/src/Generate/Overtone/OvertoneConfig.md).
- Where its keys are declared and registered: [`docs/human-documentation/src/Graphics/Configs/ConfigKeys.md`](docs/human-documentation/src/Graphics/Configs/ConfigKeys.md), [`docs/human-documentation/src/Graphics/Configs/ConfigFactory.md`](docs/human-documentation/src/Graphics/Configs/ConfigFactory.md).

## Role
Layout data for an `OutputSectionComponent`: the panel it is drawn as, the keys of the four widgets it builds, the pixel height of each of its four rows, the width of the band its lower three controls share, the gap between its toggles, and its padding.

## Design reasoning

**It is co-located with its component rather than living in `Graphics/Configs/`, and that is a rule rather than a convenience.** `Graphics/Configs/Components/` holds configs for **reusable** widgets; this one configures a section-specific Unit that only the overtone generator builds. `HarmonicEditorConfig` and `OvertoneConfig` sit beside their own components for exactly the same reason.

**It holds the panel key as a child key**, the way `OvertoneConfig` does, so the component takes one key rather than two: `OutputSectionComponent` derives `PanelComponent` and passes `getPanelKey()` straight up to its base. That indirection also keeps module-specific numbers out of `PanelConfig`, which every panel in the plugin shares — a `toggleHeight` field added there would attach this module's proportions to `WaveformDisplayPanel`, `TabPanel` and the rest.

**No fixed-size fields, deliberately.** The module's fixed width and flexing height come from the `PanelConfig` that `panelKey` resolves, which `PanelComponent` already forwards. There is therefore nothing here for a `getFixedWidth()`/`getFixedHeight()` override to read, and adding one would introduce a second place the row's shape could be decided from.

**Every row height is a pixel count, including the knob's, and the knob's is the one that had to be learned.** The other three are pixels for the reason `AhdsrConfig`'s are: type does not scale with a ratio, so a label and a readout need the height their font needs. The knob was originally given the *leftover* instead — which is fine in a short row and wrong in a tall one, where it left the knob at the top of the module with the readout stranded above the toggles. Authoring all four means the three level rows form a group of known height, and the module's slack becomes one deliberate gap between that group and the toggles rather than something a control silently absorbs.

**`knobHeight` is authored rather than read off the knob's own `KnobConfig`.** It is set to the knob's own width plus its 4px margin on each side, so the row is exactly the footprint the knob claims — but the number lives here, with the other three, so all four stacked rows are decided in one place. Reading it from the knob's config would split that decision across two files and make the module's layout depend on a widget config it does not own.

**`controlWidth` is the same decision on the horizontal axis, added 2026-09-04.** The row heights decide how much *height* a control gets; this decides how much *width*, and the component applies it as a band centred in the content rather than as three independent margins. It is authored rather than derived from the knob's `fixedWidth` for exactly the reason `knobHeight` is — and the two being *equal* (60 and 60) is what makes the readout and both toggles line up with the knob, while them being *separate* is what lets either move without dragging the other with it. The invariant the component holds is `controlWidth >= the knob's width`, not equality: a narrower band would leave the knob sticking out of the column its rows form.

**`toggleSpacing` exists because the box model could not express it.** Until 2026-09-04 the only separation between the two stacked toggles was their two 3px margins meeting, which is what the box model gives for free — the developer asked for visible vertical spacing, and widening the shared toggle margin would have changed the gap on every edge of both buttons rather than only between them. One authored number here does exactly what was asked and nothing else.

**`paddingKey` was authored and unread for eight days, which is worth recording rather than quietly fixing.** The field, its getter and its `EdgeConfig(8)` were all correct; the last hop was missing, because `PanelComponent::getPaddingKey()` answers from the `PanelConfig` and the module's panel authors none. Nothing failed — the plumbing compiles perfectly with no consumer, and the test that should have caught it asserted *"a toggle spans the content width"* against `getContentBounds()` itself, which is true whether or not padding is applied. `OutputSectionComponent` now overrides `getPaddingKey()` to answer from this config, so the field does what it always said it did. **Adding a field here is not the same as it having an effect**; check for a consumer of the getter before trusting the number.

**The four heights and `toggleSpacing` together imply a minimum comfortable height for the module** — `padding + labelHeight + knobHeight + valueHeight + toggleHeight * 2 + toggleSpacing`. That is recorded in the class comment rather than left to be rediscovered, because the module is a shared `Graphics/Units/` component now and a future host of it need not be as tall as the generator row. Below the minimum the readout's row gives way and the toggles keep their authored height, which is asserted by `OutputSectionComponentTests` rather than trusted.

**One toggle key, not two.** Mute and invert differ only in their label text, which is per-instance content, so they share a single `ButtonTextType` — the rule-7 case of owners co-located by design rather than by coincidence.

## History & evolution

**Created 2026-08-27**, alongside the component it configures, as the third chapter of the per-oscillator output module's plan.

**It gained `knobHeight` within the same session it was written.** The first version had three heights and gave the knob the remainder; the module's own screenshot baseline showed what that produced in a tall row, and the field was added rather than the layout being worked around. That is the whole reason the field exists, and it is worth knowing before anyone tries to simplify it back out.

**`valueKey` is not in the plan's key table.** The plan specified a static label and no readout; the developer added a draggable readout so the level can be read and typed in place — and so the decibel floor's `-inf` rendering is visible somewhere other than the right-click popup. See the component's doc for that decision.

## Open questions / friction with Plugin-vision

- **The four heights are first drafts.** Nothing has judged them in place; 16/52/20/22 were chosen to make an 11px toggle label legible inside a 3px margin and to give the knob its exact footprint, not from any interface-approval pass.
- **There is no field for the gap between the level group and the toggles**, because there is no gap to author — it is whatever the module's height leaves. A module short enough that the group and the toggles meet has no separation at all, and nothing reports that.
- **`toggleKey` being shared assumes the two toggles never diverge.** If invert ever needs to look different from mute, this becomes two fields, and rule 7 says that is the moment to split the colour keys too.

## Reference

**Construction**
- `OutputSectionConfig(ConfigKeys::PanelType panelKey, ConfigKeys::KnobType knobKey, ConfigKeys::TextLabelDraggableType valueKey, ConfigKeys::TextLabelStaticType descriptorKey, ConfigKeys::ButtonTextType toggleKey, int labelHeight, int knobHeight, int valueHeight, int toggleHeight, int controlWidth, int toggleSpacing, std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt)`

**Getters**
- `getPanelKey()` — the `PanelConfig` the component is drawn as, and where its fixed width comes from.
- `getKnobKey()` / `getValueKey()` / `getDescriptorKey()` / `getToggleKey()` — the four child keys; the toggle key is shared by both toggles.
- `getLabelHeight()` / `getKnobHeight()` / `getValueHeight()` / `getToggleHeight()` — the four row heights, in pixels.
- `getControlWidth()` — the pixel width of the centred band the readout and both toggles are laid out in.
- `getToggleSpacing()` — the pixel gap between the two stacked toggles, on top of their two margins already meeting.
- `getPaddingKey()` — the band inside the module's border its rows are laid out within, or `std::nullopt`.
- `operator==` — defaulted field-by-field equality, for the factory round-trip test.

## Source files

**Documents this file:**
- [`src/Graphics/Configs/Units/OutputSectionConfig.h`](src/Graphics/Configs/Units/OutputSectionConfig.h)

**Related — source for files this doc refers to:**
- [`src/Graphics/Units/OutputSectionComponent.h`](src/Graphics/Units/OutputSectionComponent.h)
- [`src/Generate/Overtone/Units/HarmonicEditorConfig.h`](src/Generate/Overtone/Units/HarmonicEditorConfig.h)
- [`src/Generate/Overtone/OvertoneConfig.h`](src/Generate/Overtone/OvertoneConfig.h)
- [`src/Graphics/Configs/ConfigKeys.h`](src/Graphics/Configs/ConfigKeys.h)
- [`src/Graphics/Configs/ConfigFactory.cpp`](src/Graphics/Configs/ConfigFactory.cpp)

## The clip band (2026-09-30)

`clipPanelKey`, `clipToggleHeight` and `clipPanelPaddingKey` are appended last, and the clip panel is taken off the bottom first, joining the degradation order.
