# Warning Fix Plan -- 2026-06-27

## Files reviewed

- src/Core/Importers/GraphicsImporter.cpp / .h
- src/Core/Managers/ColorManager.cpp / .h
- src/Core/Managers/FontManager.cpp / .h
- src/Core/Parameters/ParameterConfigs.h
- src/Core/Parameters/ParameterRegistry.cpp / .h
- src/Core/Util/Constants.h
- src/Core/Util/Cordic.cpp / .h
- src/Generators/OvertoneGenerator/OvertoneComponent.cpp / .h
- src/Generators/OvertoneGenerator/OvertoneEngine.cpp / .h
- src/Generators/OvertoneGenerator/Units/HarmonicEditor.cpp / .h
- src/Graphics/Components/BoxSliderComponent.cpp / .h
- src/Graphics/Components/ButtonComponent.cpp / .h
- src/Graphics/Components/DraggableTextLabel.cpp / .h
- src/Graphics/Components/HeaderComponent.cpp / .h
- src/Graphics/Components/HorizontalViewport.cpp / .h
- src/Graphics/Components/PanelComponent.cpp / .h
- src/Graphics/Configs/ConfigFactory.cpp / .h
- src/Graphics/Configs/HeaderConfig.cpp / .h
- src/Graphics/Configs/PanelConfig.cpp / .h
- src/Graphics/LookAndFeels/BoxSliderLookAndFeel.cpp / .h
- src/Graphics/Units/TuningComponent.cpp / .h
- src/PluginEditor.cpp / .h
- src/PluginProcessor.cpp / .h

---

## Warning analysis

### Noise / infrastructure (dismissed for all files)

| Warning | Why dismissed |
|---------|---------------|
| `argument unused during compilation: '/MP'` | `/MP` is an MSVC-only parallel-compile flag; clang-tidy doesn't recognise it. Tool config noise, not a code issue. |
| `no matching constructor for initialization of 'AudioProcessor'` (juce_AudioPluginInstance.h:173) | Inside JUCE library headers, not user code. Known clang/MSVC divergence in JUCE 8. False positive across every TU. |
| `#pragma once in main file` | clang-tidy processes each header as a standalone TU; the diagnostic is a tool artefact. All project headers correctly use `#pragma once`. |

---

### Per-file diagnostics

