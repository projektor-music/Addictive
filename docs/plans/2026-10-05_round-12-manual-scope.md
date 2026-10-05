# Round 12 — A segment's manual shows only that segment

⛔ **Do not start this plan until `2026-10-05_round-11-minimized-dock-bar.md` is finished.** Order: `round-10` → `round-11` → `round-12` → `round-13` → `round-14` → `round-15`.

Design: `docs/plugin-vision.md` §9, the 2026-10-05 "Added" bullet — a segment's manual opens scoped to its chapters, the global menu and a tooltip's "Open in Manual" open the whole manual.

## Status

- **Finished** 2026-10-05.
- Last completed: chapter 4.
- Next: nothing; `round-13` is active.
- Drift: none.

## Files to be touched

| File | Change |
|---|---|
| `src/Manual/ManualLibrary.h/.cpp` | `chaptersUnder()`, `renderChapters()`; `renderAll()` delegates |
| `src/Manual/ManualViewerComponent.h/.cpp` | a scope, scoped sidebar and document |
| `src/Manual/ManualViewerController.h/.cpp` | `open()` takes a scope; swap keeps it |
| `src/PluginEditor.cpp` | the two segment handlers pass their scope |
| `src/Tests/UnitTests/ManualCoverageTests.cpp` | scope cases in "the library" |
| `docs/human-documentation/src/Manual/ManualLibrary.md`, `ManualViewerComponent.md`, `ManualViewerController.md` | the scope |
| `docs/glossary.md` | "manual scope" |

## Shared rules for every chapter

- Run `python scripts/check_comments.py` before each commit; it must report 0 findings (comments avoid the words "chapter", "plan" and ".md"; say "manual file" or "overview").
- No new test file; the cap of 53 is untouched.
- Every class here is message-thread only, as its header already says.

---

## 1. Test first

Which files a scope holds has a right answer from the contents file alone (rule 1, registry lookup).

- [x] Add a block at the end of `beginTest("the library")` in `ManualCoverageTests.cpp`:
  ```cpp
  {
      const auto page = [](const juce::String& anchor)
      {
          return "# " + anchor + " {#" + anchor + "}\n\n### Beginner\n\nAbout " + anchor + ".\n\n"
                 "## Entry {#" + anchor + ".entry}\n\n### Beginner\n\nAn entry.\n";
      };

      ManualLibrary library;
      library.loadFromStrings({ { "contents.md", "- a.md\n  - b.md\n    - c.md\n  - d.md\n- e.md" },
                                { "a.md", page("a") }, { "b.md", page("b") }, { "c.md", page("c") },
                                { "d.md", page("d") }, { "e.md", page("e") } });

      const auto names = [](const std::vector<const ManualChapter*>& chapters)
      {
          juce::StringArray result;
          for (const auto* chapter : chapters)
              result.add(chapter->fileName);
          return result.joinIntoString(",");
      };

      expectEquals(names(library.chaptersUnder("b")), juce::String("b.md,c.md"));
      expectEquals(names(library.chaptersUnder("c")), juce::String("c.md"));
      expectEquals(names(library.chaptersUnder("a")), juce::String("a.md,b.md,c.md,d.md"));
      expectEquals(names(library.chaptersUnder({})), juce::String("a.md,b.md,c.md,d.md,e.md"));
      expectEquals(names(library.chaptersUnder("missing")), juce::String("a.md,b.md,c.md,d.md,e.md"));
      expectEquals(names(library.chaptersUnder("b.entry")), juce::String("a.md,b.md,c.md,d.md,e.md"));

      juce::StringArray anchors;
      for (const auto& block : ManualLibrary::renderChapters(library.chaptersUnder("b"), ManualLevel::Beginner))
          if (block.anchor.isNotEmpty())
              anchors.add(block.anchor);
      expectEquals(anchors.joinIntoString(","), juce::String("b,b.entry,c,c.entry"));
  }
  ```
- [x] Commit: `test(manual): a scope holds its file and the files nested under it` (red until chapter 2).

## 2. The library answers a scope

- [x] Add to `ManualLibrary.h`, public, after `renderAll()`:
  ```cpp
  /** The manual file whose overview carries `scope` and every file nested under it, in contents order; every file when `scope` is empty or names no overview. */
  [[nodiscard]] std::vector<const ManualChapter*> chaptersUnder(const juce::String& scope) const;

  /** render() of every overview and entry in `scoped` documented at `level`, file by file; the pointers must come from this library's current load. */
  [[nodiscard]] static std::vector<ManualBlock> renderChapters(const std::vector<const ManualChapter*>& scoped, ManualLevel level);
  ```
