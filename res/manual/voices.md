# Voices {#voices}

### Beginner

How many notes play at once, and how the pitch glides between them.

### Advanced

*Advanced notes are still to be written.*

### Expert

Legato needs a voice limit of one, and glide applies whenever the glide time is above zero and a previous note exists.

## Voices {#voice_count}

### Beginner

How many notes can sound at once.

### Advanced

*Advanced notes are still to be written.*

### Expert

An integer entry from 1 to 32, default 8; one voice reads as Mono.

## Glide {#glideTime}

### Beginner

How long the pitch takes to slide to a new note; zero turns glide off.

### Advanced

*Advanced notes are still to be written.*

### Expert

From 0 to 5000 ms, default 0, skewed so 500 ms sits at the centre; per octave when Scaled is on.

## Legato {#legato}

### Beginner

Plays overlapping notes as one continuous note.

### Advanced

*Advanced notes are still to be written.*

### Expert

A boolean entry, default off, that only takes effect at one voice.

## Scaled {#glide_scaled}

### Beginner

Makes the glide time count per octave, so larger jumps take longer.

### Advanced

*Advanced notes are still to be written.*

### Expert

A boolean entry, default off.

## Always / Overlap {#glide_overlap}

### Beginner

Chooses whether glide applies to every note or only to notes that overlap.

### Advanced

*Advanced notes are still to be written.*

### Expert

A boolean entry, default on.

## Computer Keyboard {#voices.qwerty}

### Beginner

Plays notes from the computer keyboard; Z and X shift the octave.

### Advanced

*Advanced notes are still to be written.*

### Expert

Ableton's layout, with modified keys never treated as notes; stored per wrapper, on by default in the standalone and off in a plugin.
