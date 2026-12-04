# Harmonic Filter {#harmonicFilter}

### Beginner

The Filter insert filters the harmonics directly inside every note, so each note can be swept on its own; raise the slot's V depth to hear it. Use it for plucks and basses whose brightness follows each note's envelope.

### Advanced

Key Track at 100 % makes the cutoff follow the note exactly, so every note keeps the same tone across the keyboard. The V depth blends the filter's effect on volume and the P depth its effect on phase; with both at 100 % it behaves like a real filter, but with no ringing tail.

### Expert

Type is Low Pass, High Pass, Band Pass, Notch or Peak, default Low Pass, and Slope is 6 to 48 dB for Low and High Pass and 12 or 24 dB for the others, default 12 dB. Cutoff runs from 20 Hz to 20 kHz, default about 2 kHz; Resonance, Key Track and Mix run from 0 to 100 %, defaults 0, 0 and 100 %; Output runs from -24 to +24 dB, default 0; Peak boosts by 12 dB. Key Track pivots on middle C (MIDI note 60), each voice is read every 32 samples, and a harmonic pushed above half the sample rate is never computed.