| File | Line | Warning | Verdict | Fix |
|------|------|---------|---------|-----|
| GraphicsImporter.cpp | 87 | `juce::File file` copied for each call, only used as const ref | **Valid** | Change parameter to `const juce::File& file`. |
| GraphicsImporter.cpp | 103 | `filePath` unused parameter | **Valid** | Add `juce::ignoreUnused(filePath);` until the method is implemented, or annotate `[[maybe_unused]]`. |
| ParameterConfigs.h | 27 | Narrowing conversion `int` → `float` in `0.67f / (index + 1)` | **Valid** | Change to `0.67f / static_cast<float>(index + 1)`. |
| ParameterConfigs.h | 50 | `inline juce::String octaveID` — static storage may throw | **Valid / Low priority** | Change the five `inline juce::String` ID variables to `inline const char*` (they are only ever compared or passed to JUCE APIs that accept `const char*`). |
| ParameterConfigs.h | 55 | `inline juce::String semitoneID` — same as above | **Valid / Low priority** | Same fix as line 50. |
| ParameterConfigs.h | 60 | `inline juce::String centID` — same | **Valid / Low priority** | Same fix as line 50. |
| ParameterConfigs.h | 65 | `inline juce::String coarsePitchID` — same | **Valid / Low priority** | Same fix as line 50. |
| ParameterConfigs.h | 70 | `inline juce::String frequencyOffsetID` — same | **Valid / Low priority** | Same fix as line 50. |
| Constants.h | 22 | `minWidth` unused | **Low priority** | Constants are declared for future use; remove them when confirmed unused, or leave until the resize-constraint code is wired up. |
| Constants.h | 23 | `minHeight` unused | **Low priority** | Same as above. |
| Constants.h | 24 | `maxWidth` unused | **Low priority** | Same as above. |
| Constants.h | 25 | `maxHeight` unused | **Low priority** | Same as above. |
| Constants.h | 27 | `draggableTextLabelSensitivity` unused | **False positive** | It is used in `DraggableTextLabel.cpp:38`; clang-tidy misses cross-TU usage when processing the header standalone. |
| Constants.h | 29 | `harmonicAmount` unused | **False positive** | Used in `HarmonicEditor.h:66–68` as array size; same standalone-TU artefact. |
| OvertoneComponent.h | 56 | **ERROR**: `static constexpr OvertoneLayout layout{}` — default member initialiser for `tuningWidthFraction` unavailable at point of definition | **Valid (conformance bug)** | Remove default member initialisers from `OvertoneLayout` and provide explicit values in the `layout` definition: `static constexpr OvertoneLayout layout = { 1.0f / 7.0f, 2.0f / 7.0f };`. MSVC accepts this code today, but clang rejects it and the standard sides with clang (CWG 1626). |
| OvertoneComponent.cpp | 48 | Narrowing conversion `int` → `float` in `total * layout.waveformWidthFraction` | **Valid** | Change `total` to `float` or cast: `static_cast<float>(total) * layout.waveformWidthFraction`. |
| HarmonicEditor.h | 54 | **ERROR**: `static inline constexpr Layout layout{}` — same CWG 1626 issue | **Valid (conformance bug)** | Same fix: remove default member initialisers from `Layout` and list values explicitly in the `layout` definition. |
| HarmonicEditor.cpp | 84 | Narrowing `int` → `float` in font height calculation | **Valid** | Cast: `static_cast<float>(harmonicSliderWidth)`. |
| HarmonicEditor.cpp | 261 | Narrowing `int` → `float` (three sites on same line) | **Valid** | Store `oldPos.getX()`, `viewWidth`, and `oldWidth` as `float`, or cast each site with `static_cast<float>()`. |
| HarmonicEditor.cpp | 272 | Narrowing `int` → `float` in viewport X calculation | **Valid** | Cast: `static_cast<float>(harmonic_content_panel->getWidth())` and `static_cast<float>(viewWidth)`. |
| OvertoneEngine.cpp | 26 | `samplesPerBlock` unused parameter | **Valid** | Add `juce::ignoreUnused(samplesPerBlock);` at the top of the function body. |
| OvertoneEngine.cpp | 40 | `juce::MidiBuffer::Iterator` is deprecated | **Valid** | Replace with a range-based for loop: `for (const auto meta : midiMessages) { ... }` using `juce::MidiMessageMetadata`. |
| OvertoneEngine.cpp | 63 | Narrowing `double` → `float` in `readSample()` return | **Valid** | Cast: `float output = static_cast<float>(readSample());`. |
| BoxSliderComponent.h | 27 | `mouseDrag` overrides a virtual but lacks `override` | **Valid** | Add `override` to the declaration: `void mouseDrag(const juce::MouseEvent& e) override;`. |
| ButtonComponent.cpp | 54 | Unused parameter `event` in `mouseDown` | **Valid** | Rename to `/*event*/` or add `juce::ignoreUnused(event);` — consistent with JUCE idiom for mandatory-signature overrides. |
| ButtonComponent.cpp | 61 | Unused parameter `event` in `mouseUp` | **Valid** | Same as above. |
| ButtonComponent.cpp | 76 | Unused parameter `event` in `mouseEnter` | **Valid** | Same as above. |
| ButtonComponent.cpp | 84 | Unused parameter `event` in `mouseExit` | **Valid** | Same as above. |
| ButtonComponent.cpp | 86 | `false;` — expression result unused (dead statement) | **Valid (bug)** | Delete the `false;` line; it is a dangling leftover — likely a `hovering = false;` that had its LHS accidentally deleted. Add `hovering = false;` if that was the intent, or simply delete the line. |
| DraggableTextLabel.cpp | 17 | Constructor initialiser order doesn't match declaration order | **Valid** | Reorder the initialiser list to match the declaration order in the header: `background`, `outline`, `valueDisplay`, `decimalPlaces`, `dragStartY` (implicit zero), `parameter`. |
| DraggableTextLabel.cpp | 30 | Narrowing `int` → `float` for `dragStartY` | **Valid** | Cast: `dragStartY = static_cast<float>(e.getPosition().y);`. |
| DraggableTextLabel.cpp | 37 | Narrowing `int` → `float` for `dy` calculation | **Valid** | Cast: `float dy = dragStartY - static_cast<float>(e.getPosition().y);`. |
| HeaderComponent.cpp | 51, 54 | Narrowing `int` → `float` in `withHeight(getHeaderHeight())` | **Valid** | Cast: `withHeight(static_cast<float>(getHeaderHeight()))`. |
| HeaderComponent.cpp | 57 | Mixed narrowing: `float textWidth + int offset` stored as `int textTotal` | **Valid** | Declare `textTotal` as `int` but cast both operands: `int textTotal = static_cast<int>(textWidth) + config.getTextOffset();`, or keep as `float`. |
| HeaderComponent.cpp | 61–140 | ~25 narrowing `int` → `float` at `g.drawLine()` / `g.fillRect()` call sites | **Valid** | Declare the local layout variables (`x`, `y`, `width`, `height`, `lowerY`, `barrierX`, `i`) as `float` instead of `int`, or cast each argument. Converting the locals to `float` is the cleaner fix since they originate from `getWidth()` / `getHeight()`. |
| HorizontalViewport.cpp | 27 | Unused parameter `event` in `mouseWheelMove` | **Valid** | Add `juce::ignoreUnused(event);` or rename to `/*event*/`. |
| HorizontalViewport.cpp | 29 | `content` is bound by `auto*` but never used inside the if-body | **Valid** | The null-guard is correct, but the variable itself is unused; change `if (auto* content = getViewedComponent())` to `if (getViewedComponent() != nullptr)`. |
| PanelComponent.h | 69 | `mouseUp` overrides a virtual but lacks `override` | **Valid** | Add `override`: `void mouseUp(const juce::MouseEvent& event) override;`. |
| HeaderConfig.cpp | 17 | `name` parameter copied once; could be moved | **Valid** | Change the initialiser from `name(name)` to `name(std::move(name))`. |
| BoxSliderLookAndFeel.cpp | 28 | `getSlopeAmount()` can be `const` | **Valid** | Add `const` to the definition and declaration: `float getSlopeAmount() const`. |
| BoxSliderLookAndFeel.cpp | 33–34 | Seven unused parameters in `drawLinearSlider` override | **Valid** | These are required by the JUCE virtual interface; add `juce::ignoreUnused(x, y, width, height, sliderPos, minSliderPos, maxSliderPos);` at the top of the function. |
| BoxSliderLookAndFeel.cpp | 38 | Narrowing `double` → `float` in `slider.getValue()` | **Valid** | Cast: `float val = static_cast<float>((slider.getValue() - slider.getMinimum()) / ...);`. |
| BoxSliderLookAndFeel.cpp | 53 | Narrowing `int` → `float` in `slider.getWidth()` | **Valid** | Cast: `int(static_cast<float>(slider.getWidth()) * val)`. |
| BoxSliderLookAndFeel.cpp | 58 | Narrowing `int` → `float` in `slider.getHeight()` | **Valid** | Same as line 53. |
| TuningComponent.cpp | 71 | `frequencyOffsetW` calculated but never used | **Valid** | Either wire up the `frequencyOffset` label with this width, or delete the variable until the label is added. |
| PluginEditor.cpp | 119–162 | 22 × `ptr.get()->method()` — redundant `.get()` | **Valid (style)** | Replace all `ptr.get()->` with `ptr->` throughout the tab-switching lambda and `resized()`. |
| PluginEditor.cpp | 207 | Narrowing: `float * int` result stored in `int modulatorBoundryY` | **Valid** | Cast: `int modulatorBoundryY = static_cast<int>(bounds.getHeight() * modulatorDividerPercentage);`. |
| PluginEditor.cpp | 214 | Two more `generatePanel.get()->` calls | **Valid** | Same fix as the block above. |
| PluginEditor.cpp | 216 | Narrowing `float` → `int` in `setBounds` height argument | **Valid** | Cast: `static_cast<int>(bounds.getHeight() * (1 - modulatorDividerPercentage) - 2)`. |
| PluginProcessor.cpp | 80 | Unused `index` in `setCurrentProgram` | **Low priority** | JUCE boilerplate stub; add `juce::ignoreUnused(index);`. |
| PluginProcessor.cpp | 84 | Unused `index` in `getProgramName` | **Low priority** | Same. |
| PluginProcessor.cpp | 89 | Unused `index`, `newName` in `changeProgramName` | **Low priority** | Same: `juce::ignoreUnused(index, newName);`. |

