# Output {#output}

### Beginner

The oscillator's last stage: its volume, mute, polarity and clipping.

### Advanced

*Advanced notes are still to be written.*

### Expert

Volume is applied to each voice before they are summed; then come Mute, Invert and finally the clip stage, Hard Clip limiting the sum to full scale and Soft Clip rounding it with a tanh curve. Because Volume sits before the clip, it is also the drive control for both clip stages.

## Volume {#oscVolume}

### Beginner

The oscillator's level.

### Advanced

*Advanced notes are still to be written.*

### Expert

From -60 to 0 dB, default 0, where -60 dB is silence. With Soft Clip on, this sets how hard the clipper is driven, so lowering it cleans the sound up as well as quietening it.

## Amp Env {#osc_amp_env}

### Beginner

Whether the Amp Envelope shapes this generator.

### Advanced

*Advanced notes are still to be written.*

### Expert

On by default. Turn it off to hold the generator at full level and shape it with an added envelope; the note still ends when the Amp Envelope's release ends.

## Mute {#osc_mute}

### Beginner

Silences the oscillator.

### Advanced

*Advanced notes are still to be written.*

### Expert

Off by default; the voices keep running while muted, so unmuting resumes what is already playing. Route an LFO drawn as a square to it for rhythmic gating of the whole oscillator.

## Invert {#osc_polarity}

### Beginner

Flips the waveform upside down.

### Advanced

*Advanced notes are still to be written.*

### Expert

Off by default; it multiplies the output by -1. On its own it sounds the same, but when this sound is layered with another, inverting one can cancel or reinforce their shared low end.

## Hard Clip {#osc_hard_clip}

### Beginner

Cuts off anything louder than full scale.

### Advanced

*Advanced notes are still to be written.*

### Expert

Off by default; it limits the output to -1..1 and wins over Soft Clip when both are on. Push Volume high with it on for a harsh, square-like edge that adds strong odd harmonics.

## Soft Clip {#osc_soft_clip}

### Beginner

Rounds off loud peaks smoothly.

### Advanced

*Advanced notes are still to be written.*

### Expert

Off by default; it passes the output through a tanh curve. Use it for warm saturation that rounds loud peaks gradually rather than cutting them off.
