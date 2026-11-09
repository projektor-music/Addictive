# OvertoneComponent

## Related docs
- Module doc: [`docs/human-documentation/src/Generate/Overtone/_module.md`](docs/human-documentation/src/Generate/Overtone/_module.md) — the block/child layout contract this class is the container half of.
- Base class: [`docs/human-documentation/src/Graphics/Components/General/PanelComponent.md`](docs/human-documentation/src/Graphics/Components/General/PanelComponent.md); the row mechanism it calls: [`docs/human-documentation/src/Graphics/Components/BaseComponent.md`](docs/human-documentation/src/Graphics/Components/BaseComponent.md).
- Its children: [`docs/human-documentation/src/Generate/Overtone/TuningPanelComponent.md`](docs/human-documentation/src/Generate/Overtone/TuningPanelComponent.md), [`docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md), [`docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayComponent.md), [`docs/human-documentation/src/Graphics/Units/OutputSectionComponent.md`](docs/human-documentation/src/Graphics/Units/OutputSectionComponent.md), [`docs/human-documentation/src/Generate/Overtone/Units/EffectsStripComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/EffectsStripComponent.md).
- [`docs/plugin-vision.md`](docs/plugin-vision.md) §4.1 "OSC Tab", §3 "Signal Chain" — the lane model this class currently stands in for.

## Role
The additive generator's top-level panel: it owns the generator's five blocks and positions them as two rows, and does nothing else.

## Design reasoning

**It positions blocks; it does not lay out controls.** `resized()` reserves the header strip, takes the top three-fifths (now `config.getTopRowNumerator()`/`getTopRowDenominator()`), hands four children to `layoutRow()`, and gives the remainder to the fifth. Every child then lays out its own interior. This is the folder's organizing principle and the reason this class is short — see [`docs/human-documentation/src/Generate/Overtone/_module.md`](docs/human-documentation/src/Generate/Overtone/_module.md). Before the 2026-06-25 extraction this same class held 512 sliders directly.

**Row composition is expressed entirely through per-axis fixed sizes, not through arithmetic here.** [`TuningPanelComponent`](docs/human-documentation/src/Generate/Overtone/TuningPanelComponent.md) declares a fixed width (200) and a flexible height, so it stretches to fill the row's cross axis while keeping its width; [`OutputSectionComponent`](docs/human-documentation/src/Graphics/Units/OutputSectionComponent.md) is likewise fixed-width (150), and inherits that declaration from its own `PanelConfig` rather than overriding the getters; [`HarmonicEditor`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md) and [`WaveformDisplayComponent`](docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayComponent.md) declare no fixed axis at all and split whatever remains **evenly** — `layoutRow()`'s default, since no per-child weighting mechanism exists yet. The consequence worth knowing: changing the row's proportions is a config edit, not a code edit.

**`PanelComponent::resized()` is called *last*, deliberately.** The base class's layout pass includes a child-visibility check that hides children still sitting at y=0, so running it before positioning would hide everything. The same inversion appears in [`TuningPanelComponent`](docs/human-documentation/src/Generate/Overtone/TuningPanelComponent.md), and both files carry the comment explaining it.

**`paint()` exists only to delegate.** It calls `PanelComponent::paint(g)` so the base can draw its outline — an explicit override rather than an omission, because omitting it would be indistinguishable from forgetting.

**The second row arrived 2026-09-05, and it is given the remainder rather than a size.** [`EffectsStripComponent`](docs/human-documentation/src/Generate/Overtone/Units/EffectsStripComponent.md) takes whatever the ⅗ split left, handed over whole by `setBounds()` rather than through `layoutRow()` — there is nothing beside it to share a row with, so a row mechanism would be resolving a row of one. Stating a height for it here would be worse than redundant: the strip flexes on both axes and derives its six slots from the width it is given, so a number here would be a second owner of the space the ⅗ split already decided. The proportion stays the only vertical decision this class makes.

**That leftover is also where the bar's height comes from, and nothing else states it.** The strip is ~79 px at the reference window size, and that figure is the arithmetic of the panel's header, its padding and the ⅗ split rather than an authored number anywhere. It is why the generator now carries a whole-composition screenshot baseline: every other entry in the suite renders one block in isolation, and a lane made of correct blocks is not a correct lane — the editor's own arithmetic once left two panels overlapping by 26 px with every component baseline green.

**All four children of the upper row are real as of 2026-08-28, and the row's shape is unchanged by that.** Two of them were outline-only `PanelComponent` placeholders with no content, standing in the row since 2026-07-12 specifically so `layoutRow()` was exercised with more than two members. The fixed-width one became [`OutputSectionComponent`](docs/human-documentation/src/Graphics/Units/OutputSectionComponent.md) on 2026-08-27; the flexible one became [`WaveformDisplayComponent`](docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayComponent.md) on 2026-08-28. **Each kept its placeholder's per-axis declaration exactly** — fixed-width/flexing-height for the first, both-axes-flex for the second — so the four-member mix of fixed and flexible children that exercises `layoutRow()`'s hard cases survived both swaps intact. That mattered: it had already caught two layout bugs a two-member row could not have surfaced, and losing it would have been silent. What the two *stood in for* was specified in 2025, not invented for the test (see History). *(Until 2026-07-26 the `.cpp` carried a second copy of the placeholder note; it was removed as a duplicate.)*

## History & evolution

**Created 2025-11-01, first committed at `0b13e01`** (2025-11-02) in the old repository — the same commit that added the tab system. It has been a [`PanelComponent`](docs/human-documentation/src/Graphics/Components/General/PanelComponent.md) subclass since that moment, which is the origin of the inheritance-vs-composition split later noticed across the codebase (Units use composition; this uses inheritance, and no decision was ever made between them).

**Its constructor collapsed in three steps**, tracking the Graphics config work rather than anything generator-specific: **16 positional arguments** in the old repo (header text, five booleans, text metrics, six `ColourManager::Type` values, the APVTS) → a single `const PanelConfig&` at `c4901a0` → a single `ConfigKeys::PanelType` key at `a7d2200` → `(key, registry)`. **On 2026-07-26 that key changed type** from `PanelType` to `OvertoneType`: it now resolves this component's own config, which holds the panel key as a child key. The argument *count* is unchanged — the point of the child key was to keep it that way.

**It used to be the harmonic editor.** From `58de49f` (2025-11-09) until the 2026-06-25 extraction, the slider/label/switch arrays, the viewport, the zoom and slope controls and the slope conversion functions were all members of *this* class. The extraction — prompted by building [`TuningComponent`](docs/human-documentation/src/Graphics/Units/TuningComponent.md) and reasoned about as a layout problem — is covered in [`docs/human-documentation/src/Generate/Overtone/_module.md`](docs/human-documentation/src/Generate/Overtone/_module.md). Its most important consequence for this file is that the slope conversion left: **this file was "too macro… to handle details like conversions of individual parameters,"** and that reasoning is now a general principle in the project.

**The layout arc.** `resized()` originally used an `OvertoneLayout` fraction struct — percentage math, including a `waveformWidthFraction` field reserving space for a waveform viewer that **did not exist**. `a2df52c` (2026-07-09) deleted that struct and made this class the **first production consumer of `layoutRow()`**; the commit's stated purpose was that "TuningComponent no longer scales with the window." `3bd0dec` then moved the row onto per-axis fixed sizes.

**The dummy panels arrived at `0d65ca2`** (2026-07-12) to stress `layoutRow()` with four members instead of two — and immediately earned their place by surfacing two real bugs: the **multi-fixed-sibling** bug (each fixed child measured its fit against the whole row, ignoring other fixed siblings' claims, which went unnoticed while every row had only one) and the **compounding-transform** bug that ended in the local scaling system being removed entirely (see [`docs/human-documentation/src/Generate/Overtone/TuningPanelComponent.md`](docs/human-documentation/src/Generate/Overtone/TuningPanelComponent.md)).

**What they stand in for was written down in 2025.** The old repository's vault (`Docs/Architecture/Architecture.md` §1, "Generators Panel") already specified "a harmonic editor **and a wavecycle display** similar to a wavetable display but without the ability to show changes over time due to non harmonic frequency values," plus per-generator volume, panning, unison with detune and width, tuning, and a key-tracking graph. So both were placeholders for a specified design, not invented geometry -- and both have now been built to it, the output section on 2026-08-27 and the waveform display on 2026-08-28. The wavecycle display's own 2025 caveat is worth keeping in view: "without the ability to show changes over time due to non harmonic frequency values" anticipated exactly the limitation the reconstruction carries today, where a partial at a non-integer ratio has no bin to sit in.

**Two pieces of the extraction's scaffolding outlived it and were removed on 2026-08-08.** When the 512 sliders lived here, this class was genuinely parameter-reactive: it derived `juce::AudioProcessorValueTreeState::Listener` and held `registry` where its slider code could reach it. The 2026-06-25 `HarmonicEditor` extraction moved the sliders — and the listener registration with them — but left both behind. What remained was an **empty interface implementation that falsely advertised the component as parameter-reactive** (`addParameterListener` appears only in [`HarmonicEditor`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md)) plus a public data member nothing outside the class read. The developer's rulings: the listener is "clearly remove, leftover code from old implementation"; the field is an oversight, and **"if future access is needed that should be provided through a get method, not by having the field public"** — so a later consumer (a lane system, preset or randomization enumeration) adds `getRegistry()` rather than reverting the field. `registry` is kept rather than deleted outright because the reference must outlive the children it was handed to, even though nothing reads it after construction.

### It gains one drawn thing: the exit arrow (2026-09-06)

This component positioned blocks and drew nothing of its own — `paint()` existed purely to delegate,
so that "paints nothing" was stated rather than indistinguishable from a forgotten override. It now
draws exactly one thing: the arrow carrying the signal out of the chain's locked slot and up into the
tuning column.

**Why it moved here from the chain strip.** Two independent reasons, and either alone would be
enough. The arrow is **static** — it never dims and nothing in the chain alters it — so it did not
belong among the strip's two occupancy colours. And it **spans two siblings**, which only their
parent knows the positions of.

**`paintOverChildren()`, not `paint()`.** The arrow sits inside a sibling that fills its own
background — anything drawn beneath it would be covered, silently, with no error and nothing to
debug. Which sibling changed on 2026-09-07, from the locked slot to the tuning panel; the mechanism
did not. The row divider below is drawn there for the same reason, and first: the divider is the
surface and the arrow is the mark on it.

### The row divider: one rule, one owner (2026-09-07)

**The line between the two rows used to be whatever the top row's panels happened to draw, and only
two of the four draw anything.** `TuningPanel_OutlineMain` resolves to `ColorManager::Transparent`,
so `PanelComponent::paint()` skips its `drawRect()` entirely; `HarmonicEditor` derives
`BaseComponent`, not `PanelComponent`, and draws no rectangle at all. Only the waveform display and
the output section carry a bottom outline. So the line ran across the right two-thirds of the
generator and stopped exactly above the locked slot — which is the one place it was load-bearing,
because that slot's own top outline is deliberately clipped away on the stated premise that this line
stands in for it. **The locked slot had no visible top edge from the day that premise shipped until
this was found.**

**This component draws it, for the same reason it draws the arrow:** the line spans four siblings and
only their parent knows where all four are. *Rejected: having each panel widen its own bottom outline
into its neighbours* — four owners of one line, and it still could not cover the tuning column, whose
panel draws nothing. *Rejected: giving the five insert slots their top edge from it too*, the way the
locked slot does — those slots are being redesigned later and keep their own complete boxes.

**Drawn across the full width, including where an outline already exists.** Overdrawing the two
panels that draw their own bottom edge is idempotent — same colour, same row. Drawing only the
missing segments would put the line's continuity at the mercy of four panels' colour keys, which is
precisely the failure mode that produced this section.

**One row at every scale, and this is the one number in the whole downscale pass that deliberately
does not scale.** `PanelComponent::getOutlineWidth()` returns its authored config value with no step
applied, so panel outlines are one pixel at every scale; a rule continuing them has to be too, or it
would visibly thicken relative to the boxes it joins as the window shrinks. Asserted rather than
assumed, because it reads like an oversight.

**`Overtone_RowDivider` is its own colour key** rather than a reach into a top-row panel's outline
key, for the reason `Overtone_ExitArrow` was: retuning either would silently move the other, and a
panel's outline being turned transparent is exactly what broke this line the first time.

### Everything this component draws by hand is measured in scaled pixels (2026-09-07)

**It flexes on both axes, so `layoutRow()` gives it no transform — correctly.** Only the marks it
paints itself need the editor-wide step, so it reads the step through `scaleStep()` and multiplies,
exactly as `layoutRow()` does for a fixed-size child. Read once in one place so the arrow's four
numbers cannot end up measured in two different scales.

**The arrow's *position* corrected itself for free** once the chain strip started scaling the locked
slot's footprint, because the arrow is centred on that footprint. Its head, spread, gaps and stroke
did not, and were authored pixels drawn straight into untransformed coordinates — at the ladder's
floor the arrow was twice the size it should have been relative to everything around it. The
minimum-length rule scales with them, so *"shorter than a head plus an equal stem"* stays the same
statement at every step rather than getting stricter as the window shrinks.

**The arrow's top was being computed in two different coordinate spaces, and the picture is what
found it.** `tuningPanel->getY() + tuningPanel->getContentBottom()` adds a *pre-transform* position
in this component's space to an offset in the *panel's own* logical space. Both are the same number
at step 1.0 and neither is at any other step, so at half scale the arrow's top landed 82px too low —
below the divider — the band came out negative, and the arrow silently disappeared exactly where the
shrinking column had freed the most slack for it. It is converted through `getLocalArea()` now.

*The unit case covering that gap did not catch it, and could not have.* It asserted
`arrow.getY() == tuning->getY() + tuning->getContentBottom() + gap` — the implementation's own
expression restated, so it agreed with the bug at every step. That is the failure mode `CLAUDE.md`
calls testing the shape the implementation has rather than the shape the bug has, caught here by a
downscaled screenshot entry added in the same pass.

**Spanning two empty bands was load-bearing — until the arrow stopped spanning two (2026-09-07).**
The original design ran the arrow through the tuning panel's slack *and* a band the locked slot
reserved, because at the minimum generator height the top row is exactly 120px, the tuning panel's
two fixed units fill it, and its slack is **zero**. The reserved band was the only space that existed
at every size, which is why the reservation and the arrow were one design rather than two.

**Seen on screen, that read as a line entering a box.** The arrow ended a few pixels above the locked
slot's labels, and the eye read something going *into* the chain — the opposite of what an exit arrow
says. Both of the developer's mockups stop it above the divider line entirely.

**So it now lives in the tuning column's slack alone, and is allowed to vanish.** *"I'm OK with the
arrow being the first element to go if the height is such that that is required."* It stops one gap
short of the divider row and starts one gap below the tuning panel's `getContentBottom()` — converted
out of that panel's own coordinate space, see below — and below a head plus an equal stem it is not
drawn at all — shorter than that it stops reading as an arrow and
becomes a stray chevron pointing at nothing. The minimum is derived from `arrowLength` rather than
authored as a second number, so the two cannot drift.

**The same gap at both ends is deliberate.** The arrow is one mark spanning one empty band; an
asymmetric pair of gaps reads as the arrow belonging to whichever end it sits nearer.

**What that costs, measured rather than estimated: there is no arrow at the composition height.** The
tuning column's units stop at y = 143 once the top row is tall enough to hold them, and the divider
sits at y = 139 at the 221px composition height — so the slack is negative there, let alone big
enough for two gaps and a stem. The generator has to be roughly **280px** tall before an arrow is
drawn. That follows directly from the decision above rather than contradicting it, but it means the
arrow is absent at the reference window size and not only at the minimum. It reappears there as soon
as the editor is scaled down, because the column's two fixed units shrink while the row division does
not — which is what the `OvertoneComponent_Downscaled` baseline photographs.

*Rejected: flooring the top a band's height above the strip*, which guaranteed a minimum length. With
no slack to spend that puts the arrowhead over the tuning unit's own bottom row — a guaranteed length
is not worth a guaranteed collision.

**The tuning panel reports its own slack.** `TuningPanelComponent::getContentBottom()` says where it
stops laying out. *Rejected: having this component scan the panel's children for the lowest bottom* —
that makes the parent a second owner of a layout the panel already decided, and it keeps answering
plausibly after the stacking order changes.

**The arrow's numbers are authored in `OvertoneConfig`, not borrowed from `EffectsStripConfig`.** They
are deliberately identical today — 1.5px of stroke, a 5px head with 4px of spread, the same accent —
so the exit reads as the same line leaving. Reaching into the strip's config for them would look like
reuse and would make either config un-retunable: the strip's numbers describe a flow *between* slots
and these describe a single exit.

### It polls the harmonic count and pushes it into the editor (2026-09-11)

**A `juce::Timer` at 15 Hz, not an APVTS listener, and the two reasons point the same way.** Nothing in `src/` subscribes to APVTS — the established idiom for "learn that a value changed" is a timer, as `DomainStateWatcher` and both measured views do.

**An APVTS listener fires from wherever `setValueNotifyingHost()` was called, which for a host automation lane is the audio thread.** That is the exact hazard the 2026-08-28 domain-state migration removed from the harmonic editor, and reintroducing it to move one integer would have been a poor trade.

**The parameter's atomic is resolved once at construction and the count is seeded before the timer starts**, so an editor opened over a truncated patch is not left unwashed for the first poll interval.

**The destructor stops the timer**, for the same reason both measured views' destructors do: a running timer calling into a destroyed object.

## Open questions / friction with Plugin-vision

- **This class fuses the lane and the generator.** It owns [`HarmonicEditor`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicEditor.md) (type-specific) alongside [`TuningPanelComponent`](docs/human-documentation/src/Generate/Overtone/TuningPanelComponent.md) and the output module — both of which §5 calls **shared lane components** that persist across a type switch. The developer's evaluation: `OvertoneComponent` **is the swappable content**, with lanes deferred to V1 and a dedicated lanes area expected in the future `Generate/` folder. So the lane-level responsibilities here are **transitional**. Whether the carried-over *parameters* end up owned by the lane (as §5 currently says) or by the generator (his lean, motivated by moving oscillators between lanes) is explicitly undecided until V1 planning.
- **[`PluginEditor`](docs/human-documentation/src/PluginEditor.md) owns exactly one, named `testGenerator`.** The eight-lane model has no representation yet.
- **No per-child weighting in `layoutRow()`.** The two flexible children split the remainder evenly because that is the only option. Both are now real, so the question has stopped being hypothetical: whether a 512-bar harmonic bank and a waveform trace actually want half the row each has not been judged, only inherited from the placeholder era.
- **The ⅗ split has not been judged against a populated lower row.** It was authored when the remainder was unused space, and it now decides how tall the chain strip is. The geometry is frozen by developer instruction — *"don't touch the vertical spacing at all, once I see an interface I'll judge"* — so this is a note for that judgement rather than a defect.

## Reference

- `OvertoneComponent(ConfigKeys::OvertoneType key, ParameterRegistry& registry, DomainStateRegistry& domainState, DomainStateWatcher& watcher)` — resolves its own [`OvertoneConfig`](docs/human-documentation/src/Generate/Overtone/OvertoneConfig.md), passes that config's `getPanelKey()` up to the base class, and constructs all four children. **One key, not two** (see below).
- `void paint(juce::Graphics&) override` — delegates to `PanelComponent::paint()` so the base draws its outline.
- `void paintOverChildren(juce::Graphics&) override` — draws the row divider, then the exit arrow: one stem and two head strokes, stroked rather than filled so it is the same kind of mark as the chain strip's own arrowheads. **Over** the children rather than under them, because the siblings both marks cross fill their own backgrounds. The divider goes first — it is the surface, the arrow is the mark on it.
- `juce::Rectangle<int> getRowDividerBounds() const` — one row, the full content width, on the row directly above the chain strip. Also the locked slot's visible top edge. Empty before layout and empty if the strip has not been built.
- `float scaleStep() const` *(private)* — `GlobalScaleManager::getInstance().getScale()`. Read in one place so the arrow's four authored numbers cannot end up measured in two different scales.
- `juce::Rectangle<int> getExitArrowBounds() const` — the arrow's full extent, arrowhead spread included, in this component's coordinates: the tuning column's slack less one `arrowGap` at each end. Public and separate from the painting so the geometry is assertable without rendering, the same split `slotBoundsIn()` makes. Empty before layout, empty if the strip has not built its locked slot, and **empty whenever the slack is shorter than a head plus an equal stem** — which callers must treat as a normal outcome rather than a failure.
- `void resized() override` — reserves `getContentTop()`, takes the top `(height / denominator) * numerator` — `⅗` as authored, divide-then-multiply so the integer truncation matches what the layout was eyeballed against — calls `layoutRow({ tuningPanel, harmonicEditor, waveformDisplay, outputSection }, top)`, gives the remainder whole to `effectsStrip`, then calls `PanelComponent::resized()` **last**. Adding a fifth child makes that ordering matter more, not less.
- `ParameterRegistry& registry` / `DomainStateRegistry& domainState` / `DomainStateWatcher& watcher` *(private)* — passed to the children that need them at construction; **nothing reads them afterwards**, including this class. Add a getter rather than making one public again. `domainState` and `watcher` reach three children now: the harmonic bank, the output module and the waveform display.
- `std::unique_ptr<HarmonicEditor> harmonicEditor` *(private)* — flexible on both axes.
- `std::unique_ptr<TuningPanelComponent> tuningPanel` *(private)* — fixed width, flexible height.
- `std::unique_ptr<WaveformDisplayComponent> waveformDisplay` *(private)* — the real computed-waveform block since 2026-08-28, flexible on both axes. See [its own doc](docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayComponent.md).
- `std::unique_ptr<OutputSectionComponent> outputSection` *(private)* — the real output module since 2026-08-27, fixed width. See [its own doc](docs/human-documentation/src/Graphics/Units/OutputSectionComponent.md).
- `std::unique_ptr<EffectsStripComponent> effectsStrip` *(private)* — the whole of the lower row since 2026-09-05, and the only child not laid out by `layoutRow()`. See [its own doc](docs/human-documentation/src/Generate/Overtone/Units/EffectsStripComponent.md).
- `JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR`.

## Source files

**Documents this file:**
- [`src/Generate/Overtone/OvertoneComponent.h`](src/Generate/Overtone/OvertoneComponent.h)
- [`src/Generate/Overtone/OvertoneComponent.cpp`](src/Generate/Overtone/OvertoneComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Generate/Overtone/Units/HarmonicEditor.h`](src/Generate/Overtone/Units/HarmonicEditor.h)
- [`src/Generate/Overtone/Units/HarmonicEditor.cpp`](src/Generate/Overtone/Units/HarmonicEditor.cpp)
- [`src/Graphics/Components/General/PanelComponent.h`](src/Graphics/Components/General/PanelComponent.h)
- [`src/Graphics/Components/General/PanelComponent.cpp`](src/Graphics/Components/General/PanelComponent.cpp)
- [`src/PluginEditor.h`](src/PluginEditor.h)
- [`src/PluginEditor.cpp`](src/PluginEditor.cpp)
- [`src/Graphics/Units/TuningComponent.h`](src/Graphics/Units/TuningComponent.h)
- [`src/Graphics/Units/TuningComponent.cpp`](src/Graphics/Units/TuningComponent.cpp)
- [`src/Generate/Overtone/TuningPanelComponent.h`](src/Generate/Overtone/TuningPanelComponent.h)
- [`src/Generate/Overtone/TuningPanelComponent.cpp`](src/Generate/Overtone/TuningPanelComponent.cpp)

## Keyboard navigation (2026-10-04)

- A navigation level: a bordered section the keyboard steps into with Page Down, its groups flattened into it.
- The level carries a Title Case title, which a screen reader announces as the group's name.

- 2026-11-09: the developer removed the editor-wide downscale because shrunk controls were too small to use and the ladder cost more than a smaller window is worth, so 1300×720 is now the default and minimum size; rejected: keeping the 0.5–1.0 ladder.
