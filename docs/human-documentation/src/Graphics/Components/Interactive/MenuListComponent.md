# MenuListComponent

## Related docs
- [`docs/human-documentation/src/Graphics/Components/Interactive/MenuDropdownComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/MenuDropdownComponent.md) — its first client, and the class it was extracted out of.
- [`docs/human-documentation/src/Graphics/Components/Interactive/MenuItemComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/MenuItemComponent.md) — the rows it owns.
- [`docs/human-documentation/src/Graphics/Components/Interactive/MenuNode.md`](docs/human-documentation/src/Graphics/Components/Interactive/MenuNode.md) — the content contract it consumes.
- [`docs/human-documentation/src/Graphics/Components/Interactive/MenuFolderComponent.md`](docs/human-documentation/src/Graphics/Components/Interactive/MenuFolderComponent.md) — the row a folder node becomes.
- [`docs/plugin-vision.md`](docs/plugin-vision.md) §4.3, §11 R2, §8 S2 — the three consumers that cannot use a dropdown trigger, and are the reason this class exists separately.

## Role
The floating row list a menu opens: owns the rows, floats clear of clipping over the top-level component, and reports outside clicks.

## Design reasoning

**It exists because only one of four planned menu consumers uses a dropdown trigger.** Randomization and Broadcast Scale open from the preset browser's **menu button**, and the effects add-menu spawns at a **right-click point**. While this class was a private nested `ListHolder` inside [`MenuDropdownComponent`](docs/human-documentation/src/Graphics/Components/Interactive/MenuDropdownComponent.md), none of them could reach it — so nested menus would have been built for the preset dropdown alone, which is the opposite of why the shared menu wave was started.

**It is a plain `juce::Component`, not a `BaseComponent`.** It is never laid out by a parent, never carries a margin, and positions itself in the top-level component's coordinate space — so the box model has nothing to contribute, and deriving `BaseComponent` would only add a contract it cannot honour.

**It knows nothing about who opened it.** Rows report clicks through a callback, and dismissal is reported through `onDismiss` rather than by calling back into an owner. That is what makes a second and third client possible without this class growing a notion of "trigger".

**It does not hide itself when dismissed** — it fires `onDismiss` and leaves the decision to the owner. The owner almost always has its own state to update in the same breath (the dropdown repaints its trigger), and a list that closed itself first would force every owner to react to a change that had already happened.

**The anchor is excluded from outside-click dismissal, and that exclusion is not a nicety.** Whatever opened the list normally has its own handling for the same press — a dropdown trigger's `mouseUp` toggles — so without the exclusion a click on the trigger would both dismiss the list *and* re-open it. The anchor pointer is cleared on `hide()` so it can never be dereferenced while closed.

**`showFor()` refuses when the anchor has no parent, and returns `false` rather than asserting.** A component's top-level is itself while it has no parent, so attaching the list there would put it back inside the very clipping this exists to escape. **This is a real state, not a defect**: it is what a component is in during construction, and — importantly — in a headless snapshot harness, where it blocks open-state screenshot capture unless the component under test is wrapped in a parent.

**Positioning is split between the two classes deliberately.** The owner computes *where the list should go* in its own coordinates, because only it knows what it wants to hang the list off; the list converts into top-level coordinates, because only it knows what it is floating over. Neither has to understand the other's space.

**Nesting is recursive by construction: a submenu is just another `MenuListComponent`.** There is no
separate submenu type and no depth limit, because the thing a folder opens is the same thing the trigger
opened. A folder row toggles — clicking the one already open closes it rather than rebuilding it.

**A submenu opens *beside* its folder row, top-aligned with it**, and takes the parent list's width. Both
choices are about legibility of the chain: alignment makes the parent-child relationship visible, and a
constant width stops the chain from stepping in and out as labels vary in length.

**The edge-flip rule, settled 2026-08-08 (it was an open question when this was scoped):** prefer the
right, flip to the left when the submenu's right edge would leave the top-level component, then **clamp
inside the window regardless**. When *neither* side fits — a window narrower than two lists — the clamp is
what still applies, so the submenu overlaps its parent rather than hanging off-screen. **The ranking is
deliberate: overlapping is worse than not overlapping, and both are far better than invisible.**
*Amended 2026-09-04* — the flip is no longer decided independently at each level, and it now applies to
root lists too. See "Placement is an edge, not a clamp" below.

