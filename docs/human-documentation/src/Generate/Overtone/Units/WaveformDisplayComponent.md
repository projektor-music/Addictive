# WaveformDisplayComponent.h / .cpp

## Related docs
- Parent module doc: [`docs/human-documentation/src/Generate/Overtone/_module.md`](docs/human-documentation/src/Generate/Overtone/_module.md).
- The views it hosts: [`docs/human-documentation/src/Generate/Overtone/Units/Views/_module.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/_module.md), [`docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.md), [`docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformMeasuredViewComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformMeasuredViewComponent.md) and [`docs/human-documentation/src/Generate/Overtone/Units/Views/SpectrumMeasuredViewComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/SpectrumMeasuredViewComponent.md).
- Where the measured view's samples come from: [`docs/human-documentation/src/Core/Analysis/AudioTap.md`](docs/human-documentation/src/Core/Analysis/AudioTap.md).
- The type it holds the current view as: [`docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformViewComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformViewComponent.md).
- Its own config: [`docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayConfig.md`](docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayConfig.md).
- The row that owns it, and the placeholder it replaced: [`docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md`](docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md).
- The block beside it whose shape it copies: [`docs/human-documentation/src/Graphics/Units/OutputSectionComponent.md`](docs/human-documentation/src/Graphics/Units/OutputSectionComponent.md).
- The list it opens: [`docs/human-documentation/src/Graphics/Components/Interactive/MenuListComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/MenuListComponent.md).
- [`docs/conventions.md`](docs/conventions.md) — the box model the padding comes from, the config/key/factory triple, and the "Host and view" rule this block is the first instance of.

## Role
The generator row's third block: a framed panel that hosts one of three views at a time — computed waveform, measured waveform, measured spectrum — and owns the chrome around them. The row's second flexible member.

## Design reasoning

**It is a host, not a picture, and that is the fact this file exists to state.** It owns the panel, the padding band, the options button and the menu that button opens, plus exactly one child view filling the content box the padding leaves over. Everything about what is actually drawn — the reconstruction, the scale modes, the trace colour and the domain-state watches that keep it current — belongs to [`WaveformComputedViewComponent`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.md), and this class reads none of it.

**The split was made before the thing that forces it arrived, on purpose.** The block is due to gain a measured waveform view and a measured spectrum view, each bringing a trigger search, a time base, a 4096-point FFT, a window function, per-bin asymmetric smoothing and its own axes. Folded in here they would be three unrelated jobs in one class, and each would need a parented, painted, timer-driven instance to exercise — where the design record says only the computed view is screenshot-testable, so the measured views' correctness has to come from unit tests or from nowhere. **This class was doing to itself exactly what the generator row had already done to itself**, and [`OvertoneComponent`](docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md)'s own header makes that argument one level up: it stays short *because* the row's blocks were extracted.

The alternatives and why they lost are on the [views module doc](docs/human-documentation/src/Generate/Overtone/Units/Views/_module.md); the short version is that a `View` enum with a branching `paint()` was the simplest thing to reach and would have buried the untestable parts inside the testable class.

**It holds the domain-state handles and the audio tap it is given and passes them straight down, using none of them itself.** There is no path from this component to the registry in either direction. They are kept as members rather than dropped after the constructor because a view built later has to be given the same references, and it will be built after that constructor has returned.

**It is no longer purely read-only in the sense the block's first header claimed**, and that is worth stating precisely because the claim was prominent. It still **writes nothing** — no registry, no parameter, no tap. What changed is that it now **depends on the audio thread**: the measured view reads samples an audio callback wrote. "Reads state and never writes it" is still true; "needs nothing from the audio thread" was true of the block when it had one view and is now true only of that view.

**The view is stored behind the abstract base, and adding the second was the re-assignment that shape was chosen for** — the whole return on splitting early, collected one day later.

**It switches between all three views from its menu, and it asks each what to offer rather than knowing.** `Scale` and `Time` appear only when the current view answers `supportsScaleModes()` and `supportsTimeBase()`. **The spectrum proved that out**: it answers *false* to both, gets neither folder, and the whole of what this class gained for it was a child key, a `ViewType` entry and a menu leaf — no menu logic, no forwarding, no fallback. That also retired the placeholder this doc used to carry: there is no "what does the menu show for a view with no scale?" fallback, because **a folder that does not apply is not offered**.

**The `View` folder lists only views that exist**, which is now all three. While the spectrum was unbuilt its leaf was **absent rather than present-and-disabled**, because a menu entry that does nothing invites a click and answers with silence.

