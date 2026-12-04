# Tuning {#tuning}

### Beginner

Transposes the generator by octaves, semitones and cents, and shifts its harmonics in hertz.

### Advanced

Use Octave and Semitone to place a layer, Cent to detune it against another generator, and Coarse Pitch for pitch movement.

### Expert

Octave, Semitone, Cent and Coarse Pitch add into one total in semitones, and the pitch is multiplied by two to the power of that total over 12; Frequency Offset instead adds hertz to each harmonic.

## Octave {#octave}

### Beginner

Moves the pitch in whole octaves.

### Advanced

Drop a bass an octave here rather than playing lower, so the keyboard range you play stays comfortable.

### Expert

From -4 to 4, default 0, worth 12 semitones each.

## Semitone {#semitone}

### Beginner

Moves the pitch in semitone steps.

### Advanced

Set a fifth (7) or an octave and a fifth (19) to make this generator a harmonic layer above another.

### Expert

From -48 to 48, default 0.

## Cent {#cent}

### Beginner

Detunes the pitch by hundredths of a semitone.

### Advanced

A few cents between two generators thickens them, and a few cents of slow LFO gives a gentle drift that keeps a static additive tone from sounding sterile.

### Expert

From -100 to 100, default 0, added after the scale snap so it is never corrected away.

## Coarse Pitch {#coarsePitch}

### Beginner

Slides the pitch smoothly in semitones.

### Advanced

Route an envelope to it with a short decay for a pitch drop at the start of each note, the classic way to make a kick or a zappy pluck.

### Expert

From -48 to 48 semitones in 0.01 steps, default 0, and it retunes a sounding note live.

## Frequency Offset {#frequencyOffset}

### Beginner

Adds a fixed number of hertz to every harmonic, which makes the sound inharmonic, from gently beating to bell-like and metallic.

### Advanced

Small offsets of a few hertz beat against the note for slow movement, while large ones give bells and metallic tones.

### Expert

From -10000 to 10000 Hz, default 0, added to every harmonic rather than to the note, so the harmonics stop being whole multiples of the note.
