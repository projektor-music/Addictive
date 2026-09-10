# Sweep plan 5 — The editor's vertical layout, the dock, and minimize direction

> ✅ **FINISHED 2026-09-10.**
> This is plan **5 of a sequenced set of nine** cut from the 2026-09-06 testing sweep. The order is
> fixed: **1 phase engine → 2 locked slot → 3 empty slot → 4 vertical viewport → 5 editor layout →
> 6 insert face → 7 presentation → 8 parameter scopes → 9 testing dial-back.**
> Plans 1 to 4 are finished.

Settled in
[`docs/overviews/2026-09-06_testing-sweep-triage.md`](docs/overviews/2026-09-06_testing-sweep-triage.md)
§3 (D9a, D9b/c, D10). Do not re-open them.

---

## Status

**Last completed:** Chapter 5 — the plan is finished.
**Next:** nothing; plan 6 is the next in the set.
**Chapter 3 addition:** the region split and the generator's inset became two pure statics on
`AddictiveAudioProcessorEditor`, `verticalRegionsFor()` and `generatorBoundsIn()`, because the plan's
swept cases had no seam to run against and constructing a real editor reads the developer's saved
window size off disk.
**Found while implementing:** `getEffectiveHeight()` takes the owner's intended height rather than
reporting the panel's own, or the dock asks for zero on the first pass and never appears; the editor
screenshot entries force a layout and restore the persisted window size, since the editor saves on
every resize and does nothing when handed identical bounds. The AHDSR card's baselines were approved
from the renders rather than by eye.
**Drift/blockers:** none; every claim Chapter 1 makes was re-verified against the tree on 2026-09-10.
Deleting the two constants forced their call sites in the same commit, so `resized()` already insets
the generator by `generatorMargin` and `ModulatorDockLayoutTests` already subtracts the new regions.

---

## The arithmetic being replaced

Worth stating once, because every chapter below refers to it.

```
tab area      = H − headerHeight(28) − 1 − modulatorPanelHeight(300)
generator     = tab area − generatorHeightReduction(150),  placed at y = generatorOffsetY(25)
dead band     = tab area − 25 − (tab area − 150) = 125       ← constant at EVERY window height
```

At `minHeight` = 528 the tab area is 199 px, so the generator is **49 px tall with 125 px of nothing
beneath it**. That is the reported breakage in one line, and it is why the controls disappear rather
than merely crowd: `PanelComponent` hides any child that ends up above its content top, silently and
with no error.

---

## Files to be touched

| File | What happens to it |
|---|---|
| `src/Core/Util/Constants.h` | `modulatorPanelHeight` 300→270; new `keyboardStripHeight`, `generatorMinHeight`, `generatorMargin`, `editorSeparatorHeight`; `generatorOffsetY`/`generatorHeightReduction` removed; `minHeight` re-derived |
| `src/PluginEditor.h` | Owns the tab viewport; new `layoutTabArea()` |
| `src/PluginEditor.cpp` | `resized()` rewritten; viewport wired; dock laid out from its effective height |
| `src/Graphics/Configs/Components/PanelConfig.h` | New `minimizeToBottom` field |
| `src/Graphics/Components/General/PanelComponent.h` / `.cpp` | `getEffectiveHeight()`, `onMinimizeChanged`, direction-aware `minimize()` |
| `src/Graphics/Configs/ConfigFactory.cpp` | `ModulationPanel` gains the flag; `AhdsrPanel` and `AhdsrConfig` 240→214 |
| `src/Modulation/Ahdsr/AhdsrConfig.h` | No change to shape; only its registered values move |
| `src/Tests/UnitTests/ModulatorDockLayoutTests.cpp` | Dock arithmetic at the new height |
| `src/Tests/UnitTests/PanelComponentTests.cpp` | Minimize direction |
| `src/Tests/UnitTests/EditorLayoutTests.cpp` | **New** — the editor's own arithmetic, which nothing tests today |
| `src/Tests/ScreenshotTestRunner.cpp` | AHDSR entries resize; a composition at `minHeight` is added |
| `docs/human-documentation/src/PluginEditor.md`, `.../PanelComponent.md`, `.../AhdsrConfig.md` | Reasoning |

---

## Chapter 1 — The constants, and an honest `minHeight`

