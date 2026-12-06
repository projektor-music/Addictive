# u8 — More pictures in the manual

Plan 8 of the set u1..u8, run in order u1 → u8.

## Status

- Finished: chapters 1–2 done (2c6eb30, 979b675).
- Drift: built on the runner's shared processor the interface showed "Init*", posed by the entries before it, so it builds its own processor and editor in a small host component.
- Drift: the re-render also refreshed five existing pictures that u1, u3 and the t set had already changed.

## Decisions

- Six pictures join the thirteen: the whole interface, an LFO card, an Envelope card, a Mod Wheel card, the keyboard strip and the unison popup, because those chapters and entries describe something the reader cannot see in an existing picture.
- The whole interface is the editor at its default 1300 × 746 on the Generate tab, the one picture that shows how the tabs, the dock and the keyboard fit together.
- Sub-units already inside the Overtone picture (tuning, scale, waveform, output) get no picture of their own.
- Every new picture is rendered by `render_manual_screenshots.py` from a live component, never captured by hand, so a re-render keeps them current.

## Files to be touched

| File | Change |
|---|---|
| `src/Tests/ScreenshotTestRunner.h/.cpp` | six manual entries; the editor's saved size is kept |
| `res/manual/images/*.png` | six new pictures, the existing ones re-rendered |
| `res/manual/interface.md`, `lfo.md`, `envelope.md`, `mod-wheel.md`, `keyboard.md`, `mix.md` | one image line each |

## 1. The entries

- [x] `ScreenshotTestRunner::manualEntries()` gains, after the amp envelope, these entries, each with width and height 0 unless stated:
  - `{ "AddictiveAudioProcessorEditor", "interface", Constants::width, Constants::height }` building `std::make_unique<AddictiveAudioProcessorEditor>(*processor)`;
  - `{ "LfoComponent", "lfo" }` building `LfoComponent(ConfigKeys::Lfo, 0, registry, domainState, *domainStateWatcher, *floatingLayer)`, where `floatingLayer` is a new runner member `std::unique_ptr<FloatingLayerComponent>` ("Stands in for the editor's, for the LFO card that needs one to construct.") made in the constructor beside `domainStateWatcher`;
  - `{ "AhdsrComponent", "envelope" }` building `AhdsrComponent(ConfigKeys::Envelope, AhdsrBinding::envelope(0), registry)`;
  - `{ "ModWheelComponent", "mod-wheel" }` building `ModWheelComponent(ConfigKeys::ModWheel, 0, registry, domainState, *domainStateWatcher)`;
  - `{ "KeyboardStripComponent", "keyboard", Constants::width, Constants::keyboardStripHeight }` building `KeyboardStripComponent(ConfigKeys::KeyboardStrip, processor->getKeyboardInput(), registry, domainState, *domainStateWatcher)`;
  - `{ "UnisonPopupComponent", "unison", popupWidth, popupHeight }` building `UnisonPopupComponent(matrixConfig, 0, domainState, *domainStateWatcher)`, with `matrixConfig` and both sizes from `getMixMatrixConfig(ConfigKeys::MixMatrix)`.
- [x] `renderManualImages()` records `UserSettingsManager`'s editor width and height before its loop and writes them back and saves after it, as `ManualCoverageTests::withEditor` does, because building the editor stores its size.
- [x] The member comment "its editor is never created" becomes "its editor is created only for the manual's interface picture."
- [x] Not testable: pictures (testing rule 2).
- [x] Commit `feat(manual): six more manual pictures`.

## 2. Render and place

- [x] Run `python scripts/render_manual_screenshots.py` behind the banner; it writes all nineteen pictures without a failure.
- [x] Open each new picture and check it against `docs/design-standard.md`: nothing clipped, no stray state, text unelided.
- [x] Add one image line after each file's first Beginner paragraph, in the existing form:
  - `interface.md`: `![The whole interface](interface.png)`;
  - `lfo.md`: `![An LFO card](lfo.png)`;
  - `envelope.md`: `![An Envelope card](envelope.png)`;
  - `mod-wheel.md`: `![A Mod Wheel card](mod-wheel.png)`;
  - `keyboard.md`: `![The keyboard strip](keyboard.png)`;
  - `mix.md`, after the Unison entry's Beginner band: `![The unison popup](unison.png)`.
- [x] Run `python scripts/run_unit_tests.py --filter ManualCoverage` behind the banner; it passes.
- [x] Commit `docs(manual): pictures for the interface, the modulator cards, the keyboard and unison`.

## Layout spec

- Each picture is its component at its own authored size, the interface at 1300 × 746, the keyboard strip at 1300 × 80, the unison popup at 150 × 188; the manual viewer and the PDF scale them as they scale the existing ones.
- Every rule in `docs/design-standard.md` applies to what is pictured and was checked when the pictured components were designed; this plan changes no component.
