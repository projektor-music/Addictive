# RemapEditorComponent

## Related docs
- Its one subclass today: [`docs/human-documentation/src/Generate/Overtone/Units/RemapEditorComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/RemapEditorComponent.md).
- [`docs/human-documentation/src/Graphics/Configs/Components/CurveEditorConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/CurveEditorConfig.md) — its style and interaction numbers
- [`docs/human-documentation/src/Core/Curve/DrawableCurve.md`](docs/human-documentation/src/Core/Curve/DrawableCurve.md) — the curve it draws and edits
- [`docs/human-documentation/src/Generate/Overtone/Inserts/RemapInsert.md`](docs/human-documentation/src/Generate/Overtone/Inserts/RemapInsert.md) — the effect whose state this is, and the axis mapping it asks for
- [`docs/human-documentation/src/Modulation/Ahdsr/AhdsrGraphComponent.md`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrGraphComponent.md) — the bend gesture, called rather than reproduced
- [`docs/human-documentation/src/Generate/Overtone/Units/InsertSlotComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/InsertSlotComponent.md) — the pop-out button that opens this

## Role
One insert block's remap curve, drawn and edited directly, in a floating window.

## Design reasoning

**It exists because the compact slot face cannot hold it, and that is not a preference.** At 182 px a
512-harmonic axis gets 0.36 px per harmonic. The developer's own words when the floating-window layer
was prioritised ahead of this: *"I don't see why we should spend time trying to make the remap work
without it as that won't work … it will be essentially useless without a floating window you can open
to edit the curve."* This component is the payoff for building that layer first.

**The X axis is the harmonic axis, logarithmically — and this component does not define that
mapping.** It calls
[`RemapInsert`](docs/human-documentation/src/Generate/Overtone/Inserts/RemapInsert.md)'s
`harmonicToCurvePosition()`, including for its own gridlines. A picture drawn on a *different* axis
from the one the sound uses is worse than no picture, and the two would be exactly the pair that
drifts.

**The Y axis is deliberately unlabelled**, and that is a consequence of the effect rather than a gap.
One curve feeds three targets whose neutral values differ — volume at 1, phase at 0, ratio at 0.5 —
so there is no single unit to put on the axis. What the editor draws instead is a horizontal line at
each of those three levels, so a user aiming for neutral on whichever target they are driving can see
where it is.

**Gridlines mark octaves of harmonics, not even fractions of the width.** On a logarithmic axis those
are the same positions today, and they are drawn from the mapping anyway. Evenly spaced lines are
harmonics 1, 2, 4, 8 … 512, which is what makes it readable that the left half is the first four and
a half octaves rather than the first half of the spectrum.

**The border paints FIRST, under everything else, and that is load-bearing rather than stylistic.**
Both endpoints are pinned to x = 0 and x = 1, and the default curve is flat at y = 1 — so the curve
and two of its handles land *exactly* on the plotting rectangle. Stroking the border last painted over
all three, and a freshly opened editor rendered as an empty blue box with no curve in it at all. That
was caught by looking at the first screenshot baseline before approving it; no test would have flagged
it, because every value was correct.

**Control points are hit-tested before bend handles.** A bend handle sits on the line between two
points and can overlap one on a short segment; the point is the primary control, so it wins.

**A bend handle sits at the CURVE's height at the segment's midpoint, not between the two levels.** A
handle that tracked the midpoint of the levels would drift off its own line the moment the segment was
bent — which is exactly when it is being looked at.

**Point drags are positional; bend drags are relative.** That asymmetry is inherited from
[`AhdsrGraphComponent`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrGraphComponent.md) and is
forced rather than chosen: the bend response is deliberately finer in the middle, so a bent map is
only the identity at 0, 0.5 and 1 and the handle *cannot* sit under the cursor. Measuring from an
anchor buys back what that costs — no snap when a handle is grabbed slightly off-centre, and no jump
when Ctrl is pressed or released mid-drag, since the anchor is re-taken on the modifier transition as
well as at the start of the gesture.

**The bend arithmetic is that component's three public statics CALLED, not copied.** Two different
feels for one shared piece of arithmetic would be a defect even if each were reasonable alone, and the
two sit a tab apart in one plugin under one modifier ruleset. The unit suite asserts the equality over
a grid of anchors, so a divergence is a test failure rather than a thing someone notices by feel.

**A double-click on an existing handle adds nothing.** Double-clicking a handle is how a user grabs
one twice in quick succession; answering that with a second point stacked on the first would be a
surprise every time.

**It polls its entry rather than being pushed to.** A preset load or a modulator writing the same
entry redraws it without either of them knowing this exists — the same arrangement every other
domain-state-reading control uses. The gesture path repaints directly rather than waiting for the
poll, because a drag that only redrew when the poll came round would visibly lag the pointer.

**Every gesture writes straight through to domain state.** There is no commit step and no local
buffer beyond the working copy, so what the editor shows and what the cook applies cannot diverge —
which is the same invariant `RemapCurve` exists to hold, extended one layer outward.

### The grid strip carries its own label band

The strip's three controls — two division fields and the snap toggle — were unnamed. The strip now
takes a label band off its own top and lays three labels across it with the controls' own widths and
gaps.

**The strip's authored height grew rather than being shared.** `gridStripHeight` went from 22 to
22 + 11, because the control row's height is what the field widths are measured against: the width is
a multiple of the row's height, so letting the labels eat into the row would have narrowed all three
controls as a side effect of naming them.

The labels are built inside the same `grid.has_value()` branch the controls are. An editor with no
grid binding — the remap's — has no strip, so it has nothing to name.

### The snap toggle now looks different when it is on

`CurveEditorSnapButton` resolved its background from `CurveEditor_Background` and its text from
`CurveEditor_GridStripText`, neither of which declares a Select colour. The toggle latched correctly
the whole time and simply looked identical either way, which reads on screen as a control that does
nothing.

It now has its own two colour keys, declared exactly as an insert slot's target toggle is — Select
entries and all. **That is the general lesson: a latching toggle needs colours that declare Select**,
and pointing one at a shared non-interactive key is a failure that no test catches and that looks
like a logic bug.

## History & evolution

**Split in two on 2026-09-13**, when the drawable LFO needed the same editor over an axis that is a
cycle rather than a spectrum. The generic half moved here from `Generate/Overtone/Units/` and the
harmonic axis stayed behind as a subclass, because `Graphics/` may not depend on a generator and the
octave gridlines were the only thing that made it.

The same commit gave it an optional `GridBinding`: an even snap grid, a control strip above the
plotting area, and Alt as a held inversion of the snap toggle. A struct rather than three handles,
so "no grid" is one `std::nullopt` rather than three invalid handles indistinguishable from a
resolve that failed. The remap insert passes none of it -- an even division of a logarithmic
harmonic axis means nothing.

**Created 2026-09-06**, as the last chapter of the remap insert's build-out and the first real
occupant of the floating-window layer built the day before.

**`InsertLibrary::createEditor()` gained a registry, a watcher and a block index** in the same change.
It previously took only the type, which would have left all five slots editing one curve — an effect's
bulk state is per block, and an editor edits the block it was opened from.

**`ShippingInsertLibrary::createEditor()` moved out of its header for this.** It constructs a real UI
component, and `OvertoneEngine` includes that header — so an inline definition would have made the
audio engine depend on the whole widget library. That is what `HarmonicInsertType.cpp` exists for.

## Open questions / friction with Plugin-vision

- **Nothing here says which target a curve is driving.** With three depths and one curve, a user can
  draw a shape that is neutral for the target they are actually using and not notice. The three
  neutral lines are the mitigation; whether that is enough is a question for the interface-approval
  gate.
- **The default pose is a flat line along the top edge**, because volume's neutral is 1. It is
  correct and it is not much to look at; the alternative was making a fresh remap non-neutral on the
  target most people reach for.
- **No zoom, no pan.** The envelope graph has both because time is unbounded; the harmonic axis is
  not — it always spans exactly harmonics 1..512 — so there is nothing off-screen to reach.

## Reference

- `RemapEditorComponent(ConfigKeys::RemapEditorType, DomainStateRegistry&, DomainStateWatcher&, int)`
  — resolves that block's curve entry and starts watching it.
- `~RemapEditorComponent()` — unwatches; required, the watcher holds a bare pointer.
- `shapeForBendDrag(cursor, anchorCursor, anchorValue, fine)` — the shape a bend drag produces, as a
  pure static so a test can assert it equals the envelope graph's.
- `bendAnchorFor(shape)` — the drag progression a stored shape corresponds to.
- `positionToFraction()` / `valueToFraction()` — the two axis mappings. X is the identity; Y flips,
  because a value of 1 is drawn at the top and screen y grows downward.
- `getCurve()` — the working curve, by value.
- `paint`, `mouseDown`, `mouseDrag`, `mouseUp`, `mouseDoubleClick` — message thread only.

## Source files

**Documents this file:**
- [`src/Graphics/Components/CurveEditorComponent.h`](src/Graphics/Components/CurveEditorComponent.h)
- [`src/Graphics/Components/CurveEditorComponent.cpp`](src/Graphics/Components/CurveEditorComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Generate/Overtone/Units/RemapEditorComponent.h`](src/Generate/Overtone/Units/RemapEditorComponent.h)
- [`src/Graphics/Configs/Components/CurveEditorConfig.h`](src/Graphics/Configs/Components/CurveEditorConfig.h)
- [`src/Core/Curve/DrawableCurve.h`](src/Core/Curve/DrawableCurve.h)
- [`src/Generate/Overtone/Inserts/RemapInsert.h`](src/Generate/Overtone/Inserts/RemapInsert.h)
- [`src/Generate/Overtone/Inserts/HarmonicInsertType.cpp`](src/Generate/Overtone/Inserts/HarmonicInsertType.cpp)
- [`src/Modulation/Ahdsr/AhdsrGraphComponent.h`](src/Modulation/Ahdsr/AhdsrGraphComponent.h)

## The grid strip sits above the padding (2026-09-30)

The padding protects handles pinned to the plot's edge, so the strip now starts at the border box and the plot one top inset below it, instead of both spending that band.

## The snap toggle reads On/Off (2026-09-30)

The toggle names its state and the label above it, now "Grid Snap", names its subject; the snap column takes the strip's remainder, and the LFO passes its own card-styled field and toggle keys.

## Keyboard navigation (2026-10-04)

- The editor is a level of its points, which arrows move in X and Y while adjusting; a curve with snapping on moves one grid division per press.
- The developer kept bending a segment and adding or deleting points mouse-only.


## Grid columns and the plot are public (2026-10-04)

`getGridColumns()` and `getPlotBounds()` are public so the LFO card can line its bottom row up under the grid strip and put its pop-out button on the graph.
