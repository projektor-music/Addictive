# Harmonic Editor {#harmonicEditor}

### Beginner

The bars set each harmonic's volume and phase, lowest harmonic on the left; drag a bar up or down to change it, and right-click a bar for a menu of quick edits such as Clear, Saw, Square and Randomize.

![The harmonic editor](harmonic-editor.png)

### Advanced

Turn on Draw mode in the right-click menu to paint across many bars in one stroke, and turn it off again from the same menu to drag single bars. Lower and Higher in the menu mean the harmonics below and above the bar you right-clicked, so right-click the bar where the change should start. The Randomize entries keep the menu open, so you can roll again until a result fits. Copy and Paste move a whole row between generators, and Type value opens the bar's popup. Double-click a bar to reset it, and note that the washed-out bars above the harmonic count are silent and cannot be edited.

## Harmonic Volume {#harmonic_volume}

### Beginner

How loud each harmonic is. Loud low harmonics give a full, warm sound, while loud high harmonics make it bright and buzzy.

### Advanced

Silence every even harmonic for a hollow, square-like tone (Exclude even in the menu does it in one click), keep only a few low harmonics for an organ, or leave single high harmonics standing for glassy, bell-like overtones. Shift octave up makes the sound an octave higher while the note stays the same, since only the even harmonics are left sounding.

### Expert

From 0 to 1 per harmonic; the default gives harmonic n a level of 0.54 / n, which is a sawtooth, and the menu's Square gives the odd harmonics 1 / n so it peaks as high as the saw. Saw skewed randomizes each bar between silence and twice its sawtooth level, Random gaps silences about a third of the bars, Progressive fade scales the bars down in a straight line to silence at the harmonic count, and Repeat bins repeats the bars up to the clicked one as you see them at the current Slope. Shift octave up moves harmonic n to harmonic 2n, and Shift octave down moves harmonic 2n back to n and drops the odd harmonics.

## Harmonic Phase {#harmonic_phase}

### Beginner

Where in its cycle each harmonic starts. On its own it barely changes the sound, but it changes the waveform's shape.

### Advanced

Phase changes how the effects after the generator react, since distortion and clipping respond to a waveform's shape rather than its spectrum, so listen for it through Hard Clip, Soft Clip or a Distortion effect.

### Expert

From 0 to 1 cycle per harmonic; harmonics 1, 3, 5 and so on default to half a cycle and the rest to 0, which is what the menu's Saw series restores. Square series puts every harmonic at half a cycle, Clear and Random gaps set phases to 0, and Random bins gives about a third of the bars a random phase.

## Zoom {#harmonicEditor.zoom}

### Beginner

Widens or narrows the bars, so you can see many harmonics at once or edit a few precisely.

## Slope {#harmonicEditor.slope}

### Beginner

Shows the volumes relative to the default sawtooth, so the small upper harmonics become large enough to edit; it changes only the view, never the sound.

### Advanced

At full Slope a sawtooth reads as a flat row of half-height bars and a bar snaps to that height as you drag; hold Ctrl while dragging to edit finely around it without snapping.
