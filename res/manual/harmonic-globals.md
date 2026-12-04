# Harmonic Globals {#harmonicGlobals}

### Beginner

The locked last slot: a global phase, phase randomization and how many harmonics sound.

### Advanced

These are the last changes to the harmonics before they sound, so they act on whatever the inserts have already done.

### Expert

After the inserts, every harmonic above Count is silenced, and each phase is rotated by the global phase times the harmonic's ratio and rolled by Randomize.

## Phase {#osc1_basics_phase}

### Beginner

Shifts the whole waveform along its cycle, which changes where each note starts.

### Advanced

A steady tone sounds the same at any value, so set it for the start of each note, which changes the click of a fast attack.

### Expert

From 0 to 360 degrees, default 0; each harmonic's phase moves by the rotation times its ratio.

## Randomize {#osc1_basics_randomize}

### Beginner

Gives each harmonic a random starting phase, so notes start slightly differently from one another.

### Advanced

The spectrum stays the same, so it changes the wave's shape rather than its steady tone, and is heard most through the clip stages and distortion.

### Expert

From 0 to 100 %, default 0; at 100 % each phase is rolled by up to half a cycle either way.

## Count {#osc1_basics_count}

### Beginner

How many harmonics sound, counting from the lowest; fewer harmonics give a darker, simpler tone.

### Advanced

Route an envelope to it for a filter-like sweep that removes harmonics one by one, with a stepped, more digital character than a real filter.

### Expert

From 1 to 512, default 512; every harmonic above the count is silenced.
