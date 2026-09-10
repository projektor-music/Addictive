# Sweep plan 6 — The insert face: header toggles, a preview band, depths at the bottom

> ✅ **FINISHED 2026-09-10.**
> This is plan **6 of a sequenced set of nine** cut from the 2026-09-06 testing sweep. The order is
> fixed: **1 phase engine → 2 locked slot → 3 empty slot → 4 vertical viewport → 5 editor layout →
> 6 insert face → 7 presentation → 8 parameter scopes → 9 testing dial-back.**
> Plans 1 to 5 are finished.

Settled in
[`docs/overviews/2026-09-06_testing-sweep-triage.md`](docs/overviews/2026-09-06_testing-sweep-triage.md)
§3 (D6, D6b). Do not re-open them.

---

## Status

**Last completed:** Chapter 4 — the plan is finished.
**Next:** nothing; plan 7 is the next in the set.
**Chapter 4 note:** the strip entries and the generator composition did NOT move, because both pose
domain-state defaults and therefore render every slot empty; only the two occupied faces changed.
`InsertSlotComponent_Empty` held, as plan 3 requires.
**Chapter 4 note:** the three baselines were approved from the renders rather than by eye — the look
is still owed a manual pass.
**Chapter 3 decision:** the preview watches are registered ONCE at construction, over every entry any
of the library's previews reads, rather than churned per occupant — `DomainStateWatcher` forbids a
callback from calling `watch()` or `unwatchAll()`, and a rebuild driven by the occupant watch would do
exactly that to the vector the poll is walking.
**Chapter 3 drift:** the two watch cases the chapter listed are unobservable headlessly, since JUCE
only calls `paint()` through a window peer; what is asserted instead is that the painter is handed the
band and this slot's block, and that an emptied slot paints none.
**Chapter 3 addition:** `StubHarmonicInsert` needed no change — a preview is declared on
`InsertDescription`, so only `StubInsertLibrary` grew one.
**Chapter 2 decision:** the accessory list reads LEFT TO RIGHT, so `{ volume, phase, ratio }` lands in
that order on screen; the chapter's interface said "leftmost last" and its own test said "first element
ends up leftmost", and the caller-facing reading won.
**Chapter 2 addition:** `HeaderComponent::rightReservedWidth()` is public, because the chapter's test
asserts against it.
**Found while implementing:** `check_comments.py` read every `@param` on a function-pointer alias as
a ghost, because an alias's first parenthesised group is `(*)` rather than its parameter list.

---

## Files to be touched

| File | What happens to it |
|---|---|
| `src/Generate/Overtone/Inserts/InsertLibrary.h` | `InsertDescription` gains two function pointers |
| `src/Generate/Overtone/Inserts/RemapInsert.h` / `.cpp` | Supplies a preview painter and its watch IDs |
| `src/Graphics/Components/General/HeaderComponent.h` / `.cpp` | Accessory components in the strip |
| `src/Generate/Overtone/Units/InsertSlotConfig.h` | `previewMinHeight`, `accessoryWidth`; `toggleHeight` repurposed |
| `src/Generate/Overtone/Units/InsertSlotComponent.h` / `.cpp` | New face layout, preview band, click target |
| `src/Graphics/Configs/ConfigFactory.cpp` | Registration values |
| `src/Tests/UnitTests/StubHarmonicInsert.h`, `StubInsertLibrary.h` | A stub that supplies a preview, and one that does not |
| `src/Tests/UnitTests/InsertSlotTests.cpp` | Face layout, preview band, click target |
| `src/Tests/UnitTests/RemapInsertTests.cpp` | The preview painter's own geometry |
| `src/Tests/ScreenshotTestRunner.cpp` | Occupied-slot entries re-rendered; one with a drawn curve |
| `docs/human-documentation/src/Generate/Overtone/...` | Three mirrored docs |

---

## Chapter 1 — `InsertDescription` learns to describe a preview

The face is generic: `InsertSlotComponent` serves every effect from `InsertDescription`. The preview
is effect-specific. D6 settled that the preview face becomes **the** face and effects supply their
own painter, rather than the remap getting a second layout mode or its own subclass.

The evidence is finding 7's own wording — *"a visual indicator of what the insert is doing, instead
on having to rely purely on header title"* — which is a claim about **inserts**, not about the remap.
A filter, a phaser and a comb each want that band for the same reason.

