# Effects {#effects}

### Beginner

The Effects tab is a canvas where you place effects as faces and connect them with cables, from Audio In to Audio Out.

### Advanced

From the keyboard, arrows move between effects, Ctrl+N adds one, Ctrl+E opens its window and Delete removes it. Ctrl+L picks an effect's nodes with Up and Down; on an output, Ctrl+L or Enter arms a cable, and the same key on another effect connects it. Escape drops an armed cable, and the arrow away from the effect opens a node's cables.

### Expert

Drag empty canvas to pan, scroll to zoom, right-click empty canvas to add an effect, drag between nodes to connect, and press Delete to remove the selected effects; keyboard keys for the canvas arrive with its keyboard model.

## Canvas {#effectsCanvas}

### Beginner

Drag empty space to pan, scroll to zoom about the pointer, and right-click to add an effect where you clicked.

### Advanced

*Advanced notes are still to be written.*

### Expert

Hold Alt and drag to select several faces, Ctrl-click a header to add or remove one, and drag any selected header to move them all; the view and every position are saved with the patch. Hold Alt and click a cable to delete it.

## Fit {#effectsCanvas.fit}

### Beginner

Zooms and pans so every effect is on screen.

### Advanced

*Advanced notes are still to be written.*

### Expert

Never zooms in past 100 %, so a small patch stays at its real size.

## Effect Face {#effectFace}

### Beginner

One effect on the canvas: its name, a picture of what it does, and its four main knobs, with its nodes just outside its edges, inputs darker than outputs, lighting up under the pointer.

### Advanced

*Advanced notes are still to be written.*

### Expert

Double-click the picture or press the header's pop-out button to open every parameter in a window; drag the header to move the face.

## Bypass {#effectFace.bypass}

### Beginner

The power button in the header lets the sound pass through this effect unchanged while it is lit.

### Advanced

*Advanced notes are still to be written.*

### Expert

Bypass crossfades over a few milliseconds and stays time-aligned, so it can be automated or modulated without clicks.

## Remove {#effectFace.remove}

### Beginner

Removes this effect and every cable attached to it.

### Advanced

*Advanced notes are still to be written.*

### Expert

Removing resets the effect, so adding it again starts from its defaults rather than from where you left it.

## Effect Parameter {#effectParameter}

### Beginner

One of this effect's controls; drag it to change the value.

### Advanced

*Advanced notes are still to be written.*

### Expert

Every effect parameter can be automated by the host and modulated by any modulator.

## Mode {#effectEditor.mode}

### Beginner

Chooses which flavour of the effect runs. The arrows step to the previous or next choice.

### Advanced

*Advanced notes are still to be written.*

### Expert

A mode is part of the patch rather than a parameter, so it is not automatable; switch modes between sections, not inside them.

## Option {#effectEditor.option}

### Beginner

Chooses the mode's secondary setting, such as the delay's time unit or the filter's slope. The arrows step to the previous or next choice.

### Advanced

*Advanced notes are still to be written.*

### Expert

Like the mode, it is saved with the patch and cannot be automated.

## Node Popup {#nodePopup}

### Beginner

Rest the pointer on a node to see its cables, each with a gain, mute, solo and delete. Once you press a cable gain, the popup stays open until you click outside it.

### Advanced

*Advanced notes are still to be written.*

### Expert

The popup stays open while a modulator is armed, so you can drop a modulator onto a cable gain, mute or solo.

## Cable Gain {#nodePopup.gain}

### Beginner

Sets how loud this cable is at this end.

### Advanced

*Advanced notes are still to be written.*

### Expert

A cable has a gain at each end and the two multiply, so the source end sets a send level and the destination end trims what arrives.

## Mute {#nodePopup.mute}

### Beginner

Silences this cable.

### Advanced

*Advanced notes are still to be written.*

### Expert

Muting keeps the cable and its gains, so you can A/B a path without rebuilding it.

## Solo {#nodePopup.solo}

### Beginner

Silences every other cable sharing this cable's source or destination.

### Advanced

*Advanced notes are still to be written.*

### Expert

Only one cable is soloed at a time, which makes it a quick way to hear one branch of a split or one input of a sum.

## Delete {#nodePopup.delete}

### Beginner

Removes this cable.

### Advanced

*Advanced notes are still to be written.*

### Expert

Deleting resets the cable's gains, mute and solo, so a new cable in the same place starts clean.

## Audio In {#audioIn}

### Beginner

Where the generator's sound enters the effects: a title-only block with one output node on its right.

### Advanced

*Advanced notes are still to be written.*

### Expert

Connect it straight to Audio Out to hear the generator dry, alongside any effect paths.

## Audio Out {#audioOut}

### Beginner

Where the effects' sound leaves for the host: a title-only block with one input node on its left.

### Advanced

*Advanced notes are still to be written.*

### Expert

Everything cabled into it is summed, so parallel paths add up here.
