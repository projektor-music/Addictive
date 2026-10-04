# Harmonic Globals {#harmonicGlobals}

### Beginner

The locked last slot: a global phase, phase randomization and how many harmonics sound.

### Advanced

*Advanced notes are still to be written.*

### Expert

Its arithmetic runs on every harmonic after the inserts:

```cpp
arrays.volumes[h] = cookedHarmonicVolume(arrays.volumes[h], h, harmonicCount);
arrays.phases[h]  = rotatedPhaseCycles(arrays.phases[h], arrays.ratios[h], phaseOffsetCycles);
```

## Phase {#osc1_basics_phase}

### Beginner

Shifts the whole waveform along its cycle.

### Advanced

*Advanced notes are still to be written.*

### Expert

A parameter from 0 to 360 degrees, default 0, that adds the rotation times each harmonic's ratio to its phase.

## Randomize {#osc1_basics_randomize}

### Beginner

Gives each harmonic a random starting phase.

### Advanced

*Advanced notes are still to be written.*

### Expert

A parameter from 0 to 100 %, default 0; each phase is rolled by up to half a cycle either way at 100 %.

## Count {#osc1_basics_count}

### Beginner

How many harmonics sound, counting from the lowest.

### Advanced

*Advanced notes are still to be written.*

### Expert

An integer parameter from 1 to 512, default 512; every harmonic at or above the count is silenced.
