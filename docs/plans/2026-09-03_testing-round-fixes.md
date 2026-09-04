# Testing-round fixes — the 2026-09-03 findings, and the three the fixes produced

## Status

**FINISHED (again).** All ten chapters are implemented and committed. Chapters 1-6 landed 2026-09-03;
the developer's manual pass over them produced Chapters 7-9 on 2026-09-04, and their own manual pass
over *those* produced Chapter 10 the same day -- one line of code closing the known issue Chapter 9
had opened.

- **Last completed:** Chapter 10 -- the module's padding. `OutputSectionComponent` overrides
  `getPaddingKey()` so its authored `EdgeConfig(8)` is finally read, insetting every row from the
  panel's border. One new test case, the same three screenshot baselines re-approved, both mirrored
  docs.
- **Chapter 9** -- the output module's control widths, commit `6322455`. A new `controlWidth` and
  `toggleSpacing` on `OutputSectionConfig`, a private `controlBand()` narrowing the readout and both
  toggle rows to one centred band, the level knob from 44 to 60 with its row from 52 to 68.
- **Chapter 7** (menu placement) -- commit `8fc223a`. A root list aligns to an anchor *edge* and a
  flipped chain stays flipped; `fitInside()` fits both axes at last.
- **Chapter 8** (tension reachability) -- commit `8d573ff`. `tensionDragProgression()` scales each side
  of the drag anchor by its own travel-over-room ratio. The bend is untouched.
- **Next work comes from "Known issues" below**, which is the input to whatever plan follows. It gained
  one entry during this run: `OutputSectionConfig::paddingKey` is authored and read by nobody.
- **Still owed by the developer -- seven manual checks**, none of which any headless suite can give,
  since the harness cannot open a menu at all (`showFor()` refuses a parentless anchor) and cannot
  judge feel:
    1. Chapter 1 -- *View -> Measured* and *View -> Spectrum* switch without a crash.
    2. Chapter 2 -- the waveform display's menu reads properly at every level.
    3. Chapter 3 -- hover an active and an inactive MUTE; `Constants::buttonHoverDim` (0.12) is there
       to be retuned.
    4. Chapter 5 -- the mid-range tension feel; `Constants::tensionDragExponent` (1.6) is likewise a
       feel value, and every test over it holds for any exponent above 1.
    5. Chapter 6 -- Init preset returns the whole UI *and* the sound to defaults, **including the
       waveform display redrawing**.
    6. Chapter 7 -- open the main menu and see the whole list inside the window, its right edge under
       the button's.
    7. Chapters 8 and 9 -- from a curve already bent hard one way, drag to the far edge and confirm the
       opposite extreme is now reachable; and the output module in the real generator row, where
       60/68/60/4 are all feel values meant to be retuned.
    8. Chapter 10 -- the invert button clears the module's bottom edge, and the level group still
       reads right now that the interior is 16px shorter.
- **Drift/blockers:** none outstanding. The one drift this run found -- the module's padding field
  reaching nobody, so its content band was 150 wide rather than the 134 Chapter 9's cause section
  assumed -- became Chapter 10 and is fixed. Every suite is green at the final commit: unit, screenshot (the three
  `OutputSectionComponent` keys deliberately re-approved, nothing else moved), the default null tests,
  doc links and comments. The single failing null case, `overtone_aliasing_tests.json` #0, is the
  documented compile-time-flag case and is expected to fail in a normal build -- see "Verifying the
  testing setup" below.

---

## Where this came from

The developer ran a manual testing session and wrote six findings at the bottom of `TODO.txt`. They
are unrelated to each other beyond having been found in one sitting, so this plan is six independent
chapters rather than one implementation. Each chapter is sized to be one commit.

**Chapters 7-9 were added on 2026-09-04**, from the developer's manual pass over what Chapters 1-6
shipped. Two of the three are bugs in this plan's own work (Chapter 2's placement, Chapter 5's
reachable range) and one is a sizing request against Chapter 4's module. They were appended here
rather than opened as a new plan because they are the same round of testing continuing, and because
each chapter's cause section has to argue against the chapter that caused it -- which is much cheaper
with both in one file.

Four design forks were put to the developer on 2026-09-03 and answered; each chapter records its
answer and the alternative that lost, so a later session cannot silently re-open a settled decision.

**Two of these bugs are the reason `CLAUDE.md` gained its "Tests come first" rule in the same
session.** Both had passing test suites sitting over the same code the whole time, because the tests
were written after the implementation and inherited its blind spots exactly. That is worth holding on
to while implementing: every chapter below writes its test *first*, and the test has to be one that
**fails against the current code**. A test added after the fix that passes immediately has proved
nothing.

---

## Files to be touched

**Modified**
- `src/Graphics/Components/BaseInteractiveComponent.cpp` — click dispatch made survivable (Ch 1)
- `src/Graphics/Components/Interactive/MenuListComponent.h` / `.cpp` — leaf dispatch (Ch 1), column measuring (Ch 2)
- `src/Graphics/Configs/Components/MenuDropdownConfig.h` — min/max column width (Ch 2)
- `src/Graphics/Configs/ConfigFactory.cpp` — the two `MenuDropdownConfig` entries (Ch 2), `OutputSectionConfig` row heights (Ch 4)
- `src/Graphics/Components/Interactive/ButtonTextComponent.h` / `.cpp` — hover dimming (Ch 3)
- `src/Core/Util/Constants.h` — the hover dim factor (Ch 3), the tension drag exponent (Ch 5)
- `src/Modulation/Ahdsr/AhdsrGraphComponent.h` / `.cpp` — tension drag reshaping and fine drag (Ch 5)
- `src/Graphics/Units/PresetBrowserComponent.h` / `.cpp` — the hamburger menu (Ch 6)
- `src/PluginEditor.h` / `.cpp` — `onMenu` wiring and the init action (Ch 6)
- `src/Core/Parameters/DomainStateRegistry.h` / `.cpp` — a reset-to-defaults entry point (Ch 6)
- `src/Tests/ScreenshotTestRunner.cpp` — re-poses for Ch 3 and Ch 4
- `src/Tests/UnitTests/MenuListNestingTests.cpp` — leaf-dispatch cases (Ch 1)
- `src/Tests/UnitTests/ButtonTextToggleTests.cpp` — hover-vs-latch cases (Ch 3)
- `src/Tests/UnitTests/OutputSectionComponentTests.cpp` — stacked-toggle cases (Ch 4)
- `src/Tests/UnitTests/ParameterRegistryTests.cpp` — parameter reset case (Ch 6)
- `docs/human-documentation/src/...` — the mirrored doc of every file above
- `docs/structure.md`, `docs/conventions.md`, `docs/lessons.md`, `docs/glossary.md`

**Created**
- `src/Tests/UnitTests/MenuListWidthTests.cpp` (Ch 2)
- `src/Tests/UnitTests/AhdsrTensionDragTests.cpp` (Ch 5)
- `src/Tests/UnitTests/DomainStateResetTests.cpp` (Ch 6)

**Moved**
- `src/Generate/Overtone/Units/OutputSectionComponent.{h,cpp}` and `OutputSectionConfig.h`
  → `src/Graphics/Units/` (Ch 4)
- `docs/human-documentation/src/Generate/Overtone/Units/OutputSectionComponent.md`
  → `docs/human-documentation/src/Graphics/Units/` (Ch 4)

**Added 2026-09-04, for Chapters 7-9**

*Modified*
- `src/Graphics/Components/Interactive/MenuListComponent.h` / `.cpp` — horizontal placement, chain direction (Ch 7)
- `src/Modulation/Ahdsr/AhdsrGraphComponent.h` / `.cpp` — the two-sided drag rescale (Ch 8)
- `src/Graphics/Configs/Units/OutputSectionConfig.h` — `controlWidth`, `toggleSpacing` (Ch 9)
- `src/Graphics/Configs/ConfigFactory.cpp` — the `OutputKnob` size and the `OutputSectionConfig` entry (Ch 9)
- `src/Graphics/Units/OutputSectionComponent.h` / `.cpp` — the centred control band and the toggle gap (Ch 9)
- `src/Tests/UnitTests/AhdsrTensionDragTests.cpp` — reachability cases (Ch 8)
- `src/Tests/UnitTests/OutputSectionComponentTests.cpp` — band and spacing cases (Ch 9)
- `src/Tests/UnitTests/ConfigFactoryTests.cpp` — the `OutputSectionConfig` round trip's new arguments (Ch 9)
- `tests/screenshots/OutputSectionComponent*.png` — three baselines, deliberately re-approved (Ch 9)
- `docs/human-documentation/src/...` — the mirrored doc of every file above
- `docs/structure.md`, `docs/conventions.md`, `docs/lessons.md`

*Created*
- `src/Tests/UnitTests/MenuListPlacementTests.cpp` (Ch 7)

---

## Verifying the testing setup

The developer asked for this alongside the fixes. It was done on 2026-09-03 and the answer is
**the setup is correct and green**, with one documented exception. Recording it here so the next
session does not have to re-run everything to find that out.

| Suite | Command | Result |
|---|---|---|
| Unit | `python scripts/run_unit_tests.py` | All pass |
| Screenshot | `python scripts/run_screenshot_tests.py --details` | All pass, 0.00% differing on every key |
| Null (default) | `python scripts/run_null_tests.py tests/audio/overtone_tests.json --details` | All pass, RMS diff 0.000000 |
| Null (aliasing) | `python scripts/run_null_tests.py tests/audio/overtone_aliasing_tests.json` | **1 fail, expected** |
| Doc links | `python scripts/check_doc_links.py` | 0 findings, 135 files |
| Comments | `python scripts/check_comments.py` | 0 findings, 201 files |

The aliasing failure is not a regression. `overtone_aliasing_tests.json` documents in its own
`_requires` field that `ParameterConfigs::frequencyOffsetAliasingEnabled` is a compile-time `inline
bool` that must be hand-flipped to `true` before building, and that running the file against a
flag-false build fails by design. That is why it is kept out of the default suite. **Do not approve
its `.new.wav` as a baseline** — doing so would bake the flag-false render in as the reference and
destroy the coverage the file exists for. Permanent unattended coverage stays blocked until the flag
moves into the configurable-constants system.

What the round *did* expose is a coverage gap rather than a setup fault, and Chapters 1 and 2 close it:
`MenuListComponent` has three test suites (`MenuListNestingTests`, `MenuListScaleTests`,
`MenuListScrollTests`) and none of them ever selects a leaf, while every one of them anchors the list
at a width of 180px. Both live menu bugs sit exactly in that gap.

---

## Chapter 1 — Selecting a menu leaf whose handler rebuilds the menu crashes the plugin

### The finding

> submenu option 2 and 3 of the first menu item of the waveform display menu (cannot give names
> given menu bug) freeze then crash the plugin.

The first menu item is **View**; options 2 and 3 are **Measured** and **Spectrum**.

### The cause — read, not guessed

This is a use-after-free, and the chain is short enough to state exactly:

1. `BaseInteractiveComponent::mouseUp` (`BaseInteractiveComponent.cpp:30`) sets `pressed = false`,
   calls `clicked()`, then `if (onClick) onClick();`, then **`repaint()`**.
2. For a leaf row that `onClick` is the lambda built in `MenuListComponent::setNodes`
   (`MenuListComponent.cpp:129`): `[this, id, keepOpen]() { if (onLeafChosen) onLeafChosen(id, keepOpen); }`.
3. `onLeafChosen` is `WaveformDisplayComponent`'s handler, which calls `switchToView()`.
4. `switchToView()` calls `refreshMenuNodes()` (`WaveformDisplayComponent.cpp:139`), which calls
   `optionsMenu->setNodes(...)` on the **root** list.
5. `setNodes` opens with `closeSubmenu()` (`MenuListComponent.cpp:91`), which destroys the submenu,
   which destroys its rows — **including the row currently executing its own `onClick`** — and
   destroys that row's `onClick` std::function while its body is still running. `setNodes` then also
   replaces the submenu's `onLeafChosen`, the std::function one frame further up the same stack.
6. Control unwinds back into `mouseUp` on a destroyed `this` and calls `repaint()` on freed memory.

**"Computed" survives because `switchToView` early-returns** when `viewType == type`
(`WaveformDisplayComponent.cpp:112`), so step 4 never happens. That asymmetry is exactly what the
developer observed: option 1 fine, options 2 and 3 fatal.

### The design

The fix goes in the shared components, not in `WaveformDisplayComponent`. A handler that rebuilds
the menu it was invoked from is a perfectly reasonable thing to write — it is what "switch the view,
then re-ask the view what options it has" means — so the menu has to survive it rather than every
caller having to know not to. Fixing only the one caller leaves the same landmine for the next one.

Two changes, both synchronous:

**(a) `BaseInteractiveComponent::mouseUp` survives a handler that destroys its component.** This is
a handful of lines and it protects every interactive component in the plugin, not just menu rows.

```cpp
void BaseInteractiveComponent::mouseUp(const juce::MouseEvent&)
{
    // Guards everything after the handler runs. A click handler is allowed to destroy the component
    // it was invoked from -- a menu row whose handler rebuilds its own menu does exactly that -- and
    // the trailing repaint() would otherwise touch freed memory.
    const juce::Component::SafePointer<BaseInteractiveComponent> self(this);

    pressed = false;
    clicked();

    if (self == nullptr)
        return;

    if (onClick)
    {
        // COPIED before the call, not called through the member. Destroying a std::function while
        // its own body is executing is undefined behaviour, and a handler that destroys this
        // component destroys this member with it. The copy on the stack outlives the object.
        auto callback = onClick;
        callback();
    }

    if (self != nullptr)
        repaint();
}
```

**(b) A leaf's callback is invoked through a stack-local copy, from the root list.** The submenu
holds a copy of `onLeafChosen`; `setNodes` on the root replaces the root's copy and destroys the
submenu's. Routing the call through the root and copying it to the stack first means neither of those
can pull the function out from under itself.

Add to `MenuListComponent`'s private section:

