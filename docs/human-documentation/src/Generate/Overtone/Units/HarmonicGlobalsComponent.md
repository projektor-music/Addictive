# HarmonicGlobalsComponent

## Related docs
- Module doc: [`docs/human-documentation/src/Generate/Overtone/_module.md`](docs/human-documentation/src/Generate/Overtone/_module.md).
- The engine half of the same feature: [`docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md`](docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md) — "The harmonic chain arrives as a shared cook plus a per-voice tail".
- The class this one is shaped after: [`docs/human-documentation/src/Graphics/Units/OutputSectionComponent.md`](docs/human-documentation/src/Graphics/Units/OutputSectionComponent.md).
- The parameters it is a view over: [`docs/human-documentation/src/Core/Parameters/ParameterConfigs.md`](docs/human-documentation/src/Core/Parameters/ParameterConfigs.md).
- The panel base it derives: [`docs/human-documentation/src/Graphics/Components/General/PanelComponent.md`](docs/human-documentation/src/Graphics/Components/General/PanelComponent.md).
- [`docs/plugin-vision.md`](docs/plugin-vision.md) §22.8 "OvertoneGenerator — detailed design + per-oscillator harmonic-effects chain".

## Role
The harmonic chain's locked slot: three drag-to-edit fields for the controls that apply to every harmonic at once — phase, phase randomization, and how many harmonics survive the chain.

## Design reasoning

**It is the leftmost slot and therefore the LAST stage in signal order.** That is not the obvious arrangement and it was chosen against the obvious one. Two of the controls the slot was designed around are **per-note** rather than shared — randomization, and the deferred progressive phase offset — so they are unavoidably applied after everything the inserts do. Drawn first, the picture would claim a phase remap could reshape already-randomized phases, which it cannot, and the diagram would be lying about the one thing it exists to explain. *Accepted cost:* harmonic count truncates after the inserts, so a curve drawn over the harmonic axis spans the full axis even when few partials survive it.

**"Locked" is what the missing buttons say.** Every other slot in the strip carries a close button and a pop-out button; this one carries neither, because there is nothing to remove and nothing on its face needs more room than the face gives. The panel is otherwise styled exactly like its neighbours will be — it is deliberately *not* tinted differently, since being locked is already legible from the header.

**Three controls, not four.** A progressive per-note phase offset was cut during the design session, specifically so the developer could see whether the face gets cluttered before anything is added to it. Three columns at roughly 55 px are materially less cramped than four at 42, which is itself evidence for that instinct. **Do not add a fourth without asking** — the control is deferred, not forgotten.

**It owns no state, and that is the difference between this and the output module.** All three values are APVTS parameters and each field binds straight to one, so the slot never has to be told a parameter changed and reflects a preset load or a host automation lane with no refresh path of its own. The output module's two toggles are *domain state*, which has no push notification, so it has to poll a version counter through a watcher. Same-looking modules, opposite mechanisms — because the tier the values live in differs, not because the components do.

**Fixed on neither axis, which is a contract the strip depends on.** A slot's size is derived by the chain strip dividing what is left of the bar after its gutters. A slot declaring its own width would put two owners on one number and leave whichever ran last to win, so both the `PanelConfig` and `HarmonicGlobalsConfig` deliberately decline to state one — and a unit test asserts that, because nothing else would notice a fixed width being added later.

**Its config is co-located rather than shared.** `HarmonicGlobalsConfig` sits beside the component in `Generate/Overtone/Units/`, under the rule for a config whose component is specific to one generator: only the Overtone chain can hold a locked slot. `OutputSectionConfig` moved the *other* way in 2026-09-03 for the mirror-image reason — its module stopped being generator-specific — so the two configs live in different folders on purpose rather than by accident.

**Column edges are derived from the content width, not removed three times.** `(width * index) / 3` for each edge, rather than `removeFromLeft(width / 3)` three times: integer division would otherwise strand a pixel at the right and make the last column narrower than the first by one. The gap between neighbours is taken from the **inside** of their shared edges, so the three columns still tile the content exactly and the slot's outer edges stay flush with its own border. That is the same shape `TuningComponent`'s row arithmetic uses, and for the same reason.

**Each column's pair is one vertically centred group.** Both rows are authored in pixels — type does not scale with a ratio, since a label and a readout need the height their font needs — so the slot's slack is a known gap above and below rather than something the value row silently absorbs when the slot is taller than its minimum. The two heights together imply the slot's minimum comfortable height, which since 2026-09-07 is just `labelHeight + valueHeight` — there is no header, no reserved band and no padding left to add.

**Labels are abbreviated on purpose.** "Random" rather than "Randomize", "Count" rather than "Harmonics". `drawText` clips with an ellipsis rather than shrinking, so a label that does not fit is a label that silently loses its end — the same failure that cost the cent field its unit in 2026-08-24, which is why one of this component's two screenshot baselines poses every field at its widest string.

**One widget key styles the phase and randomization fields, and one styles all three labels.** They differ only in which parameter each is handed, which is per-instance content rather than style — the same argument that gives the output module's mute and invert toggles one shared key. The count field is the documented exception below.