**It draws the current view's name, and the label is load-bearing rather than decorative.** A computed and a measured waveform look alike by design; that resemblance is the entire point of showing both. Without the label nothing on screen answers *"am I looking at what I drew, or at what I am hearing?"*, and **that ambiguity is a bug nothing would ever report**. The label is the consequence of rejecting a visible three-way selector in the block's header, which would have doubled as the name — that lost on horizontal space in a block sharing a row with three others.

**The label is painted in `paintOverChildren()`, not `paint()`, and that is required rather than stylistic.** JUCE runs a parent's `paint()` before its children, so a label drawn there is painted over by the view filling the content box. This hook is the parent's equivalent of the position the options button holds by being the last child added. Nothing would have reported the mistake: a hidden label and a drawn one both move a baseline by about the same amount.

**`refreshCurrentView()` forwards through the base rather than casting to a concrete view.** It replaced a `getMeasuredView()` accessor that would have grown one per view for the headless harness to reach them through — the harness runs no timer, so an explicit "capture now" is its only route to a deterministic frame. A view with nothing to capture inherits a no-op.

**`switchToView()` destroys before it builds.** Two views never hold the same resources at once — the computed view's watches in particular are keyed on `this`, and a second registration would tick twice before the first was torn down. The new view is added at index 0 so the button and the label stay on top, and it is laid out immediately, because a view built between resizes would otherwise sit at zero size until the next one.

**`viewType` is a member alongside the view, which is the one piece of parallel state here.** `switchToView()` is its only writer and assigns both together. It exists because the menu has to tick the row for the view that is showing, and asking the view its own type would mean either a cast chain or a virtual that exists solely to answer the menu.

**The scale-mode forwarders are plain calls through the base, with no cast and no fallback.** They used to `dynamic_cast` to the computed view, which was right while it was the only view with a scale mode; now both waveform views have one and the spectrum will not, so the base answers for whichever is current. A view without a scale mode inherits a no-op setter and a `Normalised` getter, and never gets a `Scale` folder to contradict them.

*Rejected* when that changed: **keeping the `dynamic_cast` chain**, which answers "does this support X" by enumerating types and grows with every view; and **switching on `viewType`**, which would have made that member load-bearing for behaviour rather than only for the menu's tick. Put to the developer as a three-way fork on 2026-08-29.

**`setScaleMode()` stays public on the host.** `ScreenshotTestRunner`'s two absolute-mode entries call it, and the split's entire safety property was that those entries did not have to be edited. `MenuListComponent::showFor()` refuses an anchor with no parent, which is the state in a headless harness, so posing a mode through the menu is impossible there.

**`ScaleMode` is a `using` alias of the base's enum, not a second enum.** One definition, nameable through this class or any view, and no mapping between two identical types that could drift. **The block does not decide what the modes mean** — the two waveform views agree on Normalised and deliberately differ on Absolute — it only relays the choice.

**The time options live on this block's config, not the measured view's.** The view can draw a window of any length; *which* lengths a user picks between is a menu decision, and the menu belongs to the block. **Every option must stay at or under `Constants::analysisMaxWindowMilliseconds`** — the ceiling the audio tap's ring was sized for — because exceeding it does not fail, it silently shortens the history the trigger searches back through. The view clamps as a backstop; this list is where the rule is kept.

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

**It is a `PanelComponent` holding its panel key as a child key, not a `BaseComponent` with its own background.** This is the shape [`OutputSectionComponent`](docs/human-documentation/src/Graphics/Units/OutputSectionComponent.md) established the day before, and choosing it over the `AhdsrGraphComponent` shape — a `BaseComponent` that resolves and paints its own background, outline and padding — has one concrete consequence: **the background, outline, padding and per-axis flexibility live in exactly one place**, the `PanelConfig` the panel key resolves. The rejected alternative would have restated all four on this block's own config, where a second copy could disagree with the panel's and the loser would lose silently, because nothing would read it.

**It still does not override `paint()`.** `PanelComponent::paint()` draws the frame and the child draws the picture. The label needed a hook *after* the children rather than before them, so it went to `paintOverChildren()` — which is why adding a label did not resurrect the `paint()` override the split had removed.

**It does NOT override `getFixedWidth()`/`getFixedHeight()`.** Both come from that same `PanelConfig`, which `PanelComponent` already forwards. It keeps the placeholder's both-axes-flex declaration exactly, so it still splits the generator row's remainder evenly with the harmonic editor and `layoutRow()`'s fixed/flexible mix is unchanged by the swap.

