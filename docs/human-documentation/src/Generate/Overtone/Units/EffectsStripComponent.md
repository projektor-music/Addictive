# EffectsStripComponent

## Related docs
- Module doc: [`docs/human-documentation/src/Generate/Overtone/_module.md`](docs/human-documentation/src/Generate/Overtone/_module.md).
- The slot it holds: [`docs/human-documentation/src/Generate/Overtone/Units/HarmonicGlobalsComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicGlobalsComponent.md).
- The engine the chain drives: [`docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md`](docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md) — "The harmonic chain arrives as a shared cook plus a per-voice tail".
- The base it derives: [`docs/human-documentation/src/Graphics/Components/BaseComponent.md`](docs/human-documentation/src/Graphics/Components/BaseComponent.md).
- [`docs/plugin-vision.md`](docs/plugin-vision.md) §22.8 "OvertoneGenerator — detailed design + per-oscillator harmonic-effects chain".

## Role
The generator's lower bar: six slots laid right to left, with the signal flow drawn through the gaps between them and turning up at the left end into the tuning panel and harmonic editor.

## Design reasoning

**Six is the frame, not the library.** Only one or two harmonic effects will ship, but a bar that changes shape once its contents grow is a layout re-decided *after* it has already been judged — so all six slots exist from the start and five of them are empty. *Rejected:* a demo-sized 1+1 frame, on exactly that ground.

**Right to left, so slot 5 is first in signal order and slot 0 is last.** This is the arrangement a reader is most likely to reverse, and it is not arbitrary: it follows from where the locked slot has to sit. Two of that slot's controls are per-note, so they are applied after everything the inserts do, and a locked slot drawn *first* would make the picture claim a phase remap could reshape already-randomized phases. The direction of the whole bar follows from that one constraint.

**The slot width is derived, not authored, and the config declines to state one.** Only `leftGutter` and `gutterWidth` are authored; the strip divides whatever is left six ways. Authoring a width instead gives you either a ragged right edge whenever the bar is not exactly the width the number assumed, or two owners for one number — and being the single owner of that arithmetic is the strip's job. It is also why `HarmonicGlobalsConfig` declares no fixed size: a slot that claimed its own width would fight the strip, and whichever ran last would win.

**Edges are derived cumulatively rather than by repeated subtraction, and the two properties that forces are worth stating together.** `(usable * i) / 6` for each edge means the six slots **tile the content exactly** — the leftmost starts at the left gutter, the rightmost lands on the content's right edge, at every width. What that costs is exact equality between them: six slots out of a width not divisible by six cannot both tile and match, so widths differ by at most **one pixel**. The alternative — computing one slot width and subtracting it six times — makes them all equal and puts the entire rounding shortfall on the last slot, which is the ragged edge this exists to avoid. The layout suite sweeps every width from the strip's minimum to 1400 rather than sampling one, because a tiling bug that only bites where the width divides unevenly is invisible at any convenient number.

**The flow is drawn only in the gutters, and it is two paths rather than one.** The plan called for one continuous stroked path, and the reason behind that survives: the up-turn is part of the same gesture rather than a special-cased second glyph type. Two things changed in the building. First, a path carries no colour, and a gutter has to be **dimmed when the slot feeding it is empty** — so the run is split by colour into an active path and an inactive one. They are collinear and meet at slot edges, so what is drawn still reads as one gesture. Second, the run exists only *between* slots: everything it would cross is covered by a slot's own painting, so drawing it there would be drawing invisible geometry — and under an empty slot, which is only an outline, it would put a line straight through the placeholder's middle.

**A gutter carries the output of the slot to its right.** The signal runs right to left, so gutter *g* — between slots *g* and *g+1* — is where slot *g+1*'s output travels. Its colour is decided by *that* slot's occupancy, which is what makes an empty slot read as an unbroken dim run passing straight through it. The up-turn leaves slot 0, the locked slot, which is never empty, so it is always drawn active.

**One arrowhead per gutter, not at a fixed spacing along the run.** A fixed spacing puts most of them under a slot, where they are covered — the gutter is the only place any of this is visible. Each arrowhead is two strokes rather than a filled triangle, so it belongs to the same stroked path as the run it sits on and cannot end up a different colour from it.

**The empty slots are painted, not built.** Five placeholder components would be five objects for the insert work to delete before it could add real ones; painting an outline and a plus leaves nothing behind. It also keeps the strip's child list honest — it has exactly one child, the locked slot, and a test asserts that. The plus is two drawn lines rather than a font glyph, so the mark does not depend on a typeface centring its plus in its advance width, which at 12 px is visibly wrong when it is not.

**It derives `BaseComponent`, not `PanelComponent`, and draws no background or outline.** It sits inside the generator's own panel and holds six slots that each draw their own border; a seventh border around them would be a box inside a box around boxes.

**Everything it exposes is bounds.** `getSlotBounds()` is the whole outward surface, plus `getFlowBounds()` for the one claim slot bounds cannot carry — that the up-turn actually turns up. The strip does not know what an insert *is*, and keeping that boundary is what lets the insert work be about inserts rather than about the bar.

## Open questions / friction with Plugin-vision

- **The signal has no visible entry point at the right.** The authored arithmetic reserves a gutter on the *left* only, so the rightmost slot's right edge is the content's own edge and the flow's rightmost point is the last gutter, between slots 4 and 5. It reads fine, but "signal enters here" is stated by the arrow direction rather than shown. A right gutter would fix it and would change the slot width, so it is a geometry decision rather than a drawing one.
- **The three-strand variant is the documented next thing to try.** One strand per target — volume, phase, ratio — lit where an insert touches it. Offered during the design session and declined on visual-noise grounds at a 22 px gutter, *before* anything was on screen. Nothing here forecloses it: it is a change to `rebuildFlowPaths()` and two more colour keys.
- **`isSlotOccupied()` answers "is it the locked slot" today**, because no insert exists yet. It decides two things at once — whether a slot is painted as a placeholder, and whether the gutter carrying its output is dimmed — which is why both read it from one place rather than each deciding for itself.
- **Seven feel values are authored and untuned**: `leftGutter` 24, `gutterWidth` 22, stroke 1.5, corner radius 6, arrow 5 × 4, placeholder plus 12. The two gutters came from the design session; the rest were picked to fit a 22 px gutter and are meant to be retuned once the bar is judged in place.
- **At half the generator's width the locked slot's labels clip** to "PH / RA / CO". That is the derived division working correctly at a width the plugin should never reach, and the narrow screenshot baseline exists to keep it visible rather than to bless it.

## Reference

- `static constexpr int slotCount = 6` — how many slots the bar draws, locked slot included. A constant rather than a config field, because the count is frozen by design and making it configurable invites the later re-decision the fixed frame exists to prevent.
- `static constexpr int lockedSlotIndex = 0` — leftmost, and therefore last in signal order.
- `EffectsStripComponent(ConfigKeys::EffectsStripType key, ParameterRegistry& registry)` — resolves `key`'s config and builds the locked slot. The other five are painted. Throws if `key` was never registered.
- `void paint(juce::Graphics&)` — the placeholders, then the inactive flow, then the active flow. The two do not overlap, so the order is not load-bearing today; it is the order that stays correct if the stroke widens.
- `void resized()` — positions the locked slot and rebuilds both paths. Rebuilt here rather than in `paint()`, so a repaint costs a stroke and not a rebuild.
- `juce::Rectangle<int> getSlotBounds(int index) const` — slot `index`'s rectangle, 0 (leftmost, locked) to 5 (rightmost, first in signal order). The strip's whole outward surface.
- `juce::Rectangle<int> getFlowBounds() const` — the rectangle the drawn flow occupies. Its top is the strip's top edge, because the flow leaves upward; its right is the last gutter, where the signal enters.
- `static juce::Rectangle<int> slotBoundsIn(juce::Rectangle<int> content, int index, int leftGutter, int gutterWidth)` — the division, pure and static so it can be checked as arithmetic across every width rather than sampled at one. Tiles `content` exactly; widths differ by at most one pixel and never accumulate. Never returns a negative width, because a layout pass runs before the first real `setBounds()`.
- `bool isSlotOccupied(int index) const` *(private)* — whether a slot acts on the signal. Decides both the placeholder painting and the gutter dimming.
- `void rebuildFlowPaths()` *(private)* / `void addArrowhead(juce::Path&, juce::Point<float>, bool pointingUp) const` *(private)* / `void paintPlaceholder(juce::Graphics&, juce::Rectangle<int>) const` *(private)*.
- `juce::Path activeFlow` / `inactiveFlow` *(private)* — the flow split by colour rather than by geometry.

**Config** — `EffectsStripConfig`, in `src/Generate/Overtone/Units/EffectsStripConfig.h`: `lockedSlotKey`, `leftGutter`, `gutterWidth`, `pathThickness`, `pathCornerRadius`, `arrowLength`, `arrowWidth`, `pathKey`, `pathInactiveKey`, `placeholderOutlineKey`, `placeholderIconKey`, `placeholderIconSize`, `paddingKey`. No slot width and no panel key, both deliberately.

## Source files

**Documents this file:**
- [`src/Generate/Overtone/Units/EffectsStripComponent.h`](src/Generate/Overtone/Units/EffectsStripComponent.h)
- [`src/Generate/Overtone/Units/EffectsStripComponent.cpp`](src/Generate/Overtone/Units/EffectsStripComponent.cpp)
- [`src/Generate/Overtone/Units/EffectsStripConfig.h`](src/Generate/Overtone/Units/EffectsStripConfig.h)

**Related — source for files this doc refers to:**
- [`src/Generate/Overtone/Units/HarmonicGlobalsComponent.h`](src/Generate/Overtone/Units/HarmonicGlobalsComponent.h)
- [`src/Graphics/Components/BaseComponent.h`](src/Graphics/Components/BaseComponent.h)
- [`src/Tests/UnitTests/EffectsStripLayoutTests.cpp`](src/Tests/UnitTests/EffectsStripLayoutTests.cpp)
