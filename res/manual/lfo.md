# LFO {#lfo}

### Beginner

A low-frequency oscillator that repeats a curve you draw, for movement over time such as vibrato, wobbles, tremolo and rhythmic gating. Press its X to remove it.

![An LFO card](lfo.png)

### Advanced

Open the pop-out when drawing a detailed curve, and keep the card small in the dock while you only adjust its rate. Right-click the card's header to copy the LFO and paste it onto another LFO; Paste with modulation also makes the destination drive everything the copied LFO drives.

## Curve {#lfo1Curve}

### Beginner

The shape the LFO repeats; drag points to draw it. While you hold a key, a vertical line shows where the LFO is in its cycle.

### Advanced

Draw a curve that falls quickly and rises slowly for a pumping, sidechain-like movement on Volume, or use a square shape for an on-off gate.

### Expert

A run of points, each with a position, a value and a bend, defaulting to a two-point rising ramp; the playing line follows the most recently pressed key and stops showing when that key is released.

## Trigger {#lfo1Trigger}

### Beginner

Decides where the cycle starts: at every note, freely, with the song's bars, or once per note like an envelope.

### Advanced

Use Envelope to turn the curve into an extra envelope you can draw, Transport for movement that lines up with the track every bar, and Free for a movement that flows on across notes and chords.

### Expert

Note restarts the cycle at each note-on, Free runs one shared cycle for all voices, Transport follows the host's bar position, and Envelope plays one cycle per note then holds; default Note.

## Timebase {#lfo1Timebase}

### Beginner

Counts the rate in hertz or in note lengths synced to the tempo.

### Advanced

Use a synced timebase for rhythmic effects that should stay in time when the tempo changes.

### Expert

Hertz reads the rate directly, and Beat, Dotted and Triplet read the division as written, one and a half times as long, or two thirds as long; default Hertz.

## Rate {#lfo1Rate}

### Beginner

How fast the LFO cycles while the timebase is Hertz.

### Advanced

Around 5 to 7 Hz on Cent gives a natural vibrato, and rates under 0.5 Hz give slow, evolving movement.

### Expert

From 0.01 to 40 Hz, default 4 Hz, skewed so 2 Hz sits at the centre.

## Division {#lfo1Division}

### Beginner

The note length one cycle lasts while the timebase is synced.

### Advanced

Long divisions such as 4/1 suit slow sweeps across a phrase, and 1/16 suits rhythmic gating.

### Expert

4/1, 2/1, 1/1, 1/2, 1/4, 1/8 or 1/16, default 1/4.

## Grid X {#lfo1GridX}

### Beginner

How many steps the curve's grid has across.

### Advanced

Match it to the rhythm you want, such as 16 for sixteenth steps in a one-bar cycle.

### Expert

From 1 to 64, default 16.

## Grid Y {#lfo1GridY}

### Beginner

How many steps the curve's grid has up.

### Advanced

Set it to the number of levels a stepped pattern should use, such as 2 for an on-off gate.

### Expert

From 1 to 64, default 8.

## Snap {#lfo1Snap}

### Beginner

Makes dragged points land on the grid, for stepped, sequencer-like patterns; off by default.

## Pop Out {#lfo.popOut}

### Beginner

Opens the curve in a larger window for drawing fine detail; it edits the same curve as the card, so both always agree.