The dock stops being *"incompressible at every editor size"* only in the sense that it gets shorter;
it is still fixed. What changes is that the **dead band disappears** and a **keyboard strip is
reserved** below the dock.

**Why 214 for the AHDSR card.** The dock is already 296 of its 300 px: header strip 20 + assign bar
28 + card offset 8 + card 240. JUCE clips children to their parent, so a 270 px dock with a 240 px
card clips 26 px off the card's bottom. `20 + 28 + 8 + 214 = 270` exactly. The assign bar stays
reserved — it exists so that nothing shifts when the secondary modulation add-bar arrives, and
removing it would recreate the shift it prevents.

**Why the generator's floor is 223 and not a chosen number.** The top row must hold the tuning
column's two fixed 60 px units; the strip must hold the 76 px slot its own config comments are
written against, plus 2 px of strip padding each side. At the 3/5 split those meet at exactly 200 px
of content — top row 120, strip 80 — and the generator's content is its height minus
`OscillatorHeader`'s 20 and `Panel_Padding`'s 3.

It is **authored with a test that re-derives it**, rather than computed at compile time across four
configs. A `constexpr` chain through `ConfigFactory` is not available (the factory is a runtime
singleton), and a hand-rolled duplicate of the derivation would be the second copy this codebase
keeps single. The test is what makes the constant honest.

```cpp
/**
    The modulator dock along the bottom of the editor, the strip reserved at its top, and the
    keyboard strip reserved BELOW it.

    modulatorPanelHeight is 270 as of 2026-09-06, down from 300. The dock's contents are what fixes
    that number rather than the other way round: 20 of header strip, 28 of assign bar, 8 of card
    offset and a 214-tall AHDSR card sum to exactly 270. It is not free space -- taking any of it
    without shrinking the card clips the card, because JUCE clips children to their parent.

    keyboardStripHeight is reserved and currently draws nothing. One fifth of the dock's former 300,
    the smaller end of the range the interface pass asked for: reserved space for something unbuilt
    starts conservative, and one constant grows it.
*/
static constexpr int modulatorPanelHeight = 270;
static constexpr int modulatorAssignBarHeight = 28;
static constexpr int keyboardStripHeight = 60;

/** The one-pixel separator between the tab area and the dock. Named so minHeight can include it. */
static constexpr int editorSeparatorHeight = 1;

/**
    The shortest the tab area is allowed to become. Unchanged at 200.

    It is no longer what stops the generator rendering broken -- the tab viewport does that, by
    holding the generator at its own floor and scrolling instead. This is now a usability floor: how
    much of the tab area is worth showing at all.
*/
static constexpr int minTabAreaHeight = 200;

/**
    The shortest the generator may be laid out at, below which the tab area scrolls.

    DERIVED, and re-derived by a test rather than by the compiler. The generator's content is its
    height minus OscillatorHeader's 20 and Panel_Padding's 3. That content splits 3/5 : 2/5, and both
    halves have a floor -- the top row must hold the tuning column's two fixed 60px units, and the
    strip must hold a 76px slot plus 2px of padding each side. 120 and 80 meet at exactly 200 of
    content, so 223 of height.

    Authored rather than computed because the four numbers live in a runtime config singleton and no
    constexpr path reaches them. EditorLayoutTests re-derives it from the factory and fails if any of
    them moves, which is what keeps an authored number honest -- retune the split or either unit's
    fixed height and that test tells you this constant is stale.
*/
static constexpr int generatorMinHeight = 223;

/**
    The generator's inset inside its tab panel, on all four sides of the vertical axis.

    Replaces generatorOffsetY(25) and generatorHeightReduction(150), whose difference was a CONSTANT
    125px of empty space below the generator at every window height -- dead space that did not shrink
    when the window did, which is exactly what made the generator unusable at small sizes while
    nothing above it gave way.

    The horizontal pair (generatorOffsetX, generatorWidthReduction) is deliberately untouched: the
    finding this replaces was about height, and the space on the right may yet be wanted.
*/
static constexpr int generatorMargin = 5;

/**
    Derived, and declared after everything it is made of.

    The generator no longer contributes: the tab viewport holds it at generatorMinHeight and scrolls
    below that, so the window's minimum is about how much is worth showing rather than about what
    renders correctly. Rises from 528 to 559, entirely because of the reserved keyboard strip.
*/
static constexpr int minHeight = headerHeight + editorSeparatorHeight + minTabAreaHeight
                                     + modulatorPanelHeight + keyboardStripHeight;
```

