# Manual 5 — Drafted content and the coverage check

Writes a first draft of every chapter and entry from the code, and completes `ManualCoverageTests` so a missing or stale entry fails the suite (design: `docs/plugin-vision.md` §9 "Implementation design").

## Status

- **Finished** 2026-10-05; manual-6 is now the active plan of the set.
- Last completed: chapter 6.
- Next: nothing.
- Drift: `scripts/check_comments.py` bans the words "chapter", "plan" and ".md" in comments, so every comment this plan quotes is reworded around them (for example "manual file", "contents file", "Markdown page").

## Files to be touched

| File | Change |
|---|---|
| `src/Tests/UnitTests/ManualCoverageTests.cpp` | coverage section |
| `res/manual/contents.md` | the full tree |
| `res/manual/*.md` | 24 new chapter files; `interface.md`, `manual.md`, `keyboard-navigation.md` extended |
| `docs/conventions.md` | authoring rules |

## Writing rules for every entry

- Every chapter overview and every entry has all three bands, in order.
- **Beginner**: one to three plain sentences on what the control does to the sound or the view, no jargon the band does not explain.
- **Advanced**: exactly the line `*Advanced notes are still to be written.*`.
- **Expert**: what the code does — range, unit and default read from `ParameterConfigs.h`/`DomainStateConfigs.h`, the arithmetic in words or a short fenced C++ excerpt from the implementing function, and which class does it — read from the code, never inferred from a name or comment.
- Only the manual-1 subset: no `####`, no nested lists, no blockquotes, no HTML, links only as `[text](#anchor)`.
- Each entry's `##` heading text is the label the user sees on screen (Title Case per conventions), and its anchor is the element's anchor.
- Run `python scripts/run_unit_tests.py --filter ManualCoverage` after each chapter; the coverage cases fail only for chapters not yet written.

---

## 1. The coverage section

The check that keeps the manual honest through the long gap to final authoring (MAN14).

- [x] Add `beginTest("the shipped manual covers the plugin")` to `ManualCoverageTests.cpp`, with the BinaryData-loaded library and the editor built as in the manual-3 live-tree case, asserting:
  - every anchor in `ManualAnchors::all()` is found by `find()`;
  - every non-empty `ManualAnchor::of()` on any editor descendant, hidden ones included, is found by `find()`;
  - every chapter and entry anchor in the library is in `ManualAnchors::all()`, or is the `getParameterID()` of one of the processor's parameters, or is the `id` of one of `DomainStateConfigs::createEntryDeclarations()` — otherwise it is an orphan;
  - every chapter overview and entry has its Beginner band, and all three bands are present (`isDocumentedAt` alone cannot see a missing middle band, so read `bands` directly).
- [x] Coverage stays monotonic by construction, because a level renders every band below it; no separate monotonic case is written.
- [x] Run the filter and confirm the coverage case fails, naming the missing anchors.
- [x] Commit: `test(manual): the shipped manual must cover the plugin`.

## 2. Interface, header and shared chrome

- [x] Replace `res/manual/contents.md` with:

```markdown
- interface.md
  - manual.md
  - keyboard-navigation.md
  - header.md
    - preset-browser.md
  - panel.md
  - generate.md
    - overtone.md
      - musical-scale.md
      - tuning.md
      - harmonic-editor.md
      - waveform.md
      - output.md
      - effects-strip.md
        - harmonic-globals.md
        - insert-slot.md
        - remap.md
  - modulation.md
    - amp-envelope.md
    - lfo.md
    - mod-wheel.md
    - parameter-popup.md
      - modulation-row.md
  - keyboard.md
    - voices.md
    - keyboard-scale.md
  - console.md
```

- [x] Extend `interface.md` to all three bands; give `manual.md` and `keyboard-navigation.md` their Advanced and Expert bands.
- [x] Write `header.md` (`header`: `header.tabGenerate`, `header.tabMix`, `header.tabEffect`, `header.tabAssign`, `header.manualMode`), `preset-browser.md` (`presetBrowser`: `.previous`, `.next`, `.preset`, `.menu`, the menu entry list described in `.menu`) and `panel.md` (`panel`: `panel.close`, `panel.minimize`, `panel.popOut`, with `panel.close` saying it also empties an insert slot).
- [x] Commit: `docs(manual): interface and header chapters`.

