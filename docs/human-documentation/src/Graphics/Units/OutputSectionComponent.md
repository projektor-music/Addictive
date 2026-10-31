# OutputSectionComponent.h / .cpp

## Related docs
- Parent module doc: [`docs/human-documentation/src/Generate/Overtone/_module.md`](docs/human-documentation/src/Generate/Overtone/_module.md).
- Its own config: [`docs/human-documentation/src/Graphics/Configs/Units/OutputSectionConfig.md`](docs/human-documentation/src/Graphics/Configs/Units/OutputSectionConfig.md).
- The row that owns it, and the placeholder it replaced: [`docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md`](docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md).
- The counters it polls, and the one write path it uses: [`docs/human-documentation/src/Core/Parameters/DomainStateRegistry.md`](docs/human-documentation/src/Core/Parameters/DomainStateRegistry.md), [`docs/human-documentation/src/Core/Parameters/DomainStateWatcher.md`](docs/human-documentation/src/Core/Parameters/DomainStateWatcher.md).
- The engine that applies what it controls: [`docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md`](docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md).
- The latched button it uses: [`docs/human-documentation/src/Graphics/Components/Interactive/ButtonTextComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/ButtonTextComponent.md).
- The shape it copies, down to the knob-column arrangement: [`docs/human-documentation/src/Modulation/Ahdsr/AhdsrComponent.md`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrComponent.md).
- [`docs/conventions.md`](docs/conventions.md) — the box model every gap here comes from.

## Role
The per-oscillator output module: a level knob with its label and readout, and stacked mute and invert toggles beneath them. The generator row's fixed-width member.

## Design reasoning

**It contains everything an oscillator's signal passes through on its way out, and nothing else.** That boundary is the design rather than a scope limit. **No routing control and no routing readout:** routing stays editable only in the Mixer tab, and a second editor of one piece of state is exactly what the plugin's architecture avoids — two surfaces editing one value is the class of bug that has no compiler error and no test. **No pan:** the oscillator front-end is mono and the stereo architecture is still an open question, so there is nothing yet a pan control could mean.

**It kept the placeholder's row shape exactly: fixed width, flexing height.** The grey `PanelComponent` it replaced declared both, and the generator row's four-member mix of fixed and flexible children is what exercises `layoutRow()`'s hard cases — it has already caught two layout bugs a uniform row could not have surfaced. Losing that would have been silent, so a unit test now asserts the module still declares a fixed width and still flexes on height.

**It does NOT override `getFixedWidth()`/`getFixedHeight()`.** Both come from the `PanelConfig` its own config names, which `PanelComponent` already forwards. Overriding them would create a second place the row's shape could be decided from — the mistake [`TuningPanelComponent`](docs/human-documentation/src/Generate/Overtone/TuningPanelComponent.md) made and had to undo, where an override propagated its own scale step outward and made two scale factors compound.

**Every row height is authored in pixels, the knob's included, and that was a correction rather than the first idea.** The first draft sized the label, readout and toggle rows and gave the knob whatever was left. In a short row that is invisible; in the generator's tall top band it left the knob pinned to the top with the readout stranded above the toggles and a large dead gap between them. With all four rows authored, the three level rows form one group of known height that is centred in what the toggles leave, and the module's slack becomes a single deliberate gap. The screenshot baseline caught it, which is what that baseline is for — but only because the module got one; nothing else in the plugin renders the generator row.

**The toggles come off the bottom first, before anything else is measured.** They stay pinned to the module's lower edge however tall the row turns out to be, which is what makes the arrangement stable across the range of heights the generator row can produce.

**~~The toggle row is halved by integer division with the remainder left to the second toggle.~~ The toggles are STACKED, one band each (2026-09-03).** Two `removeFromBottom()` bands rather than one halved horizontally, so each toggle gets a whole band instead of half of one — which is what let the lower one read "Invert" rather than "Inv". ~~The two are adjacent with no authored gap.~~ **Both the band's width and the gap between them were revised on 2026-09-04; see below.**

**The readout and both toggles share one centred band, and the knob is 60px rather than 44 (2026-09-04).** The developer's finding after seeing the stacked version in place: *"I would like to give a bit of padding to the 2 buttons for mute and invert as well as the drag label for the output volume. Those 3 controls should roughly line up with the width of the volume knob itself, which could be roughly 25 to 50% bigger, then a bit of vertical spacing between the buttons would be cool too."* Stacking had over-corrected: three controls each running the module's whole content width, with a small knob floating above them, read as a stack of bars rather than as a level control and its two switches. `controlBand()` narrows each of the three rows to `controlWidth`, centred, and `toggleSpacing` is removed between the two toggle bands.

**The band is an authored number, not read off the knob's own config.** The module already authors `knobHeight` separately from the knob's `fixedHeight`, for the reason its config records: the module decides the band, the child is centred inside it, and the stacked rows are therefore decided in one place. The horizontal case is the same shape of decision and gets the same treatment. The two numbers being *equal* (60 and 60) is what makes the three controls line up with the knob; them being *separate* is what lets the band move later without resizing the knob, or the knob shrink without stranding the toggles. So the invariant the layout actually holds — and the one the test asserts — is `controlWidth >= the knob's width`, not equality: a band narrower than the knob would leave the knob sticking out of the column. **All four numbers (60, 68, 60, 4) are feel values**, picked inside the range the finding gave and meant to be retuned.

**Rejected: deriving the band from `levelKnob->getFixedWidth()`.** One number instead of two, and the three controls would line up by construction. Rejected because it inverts the module/child relationship the rest of this class is built on: every other row here is a band the module authors with a child centred inside it, and a band derived from a child means the module's layout changes whenever a shared component config is retuned for some other reason. **Also rejected: horizontal padding on each child instead** — the `EdgeConfig` margins already exist and could be widened to the same visual effect, but a margin that large is not spacing any more, it is layout: it would have to be duplicated across three component configs, none of which knows what the other two are set to, and "roughly line up with the knob" expressed as three independent margins cannot be held to it.

**It overrides `getPaddingKey()`, and until 2026-09-04 it did not — so the module had no inset from its own border at all.** `OutputSectionConfig` has carried a padding key since the day it was written, and `OutputSectionComponent_Padding` has been `EdgeConfig(8)` for just as long, but nothing read either: `PanelComponent::getPaddingKey()` answers from the *PanelConfig*, which is where a panel's padding belongs (the gap below a header strip), and this module's panel authors none. So `getContentBounds()` returned the module's full bounds and every row was laid out edge to edge. The developer's finding after seeing the banded version: *"the invert button should also have padding at the bottom, the rest seems good so far."*

The override is one line and makes the authored field live. It was chosen over authoring a separate bottom-gap number, which would have left the module with two padding-shaped concepts — one live, one still dead — and left the real bug in place. **The visible cost is that the interior loses 16px of height**, so the level group compresses slightly; the left and right insets are invisible, since the three lower controls already sit in a centred band and the label and knob are centred too. That trade was put to the developer and taken.

**The minimum comfortable height therefore includes the padding**, and the test computes it as `module height - content height` rather than naming 16, so it stays right whether the edge is retuned or the override is ever removed.

**The module now has a minimum comfortable height, and its degradation order is a contract.** `labelHeight + knobHeight + valueHeight + toggleHeight * 2 + toggleSpacing`. Below that the level group has no slack and the readout's row is what gives way, because the toggles are taken off the bottom first and keep their authored height at any height. That is the right failure order — the switches stay usable and the readout is the thing that can afford to be squeezed — and it is asserted by a test rather than left as a comment, now that this is a shared `Graphics/Units/` component whose future hosts need not be as tall as the generator row.

**"Mute" is the upper of the two, which means `invertArea` is taken first.** `removeFromBottom()` works upward, so the first band taken is the lowest one. The order matters beyond looks: it matches the order the toggles are constructed and bound in, and that is the only thing making a positional lookup for them mean anything — neither `ButtonTextComponent` nor this module vends a label or a toggle accessor, so the tests can only name them by where they sit. The plan for this change had mute at the bottom; it was flipped for that consistency, with no visual argument either way.

**The knob is laid out as a `column`, not a row, purely to centre it horizontally.** `layoutRow()` aligns a fixed child on the cross axis only, so a row would centre the 44px knob vertically and leave it pinned to the module's left edge. In a column the cross axis is the horizontal one. This is the same trick [`AhdsrComponent`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrComponent.md) uses for its five knob columns, and for the same reason.

**One config key styles both toggles.** Mute and invert differ only in their label text, which is per-instance content — so they are the rule-7 case of owners genuinely co-located by design, and share one `StateColorType` per role rather than carrying four keys between them. Their colour keys are still kept separate from the envelope card's equivalents even where the palette roles currently match, because a modulator card and an oscillator's output module are *not* co-located and merging them would make restyling one silently restyle the other.

**The toggles write through `DomainStateRegistry::set()` and read back by POLLING, never by a listener.** Mute and polarity are booleans, and the tier rule puts a boolean in the modulatable-only tier because it needs threshold/gate semantics once something modulates it — so neither is an APVTS parameter and neither has a host-side notification. The write path is `set()` and nothing else, because storage is private specifically so that stays true: one choke point is what keeps undo a later one-function change. The read path is a watch at **divisor 4** (~15 Hz), because a mute button is not a meter and the only thing a lower rate costs is the delay between an outside write and the button lighting up.

**Both handles are resolved once in the constructor.** `resolve()` is message-thread only and is the one function on the registry that hashes and compares a string; resolving per click or per poll would put that on a path running at interaction rate. Handles cannot be invalidated, since the registry's entry set is fixed at its own construction, so once is enough.

**The toggles are seeded from the registry before the watches are registered, and that is load-bearing.** A watch never fires on registration — it takes the entry's current version as its starting point and reports the *next* change. Without the explicit seed, a module rebuilt over already-engaged state would open showing both toggles off, and every editor reopen is exactly that case.

**Nothing loops, and the reason is on `ButtonTextComponent` rather than here.** A click flips the button, fires `onToggle`, and writes the registry; the write bumps a version; the watcher sees it and pushes the value back with `setToggleState(..., dontSendNotification)`. That would be an echo except that `setToggleState()` on a value it already holds does nothing at all — no repaint and no callback. The refresh can therefore run unconditionally without the module having to know whether it caused the change it is reacting to.

**`refreshTogglesFromState()` refreshes both toggles however few entries moved.** Two reads cost nothing beside the repaint one of them may cause, and one function that always tells the whole truth is easier to reason about than two that each tell half of it.

**`unwatchAll(this)` in the destructor is required, not tidy.** The watcher belongs to the editor and outlives every module, so a watch left registered would call into a destroyed object on the next tick — and nothing about that is visible until it crashes.

**Values are read as `>= 0.5f` rather than `!= 0`.** The entries are `Kind::Bool` over a 0..1 range, and nothing stops a modulation source later landing one somewhere between; "past half" is the reading that stays meaningful when it does. It also means an invalid handle, which reads 0, comes out as *off* — the benign answer.

**"Invert" rather than "Polarity" or a phase glyph.** The word names what the toggle does rather than what the state is called. It read "Inv" from 2026-08-27 to 2026-09-03, for one reason only: while the two toggles shared a row, each label had 75px to survive in. Stacking gave a whole band back and the abbreviation went with it — the constraint that justified it no longer exists. Narrowing that band to 60px on 2026-09-04 does not bring the constraint back: the label is checked by the screenshot baselines, and "Invert" still reads whole at that width.

**No tempo is passed to the knob or the readout.** Both bind a decibel parameter, and a typed note value means nothing on a unit that is not a duration — the parser refuses one regardless of the tempo, so supplying one would be inert.

**`resized()` clamps to `getContentTop()` even though this panel is headerless.** The clamp is a no-op today. It is there so that giving the module a header later cannot quietly swallow the label: anything placed above that Y is treated by the base as sitting inside the header and hidden, silently and with no error.

**It lives in `Graphics/Units/` from 2026-09-03, having been built in `Generate/Overtone/Units/`.** The developer's reason, stated as part of the finding that also stacked the toggles: *"keep in mind this module is shared between all oscilators, and actually should be moved to graphics/units for this reason"*. Nothing about level, mute and polarity is overtone-specific — the module was simply built where its first consumer was.

Its config moved to `Graphics/Configs/Units/` rather than travelling beside it. That reverses the rule it was originally placed under, and deliberately: `conventions.md` keeps a generator-specific Unit's config next to its component so that plugin-specific data stays out of the reusable library, and a component that has just been declared part of that library no longer qualifies for the exception. `Graphics/Units/` holds no config headers, and this one is not the first. The plan for the move said to carry the config along to `Graphics/Units/`; that would have made it the only config in a components folder, so it was overruled against the destination's own convention.

The move also removed the exception marker in `ConfigFactory.h`: the include moved from the "configs that live outside Graphics/" block into the ordinary `Graphics/Configs/Units/` group.

## History & evolution

**Created 2026-08-27**, replacing the outline-only `PanelComponent` placeholder that had stood in the generator row since 2026-07-12. It is the third chapter of the per-oscillator output module's plan; the level parameter and its engine wiring landed first, and the latched button it needs landed second.

**Its layout was decided in conversation rather than by the plan**, which specified the key set but not the arrangement. The developer originally chose the two toggles **side by side** under the knob over stacking them full-width (more vertical room for the knob, at the cost of a third toggle not fitting the row later) and over putting the toggles above the knob (which inverts the reading order every other block uses).

**That choice was reversed on 2026-09-03, by the same developer, after seeing it running.** *"invert and mute button should be stacked"* — the vertical room the side-by-side arrangement bought turned out not to be worth having, since the module reads empty either way. Stacking costs one `toggleHeight` of the level group's slack; the group is centred in what is left, so it simply sits higher. The rejected alternative from the original decision (toggles above the knob) is still rejected and was not revisited.

**The numeric readout is a deviation from the plan's key table, added deliberately.** The plan listed only a static label, which would have meant the module showed no number at all — and the decibel floor's `-inf` rendering, settled the same day, would have been visible only in the right-click popup and the host's parameter list. The developer chose a `TextLabelDraggableComponent` readout, matching the envelope's five, so the level can be read and typed without opening anything. That cost one config key and its two supporting keys, recorded here rather than slipped in.

**It carried a `DomainStateRegistry&` that nothing read for one commit.** The toggles were built, styled and laid out before being wired to anything, deliberately: building the module and giving it state to drive are separately verifiable, and the module's screenshot baselines existed before anything could change what they showed. **The binding landed 2026-08-27**, in the chapter that P1 had blocked and the whole domain-state layer was built ahead of.

## Open questions / friction with Plugin-vision

- **Neither toggle can be modulated yet**, which is the whole reason they are domain state rather than parameters. The layer reserves for a router; no router exists, so the threshold semantics the tier rule cites are hypothetical today.
- **A modulated value between 0 and 1 would make the toggle's own display lie.** The engine and the refresh both read `>= 0.5f`, so a value of 0.4 shows the button unlatched and silences nothing — correct — but a continuously-modulated mute would make the button flicker at the poll rate rather than showing what it is. Nothing decides yet what a partially-muted oscillator should look like.
- **The two watches are registered separately and both call the same refresh**, so two entries changing in one tick produce two identical refreshes. Harmless — the second finds nothing to change — but it is a coalescing the watcher deliberately does not do.
- **The module reads empty, and filling it is deliberately deferred.** The developer's own words on 2026-09-03: *"overall output module looks fairly empty now, if we can find some extra stuff to fill it later"* — later, explicitly. Nothing should be invented to fill it; **keep in mind the module is shared between all oscillators**, so whatever lands here has to be meaningful for every oscillator type rather than for the overtone generator alone.
- ~~**A third toggle would not fit the bottom row.**~~ **Moot since stacking (2026-09-03)** — a third toggle is now another band off the bottom, at one `toggleHeight` of the level group's slack. What it costs is vertical room, not a rearrangement.
- **`registry` is held and never read after construction.** It exists only so the reference outlives the children built from it, which is the same shape [`OvertoneComponent`](docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md) uses and has the same smell.
- **The module is per-oscillator in name only.** There is one oscillator, one set of keys and one `oscVolume` parameter; §16's pre-allocation across eight slots needs section-namespaced IDs that do not exist yet, so a second generator lane would collide immediately.

## Reference

**Construction**
- `OutputSectionComponent(ConfigKeys::OutputSectionType key, ParameterRegistry&, DomainStateRegistry&, DomainStateWatcher&)` — resolves the config, passes `getPanelKey()` up to `PanelComponent`, builds the label, knob, readout and two toggles, resolves both domain-state handles, binds `onToggle` to `set()`, seeds the toggles from the registry, and registers both watches at divisor 4. Asserts if `oscVolume` or either entry is missing. All three references must outlive the component.
- `~OutputSectionComponent()` — calls `watcher.unwatchAll(this)`. Required: the watcher outlives this component.

**Layout**
- `void resized() override` — the two toggle bands off the bottom with `toggleSpacing` between them (invert first, so mute ends up above it), then the label/knob/readout group centred in the remainder, then `PanelComponent::resized()` last so the base's child-visibility pass reads final positions. The readout and both toggles are laid out through `controlBand()`; the label and knob rows are not, the knob being centred by its own column layout.
- `juce::Rectangle<int> controlBand(juce::Rectangle<int>) const` — private; the row narrowed to `controlWidth` and centred. Never widens the row, so a module narrower than its own band keeps its controls inside itself.

**Private**
- `void refreshTogglesFromState()` — pushes both toggles back to what the registry holds, with `dontSendNotification`. Called from the watch, and from the constructor as the seed.
- `const OutputSectionConfig& config` — resolved style and layout data.
- `ParameterRegistry& registry` / `DomainStateRegistry& domainState` / `DomainStateWatcher& watcher` — held so the references outlive the children. `registry` is unread after construction; `domainState` is the toggles' only write path and `watcher` their only read path.
- `DomainStateRegistry::Handle muteHandle` / `polarityHandle` — resolved once in the constructor and kept for this component's life.
- `std::unique_ptr<TextLabelStaticComponent> levelLabel` — the "Volume" descriptor.
- `std::unique_ptr<KnobComponent> levelKnob` — bound to `oscVolume`.
- `std::unique_ptr<TextLabelDraggableComponent> levelValue` — the readout, bound to the same parameter.
- `std::unique_ptr<ButtonTextComponent> muteToggle` / `invertToggle` — one shared config key, differing only in label text.

## Source files

**Documents this file:**
- [`src/Graphics/Units/OutputSectionComponent.h`](src/Graphics/Units/OutputSectionComponent.h)
- [`src/Graphics/Units/OutputSectionComponent.cpp`](src/Graphics/Units/OutputSectionComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Graphics/Configs/Units/OutputSectionConfig.h`](src/Graphics/Configs/Units/OutputSectionConfig.h)
- [`src/Generate/Overtone/OvertoneComponent.h`](src/Generate/Overtone/OvertoneComponent.h)
- [`src/Graphics/Components/Interactive/ButtonTextComponent.h`](src/Graphics/Components/Interactive/ButtonTextComponent.h)
- [`src/Graphics/Components/InteractiveSlider/KnobComponent.h`](src/Graphics/Components/InteractiveSlider/KnobComponent.h)
- [`src/Graphics/Components/Interactive/TextLabelDraggableComponent.h`](src/Graphics/Components/Interactive/TextLabelDraggableComponent.h)
- [`src/Graphics/Components/General/TextLabelStaticComponent.h`](src/Graphics/Components/General/TextLabelStaticComponent.h)
- [`src/Core/Parameters/DomainStateWatcher.h`](src/Core/Parameters/DomainStateWatcher.h)
- [`src/Core/Parameters/DomainStateRegistry.h`](src/Core/Parameters/DomainStateRegistry.h)

## Hard and soft clip (2026-09-30)

Mute and invert now share one row, and the exclusive hard/soft clip pair is stacked on a lighter headerless sub-panel pinned to the bottom, so the stacked shape itself says "exclusive"; turning one on turns the other off, and both off stays reachable.

## Two rows of two (2026-09-30)

At the developer's request each switch is a full control width, so mute/invert and hard/soft clip each form one two-column row of equal-sized toggles, the clip row on the lighter sub-panel.

## Authored size at every width (2026-10-03)

The output section opts out of the editor-wide downscale, so a narrow window no longer shrinks it along with the tuning panel.

## Keyboard navigation (2026-10-04)

- A navigation level: a bordered section the keyboard steps into with Page Down, its groups flattened into it.
- The level carries a Title Case title, which a screen reader announces as the group's name.

**2026-10-31:** The Amp Env toggle sits above Mute and Invert, as wide as the two of them.