`generatorOffsetY` and `generatorHeightReduction` are **deleted**, not set to zero. A constant whose
only purpose was to create the dead band should not survive the band.

### Steps

- [x] **Test first.** New suite `src/Tests/UnitTests/EditorLayoutTests.cpp` — the editor's own
      arithmetic has never been tested, which is precisely how it once shipped a 26 px panel overlap
      and a 30 px dead strip with every component baseline green.
    - [x] `generatorMinHeight matches its derivation` — re-derive from `ConfigFactory`:
          `OscillatorHeader` height + `Panel_Padding` top + a content height whose 2/5 share is at
          least (76 + 2 × `EffectsStripComponent_Padding`) and whose 3/5 share is at least
          (`MusicalScaleConfig` fixed height + `TuningConfig` fixed height). Assert it equals
          `Constants::generatorMinHeight`. **This is the guard that makes the authored constant
          honest** — if someone retunes the 3/5 split or a unit's fixed height, this fails.
    - [x] `minHeight leaves exactly minTabAreaHeight for the tab area` — at `H == minHeight`, the
          computed tab area equals 200. The current formula omits the 1 px separator and yields 199;
          this pins the fix.
    - [x] `the dock's contents fit its height` — 20 + 28 + 8 + card height ≤ `modulatorPanelHeight`.
          The case that would have caught the clipped card before it shipped.
- [x] Watch them fail.
- [x] Edit `Constants.h` as above; delete the two dead constants.
- [x] Change `AhdsrConfig`'s registration to `420, 214` and `AhdsrPanel`'s to `420, 214`. Both, or
      the panel and the card disagree about the same object's size.
- [x] Run `python scripts/run_unit_tests.py --filter "Editor layout"`.
- [x] Commit.

---

## Chapter 2 — Minimize keeps the edge its config names

`PanelComponent::minimize()` calls `setSize(getWidth(), getContentTop())`. `setSize` keeps the
top-left corner, so the panel's **top edge stays and its bottom edge rises** — the header ends up at
the top of where the panel was. For a dock pinned to the bottom of the editor that is backwards.

**The flag lives on `PanelConfig`**, as settled. The part that needs care is ownership: the dock's Y
belongs to `PluginEditor::resized()`, so a panel that writes its own Y is a second owner and the next
window resize overwrites it — the panel visibly jumps back. So both paths derive from the one flag:

- `PanelComponent` honours it directly, for a panel nobody lays out (a floating window's content, a
  panel in a screenshot entry).
- The owner honours it by anchoring its own layout to the same edge and sizing from
  `getEffectiveHeight()`.

They agree by construction because they read the same field, and Chapter 2's test asserts they agree.

### Interface

`PanelConfig` gains one trailing field, so no existing registration changes:

```cpp
PanelConfig(std::optional<ConfigKeys::HeaderType> headerKey,
            ConfigKeys::StateColorType backgroundKey, ConfigKeys::StateColorType outlineMainKey,
            ConfigKeys::StateColorType outlineAccentKey, ConfigKeys::StateColorType selectedKey,
            ConfigKeys::StateColorType backgroundHoverKey, float outlineWidth,
            std::optional<int> fixedWidth = std::nullopt,
            std::optional<int> fixedHeight = std::nullopt,
            std::optional<ConfigKeys::EdgeType> paddingKey = std::nullopt,
            bool minimizeToBottom = false);

/**
    Which edge a minimized panel keeps.

    false -- the default and what every panel did before 2026-09-06 -- keeps the TOP edge, so the
    panel collapses upward and its header stays where the panel's top was. true keeps the BOTTOM
    edge, which is what a dock pinned to the bottom of the window needs: its header should end up at
    the bottom, not float up to where its top used to be.

    Read in two places, and they cannot disagree because they read this same field: the panel honours
    it when nothing lays the panel out, and an owner honours it by anchoring its own layout to the
    same edge.
*/
[[nodiscard]] bool minimizesToBottom() const { return minimizeToBottom; }
```

`PanelComponent` gains:

