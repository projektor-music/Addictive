# HarmonicEditorConfig

## Related docs
- The component this configures: [`docs/human-documentation/src/Generators/OvertoneGenerator/Units/HarmonicEditor.md`](docs/human-documentation/src/Generators/OvertoneGenerator/Units/HarmonicEditor.md).
- The key/`ConfigFactory` architecture this is one instance of: [`docs/human-documentation/src/Graphics/Configs/_module.md`](docs/human-documentation/src/Graphics/Configs/_module.md), [`docs/human-documentation/src/Graphics/Configs/ConfigFactory.md`](docs/human-documentation/src/Graphics/Configs/ConfigFactory.md), [`docs/human-documentation/src/Graphics/Configs/ConfigKeys.md`](docs/human-documentation/src/Graphics/Configs/ConfigKeys.md).
- The sibling Unit configs it deliberately does not resemble: [`docs/human-documentation/src/Graphics/Configs/Units/TuningConfig.md`](docs/human-documentation/src/Graphics/Configs/Units/TuningConfig.md), [`docs/human-documentation/src/Graphics/Configs/Units/PresetBrowserConfig.md`](docs/human-documentation/src/Graphics/Configs/Units/PresetBrowserConfig.md).
- [`docs/conventions.md`](docs/conventions.md) → "Component and config architecture" (the awarding rule) and "General engineering conventions" (the `<name><Property>` naming rule this config's fields follow).

## Role
The six live-editable interaction values for [`HarmonicEditor`](docs/human-documentation/src/Generators/OvertoneGenerator/Units/HarmonicEditor.md): the zoom slider's range and default, the slope slider's step and default, and the tolerance of the midpoint snap.

## Design reasoning

**It lives next to its component, not in `Graphics/Configs/Units/` with the other two Unit configs.** Settled 2026-07-26. `Graphics/` is deliberately being built as a *reusable* component library on top of JUCE, and `HarmonicEditor` is generator-specific — so its config follows the component rather than the registry. The cost is one `Generators/`-rooted `#include` in `ConfigFactory.h`, which previously included only from `Graphics/`; that include is called out in place so the exception reads as deliberate. **Rejected alternative: `Graphics/Configs/Units/HarmonicEditorConfig.h`**, which had the stronger local case — every other config is there, `ConfigFactory` already includes that folder, and generator-specific *keys* (`HarmonicBorderPanel`, `HarmonicViewportHorizontal`, and this config's own `ConfigKeys::HarmonicEditor`) do already live in `Graphics/Configs/ConfigKeys.h`. It lost because keeping `Graphics/` clean of plugin-specific data was judged worth more than the one-folder uniformity.

**It carries no child keys and no colours — the first Unit config that does neither.** [`TuningConfig`](docs/human-documentation/src/Graphics/Configs/Units/TuningConfig.md) holds four child keys plus one colour of its own; [`PresetBrowserConfig`](docs/human-documentation/src/Graphics/Configs/Units/PresetBrowserConfig.md) is purely compositional. This one is neither: every widget `HarmonicEditor` builds already resolves its own key directly at the construction site, and the component paints nothing but a flat background. So a Unit config's shape follows what its component actually needs, not a template.

**It carries no fixed size either, which is a deliberate omission and not an oversight.** `HarmonicEditor` flexes on both axes by design — that is what makes it the elastic member of `OvertoneComponent`'s row — so `BaseComponent`'s `std::nullopt` default is already correct and there are no `getFixedWidth()`/`getFixedHeight()` overrides to feed. Adding the fields "for uniformity" would have created a live-editing knob whose only use is to contradict a settled layout decision. It is the one config besides `StateColorConfig` with no `fixedWidth`, which is why `ConfigFactoryTests` flips `zoomMax` for its round-trip rather than the usual `fixedWidth`.

**Three values the editor uses are deliberately absent, each for the same reason: the algorithm fixes them, so a field would be a knob nobody can honour.** This is the third and fourth application of a rule first settled for `AudioParameterInt`'s step during the parameter-properties pass — *a value the algorithm or the framework fixes gets prose, not a constant.*

| value | why it is not a field |
|---|---|
| slope's `0..1` domain | `calculateSlopedSliderValue()` is *defined* on a `slopeAmount` of 0..1, and the midpoint snap fires only at slope exactly 1.0. A configurable maximum would put the transform outside its own domain and silently disable the snap. This is not a range choice; it is the definition of the transform. |
| zoom's step of `1.0` | A zoom value *is* a harmonic column width in whole pixels, and `harmonicSliderWidth` is an `int` populated via `static_cast<int>`. A fractional step could not survive the cast. |
| the snap target `0.5` | At slope 1.0 the sliders display values relative to the standard series, so the midpoint is the one position meaning "no deviation from it". Any other target would snap to a position that means nothing. Only the tolerance around it is authored — that is `snapAmount`. |

**`snapAmount` belongs here, not in `ParameterConfigs.h`.** The rejected option had a real case: `harmonicVolumeDefault()`'s doc comment in `ParameterConfigs.h` already describes the snap ("the 'standard series' the harmonic editor's slope control blends toward and that its 0.5 snap position snaps to"), so the tolerance would have sat beside the series that defines it. It lost because `snapAmount` is a **mouse-interaction tolerance, not a property of any parameter** — no host sees it, no preset stores it, and `ParameterConfigs.h`'s own header promises "every parameter's ID, range and default". Keeping it with the other five also means there is one file to open when tuning how the editor *feels*.

## History & evolution

**Created 2026-07-26, closing the codebase's last config-coverage gap.** `HarmonicEditor` had been the only component in the hierarchy resolving no config at all — see its own doc's History for why that survived a month unnoticed and what generalizes from it.

**All six fields are relocations, not inventions — but three were renamed on the way.** `zoomMin`/`zoomMax`/`zoomDefault` were `Layout::minZoom`/`maxZoom`/`defaultSliderWidth`. The first two were ordered backwards against the `<name><Property>` convention settled earlier the same day, and `defaultSliderWidth` named its *effect* (a column width) rather than its *control*, which is why it never read as the third member of the zoom family despite being exactly that. Realigning them is what made the move worth doing rather than carrying the old names across. `snapAmount` moved unchanged. `slopeStep` and `slopeDefault` were bare `0.01` and `0.0` literals in `createControls()` — named here for the first time.

**Slope gets a default but no min/max, and that asymmetry is the point.** The developer's framing was that slope is "so tight to behavior a min and max doesn't make sense," and the code backs it harder than the phrasing suggests — see the `0..1` row above.

**An earlier guess got this exactly backwards.** A 2026-07-17 pass proposed that `HarmonicEditor`'s *geometry* values were config material while the *interaction* values (`snapAmount`, `minZoom`/`maxZoom`) "are tied to the slope model's behavior and may belong with the component." The 2026-07-26 ruling reversed it: every interaction value graduated, and the five geometry values stayed in `Layout` still unruled. Worth keeping because the plausible-sounding split — "behaviour stays, appearance moves" — is the one to distrust: what actually decides it is whether a user would ever want to edit the value live.

## Reference

Every member of `HarmonicEditorConfig`, one line each:

- `HarmonicEditorConfig(zoomMin, zoomMax, zoomDefault, slopeStep, slopeDefault, snapAmount)` — constructs the value object. Field order follows the `Min, Max, Step, Default` convention within each family.
- `getZoomMin() const` — narrowest harmonic column width the zoom slider allows, in pixels; `5`.
- `getZoomMax() const` — widest column width the zoom slider allows; `40`.
- `getZoomDefault() const` — starting column width and the zoom slider's double-click reset target; `15`. Also the initial value of `HarmonicEditor::harmonicSliderWidth`.
- `getSlopeStep() const` — slope slider resolution across its fixed 0..1 domain; `0.01`, i.e. 100 steps across the transform.
- `getSlopeDefault() const` — starting slope and the slope slider's double-click reset target; `0.0`.
- `getSnapAmount() const` — distance from 0.5, in slider display units, within which a volume snaps to it; `0.03f`. Read at four call sites, two of which are `static` and take it as an argument.
- `zoomMin`, `zoomMax`, `zoomDefault` *(private)* — `int`, because a zoom value is a whole-pixel column width.
- `slopeStep`, `slopeDefault` *(private)* — `double`, matching `juce::Slider::setRange`/`setValue`.
- `snapAmount` *(private)* — `float`, matching the slider display values it is compared against.

## Source files

**Documents this file:**
- [`src/Generators/OvertoneGenerator/Units/HarmonicEditorConfig.h`](src/Generators/OvertoneGenerator/Units/HarmonicEditorConfig.h)

**Related — source for files this doc refers to:**
- [`src/Generators/OvertoneGenerator/Units/HarmonicEditor.h`](src/Generators/OvertoneGenerator/Units/HarmonicEditor.h)
- [`src/Generators/OvertoneGenerator/Units/HarmonicEditor.cpp`](src/Generators/OvertoneGenerator/Units/HarmonicEditor.cpp)
- [`src/Graphics/Configs/ConfigFactory.h`](src/Graphics/Configs/ConfigFactory.h)
- [`src/Graphics/Configs/ConfigFactory.cpp`](src/Graphics/Configs/ConfigFactory.cpp)
- [`src/Graphics/Configs/ConfigKeys.h`](src/Graphics/Configs/ConfigKeys.h)
- [`src/Graphics/Configs/Units/TuningConfig.h`](src/Graphics/Configs/Units/TuningConfig.h)
- [`src/Graphics/Configs/Units/PresetBrowserConfig.h`](src/Graphics/Configs/Units/PresetBrowserConfig.h)
- [`src/Core/Parameters/ParameterConfigs.h`](src/Core/Parameters/ParameterConfigs.h)
- [`src/Tests/UnitTests/ConfigFactoryTests.cpp`](src/Tests/UnitTests/ConfigFactoryTests.cpp)
