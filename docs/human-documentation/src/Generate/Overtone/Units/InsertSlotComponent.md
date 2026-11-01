# InsertSlotComponent

## Related docs
- [`docs/human-documentation/src/Generate/Overtone/Units/InsertSlotConfig.md`](docs/human-documentation/src/Generate/Overtone/Units/InsertSlotConfig.md) — its sibling config
- [`docs/human-documentation/src/Generate/Overtone/Inserts/_module.md`](docs/human-documentation/src/Generate/Overtone/Inserts/_module.md) — the chain this slot is a face onto
- [`docs/human-documentation/src/Generate/Overtone/Inserts/HarmonicChainState.md`](docs/human-documentation/src/Generate/Overtone/Inserts/HarmonicChainState.md) — every write this slot makes
- [`docs/human-documentation/src/Generate/Overtone/Inserts/InsertLibrary.md`](docs/human-documentation/src/Generate/Overtone/Inserts/InsertLibrary.md) — what it is allowed to know about an occupant
- [`docs/human-documentation/src/Generate/Overtone/Units/HarmonicGlobalsComponent.md`](docs/human-documentation/src/Generate/Overtone/Units/HarmonicGlobalsComponent.md) — the locked slot, whose layout this matches deliberately
- [`docs/human-documentation/src/Graphics/Components/General/PanelComponent.md`](docs/human-documentation/src/Graphics/Components/General/PanelComponent.md) — the base it derives
- [`docs/glossary.md#target-toggle`](docs/glossary.md#target-toggle)

## Role
One of the chain's five insert slots: either an empty "+" dummy that opens the effect picker, or an
occupying effect's compact face — a header carrying the three target toggles, a preview band showing
what the effect is doing, and a row of draggable depths across the bottom.

## Design reasoning

**The empty state is PAINTED and has no children at all**, header included. That is stronger than it
looks: a slot holding an invisible control would still take the click meant to open the picker, and
there would be something to destroy every time an effect is placed. It also matches the call the strip
already made for its placeholders before real slots existed.

**A target the occupying effect cannot reach is painted too** — a dim label in its depth column, with
no toggle in the header and no field beneath it. "Greyed and non-interactive" is implemented as *absent* rather than as *disabled*,
for two reasons. Nothing in the widget library has a disabled state, and adding one would mean a fourth
`StateColorConfig` state on every config that has colours — a cross-cutting change for three labels.
And a control that exists but ignores clicks is a control some later change can re-enable by accident,
where a control that was never built cannot be.

**A target's controls are a latching toggle in the header and a draggable depth at the bottom.**
The toggle earns its place over simply setting the depth to zero because it *preserves* the depth: an A/B on a target returns the exact value
the user set. The depth is an APVTS parameter and binds straight to its field, so a preset load or an
automation lane reaches it with no refresh path; the toggle is domain state and is therefore polled
through a watch.

**The header's close button empties the slot; it does not close the panel.** `PanelComponent`'s
constructor wires the header's close to its own `close()`, which under a non-editor parent detaches the
panel and calls `delete` on itself — which would destroy this slot rather than empty it. The
constructor rewires that callback, and the rewiring is load-bearing rather than tidy. It is also the
only reason `PanelComponent` needed a `getHeader()` accessor at all.

**Whether an effect has an expanded editor is read from `hasExpandedEditor`, and it gates a
gesture rather than a control.** A click in the preview band opens the editor; an effect with
nothing to open simply does nothing when its band is clicked. The header carried a pop-out caret for
this until 2026-09-10 — see the history below.

**The header's title is overridden per instance for the same reason.** A header's name is a config
value; an insert slot's name is its occupant's.

**The face is destroyed and rebuilt on an occupant change rather than reconfigured.** Which columns
exist at all depends on the effect, so a reconfigure would have to add and remove children anyway. It
happens only on a user action or a preset load.

**The picker is anchored on the WHOLE SLOT, not on a small button.** `MenuListComponent` sizes its
columns from its anchor, and an anchor a few pixels wide is what once collapsed every row of a menu to
"...". A slot is the widest anchor available here, and the unit suite asserts against the width the
strip actually derives rather than a comfortable test one.

**The picker's leaf id is the occupant value itself, not a row index.** A library that gains or
reorders types cannot then silently place a different effect than the row named.

**Row selection rebuilds the face from inside the leaf handler**, which is exactly the shape of the
plugin's only crash bug — a row's trailing repaint running after its own list was destroyed. The unit
case drives the row through `mouseDown`/`mouseUp` rather than calling the handler, so that path is
actually exercised.

**Right-click on the header opens "Move left" / "Move right".** It is on the header rather than on
the slot as a whole because right-click on a PARAMETER control is already spent on the per-parameter
popup, and a header is the one part of a slot with nothing else to do. It is a menu rather than a
fifth header button because an 18px strip already carries two. Both entries are always present and
simply do nothing at the ends of the chain, rather than being hidden there — a menu whose contents
change position by position is harder to learn than one that is always the same shape.

**Left on screen is LATER in signal order**, because the chain runs right to left, so "move left"
raises the position index. That is the single easiest thing to get backwards here, and getting it
wrong would be invisible until someone listened to the result.

**The preview band opens an editor through the layer, and the slot keeps no pointer to it.** It
asks `findWindowForOwner(this)` every time instead. A remembered pointer would be wrong after any of
three ordinary things: the face being rebuilt, the user closing the window, or the layer closing it
because the tab was hidden. Asking makes "press it again" raise the one editor rather than open a
second.

**The editor dies with the effect it edits.** Changing the occupant closes it — removed *or* replaced
— because an editor for an effect that is no longer placed is a control surface for nothing. That is
the slot's job rather than the layer's: the slot is still perfectly visible, so the layer's own owner
sweep would not touch the window.

**The editor comes from the LIBRARY, not from an insert.** `InsertLibrary::createEditor(type)` builds
it, for the same reason every other piece of metadata moved there — the engine owns each instance
privately and on the audio thread. The plan for this work assumed a `createExpandedEditor()` seam on
`HarmonicInsert`; there is none, and there was never anywhere for one to be called from.

**Both watched entries are polled, not just the occupant.** A preset load rewrites either, and the
occupant is also what another view of the same block would change.

**The column derivation and the row heights are copied from the locked slot deliberately.** The two
kinds of slot sit side by side in one bar, so their rows have to line up across it; deriving the
column edges from the content width (rather than removing a fixed width three times) is what keeps
three columns tiling the content exactly instead of stranding a pixel at the right.

**Both its lists wire `onDismiss`, because a `MenuListComponent` reports an outside click rather than
acting on it.** The list reports so its owner can update its own state in the same breath, which means
an owner that assigns nothing leaves the list floating until a row is chosen — and that is exactly how
the picker and the move menu shipped, with no way to close either but picking something. The rejected
alternative — having the list hide itself — would have taken that choice away from every owner that
does need to do something else first.

## History & evolution

**Created 2026-09-05**, in the chapter that built the compact face. It has no prior form.

**The planning session had the unsupported targets "greyed and non-interactive", meaning disabled
widgets.** That was written before anyone checked whether the widget library has a disabled state — it
does not, and the version that ships paints them instead. Recorded because "grey it out" is what a
future session will reach for first.

**The face could not be built at all until the insert metadata moved off `HarmonicInsert`.** It lived
there for one chapter; the engine owns every instance privately and on the audio thread, so nothing on
screen could hold one to ask what it supported. That move is what `InsertDescription` and
`InsertLibrary` came out of.

**The target toggles had nowhere to live when this was started.** The parameter chapter declared three
depths and five generic values per block and no per-target enable, so `osc1_chain_target_enable` was
added with this work — the layout's first strided entry.

## Open questions / friction with Plugin-vision

- **The move menu is the non-drag path, but it is not yet a KEYBOARD path.** §10's keyboard
  navigation does not exist, so what shipped is a pointer-driven menu that will become
  keyboard-reachable when it does. Calling it the accessible path today would overclaim.
- **Nothing is placeable yet**, so the preview band has never been clicked outside a test: the
  shipping library is empty until the remap insert, and only an effect declaring an expanded editor
  responds to the click at all.
- **The panel's hover colour is still unreachable**, though the selected one now has a use in sight:
  a slot is grabbed during a drag, and marking the grabbed one is the obvious thing to spend it on.
- **The panel resolves a hover and a selected colour that nothing reaches** — the same dead-key shape
  the locked slot's doc flags. A slot will become selectable when dragging arrives, so this is a
  question worth answering then rather than now.
- **A slot narrower than about three columns' worth of text will clip its labels**, since `drawText`
  ellipsizes rather than shrinking. Three-letter labels are the mitigation; the strip's derived width
  is what decides whether it is enough.

## Reference

- `InsertSlotComponent(key, blockIndex, chain, registry, domainState, watcher, library)` — resolves the
  config, rewires the header's close, builds the current face and registers two watches.
- `~InsertSlotComponent()` — unregisters the watches, which the watcher outliving this makes mandatory.
- `paint()` — the panel, then either the dummy or the dim labels of unreachable targets.
- `resized()` — lays out the built columns, chains the base, then re-applies the header's visibility.
- `mouseUp()` — opens the picker when empty; does nothing when occupied.
- `getPaddingKey()` — the slot's own padding, overriding the panel's.
- `getBlockIndex()` — which block this slot shows. Fixed for its lifetime.
- `isEmpty()` — whether the dummy is drawn rather than a face.
- `rebuildFace()` *(private)* — destroys and rebuilds every column from the current occupant.
- `refreshTogglesFromState()` *(private)* — pushes the toggles' visual state back from the chain.
- `openPicker()` *(private)* — builds the effect list from the library and shows it against the slot.
- `openMoveMenu()` *(private)* — "Move left" / "Move right", anchored on the header.
- `openExpandedEditor()` *(private)* — opens the effect's editor in the layer, or raises the open one.
- `closeExpandedEditor()` *(private)* — closes this slot's editor if it has one.
- `columnAt()` *(private)* — one of three columns, with half the gap off each shared edge.
- `contentBand()` *(private)* — the content bounds clamped clear of the header.
- `paintDummy()` *(private)* — the empty state's "+".
- `paintDisabledTarget()` *(private)* — the dim label of an unreachable target.
- `supportsTarget()` *(private)* — whether the occupant reaches a target. False when empty.
- `config`, `block`, `chain`, `registry`, `domainState`, `watcher`, `library` *(private)* — held for
  this object's lifetime.
- `occupantHandle`, `targetEnableHandle` *(private)* — the two watched entries.
- `occupant`, `description` *(private)* — what the face was last built for.
- `toggles`, `depths` *(private)* — one per target, null for a target the effect cannot reach.
- `layer` *(private)* — where an editor is opened. Nullable; a slot without one opens nothing.
- `picker` *(private)* — the effect list, built once and shown on demand.
- `moveMenu` *(private)* — the move menu, built once and shown on demand. Shares the picker's style.

## Source files

**Documents this file:**
- [`src/Generate/Overtone/Units/InsertSlotComponent.h`](src/Generate/Overtone/Units/InsertSlotComponent.h)
- [`src/Generate/Overtone/Units/InsertSlotComponent.cpp`](src/Generate/Overtone/Units/InsertSlotComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Generate/Overtone/Units/InsertSlotConfig.h`](src/Generate/Overtone/Units/InsertSlotConfig.h)
- [`src/Generate/Overtone/Inserts/HarmonicChainState.h`](src/Generate/Overtone/Inserts/HarmonicChainState.h)
- [`src/Generate/Overtone/Inserts/InsertLibrary.h`](src/Generate/Overtone/Inserts/InsertLibrary.h)
- [`src/Graphics/Components/General/PanelComponent.h`](src/Graphics/Components/General/PanelComponent.h)
- [`src/Graphics/Components/General/HeaderComponent.h`](src/Graphics/Components/General/HeaderComponent.h)
- [`src/Graphics/Components/Interactive/ButtonTextComponent.h`](src/Graphics/Components/Interactive/ButtonTextComponent.h)
- [`src/Graphics/Components/Interactive/TextLabelDraggableComponent.h`](src/Graphics/Components/Interactive/TextLabelDraggableComponent.h)
- [`src/Graphics/Components/Interactive/MenuListComponent.h`](src/Graphics/Components/Interactive/MenuListComponent.h)
- [`src/Tests/UnitTests/StubInsertLibrary.h`](src/Tests/UnitTests/StubInsertLibrary.h)

## 2026-09-10 — The empty slot became a fixed square

The dummy used to be drawn into the slot's whole rectangle, which the strip derives by dividing the
bar, so it changed aspect ratio with the window.

It is now a fixed 24 px square centred in that rectangle, which turns the rectangle into an invisible
positioning box rather than a thing that is drawn.

24 px is a feel constant, not a derived one: it is the middle cell of a 3 × 3 division of the
shortest slot the layout permits, and nothing computes from it.

The slot's own panel background and outline are not painted when empty, because a small square inside
a full-slot outline is a box inside a box.

That is safe only because an empty slot has no children at all — `rebuildFace()` hides even the
header — so skipping the panel's paint leaves nothing unframed.

The whole slot stays clickable rather than only the square, because a 24 px target inside a 176 px
slot would be worse to hit and an empty slot has no other gesture to collide with.

Rejected: shrinking the slot's own rectangle to a square, which would have put a second owner on a
width the strip alone derives.

## 2026-09-10 — The picker is anchored on the square

Anchored on the whole slot, `MenuListComponent` took the slot's width as its column floor and opened
flush with the slot's top edge, so the picker read as the header unfolding rather than as a menu.

Anchoring on the square drops that floor to 24 px and the list measures its own labels instead.

That is safe because an anchor's width is only a floor on the column width, which
`MenuListComponent::showFor()` states as its own contract.

The comment that argued for the whole-slot anchor cited the 2026-09-03 bug where a narrow anchor
collapsed every row to "..." — a bug that had already been fixed, so the justification had outlived
its reason.

Rejected: a floating chooser and a centred list, both of which would have moved the menu away from
the object the user just clicked.

## 2026-09-10 — `dummyBoundsIn()` is where the square is centred

The strip has to know where a slot's square lands to run the chain arrows up to it, so the centring
rule became a pure static that takes a rectangle and a size.

`getDummyBounds()` is that static fed the slot's own bounds and its own configured size, which keeps
one owner for the rule while letting the strip ask about a slot it has not laid out yet.

## 2026-09-10 — The face became three bands, and the toggles moved into the header

The compact face used to be three columns, each a target toggle over that target's depth field. The
reported problem was that an occupied slot said nothing about what the effect was actually doing —
the header title was the only clue that a remap was bending anything, and a remap's whole content is
a shape.

The face is now header, preview band, depth row. The preview is the effect's own picture and it
absorbs every pixel of vertical slack, because it is the only band whose usefulness grows with
height; the depth row keeps its configured height at every slot size.

The toggles moved into the header strip as accessories, and that move is what paid for the preview.
A toggle row of its own cost 14 px, and at the generator's minimum height the band only has 30 px to
begin with — so leaving the toggles where they were would have halved the one thing being added. The
header strip was already there and already half empty.

The title now ellipsises on a narrow slot, which is accepted rather than worked around: the preview
identifies the effect, which was the stated purpose of adding it, so the title is the right thing to
sacrifice first.

A target this effect cannot reach keeps its COLUMN in the depth row even though it has no field, so
the reachable ones do not slide sideways when a different effect is placed.

Four options were rejected, and each is one a later session is likely to re-propose:

- **Two layout modes on one slot**, one with a preview and one without. The preview face simply
  became the face instead, because an effect with no painter still gets the band — an empty band and
  a click target, not a different arrangement.
- **A `RemapSlotComponent` subclass.** The demand is not the remap's: a filter, a phaser and a comb
  each want a picture for exactly the same reason, so the generic face had to learn it once.
- **Toggles left above their depths**, with the preview taking whatever remained. That is the 14 px
  above, and it is most of the band at the sizes that matter.
- **The toggle folded into the depth field** — a click on the number to mute the target. That
  overloads the field that already owns click, drag and typed entry, and it removes the one visible
  answer to "is this target engaged".

## 2026-09-10 — The preview band is the click target rather than a button

There is no component in the band. `mouseUp()` tests the point against `getPreviewBounds()` and
opens the expanded editor from there, gated on the same `hasExpandedEditor` flag that decides
whether an effect declares an editor at all — so the gesture and the capability cannot disagree.

Keeping it painted rather than built holds the empty state's own rule true of both faces, and it
means an effect whose type supplies no painter still has a click target rather than a hole where one
would be.

## 2026-09-10 — The preview watches are registered once, over the whole library

The obvious shape was to register the current occupant's watch entries in `rebuildFace()` and
release them when the occupant changed. That is wrong here, and not subtly: `DomainStateWatcher`
forbids a callback from calling `watch()` or `unwatchAll()`, because `timerCallback()` walks the
vector both mutate — and `rebuildFace()` is itself called from the occupant watch's callback, which
is the path a preset load takes.

So every entry any of the library's previews reads is watched once, at construction, with a repaint
callback. The library is fixed for the slot's lifetime, the entries are all this block's own, and
the destructor's existing `unwatchAll(this)` already covers them.

The cost is a spurious repaint when an entry belonging to a type that is not currently placed
changes. That is a version compare and a repaint, against a re-entrant mutation of a live iteration.

## 2026-09-10 — The header's pop-out caret was removed

Once the preview band opened the expanded editor, the caret was a second control for one action.

It cost 18px of an 18px-tall strip that three target toggles and a remove button were already
competing for, and the band is the larger and more obvious target of the two.

`InsertSlotHeader` no longer declares a pop-out button and `ConfigKeys::InsertSlotPopOutButton` was
deleted with it, so the slot's constructor wires no `onPopOut` and `rebuildFace()` no longer decides
the button's visibility. `hasExpandedEditor` still gates the band's click, which is where the flag's
whole job now lives.

`HeaderComponent` keeps the capability. No config declares one as of this change, but it is one of
four optional children built only when named — the same shape as the minimize button, which most
headers also go without.

## Keyboard navigation (2026-10-04)

- The picker and the move menu take keyboard focus when a key opened them, and only then.
- A slot is a navigation level whose Enter does what its click does (the picker when empty, the expanded editor over an effect that has one) and whose Alt+Enter opens the move menu, as a right click on its header does.
- The level carries a Title Case title, which a screen reader announces as the group's name.


## The pop-out button (2026-10-04)

An occupied slot with an expanded editor shows a pop-out button in its preview band's top-right corner, and Enter on the slot no longer opens the editor, because the developer wants keyboard navigation to reach the editor through a button rather than the band.

**Header menu and toggles beside their amounts (2026-10-29).** The header holds the name, a slot-menu button, the pop-out and remove, the menu offers Move Left, Move Right, Phase Cycles and Detach, and each V/P/R toggle shares an outline line with its whole-percent amount, because the developer wanted each target to read as one control and Detach to skip the floating window.

## Header button order (2026-10-31)

The pop-out sits left of the slot menu and takes the header button style, at the developer's request after the testing round.

## Bypass (2026-11-01)

An occupied slot gets a bypass that keeps its settings, dimming its preview and depth row, and the lit button states it.