### The header goes, and a reserved band replaces it (2026-09-06)

This file previously recorded the header as a deliberate choice — *"locked means exactly that: it
carries a header with its name and no close or pop-out button"*. That is reversed, and the reasoning
is worth keeping rather than deleting, because it says what the reversal cost.

**The header carried a name and nothing else.** No close button, no pop-out — there is nothing to
remove and nothing on the face needs more room than the face gives. Removing it does two things at
once: it frees an 18px band, and it lets the slot read as part of the tuning column above rather than
as a sixth box in a row of six.

**The name is not relocated, and that is the decision inside the decision.** The three column labels
already say what the slot does, and the freed band is wanted for the generator's exit arrow — so
putting a title back into it would spend exactly the space that removing the header existed to free.
*Rejected: a title above the columns, and a title on the left.*

**The band is reserved explicitly rather than left as slack**, and that is not a stylistic
preference. `layoutColumn()` centres each label-and-value pair in whatever height its column has, so
without a reservation the columns drift up into the free space at every height and the arrow would be
drawn over the labels at some sizes and not others. The reservation is taken *before* the columns are
placed. Taking it afterwards centres them across it, which is the mistake that looks correct at the
real slot height: centred columns already leave a 22px gap against an 18px band, so "no child is
inside the band" passes against the bug. The assertion that catches it is that the **top gap exceeds
the bottom gap by the band**.

**It is called `flowBandHeight`, not `headerHeight`.** The band happens to be the height the header
was. Naming it after the thing it replaced would invite someone to put a title back in it.

### The band goes too, and so does the padding (2026-09-07)

The band above lasted one day. The developer looked at the built result and found the arrow reading as
a line *entering* a box rather than a signal leaving one, and the slot's spacing fighting the tuning
column above it. Both were settled against two annotated mockups. The reasoning above is kept rather
than deleted, because it says what the reversal cost — and because if a future design puts the arrow
back inside the slot, the band is what has to come back.

**The band was reserved for exactly one thing, and that thing moved.** The arrow needed a corridor
that existed at every window height. It now lives entirely in the tuning column's slack above the
divider line, so a reservation whose recorded reason is no longer true is worse than none: the next
reader trusts it. *Chapter 2's reasoning was right about the mechanism — the columns are centred in
whatever is left, so anything the arrow needs has to be reserved before they are placed — and wrong
only in assuming the arrow would go there.*

**Removing it is also what re-centres the columns.** With an 18px band and no padding the group sat
9px below centre in a 76px slot, which is the asymmetry the developer chose against. The unit case is
the exact inverse of the one it replaces: that case asserted the top gap *exceeded* the bottom gap by
the band; this one asserts the two are equal within a pixel of rounding.

**The slot's own 5px padding goes with it:** it *"fills up the square it is deposited in"*. Three of
the strip's four insets already stopped applying to this slot when it escaped to the border box, so
leaving the slot's own inset would put the same gap back one level down — and its outline would sit
inside the box the tuning column's units draw theirs *on*.

`HarmonicGlobalsComponent_Padding` had no references left afterwards and was deleted with its key,
per the rule that a config entry goes when its last reference does. **`getPaddingKey()` itself
stays**, answering `std::nullopt`: without the override the slot would silently inherit the shared
panel padding, which is a different number owned by a different config.