```cpp
/**
    The height this panel should be given by whatever lays it out: its header strip when minimized,
    its full height otherwise.

    Exists so an owner can size a minimized panel WITHOUT either of them writing the other's numbers.
    The panel owns whether it is minimized; the owner owns where it sits. Before the first
    minimize(), the full height is whatever the panel currently has.
*/
[[nodiscard]] int getEffectiveHeight() const;

/**
    Fired after minimize() has toggled, so an owner can re-run its own layout.

    The owner's layout is authoritative for position: a panel that moved its own Y would be
    overwritten by the next resize and would visibly jump back. Unwired on every panel nobody lays
    out, in which case minimize() falls back to resizing itself.
*/
std::function<void()> onMinimizeChanged;
```

`minimize()` becomes:

```cpp
void PanelComponent::minimize()
{
    const int headerOnly = getContentTop();

    if (minimized)
    {
        minimized = false;
    }
    else
    {
        oldHeight = getHeight();
        minimized = true;
    }

    const int height = getEffectiveHeight();

    // Bottom-anchored panels keep their BOTTOM edge, so the top moves instead. setSize() would keep
    // the top-left corner, which is the opposite. Both branches are computed here rather than left
    // to the owner, so a panel nobody lays out still minimizes in the direction its config declares.
    if (config.minimizesToBottom())
        setBounds(getX(), getBottom() - height, getWidth(), height);
    else
        setSize(getWidth(), height);

    juce::ignoreUnused(headerOnly);

    updateChildVisibility(true);

    // After the resize and the visibility pass, so an owner re-laying out reads settled state. The
    // owner's own layout is authoritative for position and will overwrite the bounds set above --
    // which is correct, and is why the two derive from the same flag.
    if (onMinimizeChanged)
        onMinimizeChanged();
}
```

### Steps

- [x] **Test first**, in `src/Tests/UnitTests/PanelComponentTests.cpp`:
    - [x] `a top-minimizing panel keeps its top edge` — the existing default, asserted so the change
          cannot silently invert it.
    - [x] `a bottom-minimizing panel keeps its bottom edge` — `getBottom()` unchanged across
          `minimize()`, `getY()` increased.
    - [x] `restoring returns to the captured height` — both directions, and the bottom-anchored one
          returns to its original Y as well.
    - [x] `getEffectiveHeight reports the header strip when minimized` — and the full height
          otherwise.
    - [x] `onMinimizeChanged fires after the bounds are settled` — the callback observes the new
          `getEffectiveHeight()`, not the old one. Ordering bugs here are invisible until an owner
          lays out from a stale number.
    - [x] `a headerless panel is unaffected` — `minimize()` is only reachable from a header's button,
          but the method handles a headerless panel today and must keep doing so.
- [x] Watch them fail.
- [x] Add the config field, getter and factory flag on `ModulationPanel` only.
- [x] Implement `getEffectiveHeight()`, `onMinimizeChanged` and the new `minimize()`.
- [x] Replace the "Needs attention" comment at the top of `minimize()` — it currently flags that the
      method handles a headerless panel it believes it can never be called on. Either the concern is
      real, in which case state it as a contract, or it is not, in which case delete it. Decide by
      reading the call path, not by preserving the note.
- [x] Update `PanelComponent`'s `minimize()` doc comment for the direction.
- [x] Run the unit suite.
- [x] Commit.

---

## Chapter 3 — The editor's layout, rewritten

The order of removals is the whole design, and it encodes the priority the finding asked for: **dead
space goes first, because there is none.**

```
1. tab row        off the TOP     (headerHeight)
2. keyboard strip off the BOTTOM  (keyboardStripHeight)          reserved, draws nothing
3. separator      off the BOTTOM  (editorSeparatorHeight)
4. dock           off the BOTTOM  (modulatorPanel->getEffectiveHeight())
5. what is left is the tab area, and the viewport takes all of it
6. inside the viewport, the generate panel is generatorMinHeight-floored
7. the generator is the panel inset by generatorMargin
```

Step 4 is what makes minimize-to-bottom fall out: a shorter dock taken off the bottom keeps its
bottom edge automatically. Step 6 is what makes the window shrinkable without breaking the generator:
below the floor, the viewport scrolls.

### Interface

`PluginEditor` gains:

```cpp
/**
    Lays out the tab area: the viewport, the panel inside it, and the generator inside that.

    Split out of resized() because it is the one part with a rule rather than a sequence of
    removals -- the panel is held at generatorMinHeight and the area scrolls below that, which is
    three statements that belong together and read as noise inline.

    @param area the rectangle left after the tab row, the keyboard strip and the dock are taken.
*/
void layoutTabArea(juce::Rectangle<int> area);

/**
    The tab area's viewport. Only the generate tab has one.

    The other three tabs hold nothing that can outgrow the window yet, so they keep their existing
    structure. That makes the four tab panels no longer interchangeable, which is a real cost and a
    deliberate one: whoever fills the mix tab has to add its viewport then. Recorded here so it is
    found at that moment rather than rediscovered.
*/
std::unique_ptr<ViewportVerticalComponent> generateViewport;
```

`resized()`'s body, in full — this is the arithmetic the plan exists to replace, so it is stated
rather than described:

```cpp
GlobalScaleManager::getInstance().updateFromEditorSize(getWidth(), getHeight());

juce::Rectangle bounds = getLocalBounds();
mainPanel->setBounds(bounds);

auto tabrow = bounds.removeFromTop(Constants::headerHeight);
tabrow.reduce(0, 1);
// ... tab buttons and preset browser, unchanged ...

// Reserved and then discarded, exactly as the dock's own assign bar is: taking its height now is
// what stops everything above it shifting when the keyboard arrives.
bounds.removeFromBottom(Constants::keyboardStripHeight);
bounds.removeFromBottom(Constants::editorSeparatorHeight);

// The dock's EFFECTIVE height, so minimizing it hands the space to the tab area rather than leaving
// a hole. Taken off the BOTTOM, which is also what keeps its bottom edge pinned when it minimizes --
// the direction its config declares, arrived at by the layout rather than by a second rule.
const auto modulatorArea = bounds.removeFromBottom(modulatorPanel->getEffectiveHeight());

layoutTabArea(bounds);

floatingLayer->setBounds(getLocalBounds());
floatingLayer->toFront(false);

modulatorPanel->setBounds(modulatorArea);
layoutModulatorDock();

// ... settings save, unchanged ...
```

```cpp
void AddictiveAudioProcessorEditor::layoutTabArea(const juce::Rectangle<int> area)
{
    // The three tabs without a viewport keep the old shape: positioned at the tab row's bottom edge,
    // filling the area.
    const auto panelBounds = juce::Rectangle<int>(0, Constants::headerHeight,
                                                  area.getWidth(), area.getHeight());

    mixPanel->setBounds(panelBounds);
    effectPanel->setBounds(panelBounds);
    matrixPanel->setBounds(panelBounds);

    generateViewport->setBounds(panelBounds);

    // The floor is the generator's plus its two margins, because what the viewport holds is the
    // PANEL and the generator sits inside it.
    generateViewport->layOutContent(Constants::generatorMinHeight + 2 * Constants::generatorMargin);

    // Inset uniformly on the vertical axis. The horizontal pair is deliberately left as it was.
    auto generatorBounds = generatePanel->getLocalBounds();
    generatorBounds.removeFromTop(Constants::generatorMargin);
    generatorBounds.removeFromBottom(Constants::generatorMargin);
    generatorBounds.removeFromLeft(Constants::generatorOffsetX);
    generatorBounds.removeFromRight(Constants::generatorWidthReduction - Constants::generatorOffsetX);

    testGenerator->setBounds(generatorBounds);
}
```

Construction changes: `generateViewport` is built, `generatePanel` becomes its viewed component
(`setViewedComponent(generatePanel.get(), false)` — the editor keeps ownership), and the viewport
rather than the panel is added to `mainPanel`. `modulatorPanel->onMinimizeChanged = [this] { resized(); };`
is wired beside the other callbacks.

### Steps