**The panel gained a padding band that the placeholder did not have.** In normalised mode the trace touches the top and bottom of the content box exactly, so with no padding a full-amplitude sample would be stroked half outside the border. Six pixels, for the same reason the envelope graph carries a padding band.

**The padding is registered on the `PanelConfig`, not on this block's own config**, and that is a deliberate divergence from what the neighbouring module does. `OutputSectionConfig` carries an `OutputSectionComponent_Padding` key that **nothing ever reads**: `PanelComponent::getPaddingKey()` forwards the *PanelConfig's* key, which is `std::nullopt` for that panel, so the module's authored 8px inset has never been applied. Putting this block's padding where the base class actually looks for it is what avoids repeating that.

### It now holds a `ParameterRegistry&` it never reads

The block already held the domain-state registry, the watcher and the tap purely to hand on; the
parameter registry joins them for the same reason and on the same terms. The computed view needs the
locked slot's three globals, and a view rebuilt by `switchToView()` after the constructor has
returned has to be handed the same references — which is why these are members rather than
constructor arguments dropped on the way through.

There is still no path from this component to any registry in either direction. Holding a reference
it never reads is the price of being the thing that builds the views, and it is cheaper than a view
reaching for a singleton to find what its host was already given.

## Testing

Eight screenshot baselines. Four of the computed view — two patches by two scale modes, every pairing earning its place — two of the measured waveform, and two of the spectrum. They construct **this block** and photograph what its child draws: the composition, including the frame, the padding, the label and the button over the picture, is what a pixel diff is worth running against.

- **The default sawtooth, normalised** — what the plugin opens on. A smooth ramp whose partials all fall off together, complete with the visible Gibbs overshoot 512 partials produce at the discontinuity.
- **A sparse patch, normalised** — five partials at unrelated levels and phases, with the other 507 silenced. The saw is exactly the shape a bin-mapping error is hardest to see in: move every partial up one harmonic and it is still a ramp. Here the shape depends on *which* partials are present, so the same error is unmissable.
- **The default sawtooth, absolute** — the mode's headline claim made checkable. It comes back **pixel-identical** to the normalised frame, which is that claim holding exactly rather than approximately.
- **The sparse patch, absolute** — the one frame where the two modes visibly disagree. It overflows and is clipped, because five near-aligned partials peak 1.76x the default.

**The third of those cannot test what it was added for, and the fourth is why it exists.** A frame that is pixel-identical to another frame would also pass if absolute mode silently fell back to normalised — it proves the reference is right and proves nothing about the branch that selects it. The informative frame is the one where the modes *differ*, not the one where the new mode's headline claim is demonstrated. Both are kept: one pins the reference, the other pins the branch.

This is also the plugin's first baseline of a picture **computed from state** rather than of controls displaying it, which is what makes the set worth having at all: a sign flip, a scaling error or an off-by-one in the reconstruction all still produce a plausible-looking waveform, and only a pixel comparison against an approved frame would notice.

**And that set is what verified the host/view split.** All four came back at **0.00% differing** with `ScreenshotTestRunner` untouched, which is a pure structural change proving itself. That is also why the split was done as its own step rather than folded into the first measured view: a shifted baseline could then have been either the refactor or the new view, and separating them would have meant bisecting.

**The measured pair, added when the view became selectable:**

- **`WaveformDisplayComponent_Measured`** — a **posed silent** tap. It pins the chrome, the label reading "Measured", and that the view draws at all. Silence is *posed into* the tap rather than the tap left unprepared, and that distinction is load-bearing: an unprepared tap makes the view return early, so the picture would be identical whether or not the read path worked.
- **`WaveformDisplayComponent_MeasuredSine`** — a **posed 200 Hz sine**, exactly four cycles at the default 20 ms window. This is the frame that tests something: a broken trigger, a wrong window length and a doubled scaling all still draw a flat line on silence, and all three are visible here at once. **A partial cycle at either edge means the trigger moved.**

**Both exist because the design record's claim that the measured views cannot be baselined was wrong.** Its own wording left the hatch open — "cannot be baselined *without a fixed synthetic state*" — and a posed tap is exactly that state. The correction is recorded against W5.

**The spectrum pair follows the same shape as the measured pair, and for the same reason:**

