# Tuning {#tuning}

### Beginner

Transposes the oscillator by octaves, semitones and cents, and shifts its harmonics in hertz.

### Advanced

*Advanced notes are still to be written.*

### Expert

Octave, Semitone, Cent and Coarse Pitch add into one total in semitones, and the pitch is multiplied by two to the power of that total over 12. Frequency Offset is the exception: it adds hertz to each harmonic instead of scaling them all.

## Octave {#octave}

### Beginner

Moves the pitch in whole octaves.

### Advanced

*Advanced notes are still to be written.*

### Expert

Steps from -4 to 4, default 0, worth 12 semitones each. Drop a bass an octave here rather than playing lower, so the keyboard range you play stays comfortable.

## Semitone {#semitone}

### Beginner

Moves the pitch in semitone steps.

### Advanced

*Advanced notes are still to be written.*

### Expert

Steps from -48 to 48, default 0. Set a fifth (7) or an octave and a fifth (19) to make this oscillator a harmonic layer above another sound.

## Cent {#cent}

### Beginner

Detunes the pitch by hundredths of a semitone.

### Advanced

*Advanced notes are still to be written.*

### Expert

From -100 to 100, default 0, added after the scale snap so it is never corrected away. A few cents of slow LFO here gives a gentle drift that keeps a static additive tone from sounding sterile.

## Coarse Pitch {#coarsePitch}

### Beginner

Slides the pitch smoothly in semitones.

### Advanced

*Advanced notes are still to be written.*

### Expert

From -48 to 48 semitones in 0.01 steps, default 0, retuned live while a note sounds. Route an envelope to it with a short decay for a pitch drop at the start of each note, the classic way to make a kick or a pluck.

## Frequency Offset {#frequencyOffset}

### Beginner

Adds a fixed number of hertz to every harmonic, which makes the sound inharmonic.

### Advanced

*Advanced notes are still to be written.*

### Expert

From -10000 to 10000 Hz, default 0, added to every harmonic rather than to the note, so the partials stop being whole multiples of the note and the tone turns inharmonic. Small offsets of a few hertz beat against the note for movement, while large ones give bells and metallic tones.