---

## Fix plan (in order)

Bugs first, then conformance errors that break clang builds, then style/performance, then low-priority suppressions.

1. **[BUG] ButtonComponent.cpp:86** — Delete the stray `false;` statement. If the intent was `hovering = false;`, restore that assignment; it is the only thing missing from `mouseExit`.

2. **[CONFORMANCE ERROR] OvertoneComponent.h:56** — Remove default member initialisers from `OvertoneLayout` and provide explicit values in the `layout` initialiser:
   ```cpp
   struct OvertoneLayout {
       float tuningWidthFraction;
       float waveformWidthFraction;
   };
   static constexpr OvertoneLayout layout = { 1.0f / 7.0f, 2.0f / 7.0f };
   ```
   This is required for clang compliance (CWG 1626) and has no impact on MSVC.

3. **[CONFORMANCE ERROR] HarmonicEditor.h:54** — Same fix for `Layout`. Remove default member initialisers from the struct and list all eight values explicitly in the `layout` definition:
   ```cpp
   struct Layout {
       int controlBarHeight;
       int controlGap;
       int contentPadding;
       int labelHeight;
       int textWidthThreshold;
       int defaultSliderWidth;
       int minZoom;
       int maxZoom;
   };
   static inline constexpr Layout layout = { 18, 4, 2, 14, 12, 15, 5, 40 };
   ```

