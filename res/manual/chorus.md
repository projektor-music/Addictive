# Chorus {#chorus}

### Beginner

Thickens and widens a sound by layering slightly delayed, gently wobbling copies of it. Use it to make pads lush, leads wide and plucks shimmer.

![The Chorus window](chorus.png)

### Advanced

Keep Low Cut up so the bass stays solid and centred, and use Mix to set how obvious the effect is. The face's picture traces each voice's delay over one cycle, scaled to fill the height.

### Expert

Every voice reads one modulated delay line fed by the mid signal, with constant-power panning and seeded drift, so a render always comes out the same.

## Mode {#chorus.mode}

### Beginner

Chooses the chorus style: Classic, Ensemble, Dimension or Multi.

### Advanced

Classic is the familiar two-voice wobble, Ensemble a rich, shimmering string-machine chorus, Dimension a subtle widener that stays safe in mono, and Multi a dense stack of up to eight voices.

### Expert

Default Classic; Classic is two triangle voices panned apart, Ensemble three voices with a fast shimmer, Dimension a mono-safe widener, and Multi up to eight evenly spread voices.

## Voices {#chorus.voices}

### Beginner

How many voices the Multi mode runs, from two to eight; it is greyed out in the other modes.

### Advanced

More voices sound denser and smoother, approaching a unison-like wash at eight.

### Expert

From 2 to 8, default 4; the voices' level is scaled down so the sound stays the same loudness.

## Rate {#chorus.rate}

### Beginner

How fast the voices wobble.

### Advanced

Slow rates sound lush, while fast ones turn towards vibrato and a warbling, seasick effect.

### Expert

From 0.02 to 10 Hz, default 0.6 Hz, skewed so 0.8 Hz sits at the centre.

## Depth {#chorus.depth}

### Beginner

How far the voices wobble.

### Advanced

Lower Depth as you raise Rate, so the pitch wobble stays gentle.

### Expert

From 0 to 100 %, default 50 %, of each mode's own maximum sweep, from 1 ms for Dimension to 5 ms for Multi.

## Drift {#chorus.drift}

### Beginner

Adds slow random movement to each voice, like an old analog unit.

### Advanced

A little drift stops the wobble from sounding mechanical on long, sustained sounds.

### Expert

From 0 to 100 %, default 20 %; the randomness is seeded, so the same patch always renders the same.

## Delay {#chorus.delay}

### Beginner

The base delay of the voices.

### Advanced

Short delays sound tighter, while longer ones start to sound like a doubled part.

### Expert

From 1 to 40 ms, default 12 ms, skewed so 10 ms sits at the centre.

## Feedback {#chorus.feedback}

### Beginner

Feeds the chorus back into itself for a more resonant, metallic sound.

### Advanced

With a short Delay, Feedback turns the chorus into a flanger-like jet sweep.

### Expert

From 0 to 50 %, default 0, kept below 50 % so the chorus never runs away.

## Spread {#chorus.spread}

### Beginner

How wide the voices are spread across the stereo field.

### Advanced

Lower it when the sound must stay focused in the centre of a mix.

### Expert

From 0 to 100 %, default 80 %; at 0 % every voice sits in the centre.

## Character {#chorus.character}

### Beginner

Each mode's own secondary control.

### Advanced

It darkens and saturates Classic, spaces Ensemble's voices, shapes Dimension's wobble from sine to triangle and spreads Multi's delays, so sweep it after choosing a mode.

### Expert

From 0 to 100 %, default 50 %.

## Low Cut {#chorus.lowCut}

### Beginner

Removes lows from the chorused sound only.

### Advanced

Keeping the bass out of the chorus keeps the low end solid and mono.

### Expert

From 20 Hz to 2 kHz, default 150 Hz, skewed so 200 Hz sits at the centre.

## High Cut {#chorus.highCut}

### Beginner

Removes highs from the chorused sound only.

### Advanced

A lower cut gives a darker, vintage chorus.

### Expert

From 1 kHz to 20 kHz, default 16 kHz, skewed so 6 kHz sits at the centre.

## Mix {#chorus.mix}

### Beginner

Blends the chorused sound with the original.

### Advanced

At 50 % the chorus is strongest, and at 100 % only the wobbling voices are heard, which gives a pure vibrato.

### Expert

From 0 to 100 %, default 50 %.
