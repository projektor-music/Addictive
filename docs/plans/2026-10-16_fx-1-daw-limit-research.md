# Effects 1 — DAW parameter-limit research

Answers §16 OPEN #1 for the effects set's real parameter count, before any of it is registered.

Plan 1 of 14 in the effects set.

## Status

- **Finished 2026-10-16.**
- Order: **fx-1-daw-limit-research** → fx-2-patch-model → fx-3-parameters → fx-4-engine → fx-5-canvas → fx-6-canvas-keyboard → fx-7-filter → fx-8-eq → fx-9-compressor → fx-10-distortion → fx-11-chorus → fx-12-delay → fx-13-reverb → fx-14-reverb-special-modes.
- Last completed: chapter 1.
- Next: none; fx-2-patch-model is the active plan.
- Drift: none; written against the code on 2026-10-16.

## Settled decisions

- The research is done by Claude, as the developer asked in the 2026-10-16 grilling.
- The research reports and recommends; it changes no other plan, and the instance cap stays 8 unless the developer later says otherwise.
- The count researched is the one fx-3 registers: about 1,840 parameters (800 effect parameters, 976 cable gains, the 60 that exist today).

## Files to be touched

| File | Change |
|---|---|
| `docs/overviews/2026-10-16_daw-parameter-limits.md` | New: the findings. |
| `docs/plugin-vision.md` | §16 OPEN #1 gets a one-line pointer to the findings. |

---

## Chapter 1 — Research and write-up

This chapter gathers primary-source evidence on how hosts handle a ~1,840-parameter VST3/CLAP plugin.

Not testable: research.

### What the document must answer, one section each

1. **Hard limits** per host: Ableton Live 12, Bitwig Studio 5, FL Studio 2024, Reaper 7, Cubase 13/14, Studio One 6, Logic Pro (AU, for later).
2. **Automation UX** per host past a few hundred parameters (Live's "Configure" mode, Bitwig's parameter list, FL's "Browse parameters", Reaper's envelope list).
3. **Performance**: known costs of large VST3 parameter counts (host scan time, `getStateInformation` size, per-parameter `IEditController` overhead, parameter-change queue cost), and anything JUCE's VST3 wrapper adds (`juce_audio_plugin_client/VST3`).
4. **CLAP**: whether its parameter model changes any of the above.
5. **Hiding inactive parameters**: whether VST3 or CLAP lets a plugin hide an unoccupied instance's parameters from automation lists (the §16 "needs to be checked" note), and what JUCE exposes for it (`AudioProcessorParameter::isAutomatable()`, `isMetaParameter()`, VST3 `kIsHidden`).
6. **Recommendation**: one sentence on whether 1,840 is safe, and one on what to change if it is not.

### Checkboxes

- [x] Read `lib/JUCE/modules/juce_audio_plugin_client/juce_audio_plugin_client_VST3.cpp` for how parameters are exposed and whether a hidden flag is reachable.
- [x] Search primary sources (host manuals, developer forums from the host vendors, the KVR and JUCE forums for first-hand reports, the VST3 SDK docs under `VST_SDK/`) for each question above, using the `research` skill's approach.
- [x] Write `docs/overviews/2026-10-16_daw-parameter-limits.md`: one section per question, each claim with its source link, each sentence one point.
- [x] Append to `docs/plugin-vision.md` §16 OPEN #1: "Researched 2026-10-16 for the effects set's ~1,840 parameters; see `docs/overviews/2026-10-16_daw-parameter-limits.md`."
- [x] Mark this plan finished in Status, make fx-2 the active plan (swap its banner for a Status line), and commit `docs: DAW parameter-limit research`.
