# t7 — A slight drop shadow under every card

Plan 7 of the set t1..t9, run in order t1 → t9.

## Status

- Finished: chapters 1–3 done (07a6071, 516cc39, 3515db7); the shadow measured as a 3 px gradient, and the EffectsStripComponent, OvertoneComponent and EffectsCanvas keys were approved (75947fc).
- Drift: none found at writing (2026-12-06).

## Decisions

- Oscillator cards, insert cards, the OSC tab's M1–M8 slot boxes, the Effects tab's Audio In, Audio Out and effect faces, modulator cards and Mod Matrix strips cast a slight shadow down and to the right (developer, 2026-12-06).
- The shadow is three stacked 10 % black layers offset 1, 2 and 3 px, so it fades over 3 px; *rejected:* a blurred `juce::DropShadow`, whose per-paint image blur would run under every meter and knob repaint.
- A card's parent paints its shadow before its children paint, since a component cannot paint outside its own bounds.
- Generator cards are laid out 3 px narrower than their list so the right-hand shadow shows.
- An empty insert slot casts no shadow, since its card is not there.

## Files to be touched

| File | Change |
|---|---|
| `src/Graphics/Util/CardShadow.h/.cpp` | new |
| `src/Graphics/Configs/ConfigKeys.h`, `ConfigFactory.cpp` | `CardShadow` state colour, Black |
| `src/Generate/GeneratorListComponent.h/.cpp` | paints shadows, cards 3 px narrower |
| `src/Generate/Overtone/OvertoneComponent.cpp` | casts |
| `src/Generate/Overtone/Units/EffectsStripComponent.h/.cpp` | paints shadows |
| `src/Generate/Overtone/Units/InsertSlotComponent.cpp` | casts while occupied; the locked slot casts always |
| `src/Generate/Routing/RoutingStripComponent.cpp` | a shadow under each slot box |
| `src/Effects/Canvas/EffectsCanvasComponent.cpp`, `EffectFaceComponent.cpp` | paints and casts |
| `src/Modulation/ModulatorRackComponent.cpp` | paints and casts |
| `src/Modulation/Matrix/ModMatrixComponent.cpp`, `ModMatrixStripComponent.cpp` | paints and casts |
| `docs/design-standard.md`, `docs/structure.md`, `docs/glossary.md` | rule, file, term |
| `docs/human-documentation/src/Graphics/Util/CardShadow.md` | new |

## 1. CardShadow

- [x] Create the pair with `python scripts/new_file.py --name CardShadow --type cpp --dest src/Graphics/Util`:

  ```cpp
  #include <JuceHeader.h>

  /** The slight shadow down and to the right a card casts on whatever it sits on. Message thread only. */
  class CardShadow final
  {
  public:
      CardShadow() = delete;

      /** How far the shadow reaches past a card's right and bottom edges, in pixels. */
      static constexpr int depth = 3;

      /** Each layer's opacity; the `depth` layers overlap most nearest the card. */
      static constexpr float layerOpacity = 0.1f;

      /** Paints the shadow of a card at `cardBounds` in `g`'s coordinates with `cornerRadius` rounding; call before the card paints. */
      static void paint(juce::Graphics& g, juce::Rectangle<float> cardBounds, float cornerRadius);

      /** Marks or unmarks `card` as casting a shadow of `cornerRadius`, which paintBehindChildren() reads. */
      static void setCasting(juce::Component& card, bool casts, float cornerRadius = 0.0f);

      /** Paints the shadow of every visible child of `parent` that setCasting() marked, from its bounds in `parent`; call first in `parent`'s paint(). */
      static void paintBehindChildren(juce::Graphics& g, const juce::Component& parent);
  };
  ```

