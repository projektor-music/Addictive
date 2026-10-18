# fxr-3 — Distortion: bias range, mix on the curve, DC Filter toggle

Three distortion changes from the 2026-10-18 effects-testing notes: Bias gets its full range, the curve shows Mix, and the DC blocker becomes a toggle.

## Status

- **Finished** 2026-10-18; fxr-4 is active.
- Last completed: chapter 3; no screenshot changed, and the effects null baselines are still unapproved, so all fourteen report NEW.
- Next: none.
- Drift: the new entry also needed `distDcFilter` in `ManualAnchors::all()` and the entry count in `DomainStateRegistryTests` raised from 43 to 44.

## Settled decisions

- Bias is added before Drive instead of after it, so its ±100 % moves the curve across the whole input at any drive, in the sound and on the curve alike.
- The curve shows `(1 − Mix) × input + Mix × shaped`, so it morphs toward the grey straight line as Mix falls (developer, 2026-10-18).
- DC Filter is per-instance domain state, not a parameter, because conventions make a boolean modulatable-only domain state with no APVTS slot.
- DC Filter defaults on, which is today's always-on behaviour, so an old preset without the entry sounds the same.
- DC Filter is not wired to modulation, like the EQ's band enable.
- The toggle is a latching `EffectFaceBypassButton` labelled "DC Filter", to the right of the mode menu, as the EQ's band enables are.

## Files to be touched

| File | Change |
|---|---|
| `src/Effects/Distortion/DistortionEffect.h/.cpp` | Bias before drive; the DC blocker runs only when DC Filter is on |
| `src/Effects/Distortion/DistortionVisualizerComponent.h/.cpp` | Bias before drive; Mix morphs the curve |
| `src/Core/Parameters/EffectConfigs.h` | `distDcFilterID` and its entry |
| `src/Effects/Patch/EffectsPatch.h/.cpp` | `isDcFilterOn`, `setDcFilterOn`, resets |
| `src/Effects/Distortion/DistortionEditorComponent.h/.cpp` | The DC Filter toggle |
| `src/Manual/ManualAnchors.h` | `distDcFilter` |
| `src/Tests/UnitTests/EffectsPatchTests.cpp` | The DC Filter default and reset test |
| `res/manual/distortion.md` | Bias, Mix and DC Filter text |
| `docs/human-documentation/src/...` | Appends |

## 1. Bias before drive, and Mix on the curve

At 12 dB of drive the input spans ±4 while Bias adds at most ±1, so the curve barely moves.

Not testable: the bias change has no expected value independent of the implementation, and the curve is a picture (testing rule 2).

- [x] In `DistortionEffect::processEffect`, replace the pre-shaper line with `samples[sample] = (preHigh[ch].process(preLow[ch].process(samples[sample])) + bias) * driveGain;`.
- [x] Change the `processEffect` comment in `DistortionEffect.h` to "/** Pre-filters, bias then drive, the oversampled shaper, the DC blocker when DC Filter is on, post-filters, tilt, auto gain, mix and output. */".
- [x] In `DistortionVisualizerComponent.cpp`, extend the anonymous `Parameter` enum to `{ Drive, Bias, Character, PreLowCut, PreHighCut, PostLowCut, PostHighCut, PostTilt, Mix }`.
- [x] In `paintVisualization`, read `const float mix = juce::jlimit(0.0f, 1.0f, baseValue(Mix) / 100.0f);`, and plot each point as `(1.0f - mix) * input + mix * DistortionShapers::staticCurve(mode, (input + bias) * driveGain, c)`.
- [x] Change the class comment in `DistortionVisualizerComponent.h` to "/** The current mode's static curve of (input + Bias) x Drive over input -1..1, blended with the input by Mix, output -1.2..1.2, unity diagonal in grid colour. */".
- [x] Commit: `feat(effects): distortion bias acts before drive and the curve follows Mix`.

## 2. The DC Filter toggle

The developer wants the after-shaper DC blocker switchable.

- [x] Write the test first, in `EffectsPatchTests.cpp` (rule 1: state-machine transitions), as a new `beginTest("A distortion's DC Filter starts on and resets to on")`: add a Distortion, expect `isDcFilterOn(slot)`, `setDcFilterOn(slot, false)`, expect it off, `remove(slot)`, add a Distortion again into the same slot, expect it on.
- [x] In `EffectConfigs.h`, after `viewID`, add:
  ```cpp
  /** Bool [distortion instanceCap], on by default. */
  static inline const juce::String distDcFilterID { "fx_dist_dc" };
  ```
- [x] In `entrySpecs()`, add `const int distCap = info(EffectType::Distortion).instanceCap;`, `const auto alwaysOne = [](int, int) { return 1.0f; };`, and append `{ distDcFilterID, boolKind, distCap, 1, 0.0f, 1.0f, alwaysOne, -1 }` after the `viewID` row; change its comment to "/** The eleven effects entries, in allocation order. */".
- [x] In `EffectsPatch.h`, after `setEqBand`, declare:
  ```cpp
  /** Whether a distortion slot's DC Filter is on; false for a non-distortion slot. */
  [[nodiscard]] bool isDcFilterOn(int slot) const;

  /** Turns a distortion slot's DC Filter on or off; ignored for a non-distortion slot. */
  void setDcFilterOn(int slot, bool on);
  ```
  and add `distDcFilterHandle` to the private handle list.
