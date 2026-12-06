# t4 — Effect randomization

Plan 4 of the set t1..t9, run in order t1 → t9.

## Status

- Finished: chapters 1–3 done (0cf90c1, 0f58f46, 8526115).
- Drift: none found at writing (2026-12-06).

## Decisions

- A "Randomization" folder holds Randomize, a Vary folder of 10 %, 25 % and 50 %, and Random Preset, every leaf keeping the menu open (R2, R4).
- It sits in the effect window's preset menu (R2) and in the canvas face's header right-click menu, so it is reachable on the Effects page itself (developer, 2026-12-06); *rejected:* the window menu only, the face menu only.
- Randomize draws every randomizable control uniformly over its travel, so a skewed control draws as its knob does, and draws the mode and option too (R5's discrete hint).
- A Filter draws its type first and then its cutoff from the upper half of the travel for Low Pass and the lower half for High Pass (R5's named override).
- Vary moves each randomizable control by up to its amount of the travel either way and leaves modes and options alone (R4).
- Mix, Output, Makeup, Auto Gain and Gain Scale never move, so a roll never jumps the effect's loudness or balance.
- Random Preset loads a random file from the type's preset folder through the window browser's own session, and is disabled while the folder is empty.
- Locks (R3) and undo (R7) are not built, since neither system exists yet.

## Files to be touched

| File | Change |
|---|---|
| `src/Effects/Canvas/EffectRandomizer.h/.cpp` | new |
| `src/Graphics/Components/Interactive/CopyPasteMenu.h/.cpp` | extra entries after the three |
| `src/Graphics/Units/PresetBrowserComponent.h/.cpp` | an extra folder after Show in Folder |
| `src/Effects/Canvas/EffectFaceComponent.h/.cpp` | wires the face menu |
| `src/Effects/Canvas/EffectWindowContentComponent.h/.cpp` | wires the window menu |
| `src/Tests/UnitTests/EffectsEngineTests.cpp` | randomize and vary cases, written first |
| `res/manual/effects.md`, `res/manual/preset-browser.md` | the folder |
| `docs/plugin-vision.md`, `docs/glossary.md`, `docs/structure.md` | status and file |
| `docs/human-documentation/src/Effects/Canvas/EffectRandomizer.md` | new |

## 1. EffectRandomizer

The actions themselves, independent of any menu.

- [x] Add to `EffectsEngineTests.cpp` "Randomize leaves the level rows alone and keeps every value in range": a processor, `slot = patch.add(EffectType::Distortion, {})`, `juce::Random random (7)`, `EffectRandomizer::randomize(slot, processor.getParameterRegistry(), patch, random)`; Mix and Output keep their defaults, every row's value stays inside its spec range, and the mode is a valid `DistortionMode`.
- [x] Add "Vary moves each control by at most its share of the travel": record every randomizable row's normalised value, `vary(slot, 0.1f, …)`, each moved by at most 0.1 and the mode unchanged.
- [x] Create `src/Effects/Canvas/EffectRandomizer.h` with `python scripts/new_file.py --name EffectRandomizer --type cpp --dest src/Effects/Canvas`:

  ```cpp
  #include <JuceHeader.h>
  #include <array>
  #include "Effects/Canvas/EffectUiContext.h"
  #include "Graphics/Components/Interactive/MenuNode.h"

  /** The Randomization folder's actions on one effect instance. Message thread only. */
  class EffectRandomizer final
  {
  public:
      EffectRandomizer() = delete;

      /** The folder's leaf ids; a Vary leaf is varyIdPrefix followed by its percent. */
      static inline const juce::String randomizeId { "random.randomize" };
      static inline const juce::String varyIdPrefix { "random.vary." };
      static inline const juce::String randomPresetId { "random.preset" };

      /** Vary's amounts, in percent of a control's travel. */
      static constexpr std::array<int, 3> varyPercents { 10, 25, 50 };

      /** "Randomization": Randomize, a "Vary" folder of varyPercents, and Random Preset, enabled only when `hasPresets`; every leaf keeps the menu open. */
      [[nodiscard]] static MenuNode folder(bool hasPresets);

      /** Runs folder()'s leaf `id` on `slot`, returning false for any other id. */
      static bool perform(const juce::String& id, int slot, EffectUiContext& context, juce::Random& random);

      /** Draws every randomizable row of `slot` over its travel, then its mode and option; a Filter draws its cutoff from the half of the travel its type suits. */
      static void randomize(int slot, ParameterRegistry& parameters, EffectsPatch& patch, juce::Random& random);

      /** Moves every randomizable row of `slot` by up to `amount`, 0..1, of its travel either way, clamped; the mode and option stay. */
      static void vary(int slot, float amount, ParameterRegistry& parameters, juce::Random& random);

      /** Loads a random preset of `slot`'s type through `context`'s session under `slot`'s key; false without a session or a preset. */
      static bool loadRandomPreset(int slot, EffectUiContext& context, juce::Random& random);

      /** Whether `slot`'s type folder under PresetLibrary::userRoot() lists any preset. */
      [[nodiscard]] static bool hasPresets(int slot);

      /** Whether table row `key` may move: never mix, output, makeup, autoGain or gainScale. */
      [[nodiscard]] static bool isRandomizable(const juce::String& key);
  };
  ```

- [x] `randomize()` writes each row through `apvts.getParameter(EffectParameterSpecs::parameterId(slot, row))` inside `beginChangeGesture()`/`endChangeGesture()` with `random.nextFloat()` as the normalised value, then `patch.setMode(slot, random.nextInt(modeCount))` when `EffectUi::modeLabels(type)` is not empty and `patch.setOption(slot, EffectUi::optionValueForIndex(type, random.nextInt(optionCount)))` when `EffectUi::optionLabels(type, mode)` is not empty.
- [x] The Filter override: after drawing the type, its "cutoff" row draws `0.5f + 0.5f * random.nextFloat()` for `FilterType::LowPass`, `0.5f * random.nextFloat()` for `FilterType::HighPass`, and the full travel otherwise.
- [x] `vary()` writes `juce::jlimit(0.0f, 1.0f, value + amount * (2.0f * random.nextFloat() - 1.0f))` per randomizable row.
- [x] `loadRandomPreset()` builds `EffectPresetTarget target (context.patch, context.parameters, context.domainState, slot)` and `PresetController controller (target, PresetLibrary(PresetLibrary::userRoot(), target.getFolderPath()), *context.presetSession, PresetSession::effectKey(slot))`, then loads `list()[random.nextInt(list().size())]`; the window's binding picks the new name up on its watch tick.
- [x] `hasPresets()` builds the same `PresetLibrary` from `"Effects/" + EffectConfigs::info(type).displayName` and returns `! list().isEmpty()`.
- [x] `perform()` maps `randomizeId`, each `varyIdPrefix + percent` (amount `percent / 100.0f`) and `randomPresetId` onto the three calls.
- [x] Run `python scripts/run_unit_tests.py --filter EffectsEngineTests` behind the banner; it passes.
- [x] Commit `feat(effects): randomize, vary and random preset for an effect instance`.

## 2. The two menus

Both menus gain the folder, built each time they open so Random Preset's state is current.

- [x] `CopyPasteMenu.h` gains, after `canPaste`:

  ```cpp
  /** Entries after the three, rebuilt each time the menu opens; unset adds none. */
  std::function<std::vector<MenuNode>()> extraNodes;

  /** Called with a chosen extra leaf's id; a keep-open leaf leaves the menu open. */
  std::function<void(const juce::String& id)> onExtraChosen;
  ```

- [x] `CopyPasteMenu::toggleFor` appends `extraNodes()` when set, and its leaf callback becomes `if (! keepOpen) menu->hide(); if (! dispatch(id) && onExtraChosen) onExtraChosen(id);`.
- [x] `PresetBrowserComponent.h` gains `void setExtraFolder(std::function<MenuNode()> builder, std::function<void(const juce::String& id)> onChosen);` ("Adds the folder `builder` returns after Show in Folder each time the menu opens; `onChosen` receives its leaves' ids, and a keep-open leaf leaves the menu open.") and the members `std::function<MenuNode()> extraFolderBuilder; std::function<void(const juce::String&)> onExtraChosen; MenuNode extraFolder;`.
- [x] `PresetBrowserComponent::rebuildMenu` stores `extraFolder = extraFolderBuilder()` and pushes it after Show in Folder; its leaf callback first checks `findLeafById(extraFolder.children, id) != nullptr`, and then hides only when `! keepOpen` and calls `onExtraChosen(id)`, returning before the existing dispatch.
- [x] `EffectFaceComponent.h` gains `juce::Random random;` ("Draws for the face menu's randomization; seeded from the clock."); `wireCopyPaste()` sets `copyPasteMenu.extraNodes = [this] { return std::vector<MenuNode> { EffectRandomizer::folder(EffectRandomizer::hasPresets(slot)) }; };` and `copyPasteMenu.onExtraChosen = [this](const juce::String& id) { EffectRandomizer::perform(id, slot, context, random); };`.
- [x] `EffectWindowContentComponent.h` gains `juce::Random random;`; its constructor, inside the `presetSession` branch, calls `browser->setExtraFolder([slot] { return EffectRandomizer::folder(EffectRandomizer::hasPresets(slot)); }, [this, slot, &context](const juce::String& id) { EffectRandomizer::perform(id, slot, context, random); });`.
- [x] Not testable beyond chapter 1: menu wiring.
- [x] Commit `feat(effects): the Randomization folder in an effect's face and window menus`.

## 3. Docs

- [x] `res/manual/effects.md`: where the header right-click's Copy and Paste are described, add "The same menu's Randomization folder holds Randomize, Vary and Random Preset, which stay open so you can roll again; Mix and the output levels never move."
- [x] `res/manual/preset-browser.md`: add "An effect window's menu also holds the Randomization folder, the same one as the effect's header right-click on the canvas."
- [x] `docs/plugin-vision.md` §11 Randomization: add "**Status 2026-12-06 — built for effect instances** (Randomize, Vary 10/25/50 %, Random Preset, in the window menu and the face's right-click), with Mix and output levels held and no locks or undo yet."
- [x] `docs/glossary.md` "Randomize vs. Vary": "*(randomization, built for effects 2026-12-06)*".
- [x] `docs/structure.md`: list `EffectRandomizer.h/.cpp` under `src/Effects/Canvas/`.
- [x] Create `docs/human-documentation/src/Effects/Canvas/EffectRandomizer.md`, recording why level rows never move and where the folder lives; run `python scripts/check_doc_links.py`.
- [x] Commit `docs: effect randomization`.