- [x] `setCasting` stores the radius under the component property `"cardShadow"` and removes it when `casts` is false; `paintBehindChildren` reads it through `getProperties().getVarPointer`.
- [x] `paint` draws, for each `i` in 1..`depth`, `cardBounds.translated(i, i)` filled with `CardShadow`'s colour at `layerOpacity` (rounded when `cornerRadius > 0`).
- [x] Add `CardShadow` to `ConfigKeys::StateColorType` and `stateColorConfigs.emplace(CardShadow, StateColorConfig(ColorManager::Black));` in `ConfigFactory.cpp`.
- [x] Not testable: a colour and an offset (testing rule 2).
- [x] Commit `feat(ui): CardShadow, the slight shadow under a card`.

## 2. Every card casts

- [x] `GeneratorListComponent`: add `void paint(juce::Graphics&) override;` calling `CardShadow::paintBehindChildren`; `resized()` lays generators and the add slot out `getWidth() - CardShadow::depth` wide; each `OvertoneComponent` is marked where the list creates it with `setCasting(*component, true)`, and a hidden one casts nothing.
- [x] `EffectsStripComponent::paint` calls `CardShadow::paintBehindChildren(g, *this)` first; `InsertSlotComponent::rebuildFace()` calls `setCasting(*this, isOccupied)`; the locked slot is marked once where the strip builds it.
- [x] `RoutingStripComponent::paint`: `CardShadow::paint(g, box.toFloat(), 0.0f)` before each slot box is filled.
- [x] `EffectsCanvasComponent::paint` calls `paintBehindChildren` after its background and grid; every `EffectFaceComponent`, Audio In and Audio Out included, is marked in the canvas where it is added (`setCasting(*face, true)`).
- [x] `ModulatorRackComponent` gains `paint()` calling `paintBehindChildren`; each modulator panel is marked where it is added.
- [x] `ModMatrixComponent`'s row content calls `paintBehindChildren` from its `paint()`; each `ModMatrixStripComponent` is marked with the rounding its own `BoxPainter` call uses.
- [x] Every `PanelComponent` card casts with radius 0, matching its square `fillRect` background.
- [x] Not testable: appearance.
- [x] Commit `feat(ui): cards cast a slight shadow down and to the right`.

## Layout spec

- Shadow: 3 px past the right and bottom edges, opacities about 27 %, 19 % and 10 % from the card outward, inside the parent's bounds.
- Generator list: each card is the list width minus 3; the 5 px generator gap holds the bottom shadow, and the 3 px freed on the right holds the right one.
- Modulator rack: cards keep their 5 px inset gaps, so both shadow edges fit.
- Mod Matrix: strips keep their inset gaps; the row content is the viewport's content, so the shadow scrolls with the strips.
- Effects canvas: shadows follow each face's bounds in the canvas, transform included, so they scale with the zoom.
- OSC tab slot boxes: shadows fall in the vertical gaps between slots and toward the scroll bar side.
- Every design-standard rule checked: nothing paints past its parent, no element moves except the generator cards' 3 px, and no outline or text changes.

## 3. Rules and checks

- [x] `docs/design-standard.md` "Shapes and outlines": add "A free-standing card casts the slight shadow CardShadow paints, 3 px down and to the right."
- [x] `docs/glossary.md`: add "### Card shadow" — "*(settled 2026-12-06)* — The slight 3 px shadow down and to the right that free-standing cards cast; `CardShadow`."
- [x] `docs/structure.md`: list `CardShadow.h/.cpp` under `src/Graphics/Util/`.
- [x] Create `docs/human-documentation/src/Graphics/Util/CardShadow.md` with the rejected blurred shadow; run `python scripts/check_doc_links.py`.
- [x] Run `python scripts/run_unit_tests.py --filter LayoutLintTests` behind the banner; it passes.
- [x] Run `python scripts/run_screenshot_tests.py` behind the banner once; check the changed keys against `docs/design-standard.md`, then approve them with `--approve` since the shadow is the intended change.
- [x] Commit `docs(design): cards cast a slight shadow`.
