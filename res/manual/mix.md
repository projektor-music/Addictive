# Mixer Matrix {#mix.matrix}

### Beginner

One grid: each row is a slot M1 to M8, the first eight columns let slots shape each other, and the last eight feed the mixer channels.

### Advanced

*Advanced notes are still to be written.*

### Expert

A slot is the sum of whatever is cabled to it on the OSC tab, voice by voice. The two halves carry a slight tint so the grid reads as one surface with two jobs.

## Send {#mix.send}

### Beginner

How much of a slot reaches a mixer channel.

### Advanced

*Advanced notes are still to be written.*

### Expert

From -100 to 100, where a negative level inverts the slot. Every slot feeds channel 1 at 100 by default.

## Unison {#mix.unison}

### Beginner

Stacks detuned copies of a slot on one mixer channel: click the count box to set how many, and turn the small knob beside it to set how far apart they sit.

### Advanced

*Advanced notes are still to be written.*

### Expert

A count of 2 to 16 renders that many copies of every generator on the slot, each detuned and panned by its place. Detune is the outermost copies' distance in cents, Blend from 0 to 100 fades the outer copies against the middle, and Spread sets how far they pan. Total power stays that of one voice, and a change reaches the next note. Each generator holds 128 copies.

## Modes {#mix.modes}

### Beginner

How one slot shapes another: PM and FM bend its pitch, AM and RM move its level. Click a cell's mode box to choose, and drag its amount. PM is the classic "FM" sound.

### Advanced

*Advanced notes are still to be written.*

### Expert

A full PM cell is an index of 20 radians at the fundamental, and a full FM cell deviates by four times the note's own fundamental, both taken from the source after its generators' levels and Amp Env, so a generator's level is its index. PM and FM move each partial by its own ratio, the same time shift a phase rotation is; AM and RM multiply the destination by the source, after its generators have rendered. RM at 100 is a plain product, and AM at 100 moves the level between silence and full. A negative amount inverts the source, and a modulator is limited to 8 in either direction.

A source reaches a destination with its own modulation already applied. A cell that closes a loop reads the sample before, and a slot modulating itself reads the average of its last two; slots joined by a loop render one sample at a time, which costs far more than a plain voice.

## Channel Strip {#mix.strip}

### Beginner

One mixer channel: its volume fader, level meter, mute, solo, pan and width.

### Advanced

*Advanced notes are still to be written.*

### Expert

Volume runs from -60 to +6 dB, where -60 is silence. Width runs from 0, mono, to 200 and works per voice, so it only widens what unison has spread. Mute beats Solo, and several channels can be soloed at once.