**Only a root list watches for outside clicks.** A submenu that also watched would fire on every click
inside its own parent. Instead the root's watcher asks `chainContains()`, which walks the open chain — a
click on a submenu is outside the root's own bounds but is very much inside the menu.

**`resized()` closes any open submenu.** A submenu is positioned against a row, so re-laying-out the rows
invalidates where it sits. Closing is the honest response: silently re-deriving the position would move a
menu out from under the cursor.

**Three aesthetic changes landed 2026-08-08, and the outline one was a bug rather than a request.**

**The outline was always drawn and never visible.** `paint()` has always ended with
`drawRect(getLocalBounds(), outlineWidth)`, but `resized()` laid every row at `(0, y, getWidth(), rowHeight)`
with the rows totalling exactly the list's height — so the children painted over all four edges. **The
outline existed in code and in no render.** Rows are now laid inside the outline, and
`getPreferredHeight()` carries it, so the menu has a discernible end.

**Submenus open on hover, and hover deliberately cannot toggle.** Re-entering a row whose submenu is
already open would flicker it shut while the pointer is still travelling toward it, so hover only ever
opens; the click path keeps the toggle. **Hovering a leaf closes the open chain (2026-09-23)**, so the
open folder always agrees with where the pointer is. The earlier ruling — leave it alone, so the menu
does not flicker as the cursor crosses rows on the way to the submenu — lost because a chain left open
under a leaf claims rows the pointer is nowhere near, which reads as broken rather than as stable.

**The innermost open submenu tints its rows, and a root never does.** `isDeepestOpenList()` is
`parentList != nullptr && submenu == nullptr`, so the cue means "you went deeper" rather than colouring
every menu that opens — a plain unnested list stays normal. The tint is a **depth cue, not a state**: rows
take it from their list rather than from any interaction, and hover/press resolve on top of it unchanged,
so the depth colour never competes with the pointer colour.

**Rows fill a grid row by row, and it scrolls vertically (2026-08-08).** As many columns as the width and
`MenuDropdownConfig::getMaxColumns()` allow — six for the preset browser — then rows flow downward.
**The menu spends width before it ever spends a scrollbar**, because a plugin window is far wider than it
is tall, so width keeps options visible where a scrollbar hides them. With 400 presets in a 1300px editor,
six columns show 66 at once against roughly 31 in a single column.

**It filled column-by-column with horizontal scrolling for one commit, and both halves of that were
wrong.** Column-major put "Preset 2" underneath "Preset 1" rather than beside it, which reads wrongly for
a list people scan; and horizontal scrolling through a very wide holder lagged badly with 400 rows. Going
row-major with a vertical scroll fixed the reading order and the performance together — the grid is now
only as wide as the window allows, so the holder never becomes enormous in either axis.

**The height is snapped to a whole number of rows.** A scrolling menu that showed a row sliced in half at
its bottom edge read as broken rather than as scrollable. The visible height is always
`wholeRows × rowHeight + outline`, and the scrollbar's width is paid for in the outer size so the last
column never ends up underneath it.

**Three limits apply in order, and the window always wins.** The config's maximum, then how many columns
fit the available width, then the height. A narrow window overrides the configured six without ceremony —
six columns are worth nothing if only one fits — and whatever the width refuses is what the horizontal
scroll reaches.

**A submenu is sized against the room beside its parent, not against the whole window.** Otherwise a wide
multi-column submenu grows until it cannot fit anywhere and gets clamped back *over* the list that opened
it. Measuring the space on each side and taking the larger makes it narrow instead — visibly better, and
the case that made it obvious was a 100-preset folder covering its own parent in a render.

**A floating list caps itself to the window and scrolls (2026-08-08).** Rows live in a
`juce::Viewport` rather than directly under the list, and `fitInside()` trims a rectangle that would
leave the top-level. **`getPreferredHeight()` is therefore an ideal, not a promise** — a 100-preset folder
asks for 2204px, gets 300 in a 300px window, and scrolls the rest.

