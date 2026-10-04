# Amp Envelope {#ampEnv}

### Beginner

Shapes every note's volume over time: attack, hold, decay, sustain and release.

### Advanced

*Advanced notes are still to be written.*

### Expert

Every note passes through this per-voice envelope; the time stages share a range up to 16 s, skewed so 400 ms sits at the centre of each control.

## Attack {#ampEnvAttack}

### Beginner

How long a note takes to rise to full level.

### Advanced

*Advanced notes are still to be written.*

### Expert

From 0.1 ms to 16 s, default 2 ms.

## Hold {#ampEnvHold}

### Beginner

How long the note stays at full level before decaying.

### Advanced

*Advanced notes are still to be written.*

### Expert

From 0 to 16 s, default 0.

## Decay {#ampEnvDecay}

### Beginner

How long the note takes to fall to the sustain level.

### Advanced

*Advanced notes are still to be written.*

### Expert

From 0.1 ms to 16 s, default 500 ms.

## Sustain {#ampEnvSustain}

### Beginner

The level held while the key stays down.

### Advanced

*Advanced notes are still to be written.*

### Expert

From -60 to 0 dB, default 0, skewed so -6 dB sits at the centre; converted to gain with `juce::Decibels::decibelsToGain`.

## Release {#ampEnvRelease}

### Beginner

How long the note takes to fade after the key is released.

### Advanced

*Advanced notes are still to be written.*

### Expert

From 0.1 ms to 16 s, default 50 ms.

## Envelope Graph {#ampEnv.graph}

### Beginner

Drag the handles to change the stages directly; the wheel zooms and Shift with the wheel scrolls.

### Advanced

*Advanced notes are still to be written.*

### Expert

Four boundary handles and three bend handles over a time axis that is never auto-fitted, so a short stage is drawn short; it draws by sampling the same curve function the sound uses.

## Fit Envelope {#ampEnv.fit}

### Beginner

Zooms the graph so the whole envelope fits.

### Advanced

*Advanced notes are still to be written.*

### Expert

A one-shot action that sets the visible time to fit the current stages.

## Scroll Bar {#ampEnv.scroll}

### Beginner

Scrolls the graph along its time axis.

### Advanced

*Advanced notes are still to be written.*

### Expert

Moves the graph's visible window; it is chrome, so it keeps working in manual mode.
