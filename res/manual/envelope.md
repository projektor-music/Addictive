# Envelope {#envelope}

### Beginner

Shapes any control over the life of each note without touching its volume, such as a filter that opens and closes with every pluck or a pitch drop at the start of a kick. Press its X to remove it.

![An Envelope card](envelope.png)

### Advanced

It runs apart from the Amp Envelope, so a filter sweep can outlast or undercut the note's loudness. Drag the graph's bend handles to change a stage's curve, just as on the Amp Envelope, and watch its playing line to see which stage the newest note is in.

### Expert

Each note runs its own copy, and the envelope's stages are modulation targets themselves, so another modulator can vary its timing. Right-click the card's header to copy the envelope onto another added envelope; Paste with modulation replaces the destination's assignments with copies of the source's, both the ones it makes and the ones onto its stages.

## Attack {#env1Attack}

### Beginner

How long the envelope takes to rise to full level.

### Advanced

A short attack gives a sharp, snappy movement and a long one a slow swell, such as a filter that opens gradually on a pad.

### Expert

From 0.1 ms to 16 s, default 2 ms, skewed so 400 ms sits at the centre.

## Hold {#env1Hold}

### Beginner

How long the envelope stays at full level before it starts to fall.

### Advanced

A short hold keeps a filter fully open for a moment at the start of each note, for an extra-bright attack.

### Expert

From 0 to 16 s, default 0.

## Decay {#env1Decay}

### Beginner

How long the envelope takes to fall from full level to the sustain level.

### Advanced

With sustain at 0 this is the length of the whole sweep: short for a pluck's filter snap or a kick's pitch drop, long for a slow fade.

### Expert

From 0.1 ms to 16 s, default 500 ms.

## Sustain {#env1Sustain}

### Beginner

The level the envelope stays at while the key is held.

### Advanced

Leave it at 0 for plucks and one-shot sweeps, and raise it to hold a filter partly open on sustained notes.

### Expert

From 0 to 100 %, default 0, so a fresh envelope falls away and its shape is heard as soon as it is assigned.

## Release {#env1Release}

### Beginner

How long the envelope takes to fall to nothing after the key is released.

### Advanced

Keep it close to the Amp Envelope's release, or the movement may stop early or carry on oddly while the note fades.

### Expert

From 0.1 ms to 16 s, default 50 ms, starting from wherever the envelope was when the key was released.
