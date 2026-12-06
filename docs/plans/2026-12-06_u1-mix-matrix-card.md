# u1 — The Mix matrix becomes one card with two headed halves

Plan 1 of the set u1..u8, run in order u1 → u8.

## Status

- Finished: chapters 1–4 done (a5e5d62, 804dcd4, 46a854b, 52a0cac).
- Drift: the runner writes no fresh render on a size mismatch, so MixTab was checked on the baseline `--approve` rendered.

## Decisions

- The matrix is one square card with a 1 px outline and the card shadow, holding the row labels, a header row and the grid (developer).
- The header row reads "Modulation" over the first eight columns and "Unison/Output" over the last eight, at the column labels' 16 px height (developer).
- A 12 px divider separates the two halves, with a small right-pointing arrow on each row centred on that row's amount field (developer).
- The card mirrors its label column on the right, so the divider sits at the card's centre and lines up with the middle gap between the channel strips.
- The channel strips' gap becomes the divider's width and is read from the matrix config, so the two cannot drift apart (developer asked for them to line up).
- Every channel strip casts the card shadow (developer).
- The window's default and minimum height rise from 720 to 746, so the whole matrix card and its shadow show above the dock at the minimum (developer asked for the header's height to be added).

## Files to be touched

| File | Change |
|---|---|
| `src/Core/Util/Constants.h` | `height` 746 |
| `src/Mix/UI/MixMatrixConfig.h` | `cardInset` replaces `leftGap`, `rightGap` goes, six new fields |
| `src/Mix/UI/ChannelStripConfig.h` | `stripGap` goes |
| `src/Graphics/Configs/ConfigKeys.h` | `MixMatrix_Background`, `MixMatrix_Outline`, `MixMatrix_Arrow` |
| `src/Graphics/Configs/ConfigFactory.cpp` | the new values |
| `src/Mix/UI/MixMatrixComponent.h/.cpp` | card, header row, divider, arrows, half geometry |
| `src/Mix/UI/MixTabComponent.h/.cpp` | 580 tall, strip gap from the matrix, shadows |
| `src/**`, `docs/conventions.md`, `docs/plugin-vision.md` | every "1300x720" reference becomes 746 |
| `docs/design-standard.md` | two rules |
| `res/manual/mix.md` | one sentence |

## 1. Config

The new geometry lives in the configs before any component reads it.

- [x] `Constants.h`: `height` becomes `746`, and its comment reads "The editor's default size, which is also its minimum: nothing shrinks below it, and 746 tall so the Mix tab's whole matrix card and its shadow show above the dock."
- [x] `ConfigKeys::StateColorType` gains, after `MixMatrix_LabelEmpty`, `MixMatrix_Background` ("The matrix card's fill"), `MixMatrix_Outline` ("The matrix card's outline") and `MixMatrix_Arrow` ("The arrow on each row of the matrix's divider").
- [x] `MixMatrixConfig`: the constructor's `int leftGap, int labelWidth, int rightGap,` becomes `int cardInset, int labelWidth,`, and after `float diagonalTintOpacity` it gains these parameters, each with a member, a getter and a `describeFields()` row (the `leftGap` and `rightGap` rows go, a `cardInset` row comes):

  ```cpp
  ConfigKeys::StateColorType backgroundKey, ConfigKeys::StateColorType outlineKey, ConfigKeys::StateColorType arrowKey,
  int groupHeaderHeight, int dividerWidth, int arrowWidth, int arrowHeight
  ```