**It moves before it shrinks.** `fitInside()` slides the rectangle up first and only trims what still
overflows, because a menu that has been *moved* is still whole while one that has been *shrunk* has lost
rows behind a scrollbar. Shrinking is the fallback, not the first answer.

**Scrolling is vertical only** — a menu that scrolled sideways would hide the very labels it exists to
show. The row holder takes its width from the viewport's visible area, so rows narrow when a scrollbar
appears rather than sliding underneath it.

**A submenu aligns using its folder row's own coordinate space, not the list's.** This is subtle and was
briefly wrong: a row's bounds are relative to the holder inside the viewport, so converting through the
list drops the outline inset — and, worse, ignores the scroll offset, aiming the submenu at where the row
*would* be if the list had never been scrolled. Converting from the row itself handles both.

**Rows are reached through `rowAt()`, not `getChildComponent()`.** They are grandchildren now. The
accessor exists because tests and, later, keyboard navigation must address a row directly.

**The scroll offset is driven through a narrow accessor pair, not by exposing the viewport
(2026-08-23).** `setScrollOffset()` / `getScrollOffset()` are two one-line forwards. **Why not
`getViewport()`:** it would publish an implementation detail this class deliberately keeps private,
and it is far wider than any caller needs. The pair is the same shape as `rowAt()` and exists for the
same reasons — a measurement had to drive a scroll without a mouse, and scroll-to-selection and
keyboard navigation will both want it. **Rejected:** reaching the viewport out of the list's children
with a `dynamic_cast` from a test, which bakes an internal-structure assumption into that test and
would break silently if the child order ever changed.

`setScrollOffset()` reads the horizontal position back rather than zeroing it: the grid can be wider
than the window on a narrow editor, and resetting it would yank the view sideways on every vertical
step. Clamping to the scrollable range is the viewport's, so no caller has to know the content height.

**An opening list centres itself on the selected row, and it is told which row that is rather than
tracking it (2026-08-23).** `setSelectedId()` hands the list a leaf id; `showFor()` and the submenu
path both call `scrollToSelectedRow()` after sizing, which centres that row or scrolls to the top when
this list holds no row for it. The list still does not track selection, never changes the id in
response to a click, and does not scroll when the id is set — only when a list opens.

**An id, not a row index, and it travels down the whole chain.** An index would be wrong the moment
the tree is rebuilt in a different order, and it means nothing in a submenu, whose rows are a
different vector entirely. **This matters more than it sounds:** in the preset browser the selection
almost always lives *inside a folder*, so the root list has no row for it and the list that actually
needs to scroll is the submenu. `openSubmenu()` copies the id into each new submenu, so one value is
correct in whichever list happens to contain that leaf — and harmlessly matches nothing in all the
others, which is the ordinary case rather than an error.

**Recomputed on every open, storing no offset.** The rejected alternative was remembering where the
user last scrolled to. Scroll-to-selection wins because it is self-correcting: when the selection
changed by some other route while the menu was closed — next/prev, a preset load, host automation —
this opens on the row that is selected *now*, where a remembered offset would open on a region
unrelated to it. The reset to offset 0 for a list holding no selected row is part of the same
property, and is not merely "leave it alone": the list object outlives any one opening, so without it
a reopened menu would resume wherever the last visit left the viewport.

