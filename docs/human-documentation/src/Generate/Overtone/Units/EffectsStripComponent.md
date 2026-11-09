# EffectsStripComponent

## Related docs
- Module doc: [`docs/human-documentation/src/Generate/Overtone/_module.md`](docs/human-documentation/src/Generate/Overtone/_module.md).
- The slot it holds: [`docs/human-documentation/src/Generate/Overtone/Units/HarmonicGlobalsComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicGlobalsComponent.md).
- The engine the chain drives: [`docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md`](docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md) — "The harmonic chain arrives as a shared cook plus a per-voice tail".
- The base it derives: [`docs/human-documentation/src/Graphics/Components/BaseComponent.md`](docs/human-documentation/src/Graphics/Components/BaseComponent.md).
- [`docs/plugin-vision.md`](docs/plugin-vision.md) §22.8 "OvertoneGenerator — detailed design + per-oscillator harmonic-effects chain".

## Role
The generator's lower bar: six slots laid right to left, with the signal flow drawn through the gaps between them. The up-turn at the left end into the tuning panel left this component on 2026-09-06 — [`OvertoneComponent`](docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md) draws it now.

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

### The bar takes real slots, and learns to reorder them (2026-09-05)

**The five painted placeholders became five `InsertSlotComponent`s**, and the strip's own placeholder
painter and its two placeholder colour keys were deleted rather than left unused — a config key
nothing reaches is exactly the dead-key shape the 2026-09-04 findings flagged.

**A slot is a face onto a BLOCK, and the order list decides where it is drawn.** So the five are
built once, one per block, and never rebuilt: a reorder moves them across the bar. That is the
visible form of the same split that makes reordering automation-safe — a block keeps its parameters
*and* its face, and only where it sits changes. *Rejected: binding a slot to a POSITION and rebuilding
on every reorder*, which would have thrown away and recreated live controls on every drag, and would
have made a face's identity the thing that moves rather than the thing that stays.

**Screen slot and chain position are mirrored, and the conversion has a named function each way.**
Position 0 is first in signal order and therefore rightmost; slot 0 is leftmost and is the locked
slot, so a block at position `p` is drawn at slot `slotCount - 1 - p`. Writing that as the identity
reverses the entire chain with nothing on screen to say so, which is why it is stated twice —
`slotIndexForBlock()` and `positionForSlotIndex()` — and asserted with literals rather than through
either function.

**The drag starts on a HEADER and nowhere else.** The face below it is full of controls that own
their own drags, and the header is the one part of a slot with nothing else to do. The strip listens
on each slot *and its children* (`addMouseListener(this, true)`), then accepts only events whose
original component is the header itself — so a press on the remove button is not a grab. An empty
slot has no header at all, which is what makes it ungrabbable rather than merely awkward to grab.

**The drop target is the slot under the POINTER, not under the dragged face's centre.** The face-centre
version was written first and is what the plan describes; it has to reconstruct that centre from a
grab offset and a slot width, and the two round in opposite directions — which put a drop made exactly
on a slot's centre one position out. The pointer needs no reconstruction, and "the slot I am pointing
at" is the easier rule to predict. A pointer in a gutter targets the slot to its left, which is the
slot that gutter carries the output of.

**The shuffle preview is the same rotation the drop performs**, computed by lifting the dragged block
out of the order and re-inserting it at the preview position. Anything else would let the preview
disagree with the result.

**Released outside the bar cancels**, tested against the strip's own bounds rather than its content
band — a release a pixel above a slot is not an abandonment.

**The strip watches the order and the occupants.** Both change from outside it: a preset load rewrites
either, and a slot's own "move left" rewrites the order without the strip being told.

### Where the drag is *not* covered

**A mid-drag screenshot is not takeable, and this is a statement rather than a gap.** The drag lives in
mouse state, and the screenshot harness renders one idle component with no pointer — there is nothing
to pose. What a headless test can hold is the arithmetic and the outcome, and it does: the landing
position, the untouched parameter snapshot, the cancelled drag, and the end-of-chain no-ops. What
stays unchecked is how it FEELS — whether the shuffle reads as the slots making room, and whether the
face stays under the grabbed point.

### The division stops being six equal slots (2026-09-06)

`slotBoundsIn()` divided the content six equal ways after a left gutter. It now gives slot 0 a fixed
width off the left and tiles the remainder five ways.

**Why the locked width is a parameter rather than read inside.** The function is a pure static
precisely so the division can be swept across every width rather than sampled at whatever width a
component happened to be given — the ragged edge that motivated the cumulative arithmetic appeared at
width 141, which no hand-picked width would have hit. Reading a config inside would end that.

**The tiling argument is unchanged and now applies to five rather than six.** Each edge is derived
from the whole remainder, not by subtracting a rounded-down width repeatedly. Repeated subtraction
still *tiles* — the last slot absorbs the shortfall — so the case that catches it is the one asserting
the five differ by at most one pixel, and it fails at width 117.

**Slot 0 is excluded from that equality claim on purpose.** It is a fixed width and has no business
matching the others; including it would make a correct implementation fail.

**`leftGutter` is removed rather than set to zero.** Its only purpose was holding the flow's up-turn,
and the arrow left the strip entirely — a config field reserving space for something no longer drawn
here is worse than no field, because the next reader will preserve it.

### Slot 0 leaves the content band, and loses a row on purpose (2026-09-07)

Seen on screen, the locked slot's spacing fought the tuning column above it. It carried the strip's
2px padding on every side, so its outline sat 2px inside the box it occupied while the tuning
column's units draw theirs *on* the panel outline. Two boxes meant to read as one column were inset
differently, and the developer's *"one pixel too far to the right"* was that padding.

**Three of slot 0's four sides now come off the strip's *border* box, not its content box.** The
strip keeps its padding for the five insert slots; the locked slot ignores it on left, top and
bottom. That does all the alignment work at once, and the right edge is the part worth stating
because it is not obvious: with the left edge moved out by the padding and the width unchanged, the
right edge lands on the strip's own x plus the locked width — and the strip's x *is* the generator's
content x, the same origin the tuning panel starts from. The two right outlines coincide with **no
second number authored anywhere.**

**The fourth side is a deliberate one-pixel overflow, and it is the whole trick.** The top outline
must not be drawn at all: the divider row already carries a line, and a second line directly beneath
it reads as one thick rule rather than one edge. `PanelComponent::paint()` draws all four edges with
one `drawRect()` and has no way to omit one. So the slot is positioned **one row above** the strip's
border box and JUCE clips it away — `Component::paintComponentAndChildren()` wraps each child in
`g.reduceClipRegion(child.getBounds())`, so the slot's top outline row falls outside its parent and
is never rasterised, while everything from the next row down draws normally.

*This was the developer's own idea and it beat both alternatives.* **Rejected: a per-edge outline
field on `PanelConfig`** — it works and would be reusable, but it changes a config shared by every
panel in the plugin to serve one slot. **Rejected: bridging the row division**, giving the strip a
rectangle overlapping the top row so the slot could draw its own outline on the divider row — that
costs the generator's single-owner rule, *"the lower row is given whatever the upper one did not
take"*, and makes `slotBoundsIn()` return a different height for slot 0 than for the rest.

**What the trick costs, stated so nobody removes it as dead code.** The slot's `getY()` is one less
than anything visible, so its height is one greater than its visible height, and any future code
measuring the slot from its own bounds is off by one at the top. And the visible top line is not this
slot's — it is [`OvertoneComponent`](docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md)'s
row divider. If that rule ever stops being drawn on the row directly above the strip, the locked slot
loses its top edge with nothing to report it.

**That line was originally claimed to be the tuning panel's, and it was not — the slot had no top
edge at all for a day (2026-09-07).** The premise this trick shipped on was *"the divider line the
tuning panel already draws becomes the slot's visible top edge"*, and nobody checked it against the
colour registration: `TuningPanel_OutlineMain` resolves to `ColorManager::Transparent`, and
`PanelComponent::paint()` skips its `drawRect()` entirely for a transparent outline. The harmonic
editor beside it derives `BaseComponent`, not `PanelComponent`, and draws no rectangle either. So the
line existed across the right two-thirds of the generator and was missing at exactly the one place it
was load-bearing. The fix moved ownership: one rule, drawn by the generator across its full content
width. The lesson generalised — *a panel's type does not tell you whether it draws an outline; its
colour key does* — is in `docs/lessons.md`.

**The locked slot's width follows the editor-wide step, and did not until 2026-09-07.** That width's
one job is agreeing with the tuning column above it, and that column goes through `layoutRow()`, which
scales it — while this strip placed the slot itself with a plain `setBounds()` and so opted it out of
the downscale silently. Correct at the reference size, a 200px slot under a 100px column at the
ladder's floor, and an exit arrow centred on the wrong one and drawn over the harmonic editor. The
step is applied in `getSlotBounds()`, where the width is *read*, rather than inside `slotBoundsIn()` —
that function stays a pure static about arithmetic so the division can go on being swept across every
width rather than sampled. The slot is then placed through
`BaseComponent::applyScaledFootprint()`, which is the single application point of the step.

**`sharedOutlineColumn`: one extra column, unscaled, added after the division.** The developer judged
the slot as reading one pixel short against the tuning column even though the arithmetic already put
both right outlines on the same column — so the slot draws one column wider than the width it is
given. Two things about it are load-bearing and neither is obvious:

- **It is added to slot 0's rectangle *after* `slotBoundsIn()` returns, not to the width handed in.**
  That function uses the locked width to place the five insert slots too, so passing it in pushed all
  five right and left the gutter after the locked slot at the 24px this column exists to take to 23.
- **It does not scale, and that forced an opt-out on the shared footprint rule.**
  `applyScaledFootprint()` normally resolves a fixed axis to its authored constant rather than
  dividing the footprint out, on the grounds that the two are the same number — true only while the
  footprint is `round(fixed * step)`, which this one deliberately is not. Under the default the extra
  column vanished at every step below 1.0 while `getSlotBounds()` went on claiming it. The slot is
  placed with `FootprintFit::exact` instead. *Rejected: letting the column exist only at step 1.0* —
  the correction the developer judged by eye would be absent everywhere but the reference window.
  *Rejected: authoring 201 on `HarmonicGlobalsPanel`* — that width is the number that has to AGREE
  with the tuning column's 200, and several cases assert the agreement directly. The price paid is
  that below full scale the slot lays its three columns out across one extra logical pixel.

**The overhang is derived, never authored.** `lockedSlotOverhang()` reads it off the strip's own two
box bands, which matters twice over: it is exactly the padding the insert slots keep, so the two
cannot disagree, and `LayoutParticipant`'s bands are already scaled by the editor-wide step — an
authored number would be a raw one and would drift at any scale but 1.0.

**The gutter after the locked slot is now 2px wider than the others**, and that is intended rather
than tolerated. Slot 1 is still derived from the content band exactly as before, so moving slot 0's
right edge left widens the gap without touching the five insert slots' widths at all. It matches the
mockups, where that gutter measures 23px against the insert slots' 22.

**The case asserting the overflow cannot be written the obvious way.** `getSlotBounds(0).getY() ==
getBorderBounds().getY() - clippedOutlineRow` derives both sides from the same constant, so neutering
the constant leaves it passing — verified, not assumed. What is asserted instead is that the slot's
top is above the parent's own origin, which is the claim that makes the clip happen: JUCE clips
against a parent's **local bounds**, not against a border box. That also quietly pins the strip to
having no margin.

### The up-turn leaves, and the reason is ownership rather than geometry (2026-09-06)

The strip drew the flow's up-turn: out of the locked slot, into the left gutter, and up towards the
tuning panel. It no longer does.

**The arrow is static.** It never dims, it never changes with occupancy, and nothing in the chain can
alter it — so it does not belong in the `activeFlow`/`inactiveFlow` pair, which exists entirely to
express occupancy through colour. That is the ownership question: *is this state, or is it furniture*,
not *which component is it nearest*.

**And it spans two siblings**, so only their parent can place it.
[`OvertoneComponent`](docs/human-documentation/src/Generate/Overtone/OvertoneComponent.md) draws it
now, in `paintOverChildren()`.

**What is left here is the gutter runs and nothing else.** `getFlowBounds()` no longer reaches the
strip's top edge and no longer starts left of the locked slot; a case asserts both, so the up-turn
cannot quietly come back.

*Left behind deliberately:* `pathCornerRadius` is still authored and currently draws nothing, the
up-turn having been the flow's only corner. It is kept for the branching a slot will eventually need,
but it is an authored number with no effect and should not be read as evidence of anything.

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
- `static juce::Rectangle<int> slotBoundsIn(juce::Rectangle<int> content, int index, int lockedWidth, int gutterWidth, LockedSlotOverhang overhang)` — the division, pure and static so it can be checked as arithmetic across every width *and every overhang* rather than sampled at one. Slot 0 takes `lockedWidth` off the left and escapes `content` by `overhang` on three sides; slots 1..5 ignore the overhang and tile the remainder exactly, with widths differing by at most one pixel and never accumulating. Never returns a negative width, because a layout pass runs before the first real `setBounds()`.
- `struct LockedSlotOverhang { int left, top, bottom; }` — how far slot 0 escapes the content band. Three sides only: the right edge is decided by the locked width and must not move, because it is what lines the slot up with the tuning column.
- `static constexpr int clippedOutlineRow = 1` — the one row of the locked slot deliberately placed outside the strip, so JUCE clips its top outline away.
- `static constexpr int sharedOutlineColumn = 1` — one extra column on the locked slot's right, past the width it shares with the tuning column. An eye judgement, not a derivation; unscaled; added to slot 0's rectangle after `slotBoundsIn()` returns, so the five insert slots do not move with it.
- `LockedSlotOverhang lockedSlotOverhang() const` — the overhang `getSlotBounds()` feeds the static, derived from this strip's own border and content bands rather than authored.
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

## 2026-09-10 — The flow runs meet what a slot draws, not the box it was given

The gutter runs ended at the slot rectangles, which was the same thing until an empty slot stopped
filling its own rectangle.

They now end at `drawnSlotBounds()`, which is the slot's rectangle when it is occupied and the 24 px
square when it is empty, so a run reaches the thing it points at rather than stopping half a slot
short of it.

An occupied slot is unchanged deliberately: a run reaching into it would be drawn underneath its
face.

`drawnSlotBounds()` is derived from `getSlotBounds()` rather than from the slot component's live
position, so a dragged slot does not drag the flow with it.

The square's geometry has one owner — `InsertSlotComponent::dummyBoundsIn()`, a pure static the slot
itself feeds its own bounds to — rather than the centring rule being written out twice.

Rejected: moving the arrowheads without lengthening the runs, which would have left the same gap and
merely put the head in the middle of it.

## 2026-09-10 — A run is lit by anything upstream of it, not by its neighbour

A gutter was drawn lit only when the slot immediately to its right held an effect, so an effect in
the third slot lit one run and left the rest of the chain dim.

The signal runs right to left, so every run left of an effect carries that effect's output all the
way to the globals — `isFlowRunActive()` now answers true when ANY slot right of the run is
occupied, and only the runs upstream of the rightmost effect stay dim.

That keeps the dim colour meaning "nothing has happened to this signal yet", which is the only
reading under which an empty chain being entirely dim and a full one being entirely lit are the same
rule.

Rejected: lighting a run per effect it has passed, which would have needed more than two colours to
say anything the single lit colour does not already say.

## Keyboard navigation (2026-10-04)

- A navigation level that declares its slots in on-screen order, because a drag reorders the slots without reordering the components.
- The level carries a Title Case title, which a screen reader announces as the group's name.

## 2026-10-28 — The locked slot no longer overhangs the strip

The locked slot sits inside the strip and leaves its top edge undrawn instead of overhanging by one clipped row, so the divider above stays its only top line.

- 2026-11-09: the locked slot is placed with a plain setBounds() now that the editor-wide downscale is gone.