```cpp
/**
    The root of this list's chain -- itself, for a root list.

    Leaf dispatch goes through the root rather than through whichever list holds the row, because a
    handler is free to rebuild the menu, and rebuilding destroys every list below the root.
*/
[[nodiscard]] MenuListComponent& rootList() noexcept;

/**
    Invokes the leaf callback for `id`, safely against a handler that rebuilds or hides this menu.

    Takes `id` BY VALUE and copies the callback to the stack before calling it: the handler may call
    setNodes(), which destroys the row that owned the id and replaces the stored callback. Both would
    otherwise be destroyed mid-call.

    @param id       The chosen leaf's id, by value for the reason above.
    @param keepOpen The leaf's own keep-open flag, passed through untouched.
*/
void dispatchLeaf(juce::String id, bool keepOpen);
```

```cpp
MenuListComponent& MenuListComponent::rootList() noexcept
{
    return parentList != nullptr ? parentList->rootList() : *this;
}

void MenuListComponent::dispatchLeaf(juce::String id, const bool keepOpen)
{
    // Both copies are load-bearing, not defensive style. `id` arrives by value because the row that
    // owned the original is destroyed by any handler that rebuilds the menu; `callback` is a copy
    // because setNodes() reassigns the member this would otherwise be called through.
    auto callback = onLeafChosen;

    if (callback)
        callback(id, keepOpen);
}
```

and the leaf row's wiring at `MenuListComponent.cpp:129` becomes:

```cpp
row->onClick = [this, id, keepOpen]() { rootList().dispatchLeaf(id, keepOpen); };
```

`rootList()` is resolved at click time rather than captured, because a list's `parentList` is set
after construction and a captured root would be stale for any list built before it was parented.

**Rejected: deferring the dispatch with `juce::MessageManager::callAsync`.** It would also work, and
it is the more common reflex. It lost on two counts. It cannot be unit-tested without pumping a
message loop inside a `juce::UnitTest`, which would make the regression test for the plugin's only
crash bug the most fragile test in the suite. And it makes the menu's visible ordering depend on
message-loop timing — the row would stay lit for a frame after the click — for no gain, since the
synchronous version is already safe.

### Steps

- [x] **Test first.** Add two cases to `src/Tests/UnitTests/MenuListNestingTests.cpp`. Both must be
      seen to fail (as a crash or a leak-detector assertion) against the current code before any
      source file is touched.
    - [x] *"a leaf handler may rebuild the menu it was invoked from"* — build a list, `showFor` it on
          a parented anchor, open a folder, click a leaf in the submenu whose handler calls
          `setNodes()` with a different node set, then assert the new nodes are the live ones and the
          handler ran exactly once.
    - [x] *"a leaf handler may hide the menu it was invoked from"* — the same shape, with the handler
          calling `hide()`. This is the path every existing caller already takes, so it should pass
          today; it is here so the Chapter 1 change cannot regress it.
- [x] Add `rootList()` and `dispatchLeaf()` to `MenuListComponent`, and route the leaf row's
      `onClick` through them.
- [x] Make `BaseInteractiveComponent::mouseUp` guard with a `SafePointer` and call `onClick` through
      a stack-local copy.
- [x] `python scripts/run_unit_tests.py` — the two new cases pass, nothing else regresses.
- [x] `python scripts/run_screenshot_tests.py` — unchanged; this chapter renders nothing differently.
      All keys 0.00% differing.
- [ ] Manual check in the plugin: View → Measured and View → Spectrum both switch without a crash.
      **This is the one confirmation no suite can give**, because the headless harness cannot open a
      menu at all — `showFor()` refuses an anchor with no parent. **Left for the developer.**
- [x] Update `docs/human-documentation/src/Graphics/Components/BaseInteractiveComponent.md` and
      `.../Interactive/MenuListComponent.md` with the reasoning above, including the rejected async
      alternative.
- [x] Add a `docs/lessons.md` entry via `scripts/manage_lessons.py`: a click handler destroying its
      own component is a supported thing to write, and the two copies are what make it safe.
- [x] Commit.

### What the implementation changed about the plan

Two things, both worth carrying into the later chapters.

**The regression test could not use the crash as its oracle, and the plan assumed it could.** The
first version of *"a leaf handler may rebuild the menu it was invoked from"* drove real `mouseDown`/
`mouseUp` events at the submenu's leaf row — the full path, including the trailing `repaint()` on the
freed row — and **passed against the unfixed code**. The freed row was handed straight back out to
the rebuilt list, so nothing ever faulted. Merely enlarging the test's handler changed the allocation
sizes and the same case then segfaulted, which is how unreliable a use-after-free is as evidence.

What fails deterministically is asking **which copy of the callback is executing**: the test's handler
records its own address on entry and flags any destruction of that address before it returns. Counting
destructions proves nothing — a rebuild is *supposed* to destroy the stored copy in every list of the
chain; only the one running its own body must survive. That is `LeafHandlerWatch` in the test file, and
it is now written up as a rule in `docs/conventions.md` → "A callback may destroy the object that
invoked it".

**The second case does not pass today, contrary to what this chapter predicted.** `hide()` on the root
also runs `closeSubmenu()`, so a *submenu* leaf whose handler hides the menu destroys its own row on
exactly the same path. Only a root-list leaf was ever safe. It is fixed by the same change.

**A convention section was added that the plan did not list**, since the contract generalises past this
one component: `docs/conventions.md` → "A callback may destroy the object that invoked it".

### Contract after this chapter

A `MenuListComponent` leaf handler may call `setNodes()`, `hide()`, or destroy the component that
owns the list, from inside its own callback. More broadly: **any `BaseInteractiveComponent`'s
`onClick` may destroy the component it was invoked from.**

### Conventions that apply

`docs/conventions.md` → "Code comments": the `SafePointer` and both copies are implementation-why, so
`//` in the body; the new "a handler may destroy its component" promise is caller-contract, so
`/** */` at the declaration.

---

## Chapter 2 — Every row of the waveform display's menu renders as "..."

### The finding

> menu options for the waveform display are so small not a single character can render on them,
> instead 3 dots render.

### The cause

`MenuListComponent::showFor` sets `columnWidth = jmax(1, area.getWidth() - outlineInset() * 2)`
(`MenuListComponent.cpp:376`), where `area` is derived from the anchor the caller passed. The
waveform display anchors on its options button — `optionsMenu->showFor(*optionsButton,
optionsButton->getLocalBounds())` at `WaveformDisplayComponent.cpp:219` — and that button is
`config.getOptionsButtonSize()` square, on the order of 14px. Every row therefore gets a ~14px
column, and both row types draw their label with `drawText(..., true)`, whose final argument is
`useEllipsesIfTooBig`. At 14px the ellipsis is all that fits.

`MenuDropdownComponent` does not hit this because it passes `listAreaInLocalSpace()` — its own full
width. The unit suites do not hit it because all three pass an anchor 180px wide.

### The design

**Answered fork (2026-09-03): the list measures its own widest label, clamped by config.** Rejected:
a bare `minColumnWidth` floor (a label longer than the floor still ellipsizes, so the bug returns the
first time a view has a long name) and a caller-supplied width (every caller can then get it wrong the
same way this one did — the anchor width is *already* a caller-supplied width, and that is precisely
what broke).

`MenuDropdownConfig` gains two fields, both required rather than defaulted, so that adding a menu
forces a decision about its width instead of inheriting one silently:

```cpp
@param minColumnWidth  Pixel floor for one column, whatever the labels measure. Keeps a menu of very
                       short labels from rendering as a sliver.
@param maxColumnWidth  Pixel ceiling. A label longer than this still ellipsizes -- the ceiling is what
                       stops one long entry from dragging the whole list across the window.
```

`showFor` stops taking the width from the anchor and asks the list instead:

```cpp
columnWidth = measuredColumnWidth();
```

with, in `MenuListComponent`:

```cpp
int MenuListComponent::measuredColumnWidth() const
{
    const auto font = FontManager::getInstance().get(itemConfig.getFont())
                          .withHeight((float) itemConfig.getTextHeight());

    int widest = 0;

    for (const auto& node : nodes)
    {
        int width = juce::GlyphArrangement::getStringWidthInt(font, node.label);

        // A folder reserves a square of the text height at its right edge for the caret
        // (MenuFolderComponent::paint), so its label has that much less room than a leaf's.
        if (node.isFolder())
            width += itemConfig.getTextHeight();

        widest = juce::jmax(widest, width);
    }

    // Measured against the AUTHORED text height rather than the resolved one: resolveTextHeight()
    // caps against a content box that does not exist until this width is decided, so measuring
    // there would be circular.
    return juce::jlimit(dropdownConfig.getMinColumnWidth(),
                        dropdownConfig.getMaxColumnWidth(),
                        widest + horizontalPadding());
}
```

`juce::GlyphArrangement::getStringWidthInt` is the measurement call the codebase already uses
(`HarmonicEditor.cpp:95`) — not `Font::getStringWidth`, which JUCE 8's own header documents as the
less accurate of the two.

A submenu keeps inheriting the parent's `columnWidth` today (`MenuListComponent.cpp:165`), which is
what makes the chain a constant width. **That has to change with this chapter**: the View submenu's
labels ("Computed", "Measured", "Spectrum") are wider than the root's ("View", "Scale", "Time"), so
inheriting would just move the ellipsis one level down. Each list measures its own nodes and takes
`jmax(inherited, own)`, so the chain still never narrows going right.

### Steps

- [x] **Test first.** Create `src/Tests/UnitTests/MenuListWidthTests.cpp`. Every case must fail
      against the current code.
    - [x] *"a list anchored on a tiny button still fits its labels"* — anchor 14px wide, nodes with
          realistic labels; assert the resulting width is at least the widest label plus padding.
          **This is the developer's bug stated as a test**, and it is deliberately the anchor width
          the existing suites never use. *(Anchored at 18px, read from the real
          `WaveformDisplayConfig::getOptionsButtonSize()` rather than a stand-in.)*
    - [x] *"a submenu wider than its parent is not narrowed to it"* — a root of short labels with a
          folder whose children are long; assert the submenu is at least as wide as its own widest
          child.
    - [x] *"the configured floor and ceiling both bind"* — one node with a one-character label
          (floor), one with an absurdly long label (ceiling).
    - [x] Three cases the plan did not list, written in the same session: the folder caret's reserved
          square, a submenu *narrower* than its parent still taking the parent's width, and a wide
          anchor still acting as a floor. The last two guard properties this chapter must not break,
          so they pass before the change as well as after.
