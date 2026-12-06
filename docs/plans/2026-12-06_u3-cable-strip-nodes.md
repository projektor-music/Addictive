# u3 — Output nodes hang outside the generators, and the whole cable strip takes clicks

Plan 3 of the set u1..u8, run in order u1 → u8.

## Status

- Finished: chapters 1–3 done (08d520b, 265b050).
- Drift: `--filter` takes a suite's registered name ("Editor layout", "Layout lint"), so u1's and u2's class-name filters ran nothing; both suites were run by name here and pass with u1–u3 in, and u3–u8 were corrected.

## Decisions

- A generator's output node sits wholly outside its card, its left edge on the card's right edge, so it is never clipped (developer).
- The routing strip starts at the cards' right edge, so its manual outline no longer runs into the generator (developer).
- The strip keeps its right end where it is, so the 7 px it gains on the left come out of the bridge the cables cross (44 to 37).
- The strip takes every click inside its bounds, so manual mode opens Routing Cables anywhere in it (developer); nothing lies beneath it once it stops overlapping the cards.

## Files to be touched

| File | Change |
|---|---|
| `src/Generate/GeneratorListComponent.h/.cpp` | `getCardRight()` |
| `src/Generate/Overtone/OvertoneComponent.h/.cpp` | the node centre moves outside |
| `src/PluginEditor.cpp` | the strip starts at the cards' right edge |
| `src/Graphics/Configs/ConfigFactory.cpp` | bridge 37 |
| `src/Generate/Routing/RoutingStripComponent.h/.cpp` | `hitTest()` goes |
| `src/Tests/UnitTests/EditorLayoutTests.cpp` | one test |

## 1. The test

The clipped node was a reported bug, so it gets a test written before the fix (testing rule 1, a reported bug).

- [x] `EditorLayoutTests` gains `beginTest("every output node lies wholly right of its card and inside the routing strip")`, which builds an editor as the neighbouring roster tests do, adds a second generator, and for each held generator takes `node = editor.routingStrip->nodePosition(generator)` and the card's area `editor.routingStrip->getLocalArea(card, card->getLocalBounds())`.
- [x] It expects `node->x - nodeSize / 2 >= area.getRight()` ("the node overlaps its card") and `node->x - nodeSize / 2 >= 0` ("the strip clips the node"), with `nodeSize` from `getRoutingStripConfig(ConfigKeys::RoutingStrip).getNodeSize()`.
- [x] Run `python scripts/run_unit_tests.py --filter "Editor layout"` behind the banner; the new test fails.

## 2. The node and the strip

The node moves outside the card and the strip moves with it.

- [x] `GeneratorListComponent.h` gains `/** The cards' right edge in this list's coordinates, the shadow's depth inside its own. */ [[nodiscard]] int getCardRight() const noexcept;`, returning `juce::jmax(0, getWidth() - CardShadow::depth)`, and `resized()` uses it for `width`.
- [x] `OvertoneComponent::getOutputNodeCentre` returns `{ (float) getWidth() + 0.5f * (float) nodeSize, centreY }`, and its header comment reads "The output node's centre in this component's coordinates, just outside its right edge, for a node `nodeSize` across."
- [x] `PluginEditor::resized` places the strip at `generatorList->getX() + generatorList->getCardRight()`, and its comment becomes "From the cards' right edge, so the output nodes hang outside the cards and the strip covers none of a card."
- [x] `ConfigFactory.cpp`: the routing strip's `44` becomes `37`, and its comment becomes "Node 10, bridge 37, dots 6, slot 32 and gap 2 fill the 87 from the cards' right edge to the scroll bar; eight 24-tall slots with 8 between them are 276 of the tab."
- [x] `RoutingStripComponent`: `hitTest()` and its declaration go, so the strip takes every click in its bounds.
- [x] Run `python scripts/run_unit_tests.py --filter "Editor layout"` behind the banner; it passes.
- [x] Commit `fix(generate): output nodes hang outside the cards, and the cable strip takes every click`.

## Layout spec

- Node: 10 px circle from the card's right edge to 10 px beyond it, vertically at the output section's centre, drawn over the card's 3 px shadow.
- Strip: x = card right, width 87, right end unchanged at the list's right edge + 84, full tab height.
- Bridge 37 px between the node column and the 6 px dot column, slots 32 × 24 as before.
- Every rule in `docs/design-standard.md` was checked: the node is drawn whole at its true position, no child extends past its parent, the scroll bar stays beyond the strip at the tab's right edge, and nothing overlaps.

## 3. Checks

- [x] Append to `docs/human-documentation/src/Generate/Routing/RoutingStripComponent.md` one paragraph: "Since 2026-12-06 the strip starts at the cards' right edge and takes every click in its bounds, because manual mode should open Routing Cables anywhere in it and nothing lies beneath it any more."
- [x] Run `python scripts/run_unit_tests.py --filter "Layout lint"` behind the banner; it passes.
- [x] Commit `docs: the cable strip's new edge`.