- [x] Its doc block: `@param cardInset` "Pixels inside the card's edge on the left, top and bottom; the right side mirrors the label column instead.", `@param groupHeaderHeight` "The Modulation and Unison/Output header row's height.", `@param dividerWidth` "The gap between the two halves, which the channel strips' gap also takes.", `@param arrowWidth` / `@param arrowHeight` "A divider arrow's size.", `@param backgroundKey` / `@param outlineKey` "The card's fill and outline.", `@param arrowKey` "Key for the divider arrows."
- [x] Getters: `getCardInset()`, `getGroupHeaderHeight()`, `getDividerWidth()`, `getArrowWidth()`, `getArrowHeight()`, `getBackgroundKey()`, `getOutlineKey()`, `getArrowKey()`.
- [x] `ChannelStripConfig`: the `stripGap` parameter, member, getter and `describeFields()` row go, since the strips take the matrix's divider width.
- [x] `ConfigFactory.cpp` colours: `MixMatrix_Background` → `ColorManager::Background_2`, `MixMatrix_Outline` → `ColorManager::Foreground_2`, `MixMatrix_Arrow` → `ColorManager::Text_alt`.
- [x] `ConfigFactory.cpp` channel strip: the int list becomes `4, 60, 36, 12, 14, 18, 16, 2, 14, 4, 12, 156, 40, 116` (the `stripGap` 4 removed).
- [x] `ConfigFactory.cpp` matrix: the list becomes `0.06f, 0.25f, 4, 24, 16, 38, 2, 2, 1, 18, 150, 188, 4, 24, 2, 46, 6, MixMatrix_DiagonalTint, MixMatrix_LabelEmpty, 0.12f, MixMatrix_Background, MixMatrix_Outline, MixMatrix_Arrow, 16, 12, 6, 8`.
- [x] The comment above the two entries becomes "The card is 4 + 16 + 16 + 2 + 8 rows of 38 with 2 between + 4 = 360 tall, and with 4 above it, 12 below it, the 200-tall strips and 4 under them the tab is 580."
- [x] Every "1300x720", "1300 × 720" and "1300×720" in `src/` and in `docs/conventions.md` line 336 becomes the 746 form; `docs/plugin-vision.md` lines 155 and 1012 keep their 2026-11-09 sentence and gain "raised to 1300 × 746 on 2026-12-06 so the Mix tab's whole matrix shows (developer)."
- [x] Not testable: sizes and colours (testing rule 2).
- [x] Commit `feat(mix): matrix card geometry in config, and a 746-tall minimum`.

## 2. The matrix card

The matrix paints its own card, header row, divider and arrows, and lays its two halves out around the divider.

- [x] `MixMatrixComponent.cpp` adds `static_assert(Constants::matrixSlotCount == Constants::outputBusCount, "the two halves are drawn equally wide")` and `constexpr float groupLabelFontHeight = 11.0f;` beside the other font heights.
- [x] `MixMatrixComponent.h` replaces the private `columnX` declaration with:

  ```cpp
  /** Half `half`'s left edge: 0 the modulation columns, 1 the output columns. */
  [[nodiscard]] int halfX(int half) const;

  /** One half's width: the card less its label column, that column's mirror on the right and the divider, halved. */
  [[nodiscard]] int halfWidth() const;

  /** Column `column`'s left edge, 0..columnCount - 1. */
  [[nodiscard]] int columnX(int column) const;

  /** Column `column`'s right edge, which for a half's last column is that half's right edge. */
  [[nodiscard]] int columnRight(int column) const;
  ```

- [x] `halfWidth()` is `(getWidth() - 2 * (config.getCardInset() + config.getLabelWidth()) - config.getDividerWidth()) / 2`.
- [x] `halfX(0)` is `config.getCardInset() + config.getLabelWidth()`, and `halfX(1)` is `halfX(0) + halfWidth() + config.getDividerWidth()`.
- [x] `columnX(c)` is `halfX(c / matrixSlotCount) + (c % matrixSlotCount) * halfWidth() / matrixSlotCount`, and `columnRight(c)` is `halfX(c / matrixSlotCount) + halfWidth()` when `c % matrixSlotCount == matrixSlotCount - 1`, else `columnX(c + 1)`.
- [x] `rowY(row)` becomes `config.getCardInset() + config.getGroupHeaderHeight() + config.getHeaderHeight() + config.getRowGap() + row * (config.getRowHeight() + config.getRowGap())`.
- [x] `getRequiredHeight()` becomes `rowY(Constants::matrixSlotCount) - config.getRowGap() + config.getCardInset()`.
- [x] `resized()` sizes each cell `columnX(column), rowY(row), columnRight(column) - columnX(column), config.getRowHeight()`.
- [x] `paint()`, in order: fill the bounds with `getBackgroundKey()`; draw a 1 px rect of `getOutlineKey()` inside the bounds; fill each half's tint from `y = getCardInset()` down to `getRequiredHeight() - getCardInset()`, over `halfX(h)` and `halfWidth()`.
- [x] Then the header row: `FontManager::Small` at `groupLabelFontHeight` in `getLabelKey()`, "Modulation" centred in `{ halfX(0), getCardInset(), halfWidth(), getGroupHeaderHeight() }` and "Unison/Output" in the same box at `halfX(1)`.
- [x] Then the column labels at `y = getCardInset() + getGroupHeaderHeight()`, each in `columnX(c)..columnRight(c)`, and the row labels at `x = getCardInset()`, both as now.
- [x] Then the arrows: for each row, a filled triangle in `getArrowKey()` pointing right, `getArrowWidth()` wide and `getArrowHeight()` tall, centred on `x = halfX(0) + halfWidth() + getDividerWidth() / 2` and `y = rowY(row) + (getRowHeight() - getRowInnerGap()) / 4`, which is the amount field's centre.
- [x] `paintOverChildren()`: the diagonal fill spans `columnX(slot)..columnRight(slot)`, and the glow spans `getCardInset()..columnRight(columnCount - 1)`.
- [x] Not testable: painting and geometry (testing rule 2).
- [x] Commit `feat(mix): the matrix is a card with headed halves and a divider`.