- **`WaveformDisplayComponent_Spectrum`** — posed silence. The curve sits flat along the floor, so what it pins is the frame around it: the log axis, its 1/2/5 gridlines, the decade labels, the dB lines and the label.
- **`WaveformDisplayComponent_SpectrumSine`** — the posed 200 Hz sine, and the frame that makes the *axis* checkable. **The peak must sit exactly on the 200 Hz gridline, one line right of the "100" label.** A log axis inverted, offset or built on the wrong base still draws a believable curve with the peak somewhere else. It is run to steady state rather than captured on one frame, or it would pin the smoothing's transient instead of the axis.

**The four computed baselines were re-approved when the label arrived**, moving 0.18% each, identically. They were inspected rather than approved blind: one label top-left mirroring the caret, with the sawtooth and its Gibbs overshoot untouched.

The two sparse-patch entries share one `poseSparseHarmonicPatch()` helper, and that sharing is required rather than tidy: they exist to be compared against each other, so posing the patch twice would make the comparison depend on two copies staying identical. It writes into the registry **before construction** and is picked up by the seed the view's constructor performs — the same route the output module's engaged-toggles entry uses, since neither block vends an accessor. It therefore **leaves non-default harmonic state behind**, so any entry added after those two that reads the harmonic arrays has to pose its own defaults first.

**Nothing photographs the menu open**, and nothing can: `showFor()` refuses an anchor with no parent, and a headless render never gives one. The button itself is in all four frames; the list is in none.

**Its options list wires `onDismiss`, because a `MenuListComponent` reports an outside click rather
than acting on it.** The list reports so its owner can update its own state in the same breath, so an
owner that assigns nothing leaves the list floating until a row is chosen — which is how the options
menu shipped, closable only by picking a view or a window length.

## History & evolution

**Created 2026-08-28**, replacing the outline-only `PanelComponent` placeholder that had stood in the generator row since 2026-07-12 — the last of the two placeholders, the fixed-width one having become the output module the day before. What it stands in for was specified in 2025, in the old repository's architecture vault: "a harmonic editor **and a wavecycle display** similar to a wavetable display but without the ability to show changes over time due to non harmonic frequency values."

**The panel's colours took the same transition the output module's took.** Both were `Transparent`-filled, `Color_1`-outlined placeholders, distinguished by outline colour so the two dummy panels read apart from each other while resizing. Becoming real means taking the oscillator panel's own fill and the shared `Foreground_2` outline, so the block reads as part of the generator's surface with its trace drawn on top rather than as a tile floating on it.

**The first chapter deliberately shipped normalised mode alone**, with the second scale mode and the affordance that picks between them held back, so that its baseline was about the *trace* and nothing else — and so a later screenshot diff could say whether the arithmetic or the chrome had moved. It did exactly that: adding the button on 2026-08-29 moved 0.18% of both existing frames and nothing else, which is the button and only the button.

**The options button's glyph was verified rather than assumed.** No codepoint map ships with the vendored Phosphor font, so the caret-down codepoint (`0xE136`) was a guess extrapolated from the preset browser's caret-left (`0xE138`) and caret-right (`0xE13A`). It was confirmed by rendering the frame and magnifying the corner before the baseline was approved — a wrong guess renders as a different glyph or as nothing at all, and either would have been approved into a baseline unnoticed.

**It became a host on 2026-08-29**, one day after being created and before it had ever held a second view. The reconstruction, the absolute-mode reference, both scale modes, the two domain-state watches and the trace drawing all left for [`WaveformComputedViewComponent`](docs/human-documentation/src/Generate/Overtone/Units/Views/WaveformComputedViewComponent.md); the panel, the padding, the button and the menu stayed. **Nothing was rewritten and nothing moved on screen** — the four baselines are the proof. It also lost its destructor, which had existed only to unregister the watches that left with the view.

## Open questions / friction with Plugin-vision

- **All three views exist, so the block is feature-complete against the design record.** What it has never been is *used* — see below.
- **Nothing about the block has been looked at under real audio.** Every measured frame it has drawn was posed. The label's contrast where the trace passes behind it, the refresh rate, and the trigger's stability on a 512-partial patch all need the running plugin.
- **Neither the view nor the window persists.** Both are session-local, matching the scale mode's own decision; reopening the editor comes back to the computed view at 20 ms. Nothing said it should be otherwise.
- **The menu now carries three folders and will carry three views**, which is the affordance the chrome was over-built for. If it starts feeling like a lot for one small block, this is the piece to revisit.
- **The scale mode does not persist.** Settled as session-local on 2026-08-29; `UserSettingsManager` would make it stick if that ever turns out to be wanted.
- **It is per-oscillator in name only**, the same way the output module is: one oscillator, one key, one view.

