# Harmonic Filter {#harmonicFilter}

### Beginner

The Filter insert shapes the harmonics directly, so it can sweep with every note on its own; raise the slot's V depth to hear it.

### Advanced

*Advanced notes are still to be written.*

### Expert

It has the effects filter's types and slopes, and reads each voice every 32 samples, so Key Track at 100 follows the note exactly and an envelope sweeps every note separately. The V depth blends the magnitude and the P depth the phase; with both at 100 it is the true filter, on one pass over the harmonics with no ringing tail. Output applies whenever a depth is up, and a harmonic it pushes above Nyquist is never computed.
