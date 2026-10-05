# Harmonic Globals {#harmonicGlobals}

### Beginner

The locked last slot: a global phase, phase randomization and how many harmonics sound.

### Advanced

*Advanced notes are still to be written.*

### Expert

After the inserts, every harmonic at or above Count is silenced, and each phase is rotated by the global phase times the harmonic's ratio and rolled by Randomize. These are the last changes to the harmonics before they sound.

## Phase {#osc1_basics_phase}

### Beginner

Shifts the whole waveform along its cycle.

### Advanced

*Advanced notes are still to be written.*

### Expert

From 0 to 360 degrees, default 0; each harmonic's phase moves by the rotation times its ratio, which shifts the whole waveform along its cycle. A steady tone sounds the same at any value, so set it for where each note starts, which changes the click of a fast attack.

## Randomize {#osc1_basics_randomize}

### Beginner

Gives each harmonic a random starting phase.

### Advanced

*Advanced notes are still to be written.*

### Expert

From 0 to 100 %, default 0; at 100 % each phase is rolled by up to half a cycle either way. The spectrum stays the same, so it changes the wave's shape rather than its steady tone, and is heard most through the clip stages.

## Count {#osc1_basics_count}

### Beginner

How many harmonics sound, counting from the lowest.

### Advanced

*Advanced notes are still to be written.*

### Expert

From 1 to 512, default 512; every harmonic at or above the count is silenced. Route an envelope to it for a filter-like sweep that removes harmonics one by one, with a stepped, more digital character than a real filter.