**Two function pointers, not one.** The painter needs the block index to find its state, and it gets
that as an argument. But the slot also has to know **which state entries to watch** so it can repaint
when the curve moves — and those IDs are per-block, while `describe()` is static and type-level. So
the watch IDs are a second function of the block rather than a field.

**Function pointers, not `std::function`.** These are type-level facts about an effect, always
pointing at a free function or a static; `std::function` would allow a capturing lambda, which would
imply per-instance state that `describe()`'s whole design says does not exist. The narrower type
states that.

**An effect with no painter shows an empty band, not a different layout.** That is the decision, and
it is what keeps one layout rather than two.

### Interface

```cpp
//==============================================================================
/**
    Everything the UI needs to know about one effect type, without holding an instance of it.

    Every field is a property of the TYPE rather than of a placed instance, which is what makes this
    reachable from the message thread at all: the engine owns every insert instance privately and
    runs them on the audio thread, so a face that had to ask an instance what it supports could not
    be written.
*/
struct InsertDescription
{
    /**
        Paints this effect's compact preview into `area`.

        The band an occupied slot shows between its header and its depth row. Non-interactive: it is
        a picture of what the effect is doing, and clicking it opens the expanded editor rather than
        editing anything in place.

        A raw function pointer rather than std::function, deliberately: everything else in this
        struct is a type-level fact, and std::function would admit a capturing lambda -- which would
        imply per-instance state that this struct's whole design says does not exist.

        Null for an effect with nothing to draw yet, in which case the slot leaves the band empty.
        That is not a second layout: the band is still there and still the click target.

        Message thread only. Reads `state` for the given block; must not write it.

        @param g     the graphics context, already clipped to the slot.
        @param area  the band to paint into, in the slot's own coordinates.
        @param state the domain-state registry holding this effect's own entries.
        @param block the 0-based insert block this face is showing.
    */
    using PreviewPainter = void (*)(juce::Graphics& g, juce::Rectangle<int> area,
                                    const DomainStateRegistry& state, int block);

    /**
        The domain-state entry IDs the preview depends on, for block `block`.

        A function of the block rather than a plain list, because describe() is static and
        type-level while the entries an effect reads are per-block. The slot registers one watch per
        returned ID and repaints when any of them changes.

        Null for an effect with no painter, or one whose picture depends on nothing that can change.
    */
    using PreviewWatchIds = juce::StringArray (*)(int block);

    /** What the effect is called, on the picker and on an occupied slot's header. */
    juce::String name;

    /** Which of the three targets the effect can reach. The rest are greyed on the face. */
    InsertTargets targets {};

    /**
        Whether the effect has controls that need more room than the compact face gives.

        What decides whether a slot's header carries a pop-out button, AND whether the preview band
        is a click target. An effect with nothing to open gets neither rather than a dead one.
    */
    bool hasExpandedEditor = false;

    /** Display names for whichever of the block's five generic parameters the effect uses. */
    juce::StringArray parameterNames;

    /** How this effect draws itself on the compact face, or null for an empty band. */
    PreviewPainter paintPreview = nullptr;

    /** What the slot watches to know the preview is stale, or null for a static picture. */
    PreviewWatchIds previewWatchIds = nullptr;
};
```

`RemapInsert` supplies both. The painter reads the curve through the same pair `apply()` uses, so
there is one implementation of "what this curve looks like":

```cpp
/**
    Draws the curve as a polyline across `area`, sampled at one point per pixel column.

    Non-interactive and deliberately not a shrunken copy of RemapEditorComponent: that component owns
    handles, hit testing and a grid, none of which mean anything at 176x75. What the two must agree
    on is the SHAPE, and they do because both read the same curve through RemapCurve::valueAt().

    Sampled per pixel column rather than per control point, so a curve with two points and a curve
    with sixteen are drawn by the same code path and neither is a special case.
*/
static void paintPreview(juce::Graphics& g, juce::Rectangle<int> area,
                         const DomainStateRegistry& state, int block);

/** This effect's preview depends on its own curve entry and nothing else. */
static juce::StringArray previewWatchIds(int block);
```

