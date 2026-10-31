# MixerEngine

Generators sum per voice into slots and slots reach the channels through send levels, because the matrix is per voice; it touches only the slots and channels in use, since the unused ones would otherwise cost a quarter of the CPU.

## Channel strips

A voice's mono channel becomes stereo per voice through gain, width and pan, so a generator stays mono and its stereo comes from the output cell.

Strips carry no EQ, as `docs/plugin-vision.md` §4.2 settles.
