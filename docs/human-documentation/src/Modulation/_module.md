# src/Modulation/ — module

## Related docs
- The one function everything here bends a curve with: [`docs/human-documentation/src/Modulation/EnvelopeCurve.md`](docs/human-documentation/src/Modulation/EnvelopeCurve.md).
- The anchor envelope's four files: [`AhdsrEnvelope.md`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrEnvelope.md), [`AhdsrComponent.md`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrComponent.md), [`AhdsrGraphComponent.md`](docs/human-documentation/src/Modulation/Ahdsr/AhdsrGraphComponent.md), and their configs.
- Where the envelope currently reaches the signal: [`docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md`](docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md).
- [`docs/conventions.md`](docs/conventions.md) — "Section folders — flat per-tab `src/` layout", the rule that put this folder here.
- [`docs/glossary.md`](docs/glossary.md) — **anchor AHDSR**, **tension / shape**, **visible span**, **fit action**.

## Role
Everything that shapes a value over time: the shared curve function, and the anchor amplitude envelope built from it — its DSP, its card, and its editable graph.

## Design reasoning

**This folder is unusual in mixing DSP and graphics, and that is the point rather than an oversight.** Every other top-level folder splits along that line: `Generate/` is engine code, `Graphics/` is widgets. Here `AhdsrEnvelope` renders audio and `AhdsrGraphComponent` paints pixels, and they sit side by side. The reason is the invariant below — the two are two *views* of one envelope, and separating them by discipline would put the thing they must agree about in neither folder.

**One curve function, two consumers, and no second implementation anywhere.** [`EnvelopeCurve`](docs/human-documentation/src/Modulation/EnvelopeCurve.md) owns the arithmetic that turns a shape number into a height. The graph samples it to draw the line; the DSP samples it to render the sound. Neither has its own version, and a second implementation on either side would be a defect **even if it were correct on the day it was written** — because the two would then be free to drift, and nothing would report it. The whole folder is arranged around keeping that single dependency visible: `EnvelopeCurve.h` depends on nothing, and both consumers depend on it.

**Envelope state is per-voice; envelope parameters are global.** That split runs through everything here and explains several shapes that otherwise look arbitrary. There is one amplitude envelope in the plugin, so there are eight parameters — but a note's *position* in that envelope is its own, so there is one `AhdsrEnvelope` instance per voice. This is why `AhdsrEnvelope::Settings` is passed to `nextSample()` rather than stored in the object: storing it would mean one copy per voice of numbers that are identical across all of them.

**The graph is the reason this envelope is worth building rather than reusing a stock ADSR.** It edits stage boundaries *and* the tension of each curved stage in place. Everything in `Ahdsr/` serves that: the curve model exists so the bend is one number, the config carries the axis behaviour, and the card exists to give the graph a full-width home above its knob row.

**Five stages including Hold, because the envelope is fixed in place.** Settled 2026-07-25. The anchor envelope cannot be removed or reordered, so its limitations become the instrument's limitations — which is the argument for making it more flexible than a four-stage ADSR, not less.

## History & evolution

**Created 2026-08-23**, the folder and everything in it, as the anchor AHDSR was built. It did not exist before: per the flat per-tab layout convention, a section folder is created when its section is built rather than reserved up front.

**Built interface-first, deliberately.** The card, the graph and the knob all existed and were fully interactive while the envelope was **silent by construction** — no DSP, no engine hookup. The evidence for that was the null-test suites rendering bit-identical through five chapters of UI work. Only then was the state machine written, and only then wired in. The order was the developer's call: the interface is the part that needed judging by eye, and judging it did not require the sound.

**The envelope became audible on 2026-08-23**, when [`OvertoneEngine`](docs/human-documentation/src/Generate/Overtone/OvertoneEngine.md) gained one `AhdsrEnvelope` per voice. That change also redefined what a voice *is* — a voice now sounds until its envelope reaches Idle rather than until note-off — which had a far wider blast radius in the engine than the envelope itself did.

## Open questions / friction with Plugin-vision

- **The VCA is in the wrong place, knowingly and temporarily.** The envelope multiplies the voice sum directly inside `OvertoneEngine::readSample()`, where [`docs/plugin-vision.md`](docs/plugin-vision.md) §6.1 says the amplitude envelope should reach the signal through the modulation router targeting mixer output, like every other modulator. That router does not exist yet, and shipping a permanently silent envelope until it did was judged worse. **This is the folder's single largest outstanding debt**, it is one commented line to delete, and the contradiction with §6.1 is recorded here rather than left to be discovered in the code.
- **Nothing here is generic yet.** `AhdsrEnvelope` is written to be reusable by the planned generic AHDSR modulators — it knows nothing about the amplitude path — but no second caller exists, so that claim is untested. The configs are the opposite: `AhdsrGraphConfig` has exactly one key, and a per-modulator type colour will force it to grow.
- **Only the pure functions are unit-tested.** `EnvelopeCurve`, `AhdsrEnvelope` and the graph's layout arithmetic all have suites. Everything requiring a pointer — hit-testing, dragging, the wheel gestures, the scrollbar drag — is manually verified only, because the screenshot harness captures idle state and cannot drive interaction.
- **No audio baseline covers the release tail**, since the null-test fixtures send a note-on and never a note-off. The most complex part of the envelope's runtime behaviour is guarded by unit tests alone.

## Contents

- `EnvelopeCurve.h` — the single bend function, depended on by both the graph and the DSP and depending on nothing itself.
- `Ahdsr/AhdsrEnvelope.h` / `.cpp` — the per-voice state machine. No knowledge of parameters, the registry or the processor.
- `Ahdsr/AhdsrComponent.h` / `.cpp` — the card: graph, time-axis scrollbar, five stage columns.
- `Ahdsr/AhdsrConfig.h` — the card's layout and child-key data.
- `Ahdsr/AhdsrGraphComponent.h` / `.cpp` — the directly-editable curve.
- `Ahdsr/AhdsrGraphConfig.h` — the graph's style and axis-behaviour data.

## Source files

**Documents this folder:**
- [`src/Modulation/`](src/Modulation/)