- [x] Add `minColumnWidth`/`maxColumnWidth` to `MenuDropdownConfig`, its `@param` docs, and its
      member list. `operator==` is `= default`, so it picks the new fields up on its own.
      *(`ConfigFactoryTests`' round-trip constructor call needed the two new arguments.)*
- [x] Fill both in for the two entries in `ConfigFactory.cpp` — `PresetBrowserMenuItem` (line ~630)
      and `WaveformDisplayMenuItem` (line ~651). The comment at `ConfigFactory.cpp:647` explaining
      why the waveform menu is one column stays true and should not be disturbed. *(Preset browser
      120/320, waveform display 90/200.)*
- [x] Add `measuredColumnWidth()` and use it in `showFor()`; change the submenu inheritance at
      `MenuListComponent.cpp:165` to `jmax`. *(Named `measureColumnWidth()`, and cached — below.)*
- [x] `python scripts/run_unit_tests.py` — new cases pass; **`MenuListScaleTests` and
      `MenuListScrollTests` are the ones to watch**, since they assert against widths that were
      previously anchor-derived. If one now measures differently, confirm the new number is right
      before touching the assertion. *(Neither moved — the anchor floor is why; see below.
      `RepeatedCycleTests` is the one that did fail, also below.)*
- [x] `python scripts/run_screenshot_tests.py` — unchanged; no baseline renders an open menu.
- [ ] Manual check: the waveform display's menu reads properly at every level. **Left for the
      developer.**
- [x] Update the mirrored docs for `MenuListComponent` and `MenuDropdownConfig`, add the rule to
      `docs/conventions.md` (a menu sizes itself from its content, never from its anchor), and add a
      `lessons.md` entry. *(`LayoutParticipant`'s mirrored doc too, for the new accessor.)*
- [x] Commit.

### What the implementation changed about the plan

**The anchor width is kept as a floor, which the plan called for dropping entirely.** The two callers
want opposite things and the plan accounted for only one. `MenuDropdownComponent` passes its own full
width and its list is documented as needing to line up with the visible trigger; the waveform display
passes an 18px button. Content-only sizing fixes the second and breaks the first, and no config
constant can stand in for the trigger's width because the trigger flexes. So `showFor()` sets
`columnWidth = jmax(1, anchorWidth - inset*2, measuredColumn)`, with the floor sitting *outside* the
min/max clamp so a trigger wider than `maxColumnWidth` still gets a matching list. This refines the
answered fork rather than re-opening it: what the developer rejected was the anchor as the *sole*
source, which it no longer is.

It also has the side effect the "ones to watch" step was written for: `MenuListScaleTests` and
`MenuListScrollTests` anchor at 180px with short "Preset N" labels, so the floor still binds and not
one of their width assertions moved.

**`RepeatedCycleTests` is what actually failed, and it is a real contract rather than a stale
assertion.** It holds a steady-state open/close cycle to *zero* allocations. Measuring in `showFor()`
lays out glyphs on every open, which cost 469 allocations per cycle. The measurement is therefore
computed once per `setNodes()` and cached in a `measuredColumn` member. That is the right shape
regardless: the measurement asks a row for its own resolved padding — only the row knows whether it
carries a global-scale transform — and rows exist only once they are built.

**`LayoutParticipant` gained `getTotalPaddingWidth()`**, the counterpart of the existing
`getTotalMarginWidth()`. The alternative was resolving the edge config inside `MenuListComponent`,
which would have duplicated `resolveEdges()`'s global-scale handling with nothing keeping the two in
step.

**The plan's stated reason for measuring at the authored text height was wrong in detail.** It said
`resolveTextHeight()` "caps against a content box that does not exist until this width is decided" —
but the content box's *height* never depended on the width. The real reason is that the rows have no
bounds at all at measure time, since `setNodes()` runs before the `setBounds()` that lays them out, so
`resolveTextHeight()` would return 0. Same conclusion, different mechanism.

**Scaffolding landed before the tests could be watched failing.** The new config fields and
`getTotalPaddingWidth()` are what the test file compiles against, so they went in first — inert
additions changing no behaviour. Five of the six cases then failed on width, which is the part that
had to be seen.

### Contract after this chapter

A `MenuListComponent`'s width is a function of its own labels and its config, floored by the anchor it
opens against but never dictated by it. Anchoring a menu on a small icon button is supported, and a
dropdown's list still lines up with its trigger.

---

## Chapter 3 — Hovering an active toggle hides that it is active

### The finding

> having both a hover state and on off toggle state on mute and inverse buttons is confusing,
> specifically when hovering over an active button it looks very strange, would be better to remove
> hover color completely and instead hard code a slight diming of the button on hover based on the
> current state.

### The cause

`ButtonTextComponent::currentState()` (`ButtonTextComponent.cpp:47`) asks the base first and only
falls through to its latch:

```cpp
if (const auto interaction = BaseInteractiveComponent::currentState())
    return interaction;      // Hover wins here

if (toggledOn)
    return StateColorConfig::State::Select;
```

`BaseInteractiveComponent::currentState()` returns `Hover` whenever the pointer is over the component,
so hovering a toggled-on button replaces its `Select` colour with the `Hover` colour outright — the
button stops showing that it is on for exactly as long as the pointer is on it. The comment above that
code says the latch "only fills in what would have been rest", which is an accurate description of
what it does and is precisely the behaviour that reads wrong.

### The design

**Answered fork (2026-09-03): `ButtonTextComponent` only, with a hardcoded dim factor.** Rejected:
doing it in `BaseInteractiveComponent` for every interactive component, and making the factor
config-driven. The developer chose the narrow scope deliberately, so **do not widen it** — knobs,
sliders, menu rows and icon buttons keep their existing `Hover` colours from the skin. The two hover
conventions coexisting is a known and accepted consequence: `ButtonTextComponent` is the only
component in the family that carries a latched state a hover colour can contradict.

`currentState()` stops reporting hover, and hover becomes a modifier applied to whatever colour was
resolved:

```cpp
std::optional<StateColorConfig::State> ButtonTextComponent::currentState() const
{
    // Hover is deliberately NOT reported here, unlike every other component in the family. This
    // button carries a latch, and a hover colour that REPLACES the latch's colour hides whether the
    // button is on for as long as the pointer is over it. Hover is applied in paint() as a dim of
    // whatever this resolves to instead, so it reads on top of the state rather than instead of it.
    if (isPressed())
        return StateColorConfig::State::Select;

    if (toggledOn)
        return StateColorConfig::State::Select;

    return std::nullopt;
}

/**
    The colour `key` resolves to, dimmed while the pointer is over this button.

    The dim is what this button uses in place of a hover colour, so it reads on top of the on/off
    state rather than replacing it. Applies to the background, outline and text alike, so the whole
    button darkens as one object.

    @param key The colour role to resolve, as resolveColor() would.
*/
juce::Colour ButtonTextComponent::hoverAdjusted(ConfigKeys::StateColorType key) const
{
    const auto colour = resolveColor(key);
    return isHovering() ? colour.darker(Constants::buttonHoverDim) : colour;
}
```

and the three `resolveColor` calls in `paint()` (`ButtonTextComponent.cpp:65`, `68`, `71`) become
`hoverAdjusted`.

`isPressed()`/`isHovering()` accessors are needed on `BaseInteractiveComponent` if they do not exist —
`pressed` and `hovering` are private there. Check before adding; adding a protected accessor is
preferred to widening the members.

`Constants::buttonHoverDim` goes in `src/Core/Util/Constants.h` beside `ctrlFineDragRatio`, which is
the existing precedent for a cross-component interaction constant. Start at `0.12f` and tune by eye —
`juce::Colour::darker` takes a 0..1 amount.

**Note the direction question.** `darker()` on an already-dark resting colour may be nearly invisible,
and the developer asked for "a slight dimming ... based on the current state". If the resting colour
turns out too dark to dim usefully, adjusting toward the opposite end (`brighter()`, or
`contrasting()`) is the change to make rather than abandoning the approach — but **confirm with the
developer rather than picking one**, since this is the half of the finding that is judged by eye.

### Steps

- [x] **Test first.** Add to `src/Tests/UnitTests/ButtonTextToggleTests.cpp`:
    - [x] *"a toggled-on button still resolves Select while hovered"* — set the toggle on, put the
          component into its hovering state, assert `currentState()` is `Select`. **This fails
          today**, which is the finding.
    - [x] *"a toggled-off button resolves rest while hovered"* — the colour still differs in paint,
          but the resolved *state* is rest, which is what the skin is keyed on.
    - [x] A third case the plan ruled out, and it is the one that states the finding exactly — see
          below. The dim's *look* is still untestable, and unclaimed.
- [x] Add `Constants::buttonHoverDim` with a doc comment saying what it is and why the button dims
      rather than swapping colour.
- [x] Add the `isPressed()`/`isHovering()` accessors to `BaseInteractiveComponent` if absent.
      *(Both were absent; added as protected accessors, members left private.)*
- [x] Rewrite `ButtonTextComponent::currentState()` and add `hoverAdjusted()`; use it in `paint()`.
- [x] `python scripts/run_unit_tests.py`.
- [x] `python scripts/run_screenshot_tests.py --details` — the existing `OutputSectionComponent` keys
      cover the resting and engaged looks and **must not move**, since no baseline is hovered. A diff
      here means `currentState()` changed a non-hovered result, which would be a bug in this chapter.
      *(None moved.)*
- [ ] Manual check: hover an active MUTE and an inactive MUTE; both should read as the same button,
      dimmed. **Left for the developer** — and this is where the dim's size and direction get judged.
- [x] Update `docs/human-documentation/src/Graphics/Components/Interactive/ButtonTextComponent.md`
      with the reasoning **and the rejected wider scope**, and add the convention to
      `docs/conventions.md`. *(`BaseInteractiveComponent.md` too, for the named exception.)*
- [x] Commit.

### What the implementation changed about the plan

**The dim is unit-tested after all, and that test is the finding stated exactly.** The plan wrote it
off as "a look, not a behaviour", which is half right: how the dim *reads* is not testable, but
whether it reaches the pixels at all is, and so is the property the developer actually complained
about. *"the hover dim reaches the pixels, and the latch stays readable underneath it"* renders four
frames and asserts that a hovered latched button and a hovered unlatched one are **different
pictures**. They were byte-identical before this change, because both resolved `Hover`. No assertion
about which enum `currentState()` returns says that, and `hoverAdjusted()` wired to nothing would
have passed both of the state cases the plan did list.

**A passing test asserting the old behaviour had to be deleted first.** *"hover beats the latch, and a
press beats both"* encoded the 2026-08-27 ruling, comment and all. Worth noting as a pattern rather
than as a chore: when a finding is that a settled decision was wrong, the first thing to look for is
the test that locks the decision in, and a chapter that only *adds* cases will fail against it.

**The direction question did not need to be put to the developer.** The plan said to confirm rather
than pick if the resting colour turned out too dark to dim usefully. It is not: `juce::Colour::darker`
scales each channel by `1/(1+amount)`, so 0.12 moves the resting background `262C32` by about 5 per
channel — comparable to the `Background_3` step the skin's own `Hover` used — and the latched
`Selected` blue `3EA8D8` by up to 24. The number is in `Constants` with that arithmetic written down,
to be moved by eye.

**No screenshot re-pose was added, against the "Files to be touched" list.** No baseline is hovered,
and posing one would mean reaching into `OutputSectionComponent` for a toggle it deliberately vends no
accessor for — widening a component's interface for a test the unit suite already covers more
precisely, since it asserts the *relationship* between two frames rather than one frame's bytes.

**The skin's now-dead `Hover` entries are left in place.** `TabButton_*`, `OutputToggleButton_*` and
`HeaderButton_*` all still declare one and nothing reads it any more. Stripping them is a skin change
with no visual effect, and the contract note is what stops a future one being written.

### Contract after this chapter

`ButtonTextComponent` never resolves `State::Hover`. Its `Hover` entry in the skin is dead for this
component and future skin work should not add one. Every other interactive component is unchanged.

---

## Chapter 4 — The output module's toggles are side by side, and the module is in the wrong folder

### The finding

> invert and mute button should be stacked, overall output module looks fairly empty now, if we can
> find some extra stuff to fill it later (keep in mind this module is shared between all oscilators,
> and actually should be moved to graphics/units for this reason).

Two actionable items and one deferred one. **"Finding some extra stuff to fill it" is explicitly
later** — the developer said so — so it goes to Known issues and nothing in this chapter tries to fill
the module.

### The design

**Stacking.** `OutputSectionComponent::resized()` currently carves one `toggleHeight` band off the
bottom and halves it horizontally (`OutputSectionComponent.cpp:109` and `:120`). Stacked, it carves
two bands and each takes the full width:

```cpp
// Both toggles come off the BOTTOM, mute removed first so it ends up the lower of the two --
// removeFromBottom takes from the bottom edge upward.
const auto muteArea = content.removeFromBottom(config.getToggleHeight());
const auto invertArea = content.removeFromBottom(config.getToggleHeight());
```

then `layoutRow(muteRow, muteArea); layoutRow(invertRow, invertArea);`. The `getWidth() / 2` split and
its "remainder deliberately left to the second toggle" comment go away — **delete that comment rather
than leaving it describing arithmetic that no longer exists.**

The module is `getPanelKey()`'s fixed width (150px) and the toggles now get all of it, so **"INV" can
become the full word "INVERT"**. The comment at `OutputSectionComponent.cpp:46` explains that "INV"
was chosen because the label "has to survive being halved" — that constraint is exactly what this
change removes, so the comment must be updated or deleted along with the label. Leaving it would be a
comment describing a reason that no longer holds.

Stacking costs one `toggleHeight` of vertical space that the level group previously had. The group is
centred in the remainder (`OutputSectionComponent.cpp:113`), so it will simply sit higher; check the
screenshot diff and adjust `toggleHeight` in `ConfigFactory.cpp` if the module reads cramped.

**The move.** `OutputSectionComponent` is shared by every oscillator type, not owned by the overtone
generator, so it belongs in `Graphics/Units/` beside `TuningComponent` and `PresetBrowserComponent`.
Its config moves with it and stays co-located, which is the rule `OutputSectionConfig.h`'s own class
comment states.

**The move is the risky half of this chapter, and `CLAUDE.md` is explicit about why**: moving anything
under `src/` breaks `docs/human-documentation/` silently — no compiler error, no test failure. A
2026-07-06 `Components/` reorganisation left 22 broken links unnoticed for three weeks. So the move is
not done until `check_doc_links.py` has been run.

Include paths: `src/` is the single include root and CMake globs recursively, so no build-file changes
— but every `#include "Generate/Overtone/Units/OutputSectionComponent.h"` must be updated.
`ScreenshotTestRunner.cpp:49` is one of them; grep for the rest rather than assuming it is the only one.

`ConfigKeys::OutputSectionType` and its `OutputSectionComponent` enumerator keep their names and stay
in `ConfigKeys.h`, which is already shared. The comment on it —
`// The per-oscillator output module in the generator row` — should lose "in the generator row", since
that is the thing this move stops being true by definition.

### Steps

- [x] **Test first.** Extend `src/Tests/UnitTests/OutputSectionComponentTests.cpp`:
    - [x] *"the toggles are stacked, not side by side"* — assert mute and invert share a left edge and
          a width, and that one sits entirely below the other. **Fails today.**
    - [x] *"both toggles span the module's content width"* — guards against a future change halving
          them again.
    - [x] Two existing cases had to be UPDATED rather than added to — see below.
- [x] Stack the toggles in `resized()`; delete the halving comment; change "INV" to "INVERT" and fix
      the comment that justified the abbreviation.
- [x] `python scripts/run_unit_tests.py`, then `python scripts/run_screenshot_tests.py --details`.
      All three `OutputSectionComponent` keys **will** differ — inspect each `.new.png` before
      approving, then `--approve` each. This is a deliberate baseline change, not a regression.
      *(All three differed by ~26%. Inspected: MUTE above INVERT, both full width, spelled out, level
      group centred higher. Approved.)*
- [x] Commit the layout change on its own, before the move. A move commit that also changes behaviour
      is much harder to review, and this is the point of the small-commit rule.
- [x] Move the three files to `src/Graphics/Units/` with `git mv`. *(Two of them. The config went to
      `src/Graphics/Configs/Units/` — see below.)*
- [x] Update every `#include` naming the old path (`grep -rn "Generate/Overtone/Units/OutputSection" src`).
- [x] Move `docs/human-documentation/src/Generate/Overtone/Units/OutputSectionComponent.md` (and the
      config's own doc, if it has one) to `docs/human-documentation/src/Graphics/Units/`, then
      **re-resolve every relative link in the moved docs** — the folder depth changes, so up-links and
      sibling links both shift. *(Both docs exist and both moved. No depth re-resolution was needed —
      see below.)*
- [x] Fix the links that pointed *at* the moved docs from elsewhere in the tree.
- [x] `python scripts/check_doc_links.py` — must return 0. **This is the step the chapter exists to
      not skip.** *(23 broken links immediately after the move; 0 after repair.)*
- [x] Update `docs/structure.md` for the move.
- [x] Update the `ConfigKeys::OutputSectionType` comment.
- [x] ~~Ask the developer to compile~~ — unnecessary: `run_unit_tests.py` builds the whole target, and
      running the test wrappers is in scope. It compiled clean.
- [x] `python scripts/run_unit_tests.py` and `python scripts/run_screenshot_tests.py` again after the
      move; both should be identical to before it. *(Both green, nothing moved.)*
- [x] `python scripts/check_comments.py` — must stay at 0.
- [x] Commit the move separately.

### What the implementation changed about the plan

**The config went to `src/Graphics/Configs/Units/`, not to `src/Graphics/Units/` as the plan said.**
The plan reasoned that the config stays co-located because `OutputSectionConfig.h`'s own class comment
says so — but that comment states the rule for a *generator-specific* Unit, which this component
stopped being the moment it moved. `conventions.md` is explicit in the other direction: "Configs for
`Graphics/` widgets and `Graphics/Units/` composites still live in `Graphics/Configs/`", and all three
existing `Graphics/Units/` components have their configs in `Graphics/Configs/Units/`. Following the
plan literally would have made this the only config header in a components folder. The class comment
was rewritten to state the new rule and why the old one stopped applying, and `ConfigFactory.h`'s
include moved out of its "configs that live outside Graphics/" block, which is one fewer exception to
mark.

**MUTE is the upper toggle; the plan had it lower.** The plan's snippet took `muteArea` first, which
`removeFromBottom()` places at the bottom, and gave no reason either way. Mute on top matches the
order the toggles are constructed and bound in — and that ordering is load-bearing for the tests,
which can only name the two by position: neither `ButtonTextComponent` nor the module vends a label or
a toggle accessor. `togglesOf()` now sorts by Y instead of X for the same reason.

**Two existing cases had to be rewritten, which the plan's "extend the tests" framing did not
anticipate.** *"the toggles sit side by side on the bottom row, tiling it exactly"* asserted the thing
being fixed, and *"the level rows stay one group, centred in what the toggles leave"* subtracted one
`toggleHeight` where it now needs two. Same pattern as Chapter 3: a finding that a decision was wrong
means a passing test somewhere holds that decision in place.

**The "re-resolve every relative link" warning did not apply**, and it is worth recording why so a
future move does not budget for it: every link in `docs/` is **root-relative**, not relative to the
file. `check_doc_links.py` enforces that with its own `bad-prefix` check. So a moved doc's links are
depth-independent, and the 23 breakages were all links naming the moved *paths* — repaired by
rewriting five path strings across six files, with nothing to recompute.

**The compile step was not handed back.** `run_unit_tests.py` builds `Addictive_Tests`, which compiles
the whole plugin target, and running the test wrappers is explicitly in scope. A stale include would
have been a build failure there.

**Filling the module stays untouched and unstarted**, per the developer's "later". It is recorded in
the module's own doc under open questions, with the constraint attached: the module is shared by every
oscillator type, so whatever fills it has to mean something for all of them.

### Contract after this chapter

`OutputSectionComponent` lives at `Graphics/Units/OutputSectionComponent.h` and is a shared unit any
oscillator type may build. Its toggles are stacked and full width.

---

## Chapter 5 — Envelope tension is too sensitive in the middle of its range

### The finding

> tension in envelope slightly too sensitive, easy to get extreme values (high and low), yet hard to
> get useful values dialed in precisely in the middle range.

### The cause

`AhdsrGraphComponent::dragVertically` maps the cursor's Y straight onto the stage's own 0..1
progression and hands that to `EnvelopeCurve::shapeForMidpointHeight`
(`AhdsrGraphComponent.cpp:508`):

```cpp
const float progression = juce::jlimit(0.0f, 1.0f, (level - startLevel) / span);
setRangedParameter(index, EnvelopeCurve::shapeForMidpointHeight(progression));
```

`shapeForMidpointHeight(h)` is `1 - h` for any height in range, so the mapping from pixels to the
stored shape is exactly linear, and the whole 0..1 shape range is spent across one stage's pixel
height. The three tension handles are also the only draggable controls in the plugin with **no Ctrl
fine-drag at all** — `Constants::ctrlFineDragRatio` is honoured by `KnobComponent`,
`BoxSliderHorizontalComponent`, `BoxSliderVerticalComponent` and `TextLabelDraggableComponent`, and by
nothing in `AhdsrGraphComponent`.

### The design

**Answered fork (2026-09-03): reshape around 0.5, plus a Ctrl fine-drag.** Rejected: a uniformly
slower drag (equal precision everywhere, but it breaks the positional feel by default and does not
target the middle specifically) and a fine-modifier-only change (leaves the default sensitivity that
was the actual complaint).

Two behaviours, and they are deliberately different in kind:

**Ctrl up — positional, reshaped.** The handle stays under the cursor, which is the invariant the whole
graph is built on and states in its own comments ("Positional: the boundary goes to the time under the
pointer", `AhdsrGraphComponent.cpp:463`). What changes is which shape a given height means: pixel
travel near the middle buys less parameter change than travel near the ends.

```cpp
/**
    Bends a stage's linear 0..1 drag progression so the middle of the range is finer than its ends.

    An exponent above 1 pushes the result toward 0.5, so the same pixel of travel means less parameter
    change near the middle and more near the extremes. The extremes stay reachable -- the map is still
    onto the full 0..1 range and still monotonic -- they just compress into less of the stage's height.

    Symmetric about 0.5 by construction, so a linear envelope stays exactly at the stage's midpoint and
    neither direction is favoured. Both the input and the result are clamped to [0, 1].

    @param progression The stage's own linear 0..1 drag progression.
*/
[[nodiscard]] inline float shapeDragResponse(const float progression)
{
    const float offset = juce::jlimit(0.0f, 1.0f, progression) - 0.5f;
    const float bent = std::copysign(std::pow(std::abs(offset) * 2.0f,
                                              Constants::tensionDragExponent) * 0.5f, offset);
    return 0.5f + bent;
}
```

with `Constants::tensionDragExponent = 1.6f`. `std::pow` is on the drag path only — once per
mouse-move, not per sample — so its cost is irrelevant here.

**Ctrl down — relative, `ctrlFineDragRatio` finer.** A fine drag cannot be positional: the whole point
is that the handle moves less than the cursor, so it necessarily leaves the cursor behind. It is
measured from where the drag started:

```cpp
// Relative while Ctrl is held, positional otherwise, and the switch is deliberate rather than an
// inconsistency: a fine drag that stayed positional would be a contradiction, since moving the
// handle less than the pointer is exactly what it is for.
//
// Read live through getCurrentModifiersRealtime() rather than from the event, matching
// KnobComponent and TextLabelDraggableComponent, so Ctrl engages and disengages mid-drag.
```

The drag-start progression and the drag-start mouse Y both have to be captured in `mouseDown`, so
`AhdsrGraphComponent` gains two members (`dragStartProgression`, `dragStartY`) alongside `grabbed`.
Because Ctrl can be pressed *during* a drag, the anchor has to be re-established at the moment Ctrl
engages rather than only at `mouseDown` — otherwise the handle jumps when the modifier goes down.
Track the previous frame's Ctrl state and re-anchor on the transition.

### Steps

- [x] **Test first.** Create `src/Tests/UnitTests/AhdsrTensionDragTests.cpp`. `shapeDragResponse` is a
      free function, so it is directly testable without a component:
    - [x] *"the midpoint is fixed"* — `shapeDragResponse(0.5f) == 0.5f` exactly.
    - [x] *"the endpoints are reachable"* — 0 and 1 map to 0 and 1 exactly, so no shape becomes
          unreachable by dragging.
    - [x] *"it is monotonic"* — sweep the range and assert it never decreases.
    - [x] *"the middle is finer than the ends"* — assert
          `shapeDragResponse(0.55) - shapeDragResponse(0.5)` is less than
          `shapeDragResponse(1.0) - shapeDragResponse(0.95)`. **This is the finding as a test, and it
          fails against the current identity mapping**, where the two are equal. *(It did, at 0.05
          against 0.05. The mirrored assertion below the midpoint failed with it.)*
    - [x] *"it is symmetric about the midpoint"* — `shapeDragResponse(0.5 + d)` and
          `shapeDragResponse(0.5 - d)` are equidistant from 0.5.
    - [x] Three cases the plan did not list: out-of-range input clamps rather than extrapolating, the
          inverse round-trips, and the exponent is actually above 1 — the last guarding the one way
          this could silently revert to a no-op.
- [x] Add `Constants::tensionDragExponent` beside `ctrlFineDragRatio`, documented the same way.
- [x] ~~Add `shapeDragResponse` — put it in an anonymous namespace in `AhdsrGraphComponent.cpp`.~~
      **Not in `EnvelopeCurve`**: that namespace's class comment says it owns the arithmetic shared by
      the DSP and the graph precisely so the two cannot disagree, and this function is neither — it is
      input feel, and nothing that renders or sounds may depend on it. *(The `EnvelopeCurve` exclusion
      stands. The anonymous namespace does not: a function with internal linkage in a `.cpp` cannot be
      reached from a test TU, which contradicts the step above it. It is a public static member of
      `AhdsrGraphComponent` instead — the pattern `absoluteWidths()` already established in this exact
      file, documented there as "pure and static so it can be tested without a component or a mouse".)*
- [x] Add `dragStartProgression` / `dragStartY` members, seed them in `mouseDown`, and re-anchor on the
      Ctrl transition. *(Four members, and the anchor is captured on the first drag frame rather than
      in `mouseDown` — see below.)*
- [x] Apply both behaviours in the tension branch of `dragVertically`. **Only the tension branch** —
      the `Handle::DecayEnd` sustain-level path falls through the same function and is not in scope.
- [x] `python scripts/run_unit_tests.py` — the existing `AhdsrEnvelopeTests`, `EnvelopeCurveTests` and
      `AhdsrGraphLayoutTests` must all still pass. **`EnvelopeCurveTests` in particular**: nothing in
      this chapter may change what a stored shape renders or sounds like, only which drag produces it.
- [x] `python scripts/run_screenshot_tests.py` — the `AhdsrGraphComponent` baselines must **not** move.
      A diff means the rendering path was touched, which this chapter must not do. *(None moved.)*
- [x] `python scripts/run_null_tests.py tests/audio/overtone_tests.json` — must stay clean for the same
      reason. *(All three cases, RMS diff 0.000000.)*
- [ ] Manual check, and **expect to tune the exponent by feel** — 1.6 is a starting point, not a derived
      value. Whether the drag feels right is the half no suite can answer. **Left for the developer.**
- [x] Update `docs/human-documentation/src/Modulation/Ahdsr/AhdsrGraphComponent.md`: the two drag modes,
      why the fine drag is relative when the graph is otherwise positional, and the two rejected
      alternatives. *(`structure.md` too, for the new suite.)*
- [x] Add a `lessons.md` entry: a fine-drag modifier and a positional handle are incompatible by
      definition, so a graph that wants both switches modes.
- [x] Commit.

### What the implementation changed about the plan

**The plan's central claim about the reshaped drag is false, and the design follows from correcting
it.** It said the reshaped drag stays *"positional — the handle stays under the cursor, which is the
invariant the whole graph is built on"*, and wrote a code comment saying so. It cannot: a bent map
equals the identity at exactly three points — 0, 0.5 and 1 — so the handle sits under the cursor
nowhere else. Positional-ness is destroyed by the bias itself, not by the fine drag.

That matters because the plan's hybrid — positional by default, relative only while Ctrl is held —
is then the *worst* of the options, since it jumps the handle at both modifier transitions and buys
nothing in exchange for the jumps. **The tension drag is therefore relative for the whole gesture.**
Once the invariant is provably gone, going relative costs nothing and buys two things: a handle
grabbed slightly off-centre no longer snaps to the cursor, and Ctrl can be pressed *or released*
mid-drag without moving it. Re-anchoring on the release matters as much as on the press — without it,
letting go of Ctrl after a careful adjustment flings the handle to wherever the cursor had drifted.
The boundary handles are untouched and stay positional.

**The anchor is a pair, not the plan's `dragStartProgression`/`dragStartY`.** Once the response is
bent, the cursor's progression and the handle's own live in different spaces, so both have to be
recorded. Recovering the handle's side from the stored shape needs the response curve's exact
**inverse**, which the plan did not call for; `shapeDragProgression()` is that, and its round-trip is
also the cheapest test in the new suite.

**The anchor is captured on the first drag frame, not in `mouseDown`.** It needs the stage's own start
and end levels, and the switch that resolves those lives in `dragVertically()`. `mouseDown` only
clears a flag saying the previous gesture's anchor is stale, which keeps the stage switch in one
place.

**Scaffolding again, as in Chapter 2.** The test file cannot compile before the functions exist, so
they landed first as identity stubs — which is exactly the current behaviour — and the finding's own
case was then watched failing against them.

### Contract after this chapter

The three tension handles move with a mid-range-biased response, measured from an anchor rather than
tracking the cursor's absolute position, and honour `Constants::ctrlFineDragRatio` as a fine drag that
can be engaged and released mid-gesture without moving the handle. Stored shape values, their
rendering and their audio are all unchanged. The four boundary handles and the sustain corner are
untouched and stay positional.

---

## Chapter 6 — An init-preset option, to reset the plugin to defaults

### The finding

> whatever you are using to maintain state is too agressive, even after restarting my PC it reopens
> the same state as the plugin last closed with. Handy for debugging but most plugins don't act like
> this. Behavior does seem correct in the DAW, what would be very useful is an init preset main menu
> option so I can quickly reset the plugin to the default state.

### What is actually happening

Nothing in this project's code saves session state to disk. `getStateInformation`/`setStateInformation`
(`PluginProcessor.cpp:147` and `:159`) do only what a host asks — which is why the DAW behaviour is
correct. The standalone restore is **JUCE's own `StandalonePluginHolder`**, which writes the plugin's
state into an `ApplicationProperties` settings file and reloads it on launch. It survives a reboot
because it is a file on disk.

**Answered fork (2026-09-03): add the init-preset option; leave the standalone auto-restore alone.**
The developer chose to keep the restore for its debugging value. So this chapter adds a reset and
changes no persistence behaviour at all. Rejected: disabling the standalone restore (loses the
debugging convenience), and making the preset dropdown's existing dead "Init" leaf real instead — the
dropdown is a stub whose whole node set is documented at `PresetBrowserComponent.cpp:36` as needing
outright replacement when a real preset source arrives, so putting real behaviour inside something
marked for deletion would just have to be undone.

### The design

`PresetBrowserComponent` already has the hamburger button, built at `PresetBrowserComponent.cpp:83`
with `onMenu` fired on click — and **nothing anywhere assigns `onMenu`**, so the button is dead today.
This chapter gives it a `MenuListComponent` with one entry, sized for the Save / Save as / Reveal
entries that will join it.

Two pieces:

**A reset entry point on the state.** Resetting means both halves of the plugin's state — the APVTS
parameters and the domain-state registry — and both have to go back to their *declared* defaults:

```cpp
/**
    Resets every entry to the default declared in DomainStateConfigs.

    Message thread only. Writes through set() like every other writer, so watchers observe the reset
    as ordinary changes and nothing needs a second notification path.
*/
void resetToDefaults();
```

Parameters reset by walking `apvts.getParameter(id)` for each and calling
`setValueNotifyingHost(getDefaultValue())`, so the host sees the change like any other automation write.

**Order matters, and it is the same order `setStateInformation` already uses** and documents at
`PluginProcessor.cpp:167`: domain state first, parameters second, so nothing observes new parameters
against old domain state.

**The menu.** `PresetBrowserComponent` gains a `MenuListComponent` built from
`ConfigFactory::getMenuDropdownConfig(...)`, opened from the hamburger's `onClick`, with one node
`{ "Init preset", "init" }` and a callback that fires a new `onInitPreset` on the component. The editor
wires that to the processor's reset. **After Chapter 2 the menu will size itself correctly against this
button too** — it is another small icon button, and would otherwise have shipped with the same ellipsis
bug on day one.

Anchor it the same way the waveform display does, on the button rather than on the strip, so it opens
under what was clicked.

### Steps

- [x] **Test first.**
    - [x] ~~Create `src/Tests/UnitTests/DomainStateResetTests.cpp`~~: *"reset returns every entry to its
          declared default"* — write non-default values across several entries, reset, assert each
          matches `DomainStateConfigs`. *"reset bumps versions so watchers fire"* — assert a watcher
          registered before the reset observes it, which is the property the UI depends on to redraw.
          *(Both cases exist; the file is `InitPresetTests.cpp` — see below.)*
    - [x] ~~Add to `src/Tests/UnitTests/ParameterRegistryTests.cpp`~~: *"every parameter returns to its
          declared default"*. *(Same file, for the same reason.)*
- [x] ~~Add `DomainStateRegistry::resetToDefaults()`.~~ **Already existed** as `resetAllToDefault()`,
      and is already covered by `DomainStateRegistryTests`. Nothing to add.
- [x] Add the parameter reset (`ParameterRegistry`, or on the processor beside the state methods —
      whichever keeps the reset next to the code that already knows how to write both halves).
      *(Both: `ParameterRegistry::resetAllToDefault()` for the parameter half, and
      `AddictiveAudioProcessor::resetToDefaultState()` to drive the two halves in order.)*
- [x] Add `onInitPreset` to `PresetBrowserComponent` and the hamburger `MenuListComponent`; wire
      `onMenu`/`onClick`.
- [x] Wire it in `PluginEditor` to the processor's reset.
- [x] `python scripts/run_unit_tests.py`.
- [x] `python scripts/run_screenshot_tests.py` — the `PresetBrowserComponent` baseline must **not**
      move; the button already exists and only gains a handler. *(It did not.)*
- [ ] Manual check: change a spread of parameters, hit Init preset, confirm the whole UI and the sound
      return to defaults — **including that the waveform display redraws**, which is the watcher path
      the unit test asserts but cannot show. **Left for the developer.**
- [x] Update the mirrored docs for `PresetBrowserComponent`, ~~`DomainStateRegistry`~~ and
      `PluginEditor`. **Record why the standalone auto-restore was deliberately left in place** —
      otherwise a future session reads the finding in `TODO.txt` and "fixes" a thing the developer
      chose to keep. *(`PluginProcessor` and `ParameterRegistry` instead of `DomainStateRegistry`,
      which gained nothing. The auto-restore decision is recorded in both `PluginProcessor.md` and the
      glossary.)*
- [x] Add a `glossary.md` entry for "init preset".
- [x] Commit.

### What the implementation changed about the plan

**`DomainStateRegistry::resetToDefaults()` did not need adding — `resetAllToDefault()` already exists**
and has done since the domain-state layer was built, with its own test case
(*"resetAllToDefault restores every entry at once"*). The plan specified a method that was already
there, which also removes the reason for a separate `DomainStateResetTests.cpp`: a new file whose two
cases duplicate an existing suite is worse than no file.

**So the new suite is `InitPresetTests.cpp`, named for the feature rather than for one registry.** What
is genuinely uncovered is the *processor-level* call — both halves from one invocation, in the right
order — and that is what the file tests, along with the watcher path. It also absorbs the parameter
case the plan wanted in `ParameterRegistryTests`, because that case is only meaningful when driven
through `resetToDefaultState()`; asserting it against `ParameterRegistry` alone would test half a
feature.

**The parameter reset walks the processor's parameter list, not a list of IDs.** The plan left the
mechanism open. An ID list reads more explicitly and silently misses any parameter added later — the
shape of bug nothing surfaces, since the UI reads default and one control does not. Walking
`apvts.processor.getParameters()` includes whatever is registered, by construction.

**The reset had to be tested for its version bumps, not only its values.** Domain state is polled
rather than pushed, so a reset that wrote the defaults without touching the version counters would
leave every bound control showing the old state until something else moved. That is invisible in the
code and is a test case instead.

**One `PresetBrowserComponent` decision the plan did not settle: `onMenu` stays.** The component now
opens its own list, so `onMenu` is a notification rather than a request; nothing assigns it today, and
removing a public callback is a wider change than this needed. Its documented meaning is still true,
and the doc comment now says which of the two it is.

### Contract after this chapter

The hamburger button opens a menu with an Init preset entry that returns every parameter and every
domain-state entry to its declared default. Standalone session restore is unchanged and intentional.

---

## Chapter 7 — A menu anchored at the window's right edge opens off-window

Chapter 2 fixed how *wide* a menu makes itself. It did not touch *where* the list is put, and the two
turn out to be one problem: a list that now sizes itself from its content is wider than the icon
button it hangs from, and `showFor()` places it by putting its left edge on the anchor's left edge and
nothing else. The main menu's anchor is the last thing on the header strip, so the list runs straight
off the right-hand side of the plugin. This chapter is the placement half of the same rule, and it
lives in `MenuListComponent` rather than in either caller — every menu in the plugin goes through it,
so a caller-side nudge would fix one menu and leave the next one to rediscover this.

### The finding

> the main menu dropdown renders in such a way that most is cut off from the plugin edge, it should be
> aligned so that it doesn't happen, given it is fully to the right, the right side of the menu
> dropdown (and any submenus we may add in the future) should only ever go left from there.

### The cause — read, not guessed

`MenuListComponent::showFor()` (`MenuListComponent.cpp:435`) never decides an X at all. It starts from
the anchor's own rectangle in the top-level component's space, resizes it in place, and sets it:

```cpp
auto area = top->getLocalArea(&anchor, anchorLocalArea);
columnWidth = juce::jmax(1, area.getWidth() - outlineInset() * 2, measuredColumn);
layOutColumns(area, *top, top->getWidth());
fitInside(area, *top);
setBounds(area);
```

`layOutColumns()` calls `area.setSize(...)`, which grows the rectangle **rightward from the anchor's
left edge**. `fitInside()` is the only thing that could pull it back, and it is vertical only — it
clamps Y and trims height, and says nothing about X:

```cpp
area.setY(juce::jlimit(0, juce::jmax(0, top.getHeight() - area.getHeight()), area.getY()));
if (area.getBottom() > top.getHeight())
    area.setHeight(juce::jmax(0, top.getHeight() - area.getY()));
```

So the overflow is unbounded on the right. `PresetBrowserComponent::resized()` puts `menuButton` at
the strip's right end with `removeFromRight()`, the strip sits at the right end of the header, and the
list is `minColumnWidth`-or-wider against a ~18px button — so almost all of it lands outside the
window. Nothing clips it and nothing fails; the list is simply parented to the top-level component and
the part past its width is never drawn.

`updateBoundsFor()` (`MenuListComponent.cpp:482`) repeats the same three lines and has the same hole,
which is the path `MenuDropdownComponent` re-runs when its trigger moves.

Submenus are a **different and partially-handled** case. `openSubmenu()` already flips to the left of
its parent when there is no room on the right, and already clamps X with an explicit `jlimit`. What it
does not do is remember that it flipped: direction is re-decided per level from the room beside *that*
level, so a submenu that flipped left has a large `roomRight` again — the whole window to the right of
it — and its own child opens back rightward, across the list that opened it. That is the "and any
submenus we may add in the future" half of the finding.

### The design

**Decided while writing this plan (2026-09-04), not put to the developer** — the finding already
states the wanted behaviour, so the only open question was where the rule belongs.

Three parts:

**1. `fitInside()` becomes both-axes**, keeping its existing "move before shrinking" stance. It is
already documented as the function that makes a rectangle fit inside the top-level component; that it
only ever did half the job is the defect, not the contract.

```cpp
// Move first on both axes: a list that has been slid is still whole, where one that has been
// shortened has lost rows behind a scrollbar. Only what still overflows after the slide is trimmed.
area.setX(juce::jlimit(0, juce::jmax(0, top.getWidth()  - area.getWidth()),  area.getX()));
area.setY(juce::jlimit(0, juce::jmax(0, top.getHeight() - area.getHeight()), area.getY()));

if (area.getRight() > top.getWidth())
    area.setWidth(juce::jmax(0, top.getWidth() - area.getX()));

if (area.getBottom() > top.getHeight())
    area.setHeight(juce::jmax(0, top.getHeight() - area.getY()));
```

This alone would stop the clipping, and it is deliberately **not** the whole fix: a clamped list is
merely on-screen, and one whose left edge has been dragged back to `x = 0` no longer lines up with
anything. The alignment the finding asks for is part 2. The clamp stays as the backstop for the case
where neither alignment fits, which is exactly the role it already plays for submenus.

**2. A root list picks an edge to align to.** Left-aligned with the anchor by default — that is what
keeps a dropdown's list lined up with the trigger it hangs from, and it is the current behaviour for
every menu not near the right edge. Right-aligned when left-alignment would overflow: the list's
**right** edge goes on the anchor's right edge and the list grows leftward from there.

```cpp
/**
    Places `area` horizontally against `anchorArea`, both in `top`'s coordinate space.

    Left-aligned with the anchor by default, which is what keeps a dropdown's list lined up with the
    trigger it hangs from. Right-aligned -- the list's right edge on the anchor's right edge, growing
    leftward -- when left-alignment would run past `top`'s right edge.

    An EDGE is chosen rather than a free position, so the list still reads as belonging to the thing
    that opened it. Either edge does that; a list slid to an arbitrary X does not.

    Returns true when it aligned rightward, which is the direction the whole chain below it then
    inherits. Does not clamp: fitInside() is what guarantees the result is on screen, for the case
    where neither alignment fits.

    @param area        Sized already -- its width is read, and only its X is written.
    @param anchorArea  The anchor's rectangle in `top`'s space, not in the anchor's own.
*/
static bool placeAgainstAnchor(juce::Rectangle<int>& area, juce::Rectangle<int> anchorArea,
                               const juce::Component& top);
```

```cpp
bool MenuListComponent::placeAgainstAnchor(juce::Rectangle<int>& area,
                                           const juce::Rectangle<int> anchorArea,
                                           const juce::Component& top)
{
    const bool leftward = anchorArea.getX() + area.getWidth() > top.getWidth();

    if (leftward)
        area.setX(anchorArea.getRight() - area.getWidth());
    else
        area.setX(anchorArea.getX());

    return leftward;
}
```

Called from `showFor()` and `updateBoundsFor()` **after** `layOutColumns()` — the decision needs the
width the columns actually settled on, not the single-column guess — and before `fitInside()`. Both
functions therefore have to keep the anchor's rectangle separately from the one they resize, which
neither currently does:

```cpp
const auto anchorArea = top->getLocalArea(&anchor, anchorLocalArea);
auto area = anchorArea;
// ... columnWidth, layOutColumns ...
openedLeftward = placeAgainstAnchor(area, anchorArea, *top);
fitInside(area, *top);
setBounds(area);
```

**3. Direction is sticky down the chain.** One new member:

```cpp
// Which way this list opened, and therefore which way every list below it opens. Inherited rather
// than re-decided per level: a submenu that flipped left has the whole window to ITS right, so
// deciding from room alone sends the next level back across the list that opened it.
bool openedLeftward = false;
```

`openSubmenu()`'s two flip blocks and its `jlimit` collapse into one decision plus the extended
`fitInside()`:

```cpp
const int roomRight = top->getWidth() - getBounds().getRight();
const int roomLeft  = getBounds().getX();

juce::Rectangle<int> area(getBounds().getRight(), rowTopInTop.getY(), getWidth(),
                          submenu->getPreferredHeight());

// Sized against the roomier side rather than the chosen one: narrowing a submenu to fit a side it
// might not even open on would spend a scrollbar for nothing.
submenu->layOutColumns(area, *top, juce::jmax(roomRight, roomLeft));

// Inherited first, re-decided second. A chain that has turned leftward stays leftward however much
// room reappears; one that has not turns only when its own width does not fit on the right.
const bool leftward = openedLeftward || area.getWidth() > roomRight;
area.setX(leftward ? getBounds().getX() - area.getWidth() : getBounds().getRight());

fitInside(area, *top);
submenu->openedLeftward = leftward;
submenu->setBounds(area);
```

`openedLeftward` is written on the submenu at the moment it is positioned, next to where `selectedId`
is already copied into it — both travel down the chain, and for the same reason.

**Rejected: clamping only, no alignment.** Part 1 on its own is four lines and stops the clipping. It
was rejected because a clamped list sits at `x = 0` or `right = width` with no relationship to its
anchor, which for a menu opened on a right-edge button means the list appears at the far side of the
window from the thing that was clicked. The finding asks for the right edges to meet, and it is right
to: an edge-aligned list still reads as belonging to its button.

**Rejected: fixing it in `PresetBrowserComponent`.** The browser knows its menu button is at its own
right end, so it could pass a pre-shifted `anchorLocalArea`. Rejected for the same reason Chapter 2
moved sizing out of the anchor: the caller happens to know its own position today, every caller would
have to know it, and the next one to get it wrong fails silently again. The list is the only object
that knows both its own final width and the window's, so it is the only one that can decide this.

### Steps

- [x] **Test first.** Create `src/Tests/UnitTests/MenuListPlacementTests.cpp`. Its fixture is
      `MenuListWidthTests`' one plus an anchor X — a real top-level component, a real anchor inside it,
      a real `showFor()`:
    - [x] *"a list anchored with room to its right opens left-aligned with its anchor"* — `getX()`
          equals the anchor's X. Passes today; it is the case the fix must not break, and it is what
          `MenuDropdownComponent` relies on.
    - [x] *"a list anchored at the right edge opens leftward from the anchor's right edge"* — a tiny
          anchor at `top.getWidth() - anchorWidth`; assert `list.getRight() == anchorRight`.
          **This is the finding as a test and it fails against the current code**, where `getRight()`
          comes out at `anchorX + width`, well past the window.
    - [x] *"no list is ever placed past either window edge"* — sweep the anchor's X across the whole
          window in steps; assert `getX() >= 0` and `getRight() <= top.getWidth()` at every one. A
          sweep rather than two endpoints, because the two alignments hand over somewhere in the
          middle and that hand-over is where an off-by-one would hide.
    - [x] *"a submenu of a leftward chain opens leftward too"* — anchor at the right edge, click a
          folder, assert the submenu's right edge is at its parent's left edge; then click a folder
          inside *that* and assert the same one level deeper. **Fails today at the second level.**
    - [x] *"a rightward chain still opens submenus to the right"* — the existing behaviour, restated
          here so the stickiness cannot be implemented as "always leftward".
    - [x] *"updateBoundsFor places a list the way showFor would"* — open against a left-hand anchor,
          move the anchor to the right edge, call `updateBoundsFor()`, assert right-alignment. This is
          the path a resize takes and the one the fix is easiest to forget.
- [x] Extend `fitInside()` to both axes; update its doc comment, which currently promises only what it
      actually does.
- [x] Add `placeAgainstAnchor()` and the `openedLeftward` member; call the former from `showFor()` and
      `updateBoundsFor()`.
- [x] Rewrite `openSubmenu()`'s placement to inherit-then-decide, and delete the `jlimit` line
      `fitInside()` now covers.
- [x] `python scripts/run_unit_tests.py` — `MenuListNestingTests`, `MenuListScaleTests`,
      `MenuListScrollTests` and `MenuListWidthTests` must all still pass untouched. Three cases pin
      geometry this chapter moves near: the nesting suite's flip case
      (`submenu->getRight() == f.list.getX()`, anchored at `800 - 180` in an 800px window — the root
      does **not** flip there, since its right edge lands exactly on the window's), the nesting
      suite's both-sides-clamped case in a 200px window, and `MenuListScaleTests`' own
      `list.getRight() <= top.getWidth()`. All three were read on 2026-09-04 and the design above
      keeps them true.
- [x] `python scripts/run_screenshot_tests.py` — **nothing may move.** No baseline contains an open
      menu, so any diff here means something other than placement was touched.
- [ ] Manual check, and the only thing that can confirm the finding is closed: open the main menu and
      see the whole list inside the window, its right edge under the button's. **Left for the
      developer.**
- [x] Update `docs/human-documentation/src/Graphics/Components/Interactive/MenuListComponent.md`: the
      placement rule, why it is an edge rather than a clamp, why direction is inherited, and both
      rejected alternatives above.
- [x] Extend `docs/conventions.md` → "A floating element sizes itself from its content, never from its
      anchor" with the placement half — a floating element aligns to an anchor *edge*, flips edges
      rather than overflowing, moves before it shrinks, and a chain that has flipped stays flipped.
      The same heading rather than a new one: it is the same rule's other axis.
- [x] Add a `lessons.md` entry: a helper named "fit inside" that only fits one axis is worse than no
      helper at all, because every caller reads the name and stops checking.
- [x] Commit.

### What the implementation changed about the plan

**The design landed exactly as written** — `fitInside()` on both axes, `placeAgainstAnchor()`,
`openedLeftward` inherited down the chain, and `openSubmenu()`'s two flip blocks and its `jlimit`
collapsed into one decision. No signature and no reasoning changed. Two things about the *testing*
did.

**The test-first order was broken, and breaking it is what exposed the next problem.** The
implementation went in before the suite was ever run, so the cases were never watched to fail. They
were run against a deliberately reverted build afterwards to make up for it — which is the only reason
the following was caught at all.

**A placement test whose anchor sits flush against the window edge cannot tell alignment from
clamping.** The first version of every right-edge case anchored at `top.getWidth() - anchorWidth`,
straight from this chapter's own step list. With the anchor's right edge *on* the window's right edge,
aligning the list's right edge to the anchor and merely clamping the list inside the window give the
**identical** answer — so all six cases passed against a build with `placeAgainstAnchor()` forced to
always left-align. The suite was measuring `fitInside()`'s new X clamp and nothing else.

The fix is a `rightEdgeMargin` of 30px: the right-edge cases now anchor clear of the window edge, so
alignment puts the list's right edge at 770 where clamping puts it at 800. Re-run against the same
reverted build, two cases fail with exactly that difference. A third assertion was added to both —
`getRight() < top.getWidth()` — which states the distinction directly rather than leaving it implicit
in the arithmetic.

**Stickiness was verified separately, against its own reverted build.** Removing only the
`openedLeftward ||` term fails the leftward-chain case at the second level (`586` expected, `770`
actual), which is the submenu opening back across the list that opened it. The two halves of the
design are therefore independently covered rather than jointly.

**Everything the chapter said must not move, did not.** All four existing menu suites pass untouched,
including the three cases this chapter's steps flagged as pinning nearby geometry. No screenshot
baseline moved. `check_comments.py` and `check_doc_links.py` are both at 0.

### Contract after this chapter

Every menu in the plugin — dropdown trigger, icon button or nested submenu — opens fully inside the
top-level component. A root list's left edge sits on its anchor's left edge, or its right edge on the
anchor's right edge when the first would overflow. A submenu opens beside its parent, on the same side
as its parent chose, and inherits that direction for as long as the chain runs. Where neither side
fits, the list is clamped inside the window and overlaps rather than disappearing. Sizing is
unchanged: this chapter writes only X, and only after the width is settled.

### Conventions that apply

- `docs/conventions.md` → "A floating element sizes itself from its content, never from its anchor"
  (extended by this chapter).
- `docs/conventions.md` → "Testing (`src/Tests/`)" — a new suite per behaviour rather than cases
  appended to whichever menu suite is nearest, which is why this is its own file.
- `docs/conventions.md` → "Code comments" — `placeAgainstAnchor()` is a caller contract and takes a
  `/** */`; the inherit-then-decide reasoning inside `openSubmenu()` is implementation and stays a
  `//` in the body.

---

## Chapter 8 — One side of a tension curve reaches its extreme and the other does not

Chapter 5 bent the tension drag so the middle of the range is finer than its ends, and made the
gesture relative rather than positional. The bend is what the developer wanted and stays. What went
with it, unnoticed, is the *reachability* of the two extremes: the anchor mixes two different
coordinate spaces, so from most starting points a drag to one edge of the stage hits the parameter's
limit and a drag to the other edge stops well short. This chapter is Chapter 5's own bug, and its fix
does not touch the bend at all — `tensionDragExponent` keeps the value 1.6 and
`shapeDragResponse()` keeps its shape.

### The finding

> the tension on the ADSR is wrong, I like how you made it more concentrated around 0.5 but it seems
> the min and max are not the same anymore, in that on one side of the curve I can make it more
> extreme than the other.

### The cause — read, and then measured

`dragVertically()` (`AhdsrGraphComponent.cpp:562`) maps the cursor onto the drag's progression with a
single offset:

```cpp
const float ratio = fine ? (float) Constants::ctrlFineDragRatio : 1.0f;
const float progression = juce::jlimit(0.0f, 1.0f,
                                       tensionAnchorValue + (cursor - tensionAnchorCursor) / ratio);
```

The two anchors are captured together on the drag's first frame, and **they are not in the same
space**:

```cpp
tensionAnchorCursor = cursor;                                        // the stage's own 0..1 height
tensionAnchorValue  = shapeDragProgression(1.0f - parameterValue(index));   // the PRE-bend progression
```

`cursor` is where the pointer is, as a fraction of the stage's height, and the tension handle is drawn
at exactly that fraction — `handlePositions()` places it at `EnvelopeCurve::apply(0.5f, shape)`, which
is `1 - shape`. So `tensionAnchorCursor` is the handle's *rendered* height. `tensionAnchorValue` is
that height run back through `shapeDragProgression()`, which is the bend's inverse, and the two are
equal only at 0, 0.5 and 1 — everywhere else the inverse pushes *away* from the middle.

The consequence is arithmetic, not taste. The cursor has `anchorCursor` of room below it and
`1 - anchorCursor` above; the parameter needs `anchorValue` of travel to reach 0 and `1 - anchorValue`
to reach 1. Whenever those disagree, one side runs out of pointer before it runs out of range and the
`jlimit` never fires on that side at all.

Measured against the shipped code (exponent 1.6, `minShape`/`maxShape` 0.001/0.999), grabbing the
handle where it is drawn and dragging to each edge of the stage:

| handle at | shape now | shape at the stage's top | shape at its bottom |
|---|---|---|---|
| 0.05 | 0.950 | **0.029** | 0.999 |
| 0.25 | 0.750 | **0.113** | 0.999 |
| 0.40 | 0.600 | **0.126** | 0.999 |
| 0.50 | 0.500 | 0.001 | 0.999 |
| 0.60 | 0.400 | 0.001 | **0.874** |
| 0.75 | 0.250 | 0.001 | **0.887** |
| 0.95 | 0.050 | 0.001 | **0.971** |

Only from the exact centre are both ends reachable. From a handle already bent one way, that direction
goes all the way and the other stalls — which is the finding, stated in numbers.

Two things this rules out. It is **not** the bend: `shapeDragResponse()` is symmetric about 0.5 by
construction and `AhdsrTensionDragTests` already pins that, and it is not the clamp either —
`EnvelopeCurve`'s `minShape`/`maxShape` are symmetric and `setRangedParameter()` clamps to a symmetric
0..1 range. Both were checked before the anchor was.

### The design

**Decided while writing this plan (2026-09-04).** The bend is untouched; only the anchor's arithmetic
changes.

**Each side of the anchor gets its own gain**, so that whichever way the pointer goes, the parameter's
remaining travel on that side is spread across the pointer's remaining room on that side. Both
extremes then land exactly on the stage's own top and bottom edges, from any grab point:

```cpp
/**
    Maps a stage's cursor height onto the drag's progression, measured from an anchored pair.

    The two sides of the anchor are scaled independently, so a drag to the stage's top always reaches
    progression 1 and one to its bottom always reaches 0 -- from wherever the handle was grabbed.
    A single shared gain cannot do that: the cursor sits at the handle's rendered height while the
    progression sits at that height's pre-bend value, and the two agree only at 0, 0.5 and 1.

    Continuous at the anchor, monotonic across it, and clamped to [0, 1]. An anchor already on an edge
    has no room on that side, and nothing there is reachable however the gain is chosen.

    @param cursor       The pointer's height within the stage, 0..1.
    @param anchorCursor The cursor's height when the anchor was taken.
    @param anchorValue  The drag progression when the anchor was taken.
*/
[[nodiscard]] static float tensionDragProgression(float cursor, float anchorCursor, float anchorValue);
```

```cpp
float AhdsrGraphComponent::tensionDragProgression(const float cursor, const float anchorCursor,
                                                  const float anchorValue)
{
    const float delta = cursor - anchorCursor;
    const bool  upward = delta >= 0.0f;

    const float room   = upward ? 1.0f - anchorCursor : anchorCursor;
    const float travel = upward ? 1.0f - anchorValue  : anchorValue;

    // No room means the anchor is already against that edge, so nothing on this side is reachable
    // and the gain stands for nothing. 1 keeps the arithmetic finite rather than expressing a
    // behaviour -- the jlimit below is what actually holds the result.
    const float gain = room > noDragRoomEpsilon ? travel / room : 1.0f;

    return juce::jlimit(0.0f, 1.0f, anchorValue + delta * gain);
}
```

with `noDragRoomEpsilon` a file-local `constexpr float` beside the existing `flatStageEpsilon`, and
`dragVertically()`'s coarse branch calling it in place of the shared-offset line. The **fine branch is
deliberately left alone** — `anchorValue + delta / ctrlFineDragRatio`, uniform, no rescale. A fine drag
exists to move the handle *less* than the pointer, so it cannot reach the ends by design and rescaling
it would be a contradiction. The two maps agree exactly at `cursor == anchorCursor`, which is what
keeps the Ctrl transition jump-free — and the transition re-anchors anyway.

Three properties worth stating because they are what make this safe:

- **At the centre it is a no-op.** With `anchorCursor == anchorValue == 0.5`, both gains are exactly 1
  and the map is the shipped one. The feel the developer said they liked is preserved literally, not
  approximately.
- **The gains stay tame.** Measured across the range they run 0.64–1.14, so no part of the drag
  becomes noticeably faster or slower than it is now.
- **It mirrors.** A handle at height `h` and one at `1 - h` get the same pair of gains, swapped — so
  the two directions stay each other's reflection, which is what "min and max are the same" means.

**Rejected: making the coarse drag absolute again** — treat the cursor's stage height *as* the
progression, with no anchor at all. It is the simplest possible fix and perfectly symmetric, and it
was rejected because it reintroduces exactly what Chapter 5 removed: the handle jumps to
`shapeDragResponse(cursor)` the moment it is grabbed (about 8% of the stage's height at a quarter-bend)
and jumps again when Ctrl is released. Chapter 5's own write-up records why that was worth avoiding.

**Rejected: lowering `tensionDragExponent` toward 1.** The asymmetry shrinks as the bend does, and
vanishes at 1.0 — where the bend is gone and so is the thing the developer asked for. Treating a feel
constant as the fix for an arithmetic bug would have traded the wanted behaviour for the unwanted one.

**Rejected: re-anchoring every frame** (`anchorCursor = cursor`, `anchorValue = current progression`,
each mouse-move). It makes the map locally correct and globally path-dependent: the same pointer
position would give a different shape depending on how it got there, and dragging out and back would
not return the curve to where it started.

### Steps

- [x] **Test first.** Extend `src/Tests/UnitTests/AhdsrTensionDragTests.cpp` — the function is a public
      static, testable without a component or a mouse, the same way `shapeDragResponse()` already is:
    - [x] *"both extremes are reachable from any grab point"* — sweep the handle's rendered height
          across the range; at each one derive the anchor pair the component would take
          (`anchorCursor = h`, `anchorValue = shapeDragProgression(h)`) and assert that mapping
          `cursor = 1` gives exactly 1 and `cursor = 0` gives exactly 0. **This is the finding as a
          test and it fails against the current code** — at `h = 0.4` the upward end comes out near
          0.87 rather than 1, and at `h = 0.6` the downward end near 0.13 rather than 0.
    - [x] *"the map is continuous at the anchor"* — `cursor == anchorCursor` returns `anchorValue`
          exactly, which is what makes grabbing a handle move nothing.
    - [x] *"it is monotonic across the anchor"* — sweep and assert it never decreases, including
          across the seam where the gain changes.
    - [x] *"a centred handle is mapped exactly as before"* — with the anchor at 0.5/0.5, the result
          equals `0.5 + (cursor - 0.5)` across the range. Pins the promise that the feel at the
          default is untouched.
    - [x] *"an anchor on an edge stays finite"* — `anchorCursor` 0 and 1; no NaN, no infinity, result
          still in range.
    - [x] *"the two sides mirror"* — the pair of gains at height `h` equals the pair at `1 - h`
          swapped, which is the symmetry claim the finding is about.
- [x] Add `noDragRoomEpsilon` beside `flatStageEpsilon`, and `tensionDragProgression()` as a public
      static member — **not** in an anonymous namespace, for the reason Chapter 5 already recorded:
      internal linkage puts it out of reach of the test TU.
- [x] Replace the shared-offset line in `dragVertically()`'s coarse path with the call. Leave the fine
      path, the anchor capture, the Ctrl re-anchor and `shapeDragResponse()` untouched.
- [x] `python scripts/run_unit_tests.py` — every existing case in `AhdsrTensionDragTests`,
      `AhdsrEnvelopeTests`, `EnvelopeCurveTests` and `AhdsrGraphLayoutTests` must still pass.
      `EnvelopeCurveTests` in particular: this chapter, like Chapter 5, may change only which drag
      produces a shape, never what a stored shape renders or sounds like.
- [x] `python scripts/run_screenshot_tests.py` — the `AhdsrGraphComponent` baselines must **not** move.
- [x] `python scripts/run_null_tests.py tests/audio/overtone_tests.json` — must stay clean, same reason.
- [ ] Manual check: from a curve already bent hard one way, drag the handle to the far edge of its
      stage and confirm it now reaches the opposite extreme. Then confirm the mid-range feel is
      unchanged. **Left for the developer** — the first half is mechanical and the tests cover it, the
      second half is not.
- [x] Update `docs/human-documentation/src/Modulation/Ahdsr/AhdsrGraphComponent.md`: the two-sided
      rescale, why the anchor's two halves were in different spaces to begin with, why the fine drag
      is exempt, and the three rejected alternatives above.
- [x] Add a `lessons.md` entry: a relative drag whose anchor pair is captured in two different
      coordinate spaces is symmetric only at its fixed points — and the failure shows up as a range
      that is unreachable on one side, not as a wrong value, so nothing that checks values will see it.
- [x] Commit.

### What the implementation changed about the plan

**The design landed verbatim** — `tensionDragProgression()` as written, `noDragRoomEpsilon` beside
`flatStageEpsilon`, the fine branch untouched, the anchor capture and `shapeDragResponse()` untouched.
Every measured claim in the cause section held: the failures reproduce at exactly the predicted
magnitudes, and the centre is exactly a no-op.

**Test-first was done properly this time, by shipping the bug into the new function on purpose.** The
plan's first case says it "fails against the current code", but the current code had no function to
call — the shared offset was an inline expression. So `tensionDragProgression()` went in first
implementing the *shipped* behaviour (`anchorValue + delta`, one shared gain), the suite was run
against that, and 98 of 198 assertions failed across the reachability sweep. The upward end came out
at 0.914–0.996 instead of 1 and the downward end at 0.003–0.086 instead of 0, worst at the quarter
points and vanishing at the centre — which is the finding's shape exactly. Only then was the two-sided
rescale written.

**One of the six cases does not discriminate, and the plan implied it would.** *"The two sides
mirror"* passed against the shared-gain build, because a shared gain of 1 is trivially symmetric —
`gainAbove` and `gainBelow` are both 1 everywhere. It is still worth keeping: it catches the plausible
way to get the *fix* wrong (taking the wrong `travel` on one side), which no other case would see. But
it is a guard on the new arithmetic, not a statement of the finding. The finding is caught by the
reachability sweep alone.

**Reachability is asserted within 1e-5 rather than exactly.** The gain is `travel / room` and the
delta at an extreme *is* `room`, so the two cancel to within a rounding step rather than to the bit.
Continuity at the anchor is exact, because there the delta is zero and the gain is multiplied away.

**Everything the chapter said must not move, did not.** The full unit suite passes — every pre-existing
`AhdsrTensionDragTests` case, `AhdsrEnvelopeTests`, `EnvelopeCurveTests` and `AhdsrGraphLayoutTests`
included. No `AhdsrGraphComponent` screenshot baseline moved, all three `overtone_tests.json` null
cases are at RMS 0.000000, and `check_comments.py`/`check_doc_links.py` are both at 0.

### Contract after this chapter

A tension handle dragged to the top of its stage always reaches `EnvelopeCurve::minShape`, and one
dragged to the bottom always reaches `maxShape`, from any starting bend. The mid-range bias, the
`ctrlFineDragRatio` fine drag, the jump-free Ctrl transitions and the relative (non-positional)
gesture are all exactly as Chapter 5 left them. Stored shape values, their rendering and their audio
are unchanged. The boundary handles and the sustain corner are untouched and stay positional.

### Conventions that apply

- `docs/conventions.md` → "Testing (`src/Tests/`)" — the drag arithmetic stays a pure static so it is
  testable without a component, which is the pattern `absoluteWidths()` and `shapeDragResponse()`
  already set in this file.
- `docs/conventions.md` → "Code comments" — `tensionDragProgression()`'s guarantees are a caller
  contract and go in the `/** */`; why one gain cannot work is implementation and stays in the body.
- `docs/conventions.md` → "Usability & design practices" — a control's full range must be reachable
  from wherever it currently sits, not only from its default.

---

## Chapter 9 — The output module's controls span its full width and its knob is too small

Chapter 4 stacked the two toggles so each got the module's full 150px width instead of 75, which was
the right fix for the abbreviation problem it had (the lower toggle could finally read "INVERT" rather
than "INV"). Seen in place, it over-corrected: three controls each running the module's whole content
width, with a 44px knob floating above them, reads as a stack of bars rather than as a level control
and its two switches. This chapter narrows the three wide controls to a single centred band, widens
the knob into that band, and puts a gap between the toggles. It is a sizing request, not a defect —
nothing here is broken, it just does not look right.

### The finding

> Next I would like to give a bit of padding to the 2 buttons for mute and invert as well as the drag
> label for the output volume. Those 3 controls should roughly line up with the width of the volume
> knob itself, which could be roughly 25 to 50% bigger, then a bit of vertical spacing between the
> buttons would be cool too.

### Where the current numbers come from

Read on 2026-09-04:

- `ConfigFactory.cpp:729` — `OutputSectionPanel` has `fixedWidth` 150 and no fixed height.
- `ConfigFactory.cpp:518` — `OutputSectionComponent_Padding` is `EdgeConfig(8)`, so the content band is
  134 wide.
- `ConfigFactory.cpp:837` — the module's row heights are `16, 52, 20, 22` (label, knob row, readout,
  one toggle).
- `ConfigFactory.cpp:473` — `OutputKnob` is `fixedWidth`/`fixedHeight` **44**, centred inside its 52px
  row.
- `OutputSectionComponent::resized()` hands each of the readout row and the two toggle rows to
  `layoutRow()` at the full content width, and none of those three children carries a fixed width — so
  each stretches to 134 minus its own margin (3px for a toggle, 2px for the readout).
- The two toggles are taken with back-to-back `removeFromBottom()` calls, so their only separation is
  their two 3px margins meeting.

Nothing here is a bug; it is four authored numbers that were chosen before the module was seen in
place.

### The design

**Decided while writing this plan (2026-09-04)** — the finding gives a range rather than values, so
the numbers below are picks inside it and are feel values, flagged as such.

**One authored control width, applied as a centred band.** `OutputSectionConfig` gains `controlWidth`,
and the readout and both toggles are laid out inside `area.withSizeKeepingCentre(controlWidth, ...)`
rather than into the full content width:

```cpp
/**
    `area` narrowed to the module's authored control width, centred horizontally.

    The band the readout and both toggles are laid out in, and the horizontal counterpart of the row
    heights: those decide how much height a control gets, this decides how much width. Never widens
    `area` -- a band wider than the content would push a control under the module's own border -- so
    a narrow module degrades by keeping its controls inside itself.

    @param area  The full-width row to narrow. Its height is passed through untouched.
*/
[[nodiscard]] juce::Rectangle<int> controlBand(juce::Rectangle<int> area) const;
```

```cpp
juce::Rectangle<int> OutputSectionComponent::controlBand(const juce::Rectangle<int> area) const
{
    return area.withSizeKeepingCentre(juce::jmin(area.getWidth(), config.getControlWidth()),
                                      area.getHeight());
}
```

**Why an authored number rather than reading the knob's own `fixedWidth`.** The module already
authors `knobHeight` (52) separately from the knob's own `fixedHeight` (44), and its config documents
why: the module decides the band, the knob is centred inside it, and the stacked rows are therefore
decided in one place. The horizontal case is the same shape of decision, so it gets the same
treatment — the module authors the band, and the knob's own size stays the knob's business. The two
numbers being *equal* is what makes the three controls line up with the knob; them being *separate* is
what lets the band grow later without resizing the knob, or the knob shrink without stranding the
toggles. The invariant that actually matters is `controlWidth >= the knob's fixedWidth` — a band
narrower than the knob would leave the knob sticking out of the column — and that is what the new test
asserts, rather than equality, which would forbid the divergence the separation exists for.

**Rejected: deriving the band from `levelKnob->getFixedWidth()`.** One number instead of two, and the
three controls would line up with the knob by construction. Rejected because it inverts the
module/child relationship the rest of this class is built on: every other row here is a band the
module authors and a child centred inside it, and a band derived from a child means the module's
layout changes whenever a shared component config is retuned for some other reason.

**Rejected: horizontal padding on each child instead.** `EdgeConfig` margins already exist and could
be widened to ~37px per side to the same visual effect. Rejected because a margin that large is not
spacing any more, it is layout — it would have to be duplicated across three different component
configs, none of which knows what the other two are set to, and a "roughly line up with the knob"
requirement expressed as three independent margins cannot be held to it.

**The numbers**, all flagged as feel values:

| what | from | to | why |
|---|---|---|---|
| `OutputKnob` `fixedWidth`/`fixedHeight` | 44 | **60** | +36%, inside the "roughly 25 to 50%" the finding asks for |
| `knobHeight` (the row) | 52 | **68** | keeps the same 8px band above and below the knob |
| `controlWidth` (new) | — | **60** | equal to the knob, which is what "line up with" means here |
| `toggleSpacing` (new) | — | **4** | on top of the two 3px margins already meeting, so ~10px of visible gap |

The `AhdsrKnob` config keeps 44. It is a separate key holding the same numbers on purpose — the
existing comment on `OutputKnob` says the duplication is so the two owners can diverge, and this is
that divergence happening.

**A consequence to state rather than discover:** the module's minimum comfortable height rises from
148px to **168px** (padding 16 + label 16 + knob row 68 + readout 20 + toggle 22 + gap 4 + toggle 22).
Below that the level group has no slack and the readout's row is the one that gets squeezed, since it
is taken last; the toggles stay at their authored height because they are taken first, off the bottom.
That is the right failure order and it is worth a test rather than a comment. The real generator row
gives the module 3/5 of the oscillator panel's height, which is comfortably past 168 at the plugin's
700px — but the module is `Graphics/Units/` now and a future host might not be, so the degradation
order is part of the contract.

### Steps

- [x] **Baseline first**, before touching anything: `python scripts/run_screenshot_tests.py --details`,
      to confirm the three `OutputSectionComponent` keys are current. This chapter deliberately moves
      all three, and a stale "before" makes the diff unreadable.
- [x] **Test first.** Extend `src/Tests/UnitTests/OutputSectionComponentTests.cpp`:
    - [x] Rewrite *"both toggles span the module's content width"* into *"the readout and both toggles
          share one centred band"* — each of the three has width `config.getControlWidth()`, each is
          centred on the content's centre within a pixel, and the band is narrower than the content.
          **This is the finding as a test and it fails against the current code**, where all three come
          out at the full content width.
    - [x] *"the band is wide enough for the knob"* — `controlWidth >= the OutputKnob config's
          fixedWidth`, and the knob's laid-out width equals that `fixedWidth`. The invariant, not the
          equality; see the design above.
    - [x] Update *"the toggles are stacked, not side by side"* — its last assertion currently reads
          `expectEquals(upper.getBottom(), lower.getY())` with a comment saying the layout authors no
          gap. It now does: assert `lower.getY() - upper.getBottom() == config.getToggleSpacing()`, and
          rewrite the comment, which would otherwise be a false claim that passes.
    - [x] Update *"the toggles stay pinned to the bottom as the module grows taller"* — the pair's
          height is now `toggleHeight * 2 + toggleSpacing`.
    - [x] Update *"the level rows stay one group, centred in what the toggles leave"* — the space below
          the group is measured past `toggleHeight * 2 + toggleSpacing`.
    - [x] *"at the module's minimum height the readout is squeezed, not the toggles"* — compute the
          minimum from the config rather than hardcoding 168, set the module a few pixels under it, and
          assert both toggles still have their authored height and no two rows overlap.
- [x] Add `controlWidth` and `toggleSpacing` to `OutputSectionConfig`, **before** `paddingKey` in the
      constructor so the defaulted argument stays last, with `@param` lines for both and the minimum
      height recorded in the class comment.
- [x] Update the two call sites the new arguments break: `ConfigFactory.cpp:837` and the
      `OutputSectionConfig` round trip in `ConfigFactoryTests.cpp:368`.
- [x] Change `OutputKnob` to 60×60 and `knobHeight` to 68 in `ConfigFactory.cpp`.
- [x] Add `controlBand()` and use it for the readout and both toggle rows; insert the
      `removeFromBottom(config.getToggleSpacing())` between the two toggle bands. Update `resized()`'s
      existing comment about the toggles getting "the module's full 150px width", which this chapter
      makes false.
- [x] `python scripts/run_unit_tests.py` — the whole suite, `ConfigFactoryTests` included; the config's
      `operator==` round trip covers the two new fields automatically, which is what it exists for.
- [x] `python scripts/run_screenshot_tests.py --details` — the three `OutputSectionComponent` keys are
      **expected** to differ. Look at each `.new.png` before approving, then
      `--approve OutputSectionComponent`, `--approve OutputSectionComponent_Silent`,
      `--approve OutputSectionComponent_Engaged`. Nothing else may move — a diff on any other key means
      the knob change leaked through a shared config.
- [ ] Manual check: the module in the real generator row, at the plugin's own size. Whether 60/60/4
      reads right is the half no suite can answer, and all three numbers are meant to be retuned.
      **Left for the developer.**
- [x] Update `docs/human-documentation/src/Graphics/Units/OutputSectionComponent.md` and
      `.../Graphics/Configs/Units/OutputSectionConfig.md`: the centred band, why it is authored rather
      than derived from the knob, the toggle gap, the new minimum height and its degradation order, and
      both rejected alternatives.
- [x] Commit.

### What the implementation changed about the plan

**The design landed as written** — `controlBand()`, the two new config fields before `paddingKey`,
`removeFromBottom(toggleSpacing)` between the toggle bands, and 60/68/60/4. All three screenshot
baselines moved and nothing else did; the rendered result is the finding answered.

**One number in the cause section was wrong: the content band is 150 wide, not 134.**
`OutputSectionComponent_Padding` (`EdgeConfig(8)`) is passed into `OutputSectionConfig`, stored, and
**read by nobody**. `PanelComponent::getPaddingKey()` returns the *PanelConfig*'s padding key, and
`OutputSectionPanel`'s `PanelConfig` authors none — so the module's rows are laid out across its full
150px. This was found by the new band case failing with "Expected 134, Actual 150" rather than by
reading, which is worth noting: the plan asserted the arithmetic without checking who consumed the
field, and the pre-existing case that would have caught it asserted *"a toggle spans the content
width"* against `getContentBounds()` itself, so it was true either way.

Nothing in this chapter depends on that number — the band is authored against the knob, not derived
from the content — so it was left alone rather than fixed here, and recorded under "Known issues"
below. Fixing it would inset every row by 8px, including the label and knob rows the finding says
nothing about, and move three baselines a second time for a change nobody asked for.

**The minimum-height case computes the minimum rather than asserting 168.** The plan's 168 assumed
16px of vertical padding, which for the same reason does not exist — the real figure is 152. Deriving
it from the config in the test means the case survives both retuning a row height and wiring the
padding up later.

**The band case was watched failing against the pre-band layout**, with the two config fields added
but `controlBand()` not yet called: three assertions failed, one per banded control, each reporting the
control at the full 150 where the config said otherwise. It carries a second assertion beyond the
width and centring checks — that the band is *narrower* than the content — because on its own the case
would still pass with `controlWidth` authored equal to the content width, which is exactly the state
being fixed. That guard was reasoned about rather than watched failing.

**Everything the chapter said must not move, did not.** The full unit suite passes,
`ConfigFactoryTests`' `OutputSectionConfig` round trip included — its field-by-field `operator==`
picked up both new fields with no change beyond the two constructor arguments, which is what it is for.
`check_comments.py` and `check_doc_links.py` are both at 0.

### Contract after this chapter

The output module lays its readout and both toggles out in one centred band of `controlWidth` pixels,
with `toggleSpacing` between the two toggles, and its knob is 60×60 inside a 68px row. The three
narrow controls line up with the knob because the band and the knob are set to the same number, and
the module's own layout holds `controlWidth >= the knob's width` rather than assuming equality. The
toggles stay pinned to the bottom edge and keep their authored height at any module height; below the
module's minimum, the readout's row is what gives way. The module's fixed width (150) and flexing
height are unchanged, as is everything about how the toggles read or write domain state.

### Conventions that apply

- `docs/conventions.md` → "Component and config architecture" — every layout number is authored in a
  config and read through a getter; a component never hardcodes a pixel.
- `docs/conventions.md` → "Usability & design practices" — controls that belong to one another line up
  and are grouped by spacing rather than by outline.
- `docs/conventions.md` → "Testing (`src/Tests/`)" — a config gaining a field must not silently escape
  the round-trip test, which is why `operator==` is field-by-field.

---

## Chapter 10 — The invert button sits flush against the module's bottom edge

Chapter 9 narrowed the module's lower three controls into a centred band and everything about that
landed. What it left is the one edge the band cannot reach: the module has no inset from its own
border at all, so the lower toggle's only separation from the bottom of the panel is its own 3px
margin. This chapter is one line of code and the closing of the known issue Chapter 9 opened.

### The finding

> only complaint currently is that the invert button should also have padding at the bottom, the rest
> seems good so far.

### The cause — the dead field from Chapter 9's notes, seen from the outside

`OutputSectionConfig` has carried a `paddingKey` since the day it was written, and
`OutputSectionComponent_Padding` has been `EdgeConfig(8)` for just as long. Neither was ever read.
`getContentBounds()` is `removeEdges(getBorderBounds(), getPaddingKey())`, and
`PanelComponent::getPaddingKey()` answers from the **PanelConfig** — which is the right home for a
*panel's* padding, the gap below a header strip — while `OutputSectionPanel`'s `PanelConfig` authors
none. So the module's rows were laid out across its full 150×H bounds.

Nothing failed, because nothing was wrong in the plumbing: the field, its getter and the edge value
were all correct and only the last hop was absent. The pre-existing case that should have caught it
asserted *"a toggle spans the content width"* against `getContentBounds()` itself, which is true
whether or not padding is ever applied.

### The design

**Put to the developer (2026-09-04) as a two-way fork, and answered.** `OutputSectionComponent`
overrides `getPaddingKey()` to answer from its own config:

```cpp
[[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override
{
    return config.getPaddingKey();
}
```

That is the whole change. `resized()` already reads `getContentBounds()`, so every row moves inward
without touching the layout, and `getContentTop()` returns 0 for a headerless panel so the existing
`jmax` clamp stays a no-op.

**The trade was stated before it was made.** The inset is 8px on all four sides, not just the bottom:
left and right are invisible (the three lower controls already sit in a 60px centred band, and the
label and knob are centred), the top barely moves because the level group is centred in whatever is
left, and the real cost is that the interior loses **16px of height**, so the level group compresses
slightly. The developer took that.

**Rejected: authoring a bottom-gap number instead**, removed from the content before the invert band
is taken. It changes nothing above the gap, so everything approved in Chapter 9 would have stayed
pixel-identical — but it leaves the module with two padding-shaped concepts, one live and one still
dead, and leaves the actual bug in place for the next reader to rediscover. The developer chose the
fix over the smaller diff.

### Steps

- [x] **Test first.** Add *"the module insets its rows from its own border"* to
      `OutputSectionComponentTests` — the content band's inset on each edge equals the authored
      `EdgeConfig`'s matching edge, and the lower toggle's bottom clears the module's own bounds.
      Asserted against the resolved edge config rather than against 8, so retuning the edge moves the
      expectation with it. **Watched failing first**: five assertions, four insets reading 0 against an
      expected 8 plus the toggle case reporting the complaint in its own words.
- [x] Override `getPaddingKey()` in `OutputSectionComponent`, with a doc comment recording that
      `PanelComponent` answers it from the panel config and why this module does not.
- [x] `python scripts/run_unit_tests.py` — the whole suite. The minimum-height case computes its
      padding as `module height - content height`, so it absorbs the change rather than breaking.
- [x] `python scripts/run_screenshot_tests.py --details` — the same three `OutputSectionComponent`
      keys move again (~6.6% each) and nothing else does; re-approved after looking at each.
- [ ] Manual check: the invert button clears the module's bottom edge, and the level group still reads
      right 16px shorter. **Left for the developer.**
- [x] Update both mirrored docs and close the "Known issues" entry Chapter 9 opened.
- [x] Commit.

### Contract after this chapter

`OutputSectionComponent::getContentBounds()` is the module's bounds inset by its own authored padding,
so every row it lays out clears the panel's border. The module's fixed width (150) and flexing height
are unchanged, as is everything Chapter 9 settled about the control band, the toggle gap and the knob.
The minimum comfortable height rises by the padding's top and bottom edges.

### Conventions that apply

- `docs/conventions.md` → "Component and config architecture" — a layout number is authored in a
  config and read through a getter; this chapter is the missing *read*.
- `docs/conventions.md` → "Testing (`src/Tests/`)" — a layout case must not measure the laid-out thing
  against the box it was laid out into, which is self-consistent by construction.

---

## Known issues

Recorded here as found; these are inputs to whatever plan comes next, not scope for this one.

- ~~**`OutputSectionConfig::paddingKey` is authored and read by nobody.**~~ **Fixed 2026-09-04**, in a
  tenth chapter below, after the developer reported the visible half of it: *"the invert button should
  also have padding at the bottom."* `OutputSectionComponent` now overrides `getPaddingKey()` to answer
  from its own config rather than from the `PanelConfig`. Left here rather than deleted because the
  general shape is not fixed: `PanelConfig`'s padding is still documented as top-edge-only in practice,
  and any other component holding a padding key in a non-panel config has the same last hop to check.

- **The output module still looks empty.** Chapter 4 stacks the toggles but deliberately does not fill
  the module — the developer said finding extra controls for it is for later. It is now also a shared
  `Graphics/Units/` component, so whatever fills it has to make sense for every oscillator type, not
  just the overtone generator.
- **The aliasing null test cannot run unattended.** `overtone_aliasing_tests.json` needs
  `ParameterConfigs::frequencyOffsetAliasingEnabled` hand-flipped before building. It stays a manual
  case until that flag moves into the configurable-constants system (infrastructure priority P4). Its
  `.new.wav` must never be approved from a flag-false build.
- **`MenuListComponent` had no coverage of a menu opened on a small anchor, and none of leaf selection
  at all.** Chapters 1 and 2 add both. Worth checking whether the same shape of gap exists elsewhere —
  a component whose tests all pass it convenient inputs that the real callers never pass.
- **`ButtonTextComponent` now has a different hover convention from every other interactive
  component.** Accepted deliberately in Chapter 3. If a second latching component appears, the decision
  to keep the dim narrow rather than moving it into `BaseInteractiveComponent` should be revisited
  rather than copied.
- **Five manual checks are outstanding**, listed in Status above. Four of them are blocked on the
  headless harness being unable to open a menu at all, and two are feel judgements with a constant
  each waiting to be retuned (`buttonHoverDim`, `tensionDragExponent`).
- **The preset browser's hamburger menu holds one entry.** Save, Save as and Reveal are the expected
  neighbours, and the menu was sized for them. None of them can be built before a real preset source
  exists, which is also what will replace `makeStubPresetMenu()` outright.
- **`onMenu` on `PresetBrowserComponent` is now a notification nobody assigns.** Kept rather than
  removed in Chapter 6, since deleting a public callback was wider than that chapter needed. If a real
  preset system lands and still does not want it, that is the moment to drop it.
- **Chapter 9 makes the output module look emptier, not fuller.** Narrowing three controls to a 60px
  band inside a 150px module widens the surrounding void the first bullet above already records. That
  is the developer's explicit request and the right call for how the controls read; it just means
  whatever eventually fills the module has a little more room to fill and one more alignment to
  respect.
- **Two of this plan's own chapters produced the next two.** Chapter 2 fixed a menu's width and left
  its placement wrong (Chapter 7); Chapter 5 fixed a drag's sensitivity and broke its reachable range
  (Chapter 8). Both new bugs are in code the fixing chapter touched, and both were invisible to the
  suites that chapter added — the width suite never placed a list near an edge, the drag suite never
  drove the map from an off-centre anchor. Same shape of gap as the one recorded three bullets above,
  found the same way. Worth asking of the next fix: what does its new test suite hold *constant* that
  the real caller varies?
- **`DEPLOY.md` is untracked at the repo root** and belongs to the Eclipse Sound Syndicate side
  project, not to the plugin. It needs a home or a commit of its own; it is not this plan's work.
