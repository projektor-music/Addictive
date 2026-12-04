# Output {#output}

### Beginner

The generator's last stage: its volume, whether the Amp Envelope shapes it, mute, polarity and clipping.

### Advanced

Every switch here can be modulated, so an LFO can gate, flip or clip the generator in time with the music.

### Expert

Each note passes through Volume and the Amp Envelope, then Mute, Invert and the clip stage, so a clip bends every note on its own rather than the chord as a whole. Because Volume comes before the clip, it is also the drive control for both clip stages.

## Volume {#oscVolume}

### Beginner

The generator's level.

### Advanced

With a clip stage on, Volume sets how hard the clipper is driven, so lowering it cleans the sound up as well as quietening it.

### Expert

From -60 to 0 dB, default 0, skewed so -6 dB sits at the centre, where -60 dB is silence.

## Amp Env {#osc_amp_env}

### Beginner

Whether the Amp Envelope shapes this generator's volume.

### Advanced

Turn it off to hold the generator at full level and shape it with an added envelope instead; the note still ends when the Amp Envelope's release ends.

### Expert

On or off, default on.

## Mute {#osc_mute}

### Beginner

Silences the generator.

### Advanced

The notes keep running while muted, so unmuting resumes what is already playing; route a square LFO to it for rhythmic gating.

### Expert

On or off, default off.

## Invert {#osc_polarity}

### Beginner

Flips the waveform upside down.

### Advanced

On its own it sounds the same, but when this generator is layered with another, inverting one can cancel or reinforce their shared low end.

### Expert

On or off, default off; it multiplies the output by -1.

## Hard Clip {#osc_hard_clip}

### Beginner

Cuts off anything louder than full scale, for a harsh, buzzy edge.

### Advanced

Push Volume high with it on for a square-like edge with strong odd harmonics; switching it on switches Soft Clip off.

### Expert

On or off, default off; it limits each note to -1..1, and wins over Soft Clip if modulation turns both on.

## Soft Clip {#osc_soft_clip}

### Beginner

Rounds off loud peaks smoothly, for warm saturation.

### Advanced

It rounds peaks gradually rather than cutting them off, so it thickens a sound without the harshness of Hard Clip; switching it on switches Hard Clip off.

### Expert

On or off, default off; it passes each note through a tanh curve.
