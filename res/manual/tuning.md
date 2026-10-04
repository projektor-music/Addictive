# Tuning {#tuning}

### Beginner

Transposes the oscillator by octaves, semitones and cents, and shifts its harmonics in hertz.

### Advanced

*Advanced notes are still to be written.*

### Expert

All the semitone controls add into one total, which becomes a frequency ratio:

```cpp
const double frequencyRatio = std::pow(2.0, totalSemitones / Constants::semitonesPerOctave);
```

## Octave {#octave}

### Beginner

Moves the pitch in whole octaves.

### Advanced

*Advanced notes are still to be written.*

### Expert

An integer parameter from -4 to 4, default 0, worth 12 semitones a step.

## Semitone {#semitone}

### Beginner

Moves the pitch in semitone steps.

### Advanced

*Advanced notes are still to be written.*

### Expert

An integer parameter from -48 to 48, default 0.

## Cent {#cent}

### Beginner

Detunes the pitch by hundredths of a semitone.

### Advanced

*Advanced notes are still to be written.*

### Expert

An integer parameter from -100 to 100, default 0, applied after the scale snap so it is never corrected away.

## Coarse Pitch {#coarsePitch}

### Beginner

Slides the pitch smoothly in semitones.

### Advanced

*Advanced notes are still to be written.*

### Expert

A float parameter from -48 to 48 in 0.01-semitone steps, default 0, retuned live while a note sounds.

## Frequency Offset {#frequencyOffset}

### Beginner

Adds a fixed number of hertz to every harmonic, which makes the sound inharmonic.

### Advanced

*Advanced notes are still to be written.*

### Expert

An integer parameter from -10000 to 10000 Hz, default 0, added per harmonic rather than to the fundamental, so negative frequencies are reachable.