- [x] **Test first**, in `src/Tests/UnitTests/RemapInsertTests.cpp`:
    - [x] `describe() supplies a painter and watch IDs` — both non-null, and the watch IDs contain
          exactly `DomainStateConfigs::insertCurveID(block)` for a couple of block values.
    - [x] `the preview samples the same curve the effect applies` — for a curve with a known shape,
          the Y the painter would place at a given X matches `RemapCurve::valueAt()` at the matching
          position. Extract the per-column sampling as a pure static
          (`previewPointFor(area, curve, x)`) so this is assertable without a `Graphics`, following
          the same split every other testable rule in this codebase makes.
- [x] Watch them fail.
- [x] Add the two aliases and two fields to `InsertDescription`.
- [x] Implement `RemapInsert::paintPreview()` and `previewWatchIds()`, and fill them in `describe()`.
- [x] Update `InsertDescription`'s class doc — it currently says "All four fields"; there are six.
- [x] Run `python scripts/run_unit_tests.py --filter "RemapInsert"`.
- [x] Commit.

---

## Chapter 2 — The header carries accessories

`HeaderComponent` lays its optional children out right-to-left, each `headerHeight × headerHeight`,
and `rightReservedWidth()` keeps the title and the decorative bars clear of them. The three target
toggles join that strip.

**The owner supplies them; the header positions them.** The header must not know what an insert
target is — it builds only what its config declares, and target toggles are the slot's business. So
it takes a list of components it does not own and gives each a slot in the strip.

**The title takes what is left and ellipsises, and that is now acceptable.** `drawText` clips with an
ellipsis rather than shrinking, so a narrow slot loses the end of "Remap". Before this plan that
would have been a real loss; after it, the preview band identifies the effect — which is finding 7's
stated purpose, *"instead on having to rely purely on header title"*. The title is the right thing to
sacrifice first.

### Interface

```cpp
/**
    Components the OWNER wants laid out inside this strip, left of the header's own buttons.

    The header does NOT own them and does not create them: it only reserves their space and places
    them. That split is what keeps this class from having to know what an insert target is -- it
    builds exactly what its config declares, and an accessory is the owner's business.

    Each is given `width` x headerHeight, laid out right to left after whichever of the close,
    minimize, pop-out and preset-browser children exist, in the order given. Passing an empty list
    clears any previously set accessories and releases their reserved width.

    The pointers must outlive this header, or be cleared before they die. Calling this again replaces
    the list wholesale.

    @param components the accessories, leftmost last.
    @param width      pixels each accessory occupies. Not the strip height, because an accessory may
                      need a word where a button needs a glyph.
*/
void setAccessories(const std::vector<juce::Component*>& components, int width);
```

Internally: `std::vector<juce::Component*> accessories;` and `int accessoryWidth = 0;`.
`resized()` continues the same right-to-left `x -=` walk after the existing children;
`rightReservedWidth()` adds `accessories.size() * (accessoryWidth + clearance)`.

- [x] **Test first**, in a new `HeaderAccessoryTests.cpp` — no suite owned header strip layout:
    - [x] `accessories are placed left of the header's own buttons` — with a close and a pop-out
          button present, the accessories' right edge is left of the leftmost button.
    - [x] `accessories are laid out in the order given, left to right` — the list's first element
          ends up leftmost. Assert by identity, not by index into the header's children.
    - [x] `reserved width grows with the accessories` — `rightReservedWidth()` before and after.
    - [x] `an empty list clears them` — the reserved width returns to its original value and the
          components are no longer children.
    - [x] `accessories are not owned` — destroying the header does not destroy them. This is what a
          reader will most likely get wrong, so it is pinned.
- [x] Watch them fail.
- [x] Implement.
- [x] Run the unit suite.
- [x] Commit.

---

## Chapter 3 — The face itself

Three bands, top to bottom: **header** (title, three toggles, remove, pop-out), **preview** (the
effect's picture, and the click target that opens its editor), **depth row** (one draggable per
supported target).

**The budget.** With plan 5 applied, an insert slot is about 176 × 121 at the default window. The
header takes 18 and the padding takes 5 each side, leaving about 93 of face: the depth row takes 18
and the preview gets the remaining **~75**. At the generator's minimum height the slot is 76 tall and
the preview gets **30** — which is why the toggles are in the header rather than costing another 14.

**An unsupported target has neither a toggle nor a depth**, and its column in the depth row is
painted as a dim label — the same "greyed and non-interactive means there is no component" decision
the face already makes, moved from a full column to a single row.

