# t1 — Tight unison restored

Plan 1 of the nine-plan set t1..t9 cut from the 2026-12-06 TODO testing notes; run in order t1 → t9.

## Status

- Chapters 1 and 2 done (4a780a0, 4228f5e); the null tests ran with t3 and the unison case still matches.
- Next: t2.
- Drift: none found at writing (2026-12-06).

## Decisions (developer, 2026-12-06)

- Tight gets its pre-2026-12-05 pan and blend back, because the developer heard the current Tight as essentially identical to Standard.
- Blend keeps its value when Style switches, so Tight at the default 80 is the old Tight at 80; *rejected:* resetting Blend to 0 on a switch to Tight.
- Spacing, Randomize and the in-phase start stay shared by both styles, since the note named only stereo and blend.
- No level normalization option is built after the reference renders below; *rejected:* a Normalize toggle in the unison popup.

## Files to be touched

| File | Change |
|---|---|
| `src/Mix/MixerEngine.h` | `unisonGain` contract, `UnisonStyle`-dependent pan documented on `resetVoice` |
| `src/Mix/MixerEngine.cpp` | Tight weight and Tight pan |
| `src/Core/Parameters/MixConfigs.h` | `UnisonStyle` comment |
| `src/Core/Parameters/DomainStateConfigs.h` | `layoutVersion` 3 |
| `src/Tests/UnitTests/MixerEngineTests.cpp` | Tight cases rewritten first |
| `res/manual/mix.md` | Tight described as it now sounds |
| `docs/plugin-vision.md` | §4.2 Matrix bullets |
| `docs/glossary.md` | "Unison style" |
| `docs/lessons.md` | the level renders, via `manage_lessons.py` |
| `docs/human-documentation/src/Mix/MixerEngine.md` | Tight's history |

## 1. Engine

Tight goes back to weighting copies by distance from the middle with Blend 0 equal, and to panning by detune position on the balance law.

- [x] Rewrite the test "Tight blend 100 sounds every copy equally…" in `MixerEngineTests.cpp` as "Tight blend 0 sounds every copy equally, and blend 100 silences the outermost copies" (count 3..16: `unisonGain(0, count, 100, Tight) == 0`, `unisonGain(count - 1, count, 100, Tight) == 0`, every copy at Blend 0 is `1 / sqrt(count)`).
- [x] Add the test "a count of 2 under Tight stays equal at any blend" (`unisonGain(0, 2, b, Tight) == unisonGain(1, 2, b, Tight)` for b in 0, 50, 100).
- [x] Add the test "Tight pans the flattest copy left and the sharpest right on the balance law" through the existing `Fixture` used by "copies replace the cell's base send and pan by their place": count 3, Spread 100, style Tight, copy 0's latched gains are `balanceGains(-1)` = (1, 0) and copy 2's are (0, 1), copy 1's are (1, 1).
- [x] In `MixerEngine::unisonGain`, the Tight lambda branch becomes `return count > 2 ? 1.0f - blend * std::abs(unisonPosition(copy, count)) : 1.0f;` (the power normalisation below it is unchanged).
- [x] In `MixerEngine::resetVoice`, the pan becomes style-dependent:

  ```cpp
  const auto [panLeft, panRight] = style == UnisonStyle::Tight
      ? balanceGains(unisonPosition(copy, count) * spread / 100.0f)
      : unisonPanGains(unisonSide(copy, count) * spread / 100.0f);
  ```

- [x] `MixerEngine.h`: `unisonGain`'s comment reads "Copy `index` of `count`'s gain at `blendPercent` under `style`, normalised so the copies' powers sum to 1: Standard fades the rest against the middle copy or pair as Blend falls, Tight fades copies by their distance from the middle as Blend rises."
- [x] `MixConfigs.h`: `UnisonStyle`'s comment reads "How a unison cell weighs and pans its copies: Standard fades the middle copy or pair against the rest and pans neighbours to opposite sides, Tight fades copies by their distance from the middle and pans them flat-left to sharp-right."
- [x] `DomainStateConfigs::layoutVersion` becomes 3, because Tight's Blend changes meaning; update the one place `DomainStateRegistryTests.cpp` or `DomainStateSerializationTests.cpp` expects 2.
- [x] Run `python scripts/run_unit_tests.py` behind the banner; the Tight cases pass.
- [x] Run `python scripts/run_null_tests.py` behind the banner; no case sets Tight, so every baseline still matches (run once after t3, covering t1 and t2).
- [x] Commit `fix(mix): Tight unison gets its original pan and blend back`.

## 2. Docs

The level renders and the restored Tight are written down where the next session looks.

- [x] `docs/plugin-vision.md` §4.2 "Matrix": replace the bullet "Both styles pan neighbouring copies hard…" with "Standard pans neighbouring copies hard to opposite sides at Spread 100, as Serum 2 and Vital were measured to (2026-12-05), and Tight pans flat left to sharp right on the balance law, restored 2026-12-06 because the developer heard the new Tight as essentially identical to Standard."
- [x] Same section: replace the Blend bullet with "Standard's Blend runs as in Serum 2 and Vital, 0 the middle copy or pair alone and 100 every copy equal, default 80, and Tight's runs its original way, 0 every copy equal and 100 the outermost copies silent (restored 2026-12-06); *rejected:* resetting Blend to 0 when switching to Tight."
- [x] Same section: add "Neither Serum 2 nor Vital normalizes level for more notes, and of the two only Vital holds unison level constant as ours does, so no normalization option is added (developer, 2026-12-06); *rejected:* a Normalize toggle in the unison popup."
- [x] `docs/glossary.md` "Unison style": "…Standard fades the middle copy or pair against the rest and pans neighbours apart, and Tight, the original sound, fades each copy by its distance from the middle and pans flat left to sharp right; `UnisonStyle`."
- [x] `res/manual/mix.md`: the Style sentence reads "Style picks Standard, the blend most synths use, or Tight, Addictive's first unison, which pans the copies from flat on the left to sharp on the right and fades the outer copies as Blend rises."; the Expert line's Blend clause reads "Blend from 0 to 100 %, default 80 %: under Standard 0 is the middle copy or pair alone and 100 every copy equal, under Tight 0 is every copy equal and 100 silences the outermost pair".
- [x] `docs/human-documentation/src/Mix/MixerEngine.md`: one sentence that Tight's pan and blend were restored on 2026-12-06 after the developer heard it as identical to Standard.
- [x] `python scripts/manage_lessons.py --action add --tags dsp,unison,level,reference --files src/Mix/MixerEngine.cpp --desc "Rendered as saws and sines at C0, Serum 2 and Vital both add 3 dB per doubling of notes, Vital holds unison level within 0.5 dB from 1 to 16 voices while Serum 2 rises about 5 dB from 3 to 16, and an in-phase start (our Randomize 0, their random phase 0) is up to 9 dB louder for the first 0.2 s."`
- [x] Commit `docs: Tight unison restored, and the level renders`.
