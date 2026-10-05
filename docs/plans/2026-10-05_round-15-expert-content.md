# Round 15 — Expert bands written for sound design

⛔ **Do not start this plan until `2026-10-05_round-14-manual-viewer-polish.md` is finished.** Order: `round-10` → `round-11` → `round-12` → `round-13` → `round-14` → `round-15`.

Design: `docs/plugin-vision.md` §9 MAN7 "Refined 2026-10-05" and `docs/conventions.md` "Manual & preset system" — the Expert band explains code only where it shapes the sound and otherwise gives sound-design tips; the developer reads the whole manual before the demo ships, so this is a draft.

## Status

- **Finished** 2026-10-05 — the last plan of the set.
- Last completed: chapter 4.
- Next: nothing.
- Drift: legato also acts with several voices (a new note continues the held voice's envelope), so its band and the Voices band now say so.

## Files to be touched

| File | Change |
|---|---|
| every `res/manual/*.md` except `contents.md` (27 files, 112 Expert bands) | Expert bands rewritten |

## Shared rules for every chapter

Every Expert band in the chapter's files is rewritten by these rules, and nothing else in those files changes.

- **Sort each entry by one question: does the code decide what you hear?**
  - **Yes** (a parameter, the harmonic arrays, tuning, scale, output, inserts, envelopes, LFO, depth, voices): explain only the arithmetic, range, curve or ordering a sound designer can reason with, then give one sound-design tip.
  - **No** (tabs, panels, buttons, menus, views, navigation, console, the manual itself): no class, function, file, identifier or implementation detail at all; give a workflow or sound-design tip instead.
- One to four sentences per band; a code excerpt only in a "yes" entry, and only when the arithmetic is the point.
- Every number stated (range, unit, default, rate) is read from the implementing code, never from the old band or memory.
- Keep every heading, anchor and band; the Beginner and Advanced bands stay untouched, and an Expert band must never be emptied (`ManualCoverageTests` checks monotonic coverage).
- Example of a "no" rewrite — `waveform.viewComputed` was "Reconstructs one cycle from the harmonic arrays on a phase axis, applying the same count silencing and phase rotation the engine does; it only reads state." and becomes "Use Computed while shaping harmonics with no note held: it draws the cycle your edits describe before any modulation, so a sharp corner here means strong upper harmonics before you hear them."
- Run `python scripts/run_unit_tests.py --filter ManualCoverageTests` before each commit; it must pass.
- Do not run `scripts/build_manual_pdf.py` (pandoc and Typst are not installed).

Not testable beyond `ManualCoverageTests` (prose).

---

## 1. Interface, manual, navigation, header, preset browser and panel

The interface-level files are almost entirely "no" entries.

- [x] Rewrite the Expert bands of `interface.md`, `manual.md`, `keyboard-navigation.md`, `header.md`, `preset-browser.md` and `panel.md`.
- [x] Commit: `docs(manual): interface Expert bands give tips, not code`.

## 2. The generate tab and the Overtone Generator

- [x] Rewrite the Expert bands of `generate.md`, `overtone.md`, `musical-scale.md`, `tuning.md`, `harmonic-editor.md`, `waveform.md`, `output.md`, `effects-strip.md`, `harmonic-globals.md`, `insert-slot.md` and `remap.md`.
- [x] Commit: `docs(manual): generator Expert bands written for sound design`.

## 3. Modulation

- [x] Rewrite the Expert bands of `modulation.md`, `amp-envelope.md`, `lfo.md`, `mod-wheel.md`, `parameter-popup.md` and `modulation-row.md`.
- [x] Commit: `docs(manual): modulation Expert bands written for sound design`.

## 4. Keyboard and console

- [x] Rewrite the Expert bands of `keyboard.md`, `voices.md`, `keyboard-scale.md` and `console.md`.
- [x] Commit: `docs(manual): keyboard and console Expert bands written for sound design`.
- [x] Tick this plan's boxes and set Status to finished — the last plan of the set — in the same commit.
