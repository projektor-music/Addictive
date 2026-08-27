# OutputSectionComponent.h / .cpp

## Related docs
- Parent module doc: [`docs/human-documentation/src/Generate/Overtone/_module.md`](docs/human-documentation/src/Generate/Overtone/_module.md).
- Its own config: [`docs/human-documentation/src/Generate/Overtone/Units/OutputSectionConfig.md`](docs/human-documentation/src/Generate/Overtone/Units/OutputSectionConfig.md).
- The row that owns it, and the placeholder it replaced: [`docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md`](docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md).
- The engine that applies what it controls: [`docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md`](docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md).
- The latched button it uses: [`docs/human-documentation/src/Graphics/Components/Interactive/ButtonTextComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/ButtonTextComponent.md).
- The shape it copies, down to the knob-column arrangement: [`docs/human-documentation/src/Modulation/Ahdsr/AhdsrComponent.md`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrComponent.md).
- [`docs/conventions.md`](docs/conventions.md) — the box model every gap here comes from.

## Role
The per-oscillator output module: a level knob with its label and readout, and mute and invert toggles beneath them. The generator row's fixed-width member.

## Design reasoning

**It contains everything an oscillator's signal passes through on its way out, and nothing else.** That boundary is the design rather than a scope limit. **No routing control and no routing readout:** routing stays editable only in the Mixer tab, and a second editor of one piece of state is exactly what the plugin's architecture avoids — two surfaces editing one value is the class of bug that has no compiler error and no test. **No pan:** the oscillator front-end is mono and the stereo architecture is still an open question, so there is nothing yet a pan control could mean.

**It kept the placeholder's row shape exactly: fixed width, flexing height.** The grey `PanelComponent` it replaced declared both, and the generator row's four-member mix of fixed and flexible children is what exercises `layoutRow()`'s hard cases — it has already caught two layout bugs a uniform row could not have surfaced. Losing that would have been silent, so a unit test now asserts the module still declares a fixed width and still flexes on height.

**It does NOT override `getFixedWidth()`/`getFixedHeight()`.** Both come from the `PanelConfig` its own config names, which `PanelComponent` already forwards. Overriding them would create a second place the row's shape could be decided from — the mistake [`TuningPanelComponent`](docs/human-documentation/src/Generate/Overtone/TuningPanelComponent.md) made and had to undo, where an override propagated its own scale step outward and made two scale factors compound.

**Every row height is authored in pixels, the knob's included, and that was a correction rather than the first idea.** The first draft sized the label, readout and toggle rows and gave the knob whatever was left. In a short row that is invisible; in the generator's tall top band it left the knob pinned to the top with the readout stranded above the toggles and a large dead gap between them. With all four rows authored, the three level rows form one group of known height that is centred in what the toggles leave, and the module's slack becomes a single deliberate gap. The screenshot baseline caught it, which is what that baseline is for — but only because the module got one; nothing else in the plugin renders the generator row.

**The toggles come off the bottom first, before anything else is measured.** They stay pinned to the module's lower edge however tall the row turns out to be, which is what makes the arrangement stable across the range of heights the generator row can produce.

**The toggle row is halved by integer division with the remainder left to the second toggle.** An odd content width otherwise loses a pixel between them, and the pair stops sitting symmetrically inside padding that is equal on both sides. The two toggles are adjacent with no authored gap: every visible separation between them is their two margins meeting, which is the box model's rule rather than a number this class sets.

**The knob is laid out as a `column`, not a row, purely to centre it horizontally.** `layoutRow()` aligns a fixed child on the cross axis only, so a row would centre the 44px knob vertically and leave it pinned to the module's left edge. In a column the cross axis is the horizontal one. This is the same trick [`AhdsrComponent`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrComponent.md) uses for its five knob columns, and for the same reason.

**One config key styles both toggles.** Mute and invert differ only in their label text, which is per-instance content — so they are the rule-7 case of owners genuinely co-located by design, and share one `StateColorType` per role rather than carrying four keys between them. Their colour keys are still kept separate from the envelope card's equivalents even where the palette roles currently match, because a modulator card and an oscillator's output module are *not* co-located and merging them would make restyling one silently restyle the other.

**"INV" rather than "POLARITY" or a phase glyph.** The module is 150px wide and the label has to survive being halved. The word names what the toggle does rather than what the state is called.

**No tempo is passed to the knob or the readout.** Both bind a decibel parameter, and a typed note value means nothing on a unit that is not a duration — the parser refuses one regardless of the tempo, so supplying one would be inert.

**`resized()` clamps to `getContentTop()` even though this panel is headerless.** The clamp is a no-op today. It is there so that giving the module a header later cannot quietly swallow the label: anything placed above that Y is treated by the base as sitting inside the header and hidden, silently and with no error.

## History & evolution

**Created 2026-08-27**, replacing the outline-only `PanelComponent` placeholder that had stood in the generator row since 2026-07-12. It is the third chapter of the per-oscillator output module's plan; the level parameter and its engine wiring landed first, and the latched button it needs landed second.

**Its layout was decided in conversation rather than by the plan**, which specified the key set but not the arrangement. The developer chose the two toggles **side by side** under the knob over stacking them full-width (more vertical room for the knob, at the cost of a third toggle not fitting the row later) and over putting the toggles above the knob (which inverts the reading order every other block uses).

**The numeric readout is a deviation from the plan's key table, added deliberately.** The plan listed only a static label, which would have meant the module showed no number at all — and the decibel floor's `-inf` rendering, settled the same day, would have been visible only in the right-click popup and the host's parameter list. The developer chose a `TextLabelDraggableComponent` readout, matching the envelope's five, so the level can be read and typed without opening anything. That cost one config key and its two supporting keys, recorded here rather than slipped in.

**It carries a `DomainStateRegistry&` that nothing reads yet.** The two toggles are built, styled and laid out but are wired to nothing — binding them to `osc_mute` and `osc_polarity` is the next chapter. That split is deliberate: building the module and giving it state to drive are separately verifiable, and the screenshot baseline for the module exists before anything can change what it shows.

## Open questions / friction with Plugin-vision

- **The toggles do nothing.** They latch and repaint, and no value moves. Until they are bound, clicking one is a UI-only change that no preset saves and no engine reads.
- **There is no screenshot baseline of a latched toggle**, because the module exposes no accessor to pose one and nothing else can set the state yet. The binding chapter is where that entry belongs.
- **A third toggle would not fit the bottom row.** The side-by-side arrangement was chosen knowing this; the reserved-slot controls the vision anticipates would need a second toggle row or a different arrangement.
- **`registry` is held and never read after construction.** It exists only so the reference outlives the children built from it, which is the same shape [`OvertoneComponent`](docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md) uses and has the same smell.
- **The module is per-oscillator in name only.** There is one oscillator, one set of keys and one `oscVolume` parameter; §16's pre-allocation across eight slots needs section-namespaced IDs that do not exist yet, so a second generator lane would collide immediately.

## Reference

**Construction**
- `OutputSectionComponent(ConfigKeys::OutputSectionType key, ParameterRegistry&, DomainStateRegistry&)` — resolves the config, passes `getPanelKey()` up to `PanelComponent`, and builds the label, knob, readout and two toggles. Asserts if `oscVolume` is missing. Both registries are held by reference and must outlive the component.
- `~OutputSectionComponent()` — defaulted; declared out of line because the members are `unique_ptr`s to types the header only forward-uses through complete includes.

**Layout**
- `void resized() override` — toggles off the bottom, then the label/knob/readout group centred in the remainder, then `PanelComponent::resized()` last so the base's child-visibility pass reads final positions.

**Private fields**
- `const OutputSectionConfig& config` — resolved style and layout data.
- `ParameterRegistry& registry` / `DomainStateRegistry& domainState` — held so the references outlive the children; `domainState` is unread until the toggles are bound.
- `std::unique_ptr<TextLabelStaticComponent> levelLabel` — the "VOLUME" descriptor.
- `std::unique_ptr<KnobComponent> levelKnob` — bound to `oscVolume`.
- `std::unique_ptr<TextLabelDraggableComponent> levelValue` — the readout, bound to the same parameter.
- `std::unique_ptr<ButtonTextComponent> muteToggle` / `invertToggle` — one shared config key, differing only in label text.

## Source files

**Documents this file:**
- [`src/Generate/Overtone/Units/OutputSectionComponent.h`](src/Generate/Overtone/Units/OutputSectionComponent.h)
- [`src/Generate/Overtone/Units/OutputSectionComponent.cpp`](src/Generate/Overtone/Units/OutputSectionComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Generate/Overtone/Units/OutputSectionConfig.h`](src/Generate/Overtone/Units/OutputSectionConfig.h)
- [`src/Generate/Overtone/OvertoneComponent.h`](src/Generate/Overtone/OvertoneComponent.h)
- [`src/Graphics/Components/Interactive/ButtonTextComponent.h`](src/Graphics/Components/Interactive/ButtonTextComponent.h)
- [`src/Graphics/Components/InteractiveSlider/KnobComponent.h`](src/Graphics/Components/InteractiveSlider/KnobComponent.h)
- [`src/Graphics/Components/Interactive/TextLabelDraggableComponent.h`](src/Graphics/Components/Interactive/TextLabelDraggableComponent.h)
- [`src/Graphics/Components/General/TextLabelStaticComponent.h`](src/Graphics/Components/General/TextLabelStaticComponent.h)
- [`src/Tests/UnitTests/OutputSectionComponentTests.cpp`](src/Tests/UnitTests/OutputSectionComponentTests.cpp)