## 3. The generator

- [x] Write `generate.md` (`generate`) and `overtone.md` (`overtone`).
- [x] Write `musical-scale.md` (`musicalScale`: `osc_scale_key`, `osc_scale_type`, `osc_scale_coarse`, `osc_scale_freq_offset`).
- [x] Write `tuning.md` (`tuning`: `octave`, `semitone`, `cent`, `coarsePitch`, `frequencyOffset`).
- [x] Write `harmonic-editor.md` (`harmonicEditor`: `harmonic_volume`, `harmonic_phase`, `harmonicEditor.zoom`, `harmonicEditor.slope`).
- [x] Write `waveform.md` (`waveform`: `waveform.viewComputed`, `waveform.viewMeasured`, `waveform.viewSpectrum`, `waveform.scale`, `waveform.time`).
- [x] Write `output.md` (`output`: `oscVolume`, `osc_mute`, `osc_polarity`, `osc_hard_clip`, `osc_soft_clip`).
- [x] Write `effects-strip.md` (`effectsStrip`), `harmonic-globals.md` (`harmonicGlobals`: `osc1_basics_phase`, `osc1_basics_randomize`, `osc1_basics_count`), `insert-slot.md` (`insertSlot`: the three `insertSlot.target*`, the three `insertSlot.depth*`, `insertSlot.popOut`) and `remap.md` (`remap`).
- [x] Commit: `docs(manual): generator chapters`.

## 4. Modulation

- [x] Write `modulation.md` (`modulation`: `modulation.chip`, with arming, Shift-drag and Alt-bipolar in its bands).
- [x] Write `amp-envelope.md` (`ampEnv`: `ampEnvAttack`, `ampEnvHold`, `ampEnvDecay`, `ampEnvSustain`, `ampEnvRelease`, `ampEnv.graph`, `ampEnv.fit`, `ampEnv.scroll`).
- [x] Write `lfo.md` (`lfo`: `lfo1Curve`, `lfo1Trigger`, `lfo1Timebase`, `lfo1Rate`, `lfo1Division`, `lfo1GridX`, `lfo1GridY`, `lfo1Snap`, `lfo.popOut`).
- [x] Write `mod-wheel.md` (`modWheelCard`: `modWheelCurve`).
- [x] Write `parameter-popup.md` (`parameterPopup`: `parameterPopup.value`, including typed note values) and `modulation-row.md` (`modulationRow`: `modulationRow.depth`, `modulationRow.bipolar`, `modulationRow.remove`).
- [x] Commit: `docs(manual): modulation chapters`.

## 5. Keyboard and console

- [x] Write `keyboard.md` (`keyboard`: `pitchBend`, `modWheel`, `keyboard_bend_up`, `keyboard_bend_down`, `keyboard.keys`).
- [x] Write `voices.md` (`voices`: `voice_count`, `glideTime`, `legato`, `glide_scaled`, `glide_overlap`, `voices.qwerty`).
- [x] Write `keyboard-scale.md` (`keyboardScale`: `keyboard_scale_key`, `keyboard_scale_type`).
- [x] Write `console.md` (`console`: `console.menu`, `console.terminal`, `console.entry`, `console.send`, every command from `CommandInterpreter::getCommandNames()` in the Expert band).
- [x] Run the filter; every ManualCoverage case must pass, and `getProblems()` must be empty.
- [x] Commit: `docs(manual): keyboard and console chapters`.

## 6. Documentation

- [x] `docs/conventions.md` "Manual & preset system": add the writing rules above as one bullet ("Beginner plain, Advanced written later, Expert read from the code").
- [x] `docs/structure.md`: list every `res/manual/` file.
- [x] Tick every box, set Status to finished, set manual-6's Status to active and remove its ⛔ banner.
- [x] Commit: `docs(manual): record the content`.