**The preview band is the click target, not a button.** There is no component in it. That keeps the
"empty is painted, not built" idea consistent across both states, and it means an effect with no
painter still has a click target rather than a hole.

### Interface

`InsertSlotConfig` — `toggleHeight` no longer describes a row in the face, so it is renamed to
`accessoryWidth` and two fields are added:

```cpp
/**
    Pixels each target toggle occupies in the header strip.

    Wider than the strip is tall, unlike the header's own buttons: a button carries a glyph and a
    toggle carries a word. 28 fits "Vol" at the toggle font with room to read.
*/
[[nodiscard]] int getAccessoryWidth() const { return accessoryWidth; }

/**
    The shortest the preview band is allowed to be before the depth row gives way.

    A floor rather than a height: the band takes whatever is left between the header and the depth
    row, and this is the point below which showing a squashed picture is worse than showing none.
    At the generator's minimum height the band is about 30px, so this sits below that.
*/
[[nodiscard]] int getPreviewMinHeight() const { return previewMinHeight; }
```

`InsertSlotComponent` — the three column accessors are replaced:

```cpp
/**
    The band the occupying effect's preview is drawn in, and the rectangle a click opens the
    expanded editor from.

    Between the header and the depth row, inside the slot's padding. Empty when the slot is empty,
    and empty before the component has been given bounds.

    Exposed because it is the slot's whole outward surface now: what a test can assert about the
    face is where this band is, and whether a click inside it opens an editor.
*/
[[nodiscard]] juce::Rectangle<int> getPreviewBounds() const;

/**
    The row the depth fields sit in, across the bottom of the face.

    Its height is the config's depthHeight; it is taken off the BOTTOM of the content band so the
    preview absorbs every pixel of slack rather than the row growing with the slot.
*/
[[nodiscard]] juce::Rectangle<int> getDepthRowBounds() const;

private:
/** Column `index` of three within `row`, with the gap removed from its inner edges. */
[[nodiscard]] juce::Rectangle<int> columnAt(juce::Rectangle<int> row, int index) const;
```

Members change: `toggles` stays a `std::array<std::unique_ptr<ButtonTextComponent>, targetCount>` but
its elements are now installed into the header as accessories rather than added to the slot;
`depths` is unchanged.

`mouseUp()` gains the preview click:

```cpp
void InsertSlotComponent::mouseUp(const juce::MouseEvent& event)
{
    if (isEmpty())
    {
        openPicker();
        return;
    }

    // The preview band opens the expanded editor. Gated on the effect declaring one, so a click on
    // an effect with nothing to open does nothing rather than opening an empty window -- the same
    // rule that decides whether the header shows a pop-out button, read from the same field.
    if (description.hasExpandedEditor && layer != nullptr
        && getPreviewBounds().contains(event.getPosition()))
    {
        openExpandedEditor();
    }
}
```

`paint()` draws the preview through the description's painter when occupied:

```cpp
if (description.paintPreview != nullptr)
    description.paintPreview(g, getPreviewBounds(), domainState, block);
```

`rebuildFace()` additionally: builds the toggles, hands them to the header via `setAccessories()`,
unwatches the previous occupant's preview entries and watches the new one's.

### Steps

- [x] **Test first**, in `src/Tests/UnitTests/InsertSlotTests.cpp`:
    - [x] `the three bands tile the slot` — header, preview and depth row do not overlap and leave no
          gap other than the padding, swept across slot heights from 76 to 200.
    - [x] `the preview absorbs the slack` — at two slot heights 40 px apart, the preview's height
          differs by 40 and the depth row's does not.
    - [x] `the depth row holds one field per supported target` — with a stub declaring only volume,
          one field; with all three, three. Count by the bound parameter's name, never by index or by
          bare type (2026-09-05 lesson: a slot's toggles and its header's buttons share a type).
    - [x] `the toggles are the header's accessories, not the slot's children` — they are children of
          the header. This is the assertion that catches them being added to the slot and drawn
          under it.
    - [x] `an unsupported target has neither toggle nor depth` — and its column is still reserved, so
          the supported ones do not shift position when a different effect is placed.
    - [x] `a click in the preview opens the editor` — with a stub declaring `hasExpandedEditor`, and
          a layer posed. Drive an actual `mouseUp` on a point inside `getPreviewBounds()`. **The
          2026-09-03 lesson applies directly here**: the options menu crashed on leaf selection
          because no test ever drove a selection. Drive the click.
    - [x] `a click in the preview does nothing without an editor` — stub with
          `hasExpandedEditor == false`; no window opens.
    - [x] `an effect with no painter still has a click target` — the band exists and is the right
          size; nothing is drawn in it.
    - [x] `changing the curve repaints` — bump the watched entry's version and assert the slot
          repaints. Without this the preview is a snapshot of whatever the curve held when the face
          was built.
    - [x] `replacing the occupant re-registers the watches` — the old effect's entries are no longer
          watched. A leaked watch is what calls into a destroyed object later.