**The visible top edge is not the slot's own.** The strip positions it one row above its own bounds so
that outline row is clipped away, leaving
[`OvertoneComponent`](docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md)'s row
divider as the slot's top edge — see
[`EffectsStripComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/EffectsStripComponent.md)
for why, and for what it costs.

That edge was originally attributed to the *tuning panel*, which draws no outline at all — its
outline colour is `Transparent` — so the slot had no visible top edge from the day the trick shipped
until 2026-09-07. The divider became one rule with one owner in response.

**The slot's on-screen width is not its declared width below full scale (2026-09-07).** It declares
the tuning column's 200 and the strip hands it a footprint of `round(200 × step) + 1`, placed with
`BaseComponent::FootprintFit::exact` — so its logical bounds stay larger and a transform does the
shrinking, exactly as the tuning column above it does. Anything comparing this slot's size against
the strip's `getSlotBounds(0)` has to read `getBoundsInParent()`, not `getBounds()`.

### The width becomes fixed, reversing half a contract (2026-09-06)

This file also recorded that the slot is *"fixed on neither axis, and that is a contract the strip
depends on"* — a slot declaring its own width would put two owners on one number. Half of that is
now reversed and half still stands.

**The width is fixed at 200, because it has a job the strip's division cannot do:** lining up with
the tuning column directly above it. 200 is not a new number — `TuningPanel` already declared it — and
the agreement *is* the requirement, which is why the test asserts against that panel's width rather
than against the literal.

**One owner is still the rule; the owner moved.** The number lives on this slot's own `PanelConfig`,
and `EffectsStripComponent::getSlotBounds()` reads it back through the `getFixedWidth()` every panel
already forwards. So there is still exactly one place it is written.

**The height is still the strip's**, unchanged: the bar is one row and every slot in it fills that
row's height.

**The count field has its own widget key (2026-09-22).** The three fields shared one style key on the
reasoning that they differ only in which parameter each is handed — true until the count's 1..512
range needed a skewed drag that phase and randomization must not have, since both are already
comfortable at a linear 0.005 per pixel. Splitting the key rather than skewing all three is what keeps
the other two feeling exactly as they did.

## Open questions / friction with Plugin-vision

- **The header's decorative bars were not chosen for this size.** `HeaderComponent` fills whatever a header's title does not use with its house bar pattern. On a full panel that is a thin strip beside a long name; on a 175 px slot it is most of the header. It is the plugin's own style applied consistently, and it has not yet been judged at slot scale — flagged for the visual pass rather than pre-emptively special-cased, since suppressing it would mean adding an option to a component every panel shares.
- **The header reads "Global" in title case**, matching the plugin's only two other headers (`"Overtone Generator"`, `"Modulation"`) rather than the all-caps its own field labels use. One string in `ConfigFactory` if that is the wrong call.
- **Four feel values are authored and untuned**: `labelHeight` 14, `valueHeight` 18, `columnGap` 4, and the fields' font size 12. They were picked to fit a 76 px slot that still had an 18 px header, and have survived both the header and the reserved band being removed — so there is now 44 px of slack rather than the ~12 px they were sized against. Meant to be retuned once the strip is on screen.
- **Whether the slot needs a hover or selected rendering at all** is undecided. It resolves both colour roles because `PanelConfig` requires them, and neither is reachable today: the slot is not selectable and nothing hovers it as a whole.

## Reference

- `HarmonicGlobalsComponent(ConfigKeys::HarmonicGlobalsType key, ParameterRegistry& registry)` — resolves `key`'s config, passes its panel key up to `PanelComponent`, and builds three label-over-field columns bound to the three locked-slot parameters. Every parameter lookup is dereferenced immediately, so an unregistered ID fails here rather than drawing a slot wired to nothing. Throws if `key` was never registered.
- `void resized()` — lays the three columns out inside `getContentBounds()`, clamped to `getContentTop()`, then chains `PanelComponent::resized()` **last**. The clamp is now **defensive**: `getContentTop()` returns 0 for a headerless panel whatever its padding says, so it is a no-op today and exists to catch a header coming back, which would otherwise swallow the top row silently.
- `std::optional<ConfigKeys::EdgeType> getPaddingKey() const` — the slot's own padding, overriding the `PanelConfig`'s. Currently `std::nullopt`, so the content band *is* the border box. The override stays rather than being deleted with the key: without it the slot would inherit the shared panel padding.
- `juce::Rectangle<int> columnAt(juce::Rectangle<int> content, int index) const` *(private)* — column 0, 1 or 2, with half the gap removed from each shared edge. Edges derived from the content width so no pixel is stranded.
- `void layoutColumn(juce::Rectangle<int>, TextLabelStaticComponent&, TextLabelDraggableComponent&)` *(private)* — places one label-over-value pair as a vertically centred group.
- `const HarmonicGlobalsConfig& config` / `ParameterRegistry& registry` *(private)* — the registry is held so it outlives the fields built from it, and is unread after construction.
- Six children *(private)*: `phaseLabel` / `randomizeLabel` / `countLabel` and `phaseField` / `randomizeField` / `countField`.

**Config** — `HarmonicGlobalsConfig`, in `src/Generate/Overtone/Units/HarmonicGlobalsConfig.h`: `panelKey`, `valueKey`, `descriptorKey`, `labelHeight`, `valueHeight`, `columnGap`, `paddingKey` (defaulted to `std::nullopt`, and that is what the shipping slot passes). The fixed **width** lives on the `PanelConfig` `panelKey` resolves, not here; there is no fixed height.

## Source files

**Documents this file:**
- [`src/Generate/Overtone/Units/HarmonicGlobalsComponent.h`](src/Generate/Overtone/Units/HarmonicGlobalsComponent.h)
- [`src/Generate/Overtone/Units/HarmonicGlobalsComponent.cpp`](src/Generate/Overtone/Units/HarmonicGlobalsComponent.cpp)
- [`src/Generate/Overtone/Units/HarmonicGlobalsConfig.h`](src/Generate/Overtone/Units/HarmonicGlobalsConfig.h)

**Related — source for files this doc refers to:**
- [`src/Graphics/Components/General/PanelComponent.h`](src/Graphics/Components/General/PanelComponent.h)
- [`src/Graphics/Units/OutputSectionComponent.h`](src/Graphics/Units/OutputSectionComponent.h)
- [`src/Core/Parameters/ParameterConfigs.h`](src/Core/Parameters/ParameterConfigs.h)

## Keyboard navigation (2026-10-04)

- A navigation level: a bordered section the keyboard steps into with Page Down, its groups flattened into it.
- The level carries a Title Case title, which a screen reader announces as the group's name.
