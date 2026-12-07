# Mixer Matrix {#mix.matrix}

### Beginner

One grid: each row is a slot M1 to M8, the first eight columns let slots shape each other through PM, FM, AM and RM, and the last eight send them to the mixer channels. The self-modulation cells on the diagonal have their own tint, and a slot label is grey while no generator feeds it. The grid's two halves are headed Modulation and Unison/Output, and an arrow on each row marks where the row's modulation ends and its outputs begin.

![The Mix tab](mix.png)

### Advanced

Let a simple generator on one slot modulate a richer one on another for classic FM tones, and send slots to different channels to give each its own level, pan and width.

### Expert

A slot is the sum of whatever is cabled to it on the Generate tab, note by note, so every voice runs its own matrix. The two halves carry a slight tint so the grid reads as one surface with two jobs.

## Send {#mix.send}

### Beginner

How much of a slot reaches a mixer channel. A send is dimmed and locked while no generator feeds its row or while its channel is muted or soloed away.

### Advanced

A negative level inverts the slot, which can cancel or reinforce what another slot sends to the same channel.

### Expert

From -100 to 100, default 100 from every slot to channel 1 and 0 to the other channels.

## Unison {#mix.unison}

### Beginner

Stacks detuned copies of a slot on one mixer channel for a wider, thicker sound, like the supersaw of trance leads: drag the count box up or down to set how many and click it to open the unison settings, and turn the small knob beside it to set how far apart they sit, which is locked at one voice.

![The unison popup](unison.png)

### Advanced

Clicking the count box opens Count, Detune, Range, Spacing, Blend, Spread and Style: Range sets how far a full Detune reaches, Spacing sets how the copies share the detune range, Blend fades the outer copies in against the middle, and Spread pans neighbouring copies to opposite sides. Style picks Standard, the blend most synths use, or Tight, Addictive's first unison, which pans the copies from flat on the left to sharp on the right and fades the outer copies as Blend rises. Set the generator's Randomize to 0 for every copy to start in phase, the hard retriggered attack of a supersaw, and raise it to give each copy its own start. Keep basses at a count of 1 so the low end stays solid and centred, and save wide unison for leads and pads.

### Expert

Count runs from 1 to 16, default 1; Detune from 0 to 100 %, default 20 %, the outermost copies' share of Range, with most of the control's travel on the low percentages; Range from 1 to 48 semitones, default 1; Spacing is Linear, Exponential (bunched toward the pitch), Inv. Exponential (bunched toward the edges) or Random (a new place for each copy on every note), default Linear; Blend from 0 to 100 %, default 80 %: under Standard 0 is the middle copy or pair alone and 100 every copy equal, under Tight 0 is every copy equal and 100 silences the outermost pair; Spread from 0 to 100 %, default 50 %; Style is Standard or Tight, default Standard. At Spread 100 under Standard every copy but an odd count's middle one is hard left or right, alternating up the detune range, while Tight spreads them from flat on the left to sharp on the right, and the total power stays that of one voice at any count, blend and spread. Every generator on the slot renders that many copies, a change reaches the next note, and each generator holds 128 copies.

## Modes {#mix.modes}

### Beginner

How one slot shapes another: PM and FM bend its pitch for metallic, bell-like and aggressive tones, while AM and RM move its level for tremolo and robotic ring-modulated sounds. Click a cell's mode box to choose, and drag its amount; PM is the sound most synths call "FM".

### Advanced

A source tuned to a whole-number multiple of the destination keeps the result pitched, while other tunings give clangorous, inharmonic tones. The amount works on a curve, so the first half adds colour gently and the top half is where the sound turns wild. A slot modulating itself offers PM, AM and RM but not FM, and its PM turns a sine toward a saw before it breaks into noise near 100 %. The source's level sets how strong the modulation is, so an envelope on the source generator's volume gives a bright attack that mellows, the classic FM bass and electric piano. A negative amount inverts the source.

### Expert

Mode is PM, FM, AM or RM, default PM, and the amount runs from -100 to 100 %, default 0. A full PM cell is an index of 16π radians at the fundamental, as in Serum 2, and a full FM cell deviates by 16π times the note's own fundamental, so a modulator at the note's pitch reaches the same index under both, each scaled by the fourth power of the amount, so 50 % is a sixteenth of full. A slot modulating itself reaches 1.2π radians at 100 %, scaled by the square of the amount, and an FM cell on the diagonal, which only an older patch can hold, runs as PM. Every depth is read from the source after its generators' levels and Amp Env, and a modulator is limited to 8 in either direction. RM at 100 % is a plain product, and AM at 100 % moves the level between silence and full. Under PM and FM each harmonic fades by how much of the time the modulation pushes it past half the sample rate, so a sustained deep sweep turns a bright source duller while the sharp edges of a square modulator leave it whole. A cell that closes a loop reads the sample before, a slot modulating itself reads the average of its last two, and slots joined by a loop render one sample at a time, which costs far more than a plain voice.

## Channel Strip {#mix.strip}

### Beginner

One mixer channel: its volume fader, level meter, mute, solo, pan and width.

### Advanced

Width only widens what unison has spread, so add unison first. Mute beats Solo, and several channels can be soloed at once.

### Expert

Volume runs from -60 to +6 dB, default 0, skewed so -6 dB sits at the centre, where -60 dB is silence; Pan from -100, full left, to 100, full right, default 0; Width from 0 %, mono, to 200 %, default 100 %, applied note by note.