- [x] In `EffectsPatch.cpp`, initialise `distDcFilterHandle(domainState.resolve(EffectConfigs::distDcFilterID))` after `viewHandle`, implement both functions on element `EffectConfigs::setOfSlot(slot)` with the type check `EffectConfigs::typeOfSlot(slot) != EffectType::Distortion`, and in `add()` and `remove()` call `restoreDefault(distDcFilterHandle, set)` (`EffectConfigs::setOfSlot(slot)` in `remove()`) when the type is Distortion, beside the EQ band resets.
- [x] In `DistortionEffect.h`, add the private member `/** fx_dist_dc for this instance, resolved in prepareEffect(). */ const std::atomic<float>* dcFilterValue = nullptr;`.
- [x] In `DistortionEffect::prepareEffect`, resolve it with `context.domainState.getRawPointer(context.domainState.resolve(EffectConfigs::distDcFilterID), EffectConfigs::setOfSlot(getSlot()))`.
- [x] In `processEffect`, read `const bool dcFilterOn = dcFilterValue == nullptr || dcFilterValue->load(std::memory_order_relaxed) >= 0.5f;` once, and start the post loop with `float wet = dcFilterOn ? dcBlocker[ch].process(samples[sample]).highPass : samples[sample];`.
- [x] In `ManualAnchors.h`, add `inline const juce::String distDcFilter { "dist.dcFilter" };` after `distAutoGain`.
- [x] In `DistortionEditorComponent.h`, include `Graphics/Components/Interactive/ButtonTextComponent.h`, add `dcToggleWidth = 72` to the constants, the member `std::unique_ptr<ButtonTextComponent> dcFilterToggle;`, and change `refreshMenuFromState`'s comment to "/** The menu and the DC Filter toggle show what the patch holds. */".
- [x] In the constructor, after the mode menu, build it:
  ```cpp
  dcFilterToggle = std::make_unique<ButtonTextComponent>(ConfigKeys::EffectFaceBypassButton, "DC Filter");
  dcFilterToggle->setToggleState(context.patch.isDcFilterOn(slot), juce::dontSendNotification);
  dcFilterToggle->onToggle = [this](const bool on) { context.patch.setDcFilterOn(slot, on); };
  ManualAnchor::set(*dcFilterToggle, ManualAnchors::distDcFilter);
  addAndMakeVisible(dcFilterToggle.get());
  ```
  and watch `EffectConfigs::distDcFilterID` with `refreshMenuFromState`, which also calls `dcFilterToggle->setToggleState(context.patch.isDcFilterOn(slot), juce::dontSendNotification)`.
- [x] In `resized()`, lay the menu row out as:
  ```cpp
  const auto menuRow = area.removeFromTop(menuRowHeight);
  const auto menuBounds = menuRow.withSizeKeepingCentre(curveWidth, menuRowHeight);
  modeMenu->setBounds(menuBounds.reduced(2));
  dcFilterToggle->setBounds(juce::Rectangle<int>(menuBounds.getRight(), menuRow.getY(), dcToggleWidth, menuRowHeight).reduced(2));
  ```
- [x] Change the class comment in `DistortionEditorComponent.h` to "/** The distortion's window: the mode menu (five family folders) with the DC Filter toggle at its right, a 240 x 160 curve, and the eleven knobs in two rows (pre and drive, post and output). Message thread. */".
- [x] Add a `## DC Filter {#dist.dcFilter}` section at the end of `res/manual/distortion.md`: Beginner "Removes the offset Bias leaves behind, which keeps the sound centred.", Advanced "*Advanced notes are still to be written.*", Expert "A 10 Hz high pass after the shaper; turn it off to keep Bias's offset in the sound."
- [x] Run `python scripts/run_unit_tests.py`; the new test and `ManualCoverageTests` pass.
- [x] Commit: `feat(effects): the distortion's DC blocker becomes a DC Filter toggle`.

## 3. Docs and verification

- [x] In `res/manual/distortion.md`, replace the Bias Expert line with "Bias is added before Drive, so its full range moves the curve across the whole input; DC Filter removes the offset it creates.", and add "The face's curve bends toward the straight line as Mix falls." to the Mix Beginner paragraph.
- [x] Append one dated sentence each to the human docs of `Effects/Distortion/DistortionEffect`, `Effects/Distortion/DistortionVisualizerComponent`, `Effects/Distortion/DistortionEditorComponent`, `Effects/Patch/EffectsPatch` and `Core/Parameters/EffectConfigs`, naming the change and "(TODO 2026-10-18)"; the `EffectConfigs` one records that DC Filter is domain state because conventions make booleans modulatable-only state.
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`; both report TOTAL 0.
- [x] Run `python scripts/run_null_tests.py`; the two distortion baselines use Bias 0, so they must still pass.
- [x] Run `python scripts/run_screenshot_tests.py --details` once; approve each changed key after checking that only the distortion curve or editor moved.
- [x] Commit: `docs(effects): distortion manual and design notes; fxr-3 finished`, with this plan ticked, Status set to finished, and fxr-4 activated.