4. **[BUG] DraggableTextLabel.cpp:17** — Reorder the constructor initialiser list to match the field declaration order in the header (`background`, `outline`, `valueDisplay`, `decimalPlaces`, `parameter`). Mismatch causes silent initialisation surprises if dependencies between fields ever arise.

5. **[DEPRECATED API] OvertoneEngine.cpp:40** — Replace `juce::MidiBuffer::Iterator` with a range-based for loop:
   ```cpp
   for (const auto meta : midiMessages)
   {
       // meta.getMessage(), meta.samplePosition
   }
   ```

6. **[MISSING OVERRIDE] BoxSliderComponent.h:27** — Add `override` to `mouseDrag`.

7. **[MISSING OVERRIDE] PanelComponent.h:69** — Add `override` to `mouseUp`.

8. **[LOGIC] HorizontalViewport.cpp:29** — Replace `if (auto* content = getViewedComponent())` with `if (getViewedComponent() != nullptr)` to eliminate the bound-but-unused variable warning and make the intent explicit.

9. **[PERFORMANCE] GraphicsImporter.cpp:87** — Change `juce::File file` to `const juce::File& file`.

10. **[PERFORMANCE] HeaderConfig.cpp:17** — Change the `name(name)` initialiser to `name(std::move(name))`.

11. **[CORRECTNESS] BoxSliderLookAndFeel.cpp:28** — Add `const` to `getSlopeAmount()`.

12. **[NARROWING — OvertoneEngine]** OvertoneEngine.cpp:63 — Cast `readSample()` return to `float`.

13. **[NARROWING — HarmonicEditor]** HarmonicEditor.cpp:84, 261, 272 — Cast `int` pixel values to `float` at each arithmetic site.

14. **[NARROWING — OvertoneComponent]** OvertoneComponent.cpp:48 — Cast `total` to `float`.

15. **[NARROWING — HeaderComponent]** HeaderComponent.cpp, all sites — Declare `x`, `y`, `width`, `height`, `lowerY`, `barrierX` as `float` (or cast); they originate from `getWidth()` / `getHeight()` and are only passed to `g.drawLine()` / `g.fillRect()` which take `float`.

16. **[NARROWING — BoxSliderLookAndFeel]** BoxSliderLookAndFeel.cpp:38, 53, 58 — Cast `double/int` operands to `float`.

17. **[NARROWING — DraggableTextLabel]** DraggableTextLabel.cpp:30, 37 — Cast `e.getPosition().y` to `float`.

18. **[NARROWING — PluginEditor]** PluginEditor.cpp:207, 216 — Cast the floating-point layout calculations to `int` for `setBounds`.

19. **[NARROWING — ParameterConfigs]** ParameterConfigs.h:27 — `static_cast<float>(index + 1)`.

20. **[STYLE] PluginEditor.cpp:119–162, 214** — Replace all `ptr.get()->` with `ptr->` (24 occurrences).

21. **[UNUSED] TuningComponent.cpp:71** — Delete `frequencyOffsetW` until the `frequencyOffset` label is wired to a width.

22. **[UNUSED PARAMS — stubs] ButtonComponent.cpp:54, 61, 76, 84** — Add `juce::ignoreUnused(event);` to each handler that ignores its parameter.

23. **[UNUSED PARAMS — stubs] BoxSliderLookAndFeel.cpp:33–34** — Add `juce::ignoreUnused(x, y, width, height, sliderPos, minSliderPos, maxSliderPos);`.

24. **[UNUSED PARAMS — stubs] HorizontalViewport.cpp:27** — Add `juce::ignoreUnused(event);`.

25. **[UNUSED PARAMS — stubs] OvertoneEngine.cpp:26** — Add `juce::ignoreUnused(samplesPerBlock);`.

26. **[UNUSED PARAMS — boilerplate] PluginProcessor.cpp:80, 84, 89** — Add `juce::ignoreUnused(...)` to the three JUCE-mandated stub overrides.

27. **[UNUSED PARAM] GraphicsImporter.cpp:103** — Add `juce::ignoreUnused(filePath);` until `save()` is implemented.

28. **[LOW PRIORITY — static init] ParameterConfigs.h:50–70** — Change the five `inline juce::String` ID variables to `inline constexpr const char*` to eliminate any theoretical static-initialisation-order risk.

29. **[LOW PRIORITY — unused constants] Constants.h:22–25** — Leave `minWidth`, `minHeight`, `maxWidth`, `maxHeight` until the resize-constraint code is added; remove them at that point if not used.