- [x] Implement `chaptersUnder()` in `ManualLibrary.cpp`: find the index `i` whose `chapters[i].overview.anchor == scope`; when none, return a pointer to every chapter; otherwise push `chapters[i]` and every following chapter while its `depth > chapters[i].depth`.
- [x] Move the body of `renderAll()` into `renderChapters()` (looping over the pointers), and make `renderAll()` `return renderChapters(chaptersUnder({}), level);`.
- [x] Run `python scripts/run_unit_tests.py --filter ManualCoverageTests`; it must pass.
- [x] Update `ManualLibrary`'s mirrored doc (one sentence: scoping walks the contents nesting, so a segment's scope follows `contents.md` with no second list).
- [x] Commit: `feat(manual): the library answers a scope`.

## 3. The viewer shows a scope

`ManualViewerComponent::rebuild()` always renders `library.renderAll(level)` and a sidebar row per chapter; it now renders only its scope.

- [x] Change the constructor in `ManualViewerComponent.h` to:
  ```cpp
  /** Builds every child from `key`'s config and renders the files under `scope` (empty = all) of `library` at `level`; `library` must outlive this. */
  ManualViewerComponent(ConfigKeys::ManualType key, ManualLibrary& library, ManualLevel level, juce::String scope);
  ```
  and add, public, after `setLevel()`:
  ```cpp
  /** Shows the files under `newScope` (empty = all) from the top; does nothing when the scope is unchanged. */
  void setScope(const juce::String& newScope);

  /** The overview anchor this viewer is scoped to, or empty for the whole manual. */
  [[nodiscard]] const juce::String& getScope() const noexcept { return scope; }
  ```
- [x] Add private members after `ManualLevel level;`:
  ```cpp
  juce::String scope;

  // One per sidebar row: its overview anchor and its depth below the scope's own file.
  // Anchors rather than ManualChapter pointers, because a reload replaces the library's files before rebuild() runs.
  std::vector<juce::String> shownOverviews;
  std::vector<int> sidebarDepths;
  ```
- [x] In `rebuild()`: `const auto scoped = library.chaptersUnder(scope);`, `const int baseDepth = scoped.empty() ? 0 : scoped.front()->depth;`, refill `shownOverviews` and `sidebarDepths` (`chapter->depth - baseDepth`) beside the rows, and call `document->setBlocks(ManualLibrary::renderChapters(scoped, level));`.
- [x] In `resized()`, the row inset becomes `sidebarDepths[i] * config.getListIndent()` (drop the `library.getChapters()` lookup).
- [x] `overviewAtTopOfView()` loops over `shownOverviews` instead of `library.getChapters()`.
- [x] `setScope()`: return when equal; else assign, `rebuild()`, and `documentViewport->setViewPosition(0, 0);`.
- [x] The document's `onLinkClicked` becomes:
  ```cpp
  document->onLinkClicked = [this](const juce::String& anchor)
  {
      // A link out of the scope widens the view to the whole manual rather than doing nothing.
      if (! document->getAnchorY(anchor).has_value() && scope.isNotEmpty())
          setScope({});
      scrollToAnchor(anchor);
  };
  ```
- [x] Commit: `feat(manual): the viewer shows a scope`.

## 4. Segments open their own scope

- [x] In `ManualViewerController.h`, change `open()` to:
  ```cpp
  /** Opens the viewer in the remembered host, or brings an open one forward, showing the files under `scope` (empty = all), then scrolls to `anchor` (empty = top). */
  void open(const juce::String& anchor, const juce::String& scope = {});
  ```
  and add `juce::String lastScope;` beside `lastAnchor` with the comment `// The scope a swap reopens with.`
- [x] In `ManualViewerController.cpp`:
  - `open()` assigns `lastScope = scope;` first, then picks the host as today, then calls `viewer->setScope(scope)` on an already-open viewer before scrolling.
  - `buildContent()` passes `lastScope` as the new fourth constructor argument.
  - The swap branch of `handleAsyncUpdate()` calls `open(lastAnchor, lastScope);`.
- [x] In `PluginEditor.cpp`, the two segment handlers become:
  ```cpp
  testGenerator->setOpenManualHandler([this] { manualViewer->open({}, ManualAnchors::overtone); });
  modulatorPanel->setOpenManualHandler([this] { manualViewer->open({}, ManualAnchors::modulation); });
  ```
  and the comment above them reads `// Each component header's manual opens the viewer scoped to that component.`
- [x] The global menu's `manualViewer->open({})` and the tooltip's `manualViewer->open(anchor)` stay as they are, so both open the whole manual.
- [x] Update the mirrored docs of `ManualViewerComponent` and `ManualViewerController` (one sentence each) and add `glossary.md` entry **Manual scope** — "The overview anchor a viewer is limited to, showing that manual file and the files nested under it in `contents.md`; empty means the whole manual."
- [x] Commit: `feat(manual): a segment's manual shows only that segment`.
- [x] Tick this plan's boxes, set Status to finished, and set `2026-10-05_round-13-manual-buttons.md`'s Status to active, in the same commit.

Chapters 3 and 4 are not testable (view wiring); chapter 1 covers the scope itself.