- [x] **Test first**, extending `src/Tests/UnitTests/EditorLayoutTests.cpp`. The editor is
      constructible headlessly (`InitPresetTests` already builds a processor), so its arithmetic can
      be driven directly:
    - [x] `there is no dead band at any height` — sweep the editor's height from `minHeight` to
          `maxHeight` and assert the generator's bottom is within `generatorMargin` of its panel's
          bottom. **This is the finding, pinned.** It fails against today's code at every height.
    - [x] `the generator grows with the window` — at two heights 200 px apart, the generator's height
          differs by 200.
    - [x] `the generator never renders below its floor` — swept, including below `minHeight` (the
          viewport is asked to lay out at heights the constrainer would refuse, because a
          programmatic `setSize()` bypasses the constrainer and this is what makes that safe).
    - [x] `the keyboard strip is reserved and empty` — nothing is laid out in the bottom
          `keyboardStripHeight`.
    - [x] `the dock keeps its bottom edge when minimized` — minimize the dock, re-run `resized()`,
          and assert its bottom is still the editor's bottom minus the keyboard strip, and that the
          tab area grew by the difference.
    - [x] `no two regions overlap` — tab row, tab area, dock and keyboard strip tile the editor
          exactly, at every height in the sweep. The 2026-09-05 lesson is that a suite of
          single-component entries cannot see a composition; this is the arithmetic version of the
          same guard.
- [x] Watch them fail.
- [x] Rewrite `resized()`, add `layoutTabArea()`, build and wire the viewport.
- [x] Wire `onMinimizeChanged`.
- [x] Update `resized()`'s long comment about the dock being incompressible — it is now compressible
      by minimizing, and the reason the dock is taken off the bottom is no longer only about
      ordering. Keep the historical note about the 26 px overlap; that is why the test suite exists.
- [x] Run the unit suite.
- [x] Commit.

---

## Chapter 4 — Baselines, and the size nothing renders

- [x] Run `python scripts/run_screenshot_tests.py --details`. Expect movement in the AHDSR entries
      (the card is 26 px shorter, and its graph absorbs most of that at the 0.62 ratio) and in the
      generator composition entry (the generator is much taller).
- [x] **Approve the AHDSR card by eye specifically.** 26 px comes off a graph that was tuned by
      looking at it. If it reads as cramped, say so in Known issues rather than silently accepting —
      the card's internal ratios are a separate retune and are not this plan's to make.
- [x] Add a composition entry rendering the whole editor at **`minHeight`**. Nothing currently
      renders the editor at all, and this is the size the breakage appeared at. Restate the size as
      literals with a comment naming the constants it derives from, per the 2026-09-05 lesson — the
      harness has no editor to ask, and a half-derived size reads as authoritative while being
      neither.
- [x] Add a second composition entry at the default 1300 × 700.
- [x] Approve both.
- [x] Commit baselines separately from code.

---

## Chapter 5 — Documentation

- [x] `docs/human-documentation/src/PluginEditor.md` — the removal order and what it encodes, why the
      keyboard strip is reserved rather than drawn, why only the generate tab has a viewport and what
      that costs.
- [x] `docs/human-documentation/src/Graphics/Components/General/PanelComponent.md` — the minimize
      direction, and the two-owners problem the flag plus `getEffectiveHeight()` solves.
- [x] `docs/lessons.md`: a fixed-height dock whose contents already sum to its height cannot be
      shortened without shrinking a child, and JUCE clips children silently — so "make this panel
      10 % shorter" is a question about its contents, not about its height. Add via
      `scripts/manage_lessons.py`.
- [x] A second lessons entry: an editor-level layout with no test can ship a constant dead band and a
      generator at 49 px while every component baseline stays green. The fix that generalises is an
      arithmetic suite over the editor's own `resized()`, swept across heights.
- [x] `python scripts/check_doc_links.py` and `python scripts/check_comments.py`; both 0.
- [x] Commit.

---

## Conventions that apply

- **`docs/conventions.md` → Code comments**, three surfaces.
- **Derived constants are declared after what they are made of** — the existing rule `minHeight`
  already follows, and this plan extends it.
- **Delete a constant when its purpose goes.** `generatorOffsetY` and `generatorHeightReduction`
  exist only to create the dead band.
- **A composition entry needs every resource its children need** (2026-09-05 lesson) — the editor
  entry poses a full processor, so the generator's waveform block has a real `AudioTap`.
- **Restate a composition's size as literals with a comment naming its constants**, rather than
  half-deriving it.

---

## Known issues

- **The horizontal dead space is untouched.** `generatorOffsetX` is 5 and `generatorWidthReduction`
  is 100, so the generator gives up 95 px on its right at every width — the horizontal twin of the
  band this plan removes. Left alone deliberately: the finding was about height, and the space on
  the right may be wanted for something. Worth a decision in a later interface pass.
- *(Append anything else found while implementing.)*
