# Round 2026-10-29, plan 5 — every target has a place: the add-parameter menu and card names

Fifth of seven sequenced plans (rt-1 → … → rt-5 → … → rt-7); finished.

## Status

- **Last completed:** chapters 1 (eb69618), 2 (9b65de2) and 3 (1ea8994) — plan finished.
- **Next:** rt-6.
- **Drift:** `ModTargetPath::effectSlotOf()` is public, since the menu needs a target's slot; `liveCables` is a `ModMatrixComponent` constructor argument stored privately rather than a public field, so the cards built inside the constructor already see the cables.

## Settled decisions

- The add-parameter menu opens on five top folders in this order: Generate, Mix, Effect, Assign, Modulation, preparing for the dynamic plugin where every section is user-filled (developer).
- Generate holds one folder per loaded generator ("Overtone Generator 1" in the demo), each with its own parameters followed by an "Inserts" folder holding one folder per reachable insert (developer).
- Effect holds one folder per occupied effect instance followed by a "Cables" folder holding one folder per live cable, so a cable that does not exist is never listed (developer).
- Assign holds one folder per existing card, holding that card's amount and the depth of each of its assignments (developer).
- Modulation holds one folder per modulator that has a modulatable parameter (developer).
- Only reachable targets are listed, and a target that already has a card is left out, as before.
- An empty top folder (Mix in the demo) holds one inert entry, "Nothing to Modulate Yet", so all five folders always show.
- A card's name shows its target's place, one level per line, skipping the top folder and the grouping folders "Inserts" and "Cables": "Overtone Generator 1" / "Insert 5" / "Phase Depth" (developer).
- An Assign target's card name is its base card's lines plus "Amount" or "<modulator> Depth", so the longest name is four lines.
- A level's leaf drops the level above it from its front when the router's name starts with it ("Insert 5 Phase Depth" under "Insert 5" reads "Phase Depth").
- A cable is named "<source instance> > <destination instance>" and its four leaves are "Source Gain", "Destination Gain", "Mute" and "Solo".
- Deleting an effect instance removes every assignment and card on its targets, and disconnecting a cable removes those on the cable's four targets (developer).

## Files to be touched

| File | Change |
|---|---|
| `src/Modulation/Matrix/ModTargetPath.h/.cpp` | new: where a target sits, and its card label |
| `src/Modulation/Matrix/ModMatrixTargetMenu.h/.cpp` | rebuilt on `ModTargetPath` |
| `src/Modulation/Matrix/ModMatrixComponent.h/.cpp` | `liveCables`, empty-id guard |
| `src/Modulation/Matrix/ModMatrixStripComponent.h/.cpp` | card label from `ModTargetPath` |
| `src/Graphics/Configs/ConfigFactory.cpp` | card name font, lines and height |
| `src/Effects/Patch/EffectsPatch.h/.cpp` | `onCableDisconnected` |
| `src/PluginProcessor.cpp` | removal cleanup |
| `src/PluginEditor.cpp` | hands the tab the live cables |
| `src/Tests/UnitTests/EffectsPatchTests.cpp`, `ModulationRouterTests.cpp` | cases written first |
| `res/manual/mod-matrix.md` | add-parameter entry rewritten |
| `docs/plugin-vision.md` §4.4, `docs/glossary.md`, `docs/structure.md` | one bullet, "Target path", new file |
| `docs/human-documentation/` mirrors | write-only |

## Layout spec

| Element | Box | Content |
|---|---|---|
| Card name | 92 × 48 at card top + 4 | Main 11, centred, up to 4 lines of 11 px, margin 2 top and bottom, `Text_main` |
| Longest line | "Overtone Generator 1", 85 px | fits 92 |
| Modulator list | 92 × rest, 3 below the name | unchanged |

Every other card box is unchanged from dq-5.
Budget at the minimum tab height (200): the card is 184 tall, which leaves the list 65, enough for one 47 px block; the list scrolls for the rest.

---

## 1. Target paths

One function decides where every target sits, so the menu and the card name cannot disagree.