**Centred rather than top- or bottom-aligned (developer's call, 2026-08-23).** Rows either side of the
selection stay visible, which reads as a position in the list rather than as its edge. The viewport
clamps at both ends, so a selection near the start or end lands off-centre instead of leaving a gap
above the first row. Minimal-scroll-from-the-top was rejected because in a long folder it puts the
selected row hard against the bottom edge, which is the common case rather than a corner one.

**Scroll cost is O(rows on screen), and always was (measured 2026-08-23).** In a one-column window, 50
rows and 400 rows both paint 13 rows per scroll step; at editor size, four columns wide, 400 rows and
1200 rows both paint 124. The count tracks what is visible and is flat in the total. **So
virtualization would cut live component count and not one paint per frame** — the 2026-08-08 ruling
that it was the wrong fix turns out to have been right for a reason it never stated, since it had only
measured the cost of *opening* a menu. **What this does not explain is the lag reported from real
use**, which stands unaccounted for; see the open question below.

**Leaf dispatch goes through the root list, not through the list holding the row (2026-09-03).** A
leaf's `onClick` calls `rootList().dispatchLeaf(id, keepOpen)` rather than invoking its own list's
`onLeafChosen` directly. The reason is a use-after-free the developer hit as the plugin's only crash
bug: choosing *View → Measured* ran a handler that called `setNodes()` on the root, whose first act is
`closeSubmenu()` — destroying the submenu, its rows, and the very `std::function` objects whose bodies
were still on the stack. *Computed* survived only because switching to the view already showing
early-returns before rebuilding anything, which is exactly the asymmetry the developer observed:
option 1 fine, options 2 and 3 fatal.

Three copies make it safe, and each covers a different link in that chain:

- `dispatchLeaf` takes **`id` by value** — the row that owned the original string is destroyed by the
  rebuild.
- `dispatchLeaf` **copies `onLeafChosen` to the stack** before calling it — `setNodes()` reassigns that
  member, and destroying a `std::function` mid-body is undefined behaviour.
- [`BaseInteractiveComponent`](docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md)`::mouseUp`
  copies `onClick` the same way and guards the trailing `repaint()` with a `SafePointer`.

**`rootList()` is resolved at click time rather than captured** into the row's lambda, because a list's
`parentList` is set after construction — a captured root would be stale for any list built before it
was parented, which is every submenu.

**The result is a widened contract, not a patch:** a leaf handler may call `setNodes()`, may call
`hide()`, and may destroy the component that owns the list, from inside its own callback. That is
deliberate. "Switch the view, then re-ask the view what options it has" is a reasonable handler to
write, so the menu has to survive it rather than every caller having to know not to — fixing only
`WaveformDisplayComponent` would have left the same landmine for client 2.

**A note on how this was tested, because the obvious test does not work.** A use-after-free is not a
reliable oracle: the first version of the regression case drove the real `mouseUp` path against the
broken code and passed, because the freed row happened to be handed straight back out to the rebuilt
list. What fails deterministically is asking *which callback copy is executing* — the test's handler
records its own address on entry and flags any destruction of that same address before it returns.
Counting destructions would prove nothing, since a rebuild legitimately destroys the stored copies in
every list of the chain; only the one running its own body must survive.

**A list's width comes from its own labels, never from the anchor it opens against (2026-09-03).**
`showFor()` used to set `columnWidth` to the anchor's width minus the outline inset. That is fine for
[`MenuDropdownComponent`](docs/human-documentation/src/Graphics/Components/Interactive/MenuDropdownComponent.md),
which passes its own full width, and catastrophic for
[`WaveformDisplayComponent`](docs/human-documentation/src/Generate/Overtone/Units/WaveformDisplayComponent.md),
which anchors on an 18px options button: every row got a ~16px column, and both row types draw with
`useEllipsesIfTooBig`, so the whole menu rendered as columns of "...". Nothing caught it because all
three existing menu suites anchor at 180px.

`measureColumnWidth()` now measures the widest label and clamps it into the config's
`minColumnWidth`/`maxColumnWidth`. **The anchor width survives as a floor**, outside that clamp:
a dropdown's list must never come out narrower than the trigger it hangs from, its trigger flexes so
no config constant can stand in for it, and a trigger wider than the ceiling still deserves a matching
list. So the rule is *never narrower than what it opens against; otherwise sized by its own labels
within config bounds*.

**A folder's measurement adds a square of the text height**, because `MenuFolderComponent` reserves
that much at its right edge for the caret before drawing its label. Measuring the label alone would
size every folder column one caret too narrow and put the ellipsis straight back.

**Measured against the AUTHORED text height, not `resolveTextHeight()`.** The resolved height caps
against the row's content box, and at measure time the rows have no bounds at all — `setNodes()` runs
before the `setBounds()` that lays them out — so the resolved answer would be zero. The two agree
whenever a row is tall enough for its own text, which every current menu is.

**The measurement is cached at `setNodes()` time rather than taken on every open, and that is a
contract rather than an optimisation.** Laying out glyphs allocates, and `RepeatedCycleTests` holds an
open/close cycle to *zero* allocations — measuring in `showFor()` cost 469 per cycle and failed it
immediately. Caching also fixes the one thing measurement could not do on its own: it must run with
the rows already built, since it asks a row for its own resolved padding rather than re-resolving the
edge config (the row is what knows whether it carries a global-scale transform). The cache is stale
only if the global scale step changes while a menu is built but closed, which costs a few pixels of
padding.

**A submenu inherits its parent's width as a floor, not as the answer.** It used to take it outright,
so the chain stayed a constant width; but a folder's own name is usually *shorter* than the entries it
holds — "View" against "Spectrum" is the exact case — so inheriting as a ceiling just moved the
ellipsis one level down. `jmax` of the two keeps the original property (the chain never narrows going
right) while letting a wide submenu be wide.

### Placement is an edge, not a clamp (2026-09-04)

**Sizing and placement turned out to be one problem, and fixing only the first exposed the second.**
Once a list sized itself from its content it became far wider than the icon button it hangs from, and
`showFor()` never decided an X at all — it started from the anchor's rectangle and grew rightward from
the anchor's left edge. The main menu's button is the last thing on the header strip, so almost the
whole list landed outside the window. Nothing clipped it and nothing failed: the list is parented to
the top-level component, and the part past its width is simply never drawn.

**`fitInside()` was the second half of the cause, and its name was the trap.** It is documented as the
function that makes a rectangle fit inside the top-level component, and it only ever clamped Y. Every
caller read the name, assumed both axes, and stopped checking.

**A root list now aligns to an anchor *edge*: left by default, right when left would overflow.**
Left-alignment is what keeps a dropdown's list lined up with the trigger it hangs from, and it is the
existing behaviour for every menu away from the right edge. Right-alignment puts the list's right edge
on the anchor's right edge and grows leftward from there.

**Rejected: clamping only, no alignment.** Extending `fitInside()` to both axes is four lines and stops
the clipping on its own. It was rejected because a clamped list sits at `x = 0` or hard against the
window's right edge with *no* relationship to its anchor — for a menu opened on a right-edge button
that means the list appears at the far side of the window from the thing that was clicked. An
edge-aligned list still reads as belonging to its button; a slid one does not. The clamp stays, as the
backstop for the case where neither alignment fits.

**Rejected: fixing it in [`PresetBrowserComponent`](docs/human-documentation/src/Graphics/Units/PresetBrowserComponent.md).**
The browser knows its menu button sits at its own right end, so it could pass a pre-shifted
`anchorLocalArea`. Rejected for the same reason sizing moved out of the anchor: the caller happens to
know its own position *today*, every caller would have to know it, and the next one to get it wrong
fails silently again. The list is the only object that knows both its own final width and the window's,
so it is the only one that can decide this.

**Direction is inherited down the chain rather than re-decided per level.** A submenu that flipped left
has the whole window to *its* right again, so deciding from room alone sends the next level back
rightward — straight across the list that opened it. `openedLeftward` is written onto a submenu at the
moment it is positioned, next to where `selectedId` is already copied into it; both travel down the
chain for the same reason.

**Placement runs after `layOutColumns()`, never before.** The decision needs the width the columns
actually settled on, not the single-column guess the anchor gave — which is also why `showFor()` now
keeps the anchor's rectangle separately from the one it resizes.

## History & evolution

**Extracted 2026-08-08 from `MenuDropdownComponent`, as step 2 of the shared menu-system wave (Chapter 7).** A pure refactor with a hard success criterion: the screenshot baselines had to be bit-identical afterwards, and were.

**`OutsideClickWatcher` moved with it**, because dismissal is a property of the floating list rather than of the trigger — the second and third clients need dismissal just as much, and would otherwise each re-implement it. Its two exclusions were reworded but not changed in substance: it now excludes *itself* and *its anchor*, where before it excluded the dropdown's list and the dropdown.

**`MenuDropdownComponent` lost its `opened` flag in the same step.** The list already knows whether it is showing, and a mirrored bool on the owner is a second source of truth that can drift. `isOpened()` now delegates.

**Scroll cost measured, and the scroll-offset accessors added, 2026-08-23.** `MenuListScaleTests`
gained a repeated-repaint-while-scrolled case that counts row paints per step at two very different
row counts. It refuted the assumption the work was scoped around: per-step cost was already bounded by
what is on screen. The planned cheap fixes and the virtualization behind them were closed unstarted
rather than built on a second unmeasured assumption — which is what the plan was written to prevent.

## Open questions / friction with Plugin-vision

- ~~**Nesting is not built yet.**~~ **Built 2026-08-08** — folder rows, flyout submenus, the close cascade and the edge-flip rule. Covered by `MenuListNestingTests`, which asserts bounds directly because no screenshot can reach an open submenu.
- ~~**No maximum height and no scrolling.**~~ **Fixed 2026-08-08** — the list caps itself to the window
  and scrolls. Still not a performance problem: building 500 rows takes ~2 ms, and virtualization remains
  unbuilt because live-component count was never the binding constraint.
- **⚠ Scrolling a large menu lags — still unexplained, but no longer a scaling problem.** Reported
  2026-08-08 against a 400-preset folder. **Measured 2026-08-23: cost per scroll step is already
  O(rows on screen) and flat in total row count**, so the suspicion that it grew with the preset count
  is refuted and virtualization is off the table for this symptom. What is left is a *constant-factor*
  question, which is a different shape of problem: "on screen" is 124 rows at the real editor size, and
  every one of them resolves a font and lays out text on every frame. Two things noted while measuring
  and neither verified — `Component::paintComponentAndChildren` iterates every child per paint (a real
  but very cheap O(total rows) term), and `setOpaque(true)` on the rows, the obvious first fix, would
  probably make it *worse*: JUCE scans all later siblings per painted child and calls
  `excludeClipRegion()` for each opaque one, which is O(n²) `RectangleList` work across hundreds of
  tiled rows.
- ~~**Scrolling has no wheel-position memory or scroll-to-selection.**~~ **Built 2026-08-23** — an
  opening list centres itself on the selected row, including a submenu opening onto a selection inside
  it, and opens at the top when it holds no such row. Keyboard navigation is still absent; when it
  arrives it wants the same `setScrollOffset()` the centring uses.
- **Nothing opens it from a button or a right-click point yet.** Clients 2 and 3 stay hypothetical until Randomization or the effects menu lands, so the separation is designed against one real consumer and two documented ones. Same risk the vision names for deferring the `Section` interface until a second section exists.
- **A submenu's width is settled once, when it opens.** Nothing re-measures a chain whose parent later widens, because nothing widens a list while it is open. If live-filtering or a rename-in-place menu ever lands, that assumption is the first thing it breaks.
- **It still takes `MenuDropdownConfig`**, which is the config of its *first client* rather than of itself. Harmless while the dropdown is the only opener, but a menu button opening one would be passing a dropdown's config to style a list it does not own. Likely wants its own config, or a shared list-style key, when client 2 arrives.

## Reference

- `explicit MenuListComponent(const MenuDropdownConfig&)` — resolves the row style once. Config held by reference and must outlive this object; throws if the item key was never registered.
- `~MenuListComponent() override` — hides first, so no global mouse listener and no parent pointer outlives the object.
- `void setNodes(const std::vector<MenuNode>&, std::function<void(const juce::String&, bool)>)` — destroys existing rows, builds one per node (leaf → `MenuItemComponent`, folder → `MenuFolderComponent`), lays them out, and closes any open submenu. **A leaf handler may call this, or `hide()`, from inside its own callback.** The callback fires with a **leaf's id only** — folders navigate, never select — plus that leaf's keep-open flag. Invalidates any pointer to a previous row. A leaf row also closes the open chain on hover.
- `int measureColumnWidth() const` *(private)* — the width one column needs for this list's own labels, clamped into the config's min/max. Adds a caret square for a folder row; measures at the authored text height. **Allocates**, so it is called once per `setNodes()` and cached in `measuredColumn`.
- `int rowPaddingWidth() const` *(private)* — the horizontal padding a row insets its label by, asked of the first row rather than resolved from the config, so the global scale step is included. 0 for an empty list.
- `MenuListComponent& rootList() noexcept` *(private)* — the root of this list's chain, or itself for a root list. Walked rather than stored, since `parentList` is set after construction.
- `void dispatchLeaf(juce::String id, bool keepOpen)` *(private)* — invokes the leaf callback safely against a handler that rebuilds or hides the menu. `id` by value and the callback copied to the stack; both copies are load-bearing.
- `void openSubmenu(const MenuNode&, const MenuFolderComponent&)` *(private)* — opens a child list beside the row, replacing any submenu already open; re-clicking the open folder closes it instead.
- `void closeSubmenu()` *(private)* — closes the open submenu and everything below it.
- `bool chainContains(juce::Point<int>) const` *(private)* — whether a screen point is inside this list or any submenu below it. Walks the chain, because only the root watches for outside clicks.
- `int getPreferredHeight() const` — height needed for every row at its configured height; reflects the last `setNodes()`, not current bounds.
- `bool showFor(juce::Component& anchor, juce::Rectangle<int> anchorLocalArea)` — floats over `anchor`'s top-level, covering an area given in `anchor`'s own coordinates. Excludes `anchor` from dismissal. **Returns false and does nothing when `anchor` has no parent.** The area's width is a **floor** on the column width, not the width itself.
- `void hide()` — detaches and stops listening. Idempotent.
- `bool isShowing() const` — whether it is currently floating.
- `int getColumnCount() const` — how many columns the rows are currently laid across. Asked for rather than derived: the list's width also carries its outline and, when it scrolls, a scrollbar, so back-computing it from pixels reports one column too few.
- `void setScrollOffset(int offsetY)` — scrolls the row area so `offsetY` pixels sit above the visible top edge, in the row area's own pixels. Clamped to the scrollable range by the viewport, so an offset past either end lands at that end.
- `int getScrollOffset() const` — how far the row area is currently scrolled, in pixels from the top.
- `void setSelectedId(juce::String)` — names the leaf whose row counts as the current selection, for this list and every submenu it opens afterwards. **Does not scroll by itself**; an empty id means nothing is selected. Matched by id rather than index so one value is correct anywhere in the chain.
- `int indexOfSelectedRow() const` *(private)* — the selected leaf's row index in this list's own nodes, or -1. **-1 is the ordinary answer**, not an error: it is what every list above the one actually holding the selection returns. Folders never match.
- `void scrollToSelectedRow()` *(private)* — centres the selected row, or scrolls to the top when this list holds no such row. Called after `setBounds()` on every open, since the scroll is measured against a viewport that only gets its size from the `resized()` that `setBounds()` triggers.
- `void updateBoundsFor(juce::Component&, juce::Rectangle<int>)` — re-positions without re-showing; no-op while hidden.
- `std::function<void()> onDismiss` — fired on a click outside both the list and its anchor. **The list does not hide itself.**
- `OutsideClickWatcher` *(private nested)* — a separate `MouseListener` rather than the list itself, because `juce::Component` already IS-A `MouseListener` and registering the list globally would make its own `mouseDown` fire for every click on screen.

## Source files
- [`src/Graphics/Components/Interactive/MenuListComponent.h`](src/Graphics/Components/Interactive/MenuListComponent.h)
- [`src/Graphics/Components/Interactive/MenuListComponent.cpp`](src/Graphics/Components/Interactive/MenuListComponent.cpp)

## Opening upward (2026-10-03)

An upward list sizes against the room above its bottom edge and stays pinned to it, and an upward submenu aligns its bottom with its folder row's bottom.

## Keyboard highlight (2026-10-04)

`moveHighlight()` steps a highlighted row up or down, stopping at either end and scrolling it into view, and `chooseHighlighted()` dispatches that leaf through the root exactly as its click would; `setNodes()` and `hide()` clear the highlight.

## Keyboard navigation (2026-10-04)

- An open menu is a level the developer chose to drive by keys: arrows move the highlight, Page Down or Enter opens a folder or chooses a leaf, Page Up leaves a folder and closes the menu at the top, Escape closes it.
- A list drives its own keys while it holds focus, reusing its existing highlight, so the navigation ring is never drawn over a menu.
- A list takes focus only when a key opened it, so a mouse user never sees a highlighted row appear, and it hands focus back on closing unless it is being destroyed.


## setLeafChecked (2026-10-04)

`setLeafChecked()` ticks or clears a leaf's checkbox in place without closing the list, and a checkable row widens the column by its box.

A context menu opened through `showAt()` spares only the press point from outside-click dismissal, because sparing the whole anchor meant a click on the canvas that opened the add menu could never close it.
