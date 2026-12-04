# Amp Envelope {#ampEnv}

### Beginner

Shapes every note's volume over time: attack determines how long the note rises, hold determines how long the note stays at full volume, decay determines how long the note takes to fade out to the sustain volume, sustain is the volume at which the note it held at the end of the decay stage and release is how long it takes for the note to fade out after the note is released.

![The Amp Envelope card](amp-envelope.png)

### Advanced

The attack, decay and hold stage have a curve option allowing you to change the shape of the stage, from rising/falling quickly at the beginning of the period of each stage to rising/falling quickly at the end of the period of the stage, with in between settings allowing for a linear rise/fall. Short attack and decay with sustain at the bottom give plucks; long attack and release give pads, which work best with sustain at 0dB.

### Expert

Every note passes through this envelope on its own, and the time stages share a range up to 16 s, skewed so 400 ms sits at the centre of each control allowing for better fine tuning of the most common settings. 

## Attack {#ampEnvAttack}

### Beginner

How long a note takes to rise to full level. Lower values are best for sounds with impacts, like plucks & bass sounds. Increase this value to obtain smoother starts to your sounds like for pads, fx and atmosphere sounds. 

### Advanced

An interesting parameter to add some slight randomization to when creating pluck sounds, so some of the notes are smoothed while others aren't. 

### Expert

From 0.1 ms to 16 s, default 2 ms. Keep it above a millisecond unless you want a click at the start of each note, which can be useful for percussive sounds.

## Hold {#ampEnvHold}

### Beginner

How long the note stays at full level before decaying.

### Advanced

A short hold keeps a pluck at full level for a moment before it decays, giving the start of each note more punch.

### Expert

From 0 to 16 s, default 0. 

## Decay {#ampEnvDecay}

### Beginner

How long the note takes to fall to the sustain level.

### Advanced

With sustain low, decay is the length of a pluck or a stab, so it is the main control for how long a short sound rings.

### Expert

From 0.1 ms to 16 s, default 500 ms. 

## Sustain {#ampEnvSustain}

### Beginner

The level held while the key stays down.

### Advanced

skewed so -6 dB sits at the centre, where -60 dB is silence. Set it to silence for plucks and percussion, and near the top for organs and pads that hold while the key is down.

### Expert

From -60 to 0 dB, default 0, 

## Release {#ampEnvRelease}

### Beginner

How long the note takes to fade after the key is released.

### Advanced

Lengthen it for pads that fade after the key is lifted, and keep it short for tight basslines where notes must not overlap.

### Expert

From 0.1 ms to 16 s, default 50 ms. 

## Envelope Graph {#ampEnv.graph}

### Beginner

Drag the handles to change the stages directly. While a note plays, a vertical line shows where it is in the envelope.

### Advanced

Drag the bend handles to change a stage's curve rather than its length: a sharply bent decay sounds snappier than a straight one of the same time. Watch the line while you play to see whether a short note ever reaches the sustain plateau.

### Expert

The line follows the most recently played note, waits at the start of the plateau while the key is held, and disappears once that note has finished its release.

## Fit Envelope {#ampEnv.fit}

### Beginner

Zooms the graph so the whole envelope fits. Press Fit after changing a long stage, so the short stages you were editing come back into view.

## Scroll Bar {#ampEnv.scroll}

### Beginner

Drag the bar to scroll the graph along its time axis, and drag the handle at either end of it to zoom.

### Advanced

Scroll along a long envelope to reach its release while keeping a zoom that shows the short stages in detail, and hold Ctrl on a handle for a finer zoom.