## 3. The tab

The tab places the card and the strips on one width, lines the strips' middle gap up under the divider and casts their shadows.

- [x] `MixTabComponent.h`: `authoredHeight` becomes `580`, and a member `const MixMatrixConfig& matrixConfig;` is resolved from `matrixKey` in the constructor.
- [x] The constructor calls `CardShadow::setCasting(*matrix, true)` and `CardShadow::setCasting(*strip, true)` for each strip.
- [x] `resized()`: `gap = matrixConfig.getDividerWidth()`, the matrix goes to `(left, stripConfig.getPadding())` at `rowWidth` × `getRequiredHeight()`, and `top = matrix->getBottom() + stripConfig.getTopGap()`.
- [x] Its comment becomes "The strips are a fixed-width row centred in the tab, the matrix card spans exactly that row, and the strips' gap is the divider's width so their middle gap sits under it."
- [x] `paint()` calls `CardShadow::paintBehindChildren(g, *this)` after the fill.
- [x] Not testable: layout (testing rule 2).
- [x] Commit `feat(mix): channel strips line up under the matrix divider and cast shadows`.

## Layout spec

- Default and minimum window 1300 × 746; the tab area at the minimum is 746 − 28 − 1 − 270 − 80 = 367 tall.
- Mix tab content 1300 × 580 in its viewport, scrolling below 580.
- Row width 8 × 116 + 7 × 12 = 1012, left edge (1300 − 1012) / 2 = 144, shared by the card and the strip row.
- Card: x 144, y 4, 1012 × 360, Background_2 fill, 1 px Foreground_2 outline inside the box, square corners, 3 px shadow; 4 + 360 + 3 = 367 fits the minimum tab area exactly.
- Inside the card: label column x 4..28 (24 wide, Mono 11 "M1".."M8" centred), modulation half x 28..500, divider 500..512, output half 512..984, mirrored empty margin 984..1012.
- Columns 59 wide (472 / 8), each cell 59 × 38 with its 1 px side insets, so an amount field is 57 × 18.
- Header row y 4..20: "Modulation" and "Unison/Output" in Small 11, Text_main, centred over their halves, the strip titles' font and size.
- Column labels y 20..36 in Mono 10; rows start at y 38 and step 40, the last ending at 356.
- Tints cover each half from y 4 to 356 at 6 %; the divider shows the card's fill.
- Arrows 6 × 8, Text_alt, centred at x 506 and at each row's y + 9.
- Strips: y 376, 116 × 200, x 144 + 128 × channel, so strip 4 ends at 644 and strip 5 starts at 656, the divider's 644..656 in tab coordinates.
- Strip bottom 576, 4 px below it to 580, room for the 3 px shadow.
- Every rule in `docs/design-standard.md` was checked: text stays at least 4 px from the card outline (header text from 6.5 px, row labels from 9.5 px), the card and the strips share one width and left edge, "Unison/Output" (about 75 px) and "Ch 8" fit unelided, no outlined elements touch, the free-standing card and strips cast the shadow, the outline lies inside the box, and the summed widths (1012) fit 1300.

## 4. Rules, docs and checks

- [x] `docs/design-standard.md` "Alignment": add "A grid split into two groups shows a gap between them and a header over each."
- [x] `docs/design-standard.md` "Alignment": add "A divider in one section lines up with the matching gap of the section below it."
- [x] `docs/plugin-vision.md` §4.2 "Matrix": add "The matrix is one card headed Modulation and Unison/Output with a divider and an arrow per row, its divider lining up with a widened gap between the channel strips, which cast the card shadow (developer, 2026-12-06)."
- [x] `res/manual/mix.md`, the chapter's Beginner band: add "The grid's two halves are headed Modulation and Unison/Output, and an arrow on each row marks where the row's modulation ends and its outputs begin."
- [x] Run `python scripts/run_unit_tests.py --filter LayoutLintTests` and `--filter EditorLayoutTests` behind the banner; both pass.
- [x] Run `python scripts/run_screenshot_tests.py` behind the banner once, open the MixTab image, check it against `docs/design-standard.md`, and approve it with `--approve MixTab`.
- [x] Any other key that differs is approved only when its difference is the taller window, after the same check.
- [x] Commit `docs: the matrix card, its headers and the 746 minimum`.
