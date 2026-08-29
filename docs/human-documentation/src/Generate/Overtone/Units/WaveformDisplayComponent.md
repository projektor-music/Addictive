# WaveformDisplayComponent.h / .cpp

## Related docs
- Parent module doc: [`docs/human-documentation/src/Generate/Overtone/_module.md`](docs/human-documentation/src/Generate/Overtone/_module.md).
- The views it hosts: [`docs/human-documentation/src/Generate/Overtone/Units/Views/_module.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/_module.md), and the one that exists today, [`docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.md).
- The type it holds the current view as: [`docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformViewComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformViewComponent.md).
- Its own config: [`docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayConfig.md`](docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayConfig.md).
- The row that owns it, and the placeholder it replaced: [`docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md`](docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md).
- The block beside it whose shape it copies: [`docs/human-documentation/src/Generate/Overtone/Units/OutputSectionComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/OutputSectionComponent.md).
- The list it opens: [`docs/human-documentation/src/Graphics/Components/Interactive/MenuListComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/MenuListComponent.md).
- [`docs/conventions.md`](docs/conventions.md) — the box model the padding comes from, the config/key/factory triple, and the "Host and view" rule this block is the first instance of.

## Role
The generator row's third block: a framed panel that hosts one waveform view at a time, and owns the chrome around it. The row's second flexible member.

## Design reasoning

**It is a host, not a picture, and that is the fact this file exists to state.** It owns the panel, the padding band, the options button and the menu that button opens, plus exactly one child view filling the content box the padding leaves over. Everything about what is actually drawn — the reconstruction, the scale modes, the trace colour and the domain-state watches that keep it current — belongs to [`WaveformComputedViewComponent`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.md), and this class reads none of it.

**The split was made before the thing that forces it arrived, on purpose.** The block is due to gain a measured waveform view and a measured spectrum view, each bringing a trigger search, a time base, a 4096-point FFT, a window function, per-bin asymmetric smoothing and its own axes. Folded in here they would be three unrelated jobs in one class, and each would need a parented, painted, timer-driven instance to exercise — where the design record says only the computed view is screenshot-testable, so the measured views' correctness has to come from unit tests or from nowhere. **This class was doing to itself exactly what the generator row had already done to itself**, and [`OvertoneComponent`](docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md)'s own header makes that argument one level up: it stays short *because* the row's blocks were extracted.

The alternatives and why they lost are on the [views module doc](docs/human-documentation/src/Generate/Overtone/Units/Views/_module.md); the short version is that a `View` enum with a branching `paint()` was the simplest thing to reach and would have buried the untestable parts inside the testable class.

**It holds the domain-state handles it is given and passes them straight down, using neither itself.** There is no path from this component to the registry in either direction. They are kept as members rather than dropped after the constructor because the view a selector builds later has to be given the same pair, and it will be built after that constructor has returned.

**The view is stored behind the abstract base even though exactly one concrete type exists.** That is what makes adding the second a re-assignment rather than a type change — the whole return on splitting early. **The switching mechanism itself was deliberately not built**: there is nothing to switch to, and a selector against one option is the bet the design record already declined to make about the view selector.

**The scale-mode forwarders recover the concrete type by `dynamic_cast`, not by a second typed pointer kept beside the owning one.** A typed pointer would be one line and no runtime cost, but it is an invariant a future selector has to remember to keep in step — and forgetting it across a context reset gives a dangling pointer rather than a compile error. The cast has nothing to maintain, and it degrades in the right direction: a scale mode arriving while a measured view is up is dropped rather than applied to a view that has no such mode.

**`getScaleMode()` answers `Normalised` when the current view is not the computed one**, which cannot happen today. It is a placeholder for a real open question — what the menu should show while a measured view is up — rather than an answer to it.

**`setScaleMode()` stays public on the host.** `ScreenshotTestRunner`'s two absolute-mode entries call it, and the split's entire safety property was that those entries did not have to be edited. `MenuListComponent::showFor()` refuses an anchor with no parent, which is the state in a headless harness, so posing a mode through the menu is impossible there.

**`ScaleMode` is a `using` alias of the view's enum, not a second enum.** One definition, nameable through either class, and no mapping between two identical types that could drift.

### Layout and chrome

**The view is added before the button, and that order is load-bearing.** JUCE paints children in the order they were added, the button sits in the padding band, and the padding band overlaps the content box the view fills — so a button added first would be painted over by the picture. Before the split this was free, because the trace was drawn in the block's own `paint()` and every child painted after it.

**`resized()` clamps the view's top to `getContentTop()` even though this panel is headerless.** The clamp is a no-op today. It is there so that giving the block a header later cannot quietly put the view behind it. It moved from `paint()` to `resized()` in the split, which is the better home for it: it is now a layout fact rather than a drawing one.

**The mode lives behind an icon button opening a menu, and the affordance is over-built for today on purpose.** One binary option does not need a menu. It is built anyway so the block's chrome is settled once and can absorb the view selector when the measured views arrive. **This is deliberately the bet that was declined about the selector itself**: a menu *host* is view-agnostic, where a three-entry view selector would have had to name two views that do not exist. *Rejected:* clicking the trace to toggle (no new chrome, but a hidden gesture with no room to grow) and a NORM/ABS button pair (visible, and matching the output module's toggles, but it does not scale past three or four options and spends horizontal space the view selector will want).

**The menu's content is a `Scale` folder, not two loose leaves**, even though Scale is the only group today. A menu whose first entries are ungrouped gains a level the day a second group appears, which moves every existing row; starting one level down means the measured-view group can be added beside Scale without touching it.

**Leaf ids are stable strings, never row positions.** `scale.normalised` and `scale.absolute` keep meaning what they mean when a group is added above them. An id the handler does not recognise is ignored rather than defaulted to a mode — a menu gaining an entry nobody wired up should do nothing, not change the picture.

**The selected id is pushed on every open rather than kept in sync from every writer.** That is the one moment the list needs it, so no path can change the mode without the next opening showing the tick against the right row. Same rule [`MenuDropdownComponent`](docs/human-documentation/src/Graphics/Components/Interactive/MenuDropdownComponent.md) follows, for the same reason. Since the split it reads the mode back through the forwarder rather than from a member, so the view stays the single source of truth for it.

**The list is anchored on the button, not on the block**, so it opens beneath the thing that was clicked. `showFor()` handles reparenting onto the top-level component, positioning and outside-click dismissal, so none of that is rebuilt here — and it **refuses outright when the anchor has no parent**, which is the state during construction and in the headless screenshot harness.

**The scale mode is session-local, not persisted.** Confirmed with the developer on 2026-08-29 rather than assumed. `UserSettingsManager` exists and would make it stick the way editor size does; nothing said it should, and the plan's own tiebreak was to leave it session-local and record the question. It also keeps the block honest as a screenshot subject — a persisted mode is state a headless render would have to pose. Cheap to change later; nothing in the current design blocks it. *Also rejected:* making it preset state, which would give this block a write path to the registry and cost the view the read-only property its header states.

**The options button sits top-right against the border box, not the content box**, so it lives inside the padding band held off the frame only by its own margin. The padding exists to keep a full-amplitude peak from being clipped; the button is not part of the trace, so there is nothing for it to be held clear of. That is the same placement and the same argument as the envelope graph's fit button — but unlike that one, this corner is **not** dead space: a waveform reaches every corner, so the button does overlap the picture. It is 18px against that button's 27 for exactly that reason: it is opened rarely and sits over a picture, so it is sized to stay out of the way rather than to invite a click.

### The panel

**It is a `PanelComponent` holding its panel key as a child key, not a `BaseComponent` with its own background.** This is the shape [`OutputSectionComponent`](docs/human-documentation/src/Generate/Overtone/Units/OutputSectionComponent.md) established the day before, and choosing it over the `AhdsrGraphComponent` shape — a `BaseComponent` that resolves and paints its own background, outline and padding — has one concrete consequence: **the background, outline, padding and per-axis flexibility live in exactly one place**, the `PanelConfig` the panel key resolves. The rejected alternative would have restated all four on this block's own config, where a second copy could disagree with the panel's and the loser would lose silently, because nothing would read it.

**Since the split it does not override `paint()` at all.** `PanelComponent::paint()` draws the frame and the child draws the picture, so there was nothing left for an override to add — and an override that only chains its base is a place for something to be added later without the reasoning being revisited.

**It does NOT override `getFixedWidth()`/`getFixedHeight()`.** Both come from that same `PanelConfig`, which `PanelComponent` already forwards. It keeps the placeholder's both-axes-flex declaration exactly, so it still splits the generator row's remainder evenly with the harmonic editor and `layoutRow()`'s fixed/flexible mix is unchanged by the swap.

**The panel gained a padding band that the placeholder did not have.** In normalised mode the trace touches the top and bottom of the content box exactly, so with no padding a full-amplitude sample would be stroked half outside the border. Six pixels, for the same reason the envelope graph carries a padding band.

**The padding is registered on the `PanelConfig`, not on this block's own config**, and that is a deliberate divergence from what the neighbouring module does. `OutputSectionConfig` carries an `OutputSectionComponent_Padding` key that **nothing ever reads**: `PanelComponent::getPaddingKey()` forwards the *PanelConfig's* key, which is `std::nullopt` for that panel, so the module's authored 8px inset has never been applied. Putting this block's padding where the base class actually looks for it is what avoids repeating that.

## Testing

Four screenshot baselines: two patches by two scale modes, and every pairing in that grid earns its place. They construct **this block** and photograph what its child draws — the composition, including the frame, the padding and the button over the picture, is what a pixel diff is worth running against.

- **The default sawtooth, normalised** — what the plugin opens on. A smooth ramp whose partials all fall off together, complete with the visible Gibbs overshoot 512 partials produce at the discontinuity.
- **A sparse patch, normalised** — five partials at unrelated levels and phases, with the other 507 silenced. The saw is exactly the shape a bin-mapping error is hardest to see in: move every partial up one harmonic and it is still a ramp. Here the shape depends on *which* partials are present, so the same error is unmissable.
- **The default sawtooth, absolute** — the mode's headline claim made checkable. It comes back **pixel-identical** to the normalised frame, which is that claim holding exactly rather than approximately.
- **The sparse patch, absolute** — the one frame where the two modes visibly disagree. It overflows and is clipped, because five near-aligned partials peak 1.76x the default.

**The third of those cannot test what it was added for, and the fourth is why it exists.** A frame that is pixel-identical to another frame would also pass if absolute mode silently fell back to normalised — it proves the reference is right and proves nothing about the branch that selects it. The informative frame is the one where the modes *differ*, not the one where the new mode's headline claim is demonstrated. Both are kept: one pins the reference, the other pins the branch.

This is also the plugin's first baseline of a picture **computed from state** rather than of controls displaying it, which is what makes the set worth having at all: a sign flip, a scaling error or an off-by-one in the reconstruction all still produce a plausible-looking waveform, and only a pixel comparison against an approved frame would notice.

**And that set is what verified the host/view split.** All four came back at **0.00% differing** with `ScreenshotTestRunner` untouched, which is a pure structural change proving itself. That is also why the split was done as its own step rather than folded into the first measured view: a shifted baseline could then have been either the refactor or the new view, and separating them would have meant bisecting.

The two sparse-patch entries share one `poseSparseHarmonicPatch()` helper, and that sharing is required rather than tidy: they exist to be compared against each other, so posing the patch twice would make the comparison depend on two copies staying identical. It writes into the registry **before construction** and is picked up by the seed the view's constructor performs — the same route the output module's engaged-toggles entry uses, since neither block vends an accessor. It therefore **leaves non-default harmonic state behind**, so any entry added after those two that reads the harmonic arrays has to pose its own defaults first.

**Nothing photographs the menu open**, and nothing can: `showFor()` refuses an anchor with no parent, and a headless render never gives one. The button itself is in all four frames; the list is in none.

## History & evolution

**Created 2026-08-28**, replacing the outline-only `PanelComponent` placeholder that had stood in the generator row since 2026-07-12 — the last of the two placeholders, the fixed-width one having become the output module the day before. What it stands in for was specified in 2025, in the old repository's architecture vault: "a harmonic editor **and a wavecycle display** similar to a wavetable display but without the ability to show changes over time due to non harmonic frequency values."

**The panel's colours took the same transition the output module's took.** Both were `Transparent`-filled, `Color_1`-outlined placeholders, distinguished by outline colour so the two dummy panels read apart from each other while resizing. Becoming real means taking the oscillator panel's own fill and the shared `Foreground_2` outline, so the block reads as part of the generator's surface with its trace drawn on top rather than as a tile floating on it.

**The first chapter deliberately shipped normalised mode alone**, with the second scale mode and the affordance that picks between them held back, so that its baseline was about the *trace* and nothing else — and so a later screenshot diff could say whether the arithmetic or the chrome had moved. It did exactly that: adding the button on 2026-08-29 moved 0.18% of both existing frames and nothing else, which is the button and only the button.

**The options button's glyph was verified rather than assumed.** No codepoint map ships with the vendored Phosphor font, so the caret-down codepoint (`0xE136`) was a guess extrapolated from the preset browser's caret-left (`0xE138`) and caret-right (`0xE13A`). It was confirmed by rendering the frame and magnifying the corner before the baseline was approved — a wrong guess renders as a different glyph or as nothing at all, and either would have been approved into a baseline unnoticed.

**It became a host on 2026-08-29**, one day after being created and before it had ever held a second view. The reconstruction, the absolute-mode reference, both scale modes, the two domain-state watches and the trace drawing all left for [`WaveformComputedViewComponent`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.md); the panel, the padding, the button and the menu stayed. **Nothing was rewritten and nothing moved on screen** — the four baselines are the proof. It also lost its destructor, which had existed only to unregister the watches that left with the view.

## Open questions / friction with Plugin-vision

- **Two of the display's three views are missing**, and both are blocked on the lock-free audio-to-UI snapshot path that has not been built. Nothing about them is settled beyond that this block will host them.
- **Nothing switches views.** The socket exists and the menu was shaped to grow a view group beside `Scale`, but no selector was built — there is one option to select.
- **What the scale menu should show while a measured view is up is unanswered.** `getScaleMode()` currently reports `Normalised` in that case, which is a placeholder rather than a decision.
- **The menu hosts one binary option**, which is over-built for today by construction and the accepted cost of settling the chrome once. If the measured views end up wanting a different affordance entirely, this is the piece to revisit.
- **The scale mode does not persist.** Settled as session-local on 2026-08-29; `UserSettingsManager` would make it stick if that ever turns out to be wanted.
- **It is per-oscillator in name only**, the same way the output module is: one oscillator, one key, one view.

## Reference

**Construction**
- `WaveformDisplayComponent(ConfigKeys::WaveformDisplayType key, DomainStateRegistry&, DomainStateWatcher&)` — resolves the config, passes `getPanelKey()` up to `PanelComponent`, builds the computed view from `getComputedViewKey()` and adds it first, then builds the options button and the menu. Both references are forwarded to the view and are not read here; both must outlive the component.
- **No destructor.** It registers nothing that needs unregistering; the child view owns its own watches and unregisters them itself.

**Scale (forwarded)**
- `using ScaleMode = WaveformComputedViewComponent::ScaleMode` — one definition of the two modes, nameable through either class.
- `ScaleMode getScaleMode() const` — the hosted computed view's mode, or `Normalised` when the current view is not the computed one.
- `void setScaleMode(ScaleMode)` — forwards to the computed view, and does nothing if that view is not current. Public so a headless test can pose a mode without opening a menu.

**Layout**
- `void resized() override` — places the options button top-right against the border box, gives the view the content box clamped to `getContentTop()`, then chains `PanelComponent::resized()` last, as that class requires.
- No `paint()` override — `PanelComponent::paint()` draws the frame and the child draws the picture.

**Private**
- `void toggleOptionsMenu()` — pushes the selected id, then opens the list anchored on the button, or hides it if already open.
- `std::vector<MenuNode> buildMenuNodes() const` — a `Scale` folder holding the two mode leaves.
- `std::unique_ptr<WaveformViewComponent> currentView` — the one view being shown, held behind the abstract base so a second is a re-assignment rather than a type change.

## Source files

**Documents this file:**
- [`src/Generate/Overtone/Units/WaveformDisplayComponent.h`](src/Generate/Overtone/Units/WaveformDisplayComponent.h)
- [`src/Generate/Overtone/Units/WaveformDisplayComponent.cpp`](src/Generate/Overtone/Units/WaveformDisplayComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Generate/Overtone/Units/WaveformDisplayConfig.h`](src/Generate/Overtone/Units/WaveformDisplayConfig.h)
- [`src/Generate/Overtone/Units/Views/WaveformViewComponent.h`](src/Generate/Overtone/Units/Views/WaveformViewComponent.h)
- [`src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.h`](src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.h)
- [`src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.cpp`](src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.cpp)
- [`src/Generate/Overtone/OvertoneComponent.cpp`](src/Generate/Overtone/OvertoneComponent.cpp)
- [`src/Generate/Overtone/Units/OutputSectionComponent.cpp`](src/Generate/Overtone/Units/OutputSectionComponent.cpp)
- [`src/Graphics/Components/General/PanelComponent.cpp`](src/Graphics/Components/General/PanelComponent.cpp)
- [`src/Graphics/Configs/ConfigFactory.cpp`](src/Graphics/Configs/ConfigFactory.cpp)
- [`src/Tests/ScreenshotTestRunner.cpp`](src/Tests/ScreenshotTestRunner.cpp)
- [`src/Graphics/Components/Interactive/MenuListComponent.h`](src/Graphics/Components/Interactive/MenuListComponent.h)
- [`src/Graphics/Components/Interactive/ButtonIconComponent.h`](src/Graphics/Components/Interactive/ButtonIconComponent.h)
