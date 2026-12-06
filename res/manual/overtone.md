# Overtone Generator {#overtone}

### Beginner

An additive generator: every note is built from up to 512 sine harmonics whose volume, phase and frequency you shape, which suits everything from pure sub basses to bright, evolving leads. The header's preset menu and its right-click menu hold Randomization, which rolls the harmonics, the locked card and the effects in the chain while pitch and output stay put.

![The Overtone generator](overtone.png)

### Advanced

Right-click the generator's header to copy it, then paste it onto another generator or into the '+' slot; Paste keeps the destination's own modulation, and Paste with modulation brings the copied generator's along. The first few harmonics give a sound its body and the upper ones its brightness and bite, so shape them in that order. A bright patch loses its top harmonics as you play higher, so check a sound across the keyboard before settling its upper harmonics.

### Expert

Each harmonic sounds at the note's frequency times its ratio, plus the frequency offset in hertz, and any harmonic at or above half the sample rate is skipped rather than aliasing.