- [x] Watch them fail.
- [x] Extend `StubHarmonicInsert.h` / `StubInsertLibrary.h` so a stub can declare a painter and watch
      IDs, and so one stub deliberately declares neither. Both cases are needed above.
- [x] Rename `toggleHeight` to `accessoryWidth`, add `previewMinHeight`, update the registration.
- [x] Implement `getPreviewBounds()`, `getDepthRowBounds()`, the new `columnAt()`, `resized()`,
      `paint()`, `mouseUp()` and `rebuildFace()`.
- [x] Update `InsertSlotComponent`'s class doc. The "one latching toggle over one draggable depth, per
      supported target" paragraph is no longer the layout; rewrite it to describe the three bands and
      say why the toggles moved to the header (the preview's 14 px). Keep the paragraph explaining
      why a toggle beats setting a depth to zero — that reasoning is unchanged and is the one a
      future reader is most likely to undo.
- [x] Run the unit suite.
- [x] Commit.

---

## Chapter 4 — Baselines and documentation

- [x] Run `python scripts/run_screenshot_tests.py --details`. Expect `InsertSlotComponent_Occupied`
      and `InsertSlotComponent_GreyedTargets` to change completely, plus both strip entries and the
      generator composition. `InsertSlotComponent_Empty` must **not** move — plan 3 settled it and
      nothing here touches the empty path.
- [x] Add a screenshot entry showing an occupied slot with a **non-flat curve** posed in domain
      state. The existing occupied entries would otherwise render a flat line, and a flat line is
      exactly what a broken painter also draws.
- [x] Approve by eye. Check: the three toggles are readable at 28 px; the title ellipsises rather
      than overlapping them; the preview's shape matches what `RemapEditorComponent` shows for the
      same curve.
- [x] Update the mirrored docs for `InsertSlotComponent`, `InsertLibrary` and `HeaderComponent`.
      Capture the rejected options from D6 and D6b — two layout modes, a `RemapSlotComponent`
      subclass, toggles above their depths, toggles folded into the depth field — with why each lost.
      Those are the four a future session will re-propose.
- [x] Add a `docs/lessons.md` entry: when a generic face needs an effect-specific picture, the
      effect declares a **function pointer plus a function returning its watch IDs**, because
      `describe()` is static and type-level while the state it reads is per-instance. A plain list of
      IDs cannot express that and is the shape this nearly shipped as.
- [x] `python scripts/check_doc_links.py` and `python scripts/check_comments.py`; both 0.
- [x] Commit.

---

## Conventions that apply

- **`docs/conventions.md` → Code comments**, three surfaces. The painter's contract is a `/** */` on
  the alias; why the band is the click target is a `//`; the rejected layouts are
  `docs/human-documentation/`.
- **Count children by label or bound parameter, never by index or bare type** (2026-09-05 lesson).
- **Drive the gesture, do not test around it** (2026-09-03 lesson) — the preview click is exercised
  with a real `mouseUp`.
- **A test posed on the real anchor size, not a convenient one** (2026-09-03 lesson) — face cases run
  at the slot widths the strip actually produces.
- **Unwatch on rebuild.** Every watch registered per occupant is released when the occupant changes.

---

## Known issues

- **At the minimum window WIDTH the face is too narrow for anything.** `minWidth` is 650, giving a
  generator about 545 px, a strip content about 541, and therefore insert slots of about 46 px. Three
  28 px toggles plus two 18 px buttons do not fit in a 46 px header, and the current three-column
  face is already unusable at that width. The horizontal minimum was out of scope for this sweep —
  the finding was about height — so this is recorded rather than fixed. A horizontal counterpart to
  plan 5's `generatorMinHeight` is what it needs.
- *(Append anything else found while implementing.)*