## Reference

**Construction**
- `WaveformDisplayComponent(ConfigKeys::WaveformDisplayType key, DomainStateRegistry&, DomainStateWatcher&)` — resolves the config, passes `getPanelKey()` up to `PanelComponent`, builds the computed view from `getComputedViewKey()` and adds it first, then builds the options button and the menu. Both references are forwarded to the view and are not read here; both must outlive the component.
- **No destructor.** It registers nothing that needs unregistering; the child view owns its own watches and unregisters them itself.

**Scale (forwarded)**
- `using ScaleMode = WaveformViewComponent::ScaleMode` — one definition of the two modes, nameable through this class or any view.
- `ScaleMode getScaleMode() const` / `void setScaleMode(ScaleMode)` — plain calls through the base; a view without scale modes inherits a no-op setter and never gets a `Scale` folder. Public so a headless test can pose a mode without opening a menu.

**Views**
- `enum class ViewType { Computed, Measured, Spectrum }` — the order the `View` menu lists them in.
- `ViewType getViewType() const` — which view is built and showing.
- `void switchToView(ViewType)` — destroys the current view and builds the named one behind the chrome, lays it out, rebuilds the menu and repaints. Silent when it is already showing. Public so a headless harness can pose the measured view.
- `void refreshCurrentView()` — captures one frame in whichever view is current, for a posed screenshot. Forwarded through the base, so it does not grow per view.

**Layout and drawing**
- `void resized() override` — places the options button top-right against the border box, gives the view the content box clamped to `getContentTop()`, then chains `PanelComponent::resized()` last, as that class requires.
- `void paintOverChildren(juce::Graphics&) override` — draws the current view's name top-left, over the trace. **After** the children, which `paint()` would not be.
- No `paint()` override — `PanelComponent::paint()` draws the frame and the child draws the picture.

**Private**
- `void refreshMenuNodes()` — rebuilds the node tree for the current view and re-wires the selection handler.
- `void toggleOptionsMenu()` — pushes the selected id, then opens the list anchored on the button, or hides it if already open.
- `std::vector<MenuNode> buildMenuNodes() const` — a `View` folder always, plus `Scale` and `Time` when the current view answers that it has them.
- `static juce::String timeLeafId(double)` — a Time leaf's id, derived from its own value so the option list can be reordered freely.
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
- [`src/Graphics/Units/OutputSectionComponent.cpp`](src/Graphics/Units/OutputSectionComponent.cpp)
- [`src/Graphics/Components/General/PanelComponent.cpp`](src/Graphics/Components/General/PanelComponent.cpp)
- [`src/Graphics/Configs/ConfigFactory.cpp`](src/Graphics/Configs/ConfigFactory.cpp)
- [`src/Tests/ScreenshotTestRunner.cpp`](src/Tests/ScreenshotTestRunner.cpp)
- [`src/Graphics/Components/Interactive/MenuListComponent.h`](src/Graphics/Components/Interactive/MenuListComponent.h)
- [`src/Graphics/Components/Interactive/ButtonIconComponent.h`](src/Graphics/Components/Interactive/ButtonIconComponent.h)

## The view name is 14px (2026-09-30)

The label height rose from 11 to 14, the testing round's 1.25x rounded up, sizing the band and the font together.

## The bar replaces the options menu (2026-10-03)

Three radio icon buttons at the top-right switch the view, with Scale and Time dropdowns to their left shown only when the current view supports them, and the view's name drawn into whatever width the bar leaves; `resized()` re-applies the dropdowns' visibility after `PanelComponent`'s own pass, which would otherwise re-show a child it once hid.

## Views start below the bar (2026-10-04)

Every view now fills the content box below the bar, so no trace or gridline passes behind the view name or the view buttons, and the view name sits `labelInset` pixels in from the panel's left border.

## Keyboard navigation (2026-10-04)

- A navigation level: a bordered section the keyboard steps into with Page Down, its groups flattened into it.
- The level carries a Title Case title, which a screen reader announces as the group's name.
- The three view buttons and both menus carry Title Case titles for screen readers.


## The bar as a header strip (2026-10-04)

The view name and the Scale and Time captions sit in boxes painted with the dropdown's own fill and outline, a line runs under the bar, and the view buttons are 18px squares, so the bar reads as one header row of controls.

## View buttons (2026-10-05)

- The view buttons share the main tab buttons' palette, so they hover and show the selected view.
