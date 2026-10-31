# Stereo or mono generators

The §5 research pass for the generators and mixer set, run on 2026-10-31.

## Decision

- Generators stay mono through the matrix, and stereo begins at the output cell.
- An output cell's unison copies are each mono and panned by spread, so a voice's channel signal is stereo from there on.
- A strip's pan and width act on that stereo signal per voice, and buses are stereo.
- With unison at 1 and pan and width at their defaults, left and right are identical, so the default patch keeps its null baselines.

## Evidence

| Question | Finding | Source |
|---|---|---|
| Where do comparable synths make stereo? | Sytrus, Vital, Serum and Omnisphere all spread unison voices across the stereo field. | [Sytrus manual](https://www.image-line.com/fl-studio-learning/fl-studio-online-manual/html/plugins/Sytrus.htm), [Vital forum](https://forum.vital.audio/t/oscillator-unison-spread-knobs-what-is/12841), [Omnisphere manual](https://support.spectrasonics.net/manual/Omnisphere/edit_page/oscillator/page22.html) |
| What does unison cost? | Sytrus states that unison triggers real voices and multiplies polyphony, and it ships a mono unison as a CPU saver. | [Sytrus manual](https://www.image-line.com/fl-studio-learning/fl-studio-online-manual/html/plugins/Sytrus.htm) |
| How does FM meet unison? | Vital users report left and right phasing and chaotic results above two voices, while Serum is reported to pair modulation per voice. | [Vital forum](https://forum.vital.audio/t/fm-synthesis-and-unison-problem/3459) |
| What does this engine cost? | 32 held voices of one generator take 5.7 % of a core at Release, so stereo generators would double a budget eight generators already multiply. | `docs/plans/2026-10-31_mod-2-dynamic-strip.md` benchmark |

## What was not confirmed

- No source documents how Vital or Serum apply FM relative to unison internally, so the forum reports are user observations.
- No source states Sytrus's unison position relative to its FM matrix.

## Consequences

- Every unison copy reads the same mono modulator, the channel's base render, so copies cannot drift apart the way the Vital reports describe.
- Per-oscillator spread is reached through a cell's unison, and pan does not exist on a generator.
- Stereo wavetable scanning stays foreclosed until a later type asks for it, which the developer can reopen with stereo generators.
- The strip's pan is a balance law, so its centre is exactly unity and a default patch stays bit-identical.
