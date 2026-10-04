# LFO {#lfo}

### Beginner

A low-frequency oscillator that repeats a curve you draw, for movement over time.

### Advanced

*Advanced notes are still to be written.*

### Expert

The card hosts one curve editor and a control row; its pop-out shows the same editor over the same state, so the two never disagree.

## Curve {#lfo1Curve}

### Beginner

The shape the LFO repeats; drag points to draw it.

### Advanced

*Advanced notes are still to be written.*

### Expert

A variable-length array of points, each a position, a value and a bend, defaulting to a two-point rising ramp.

## Trigger {#lfo1Trigger}

### Beginner

Decides where the cycle starts.

### Advanced

*Advanced notes are still to be written.*

### Expert

Note restarts each voice at its note-on, Free runs one shared phase, Transport follows the host's bar position, and Envelope plays one cycle per note then holds; default Note.

## Timebase {#lfo1Timebase}

### Beginner

Counts the rate in hertz or in note lengths.

### Advanced

*Advanced notes are still to be written.*

### Expert

Hertz reads the rate directly; Beat, Dotted and Triplet read the division, straight, one and a half times as long, or two thirds as long; default Hertz.

## Rate {#lfo1Rate}

### Beginner

How fast the LFO cycles.

### Advanced

*Advanced notes are still to be written.*

### Expert

From 0.01 to 40 Hz, default 4 Hz, skewed so 2 Hz sits at the centre.

## Division {#lfo1Division}

### Beginner

The note length one cycle lasts when the timebase is synced.

### Advanced

*Advanced notes are still to be written.*

### Expert

One of 4/1, 2/1, 1/1, 1/2, 1/4, 1/8 and 1/16, default 1/4; a value typed in the rate field can be a note length.

## Grid X {#lfo1GridX}

### Beginner

How many steps the curve's grid has across.

### Advanced

*Advanced notes are still to be written.*

### Expert

An integer from 1 to 64, default 16.

## Grid Y {#lfo1GridY}

### Beginner

How many steps the curve's grid has up.

### Advanced

*Advanced notes are still to be written.*

### Expert

An integer from 1 to 64, default 8.

## Snap {#lfo1Snap}

### Beginner

Makes dragged points land on the grid.

### Advanced

*Advanced notes are still to be written.*

### Expert

A boolean entry, default off.

## Pop Out {#lfo.popOut}

### Beginner

Opens the curve in a larger window.

### Advanced

*Advanced notes are still to be written.*

### Expert

Hosts the same curve editor over the same entry in a floating window.