- [x] `python scripts/new_file.py --name ModTargetPath --type cpp --dest src/Modulation/Matrix`.
- [x] `ModTargetPath.h`:
  ```cpp
  #pragma once

  #include <JuceHeader.h>
  #include <vector>

  #include "Modulation/ModulationTargets.h"
  #include "Modulation/ModulationUiState.h"

  /** One live effects cable: its name and its four modulatable values. */
  struct LiveCable
  {
      /** "<source instance> > <destination instance>". */
      juce::String name;
      ModTarget sourceGain = ModTarget::None;
      ModTarget destinationGain = ModTarget::None;
      ModTarget mute = ModTarget::None;
      ModTarget solo = ModTarget::None;
  };

  /** Where a modulation target sits in the plugin, for the add-parameter menu and a card's name. */
  class ModTargetPath final
  {
  public:
      /** Nothing to construct: this type is a named scope for shared functions, not an object. */
      ModTargetPath() = delete;

      /** One level of a path; `onLabel` is false for a grouping folder a card name skips. */
      struct Level
      {
          juce::String text;
          bool onLabel = true;

          bool operator==(const Level&) const = default;
      };

      /** The five top folders, in menu order: Generate, Mix, Effect, Assign, Modulation. */
      [[nodiscard]] static const juce::StringArray& topFolders();

      /** `target`'s levels, top folder first and its own name last; a cable target missing from `cables` sits under its instance with the router's name. */
      [[nodiscard]] static std::vector<Level> of(ModTarget target, const ModulationUiState& state,
                                                 const std::vector<LiveCable>& cables);

      /** `target`'s card name: its on-label levels below the top folder, one per line, and an Assign target's base name lines plus its leaf. */
      [[nodiscard]] static juce::String cardLabel(ModTarget target, const ModulationUiState& state,
                                                  const std::vector<LiveCable>& cables);

  private:
      /** `name` without `parent + " "` at its front, or `name` unchanged. */
      [[nodiscard]] static juce::String stripParent(const juce::String& name, const juce::String& parent);
  };
  ```
- [x] `ModTargetPath.cpp`, `of()` by family, `name` being `state.getRouter().targetName(target)`:
  - below `ModTarget::AmpEnv_Attack`: `{ "Generate" }, { "Overtone Generator 1" }, { name }`;
  - `AmpEnv_*`: `{ "Modulation" }, { "Amp Envelope" }, { stripParent(name, "Amp Envelope") }`;
  - `Lfo1_*`: `{ "Modulation" }, { "LFO 1" }, { stripParent(name, "LFO 1") }`;
  - `Osc1_InsertBase` up to `ModulationTargets::effectTargetBase`: block `n = (number - Osc1_InsertBase) / insertTargetStride + 1`, `{ "Generate" }, { "Overtone Generator 1" }, { "Inserts", false }, { "Insert " + n }, { stripParent(name, "Insert " + n) }`;
  - a target equal to one of a `LiveCable`'s four: `{ "Effect" }, { "Cables", false }, { cable.name }, { "Source Gain" | "Destination Gain" | "Mute" | "Solo" }`;
  - any other effect-family target: slot from the existing `ModMatrixTargetMenu::effectSlotOf()` logic (moved here as a private static `effectSlotOf()`), `{ "Effect" }, { EffectConfigs::instanceName(slot) }, { stripParent(name, instanceName) }`;
  - an amount target of X: `{ "Assign" }, { cardLabel(X, ...) with "\n" replaced by " " }, { "Amount" }`;
  - a depth target: `{ "Assign" }, { the same for depthBaseTargetOf(target) }, { sourceName + " Depth" + (occurrence > 0 ? " #" + juce::String(occurrence + 1) : "") }`, `sourceName` from `ModulationUiState::findSource(depthSourceOf(target))`.
- [x] `cardLabel()`: for an amount or depth target, `cardLabel(base) + "\n" + of(target).back().text`; otherwise the `onLabel` levels of `of(target)` after index 0, joined with "\n".
- [x] `ModMatrixTargetMenu::sectionOf()` and `effectSlotOf()` are deleted; grep for comments naming them.
- [x] Not testable as its own suite: the strings are display text (testing rule 2), and the cases in chapter 3 cover the menu's structure through `MenuNode`.
- [x] `docs/structure.md`: add `ModTargetPath.h/.cpp` under `src/Modulation/Matrix/`; `docs/glossary.md`: add "**Target path** — where a modulation target sits (top folder, owner, groupings, its own name), shared by the add-parameter menu and a Mod Matrix card's name."
- [x] Commit `feat(modulation): one path for where every modulation target sits`, tick, update Status.

## 2. Removal follows the patch

A modulation must not outlive the effect or cable it drives.

- [x] `EffectsPatchTests.cpp`, written first, category "a bug that was actually reported": `onCableDisconnected` fires once with the removed `Cable` from `disconnect()`, and once per cable when `remove(slot)` drops a cabled instance.
- [x] `ModulationRouterTests.cpp`, written first, category "state-machine transitions": building an `AddictiveAudioProcessor`, placing a Filter, assigning LFO 1 to its first parameter and calling `getEffectsPatch().remove(slot)` leaves no assignment and no card on that target.
- [x] `EffectsPatch.h`, beside `onInstanceRemoved`:
  ```cpp
  /** Fired at the end of disconnect() with the cable it removed, including each one remove() drops; message thread. */
  std::function<void(const Cable& cable)> onCableDisconnected;
  ```
  fired as the last statement of `disconnect()`.
