# Mod Matrix {#modMatrix}

### Beginner

The Assign tab lists every control a modulator moves, one card per control, in the order the cards were made.

### Advanced

Use it to see at a glance everything that moves, and to scale or silence one control's whole modulation without touching each modulator.

## Card {#modMatrixStrip}

### Beginner

One modulated control: its name, every modulator on it, and how much they move it together.

### Advanced

Each block below the name is one modulator on this control, and you edit its depth here exactly as in the control's own popup. Drag a modulator's chip from the bar onto a card, or arm it and press Enter on the card, to add it at zero depth, and hover a block to see the range it moves the control over on the meter.

## Bypass {#modMatrixStrip.bypass}

### Beginner

Silences every modulator on this control at once without removing them, so the control returns to its own value and every depth is kept for when you switch back.

## Delete {#modMatrixStrip.closeAll}

### Beginner

Deletes this card and every modulator on it, asking first when it still has modulators.

### Advanced

Removing the last modulator also removes anything that was modulating this control's amount.

## Amount {#modMatrixStrip.amount}

### Beginner

Scales every modulator on this control together, from none to their full depth.

### Advanced

The amount is itself a modulation target: arm a modulator and drag the amount to make one modulator fade another's effect in and out, or assign the Mod Wheel to bring a movement in by hand.

### Expert

From 0 to 100 %, default 100 %; it multiplies every depth on the card.

## Add Modulator {#modMatrixStrip.addModulator}

### Beginner

Adds another modulator to this control: pick one from the list and it joins the card at zero depth. Only modulators not already on the card are listed, and the button hides once every modulator is on it.

## Add Parameter {#modMatrix.addParameter}

### Beginner

Adds an empty card for a control you want to modulate: pick the control from the list, then add modulators to it.

### Advanced

The list is sorted into Generate, Mix, Effect, Assign and Modulation, nested the way the plugin is, and holds only what exists and has no card yet: the controls you can see, the parameters of every effect on the canvas, every connected cable, and each card's amount and modulator depths. Mix > Matrix holds one folder per row, M1 to M8, and a top folder with nothing to modulate is dimmed.

## Analyzer {#modMatrixStrip.analyzer}

### Beginner

Shows where this control is set and, in white, where its modulators have it right now.

### Advanced

With several notes held it follows the most recent one, exactly like the white mark on the control itself.
