# Effects {#effects}

### Beginner

The Effect tab is a canvas where you add effects and connect them with cables, from the Audio In blocks, one for each mixer channel, to Audio Out. This is where a sound gets its space, movement and character: reverb, delay, chorus, distortion, filtering, EQ and compression.

![The effects canvas](effects.png)

### Advanced

Effects can run in series or in parallel: cable one output into several effects, and their cables sum wherever they meet again. Each effect can be added up to eight times. From the keyboard, the arrows move between effects, Ctrl+N adds one, Ctrl+E opens its window and Delete removes it; Ctrl+L picks an effect's nodes with Up and Down, Ctrl+L or Enter on an output arms a cable, the same key on another effect connects it, and Escape drops an armed cable.

## Canvas {#effectsCanvas}

### Beginner

Drag empty space to pan, scroll to zoom around the pointer, and right-click to add an effect where you clicked.

### Advanced

Hold Alt and drag to select several faces, Ctrl-click a header to add or remove one, and drag any selected header to move them all; hold Alt and click a cable to delete it. The view and every position are saved with the patch.

## Fit {#effectsCanvas.fit}

### Beginner

Zooms and pans so every effect is on screen, never zooming in past 100 %, so a small patch stays at its real size.

## Effect Face {#effectFace}

### Beginner

One effect on the canvas: its name, a picture of what it does and its main knobs, with its nodes just outside its edges, inputs darker than outputs, lighting up under the pointer.

### Advanced

Double-click the picture or press the header's pop-out button to open every parameter in a window, and drag the header to move the face. The window groups its knobs by what they shape, and dragging its corner to make it bigger enlarges the picture and the knobs together, so a big window is easier to edit precisely. Right-click the header to copy the effect's settings and paste them onto another effect of the same type, with or without its modulation. The same menu's Randomization folder holds Randomize, Vary and Random Preset, which stay open so you can roll again; Mix and the output levels never move.

## Bypass {#effectFace.bypass}

### Beginner

The power button in the header; while it is lit, the sound passes through this effect unchanged.

### Advanced

Bypass crossfades over a few milliseconds and can be modulated, so an LFO or envelope can switch an effect in and out in time with the music without clicks.

## Remove {#effectFace.remove}

### Beginner

Removes this effect and every cable attached to it; adding it again starts from its defaults rather than from where you left it.

## Effect Parameter {#effectParameter}

### Beginner

One of this effect's controls; drag it to change the value.

### Advanced

Every effect parameter can be automated by the host and modulated by any modulator.

## Mode {#effectEditor.mode}

### Beginner

Chooses which flavour of the effect runs; the arrows step to the previous or next choice.

### Advanced

A mode is saved with the patch but cannot be automated or modulated, so switch modes between sections rather than inside them.

## Option {#effectEditor.option}

### Beginner

Chooses the mode's secondary setting, such as the delay's time unit or the filter's slope; the arrows step to the previous or next choice. Like the mode, it is saved with the patch and cannot be automated.

## Node Popup {#nodePopup}

### Beginner

Rest the pointer on a node to see its cables, each with a gain, mute, solo and delete; once you press a cable's gain, the popup stays open until you click outside it.

### Advanced

The popup also stays open while a modulator is armed, so you can drop a modulator onto a cable's gain, mute or solo.

## Cable Gain {#nodePopup.gain}

### Beginner

Sets how loud this cable is at this end.

### Advanced

A cable has a gain at each end and the two multiply, so the source end sets a send level and the destination end trims what arrives. Modulate it to fade an effect path in and out.

### Expert

From -60 to +6 dB, default 0, skewed so -12 dB sits at the centre.

## Mute {#nodePopup.mute}

### Beginner

Silences this cable while keeping it and its gains, so you can compare a path with and without it.

## Solo {#nodePopup.solo}

### Beginner

Silences every other cable sharing this cable's source or destination.

### Advanced

Only one cable is soloed at a time, which makes it a quick way to hear one branch of a split or one input of a sum.

## Delete {#nodePopup.delete}

### Beginner

Removes this cable; a new cable in the same place starts with its gains, mute and solo reset.

## Audio In {#audioIn}

### Beginner

Where a mixer channel's sound enters the effects, one block for each channel: a title-only block with one output node on its right.

### Advanced

Connect it straight to Audio Out to hear that channel dry alongside any effect paths; a new patch connects Audio In 1 straight to Audio Out.

## Audio Out {#audioOut}

### Beginner

Where the effects' sound leaves for your host: a title-only block with one input node on its left.

### Advanced

Everything cabled into it is summed, so parallel paths add up here.