- [x] `PluginProcessor.cpp`: `onInstanceRemoved` also calls `modulationRouter.removeAllAssignmentsOn(target)` for every target in `modulationRouter.getBoundTargets()` whose number lies in `[ModulationTargets::effectInstanceBase(slot), effectInstanceBase(slot) + ModulationTargets::effectInstanceStride)`; `onCableDisconnected` calls it for `effectCableGainTarget(cable.source.slot, true, cable.source.node, cable.sourceCable)`, `effectCableGainTarget(cable.destination.slot, false, cable.destination.node, cable.destinationCable)`, `effectCableMuteTarget(cable.source.slot, cable.sourceCable)` and `effectCableSoloTarget(cable.source.slot, cable.sourceCable)`.
- [x] Run `python scripts/run_unit_tests.py --filter EffectsPatchTests` and `--filter ModulationRouterTests` behind the banner; both pass.
- [x] Commit `fix(modulation): deleting an effect or a cable removes its modulation`, tick, update Status.

## 3. The menu and the card names

The add-parameter menu and every card read the same paths.

- [x] `ModulationRouterTests.cpp`, written first, category "registry and config lookups": `ModMatrixTargetMenu::build()` with no slot occupied and no cables returns exactly five top nodes in order Generate, Mix, Effect, Assign, Modulation; Mix has one child with an empty id; with one cable in the list, Effect's last child is "Cables" holding one folder with four leaves; a target with a card is absent.
- [x] `ModMatrixTargetMenu.h`: `build()` becomes
  ```cpp
  /**
      Five top folders in ModTargetPath::topFolders() order, nested by each reachable target's path, leaves' ids being target numbers.

      Reachable: a real target with a live control or in a slot `isSlotOccupied` accepts, a cable target of a cable in `cables`, and the amount and every assignment's depth of each existing card; a target with a card is left out. An empty top folder holds one leaf with an empty id.
  */
  [[nodiscard]] static std::vector<MenuNode> build(const ModulationUiState& state,
                                                   const std::function<bool(int slot)>& isSlotOccupied,
                                                   const std::vector<LiveCable>& cables);
  ```
- [x] `build()`: walk `getBoundTargets()` real targets skipping every cable target, then each `LiveCable`'s four in list order, then for each card from `orderedStrips()` its amount target and `depthTargetFor(source, target, occurrence)` per assignment; insert each kept target by `ModTargetPath::of()`, creating folders in first-seen order under its top folder; finally give each childless top folder `{ "Nothing to Modulate Yet", "", {} }`.
- [x] `ModMatrixComponent.h`, beside `isEffectSlotOccupied`:
  ```cpp
  /** The patch's live cables, asked each time the menu opens and the cards are built; empty when unset. */
  std::function<std::vector<LiveCable>()> liveCables;
  ```
  The add-parameter menu passes `liveCables ? liveCables() : std::vector<LiveCable> {}`, and its `onSelect` returns at once on an empty id.
- [x] `PluginEditor.cpp`: set `modMatrix->liveCables` to a lambda building one `LiveCable` per `getEffectsPatch().getCable(i)`, named `EffectConfigs::instanceName(source.slot) + " > " + EffectConfigs::instanceName(destination.slot)`, with the four targets chapter 2 lists.
- [x] `ModMatrixStripComponent`: the constructor gains `const std::vector<LiveCable>& cables` after `strip` with an `@param`; the name label reads `ModTargetPath::cardLabel(target, state, cables)`, and `setTitle()` and the delete confirmation use it with "\n" replaced by " "; `ModMatrixComponent::rebuildStrips()` passes the cables it fetched once.
- [x] `ConfigFactory.cpp`: `ModMatrixTextLabelStatic_Name` becomes text height 11 with 4 max lines; the `ModMatrix` config's `nameHeight` becomes 48.
- [x] Run `python scripts/run_unit_tests.py` behind the banner; every suite passes, including `LayoutLintTests`.
- [x] `res/manual/mod-matrix.md`: the add-parameter entry says the menu is sorted into Generate, Mix, Effect, Assign and Modulation and lists only what exists.
- [x] `docs/plugin-vision.md` §4.4: add "- The add-parameter menu follows the plugin's nesting under five top folders (Generate, Mix, Effect, Assign, Modulation), and a card's name shows its target's place one level per line (developer, 2026-10-29)."
- [x] Update the mirrors.
- [x] Commit `feat(modulation): the add-parameter menu and card names follow the plugin's nesting`, tick, update Status.
