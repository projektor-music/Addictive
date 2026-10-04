# Panels {#panel}

### Beginner

Every panel with a header shares the same small buttons on that header.

### Advanced

*Advanced notes are still to be written.*

### Expert

The buttons belong to `HeaderComponent`, which builds only the ones its config names and forwards each press to the panel that owns it.

## Close {#panel.close}

### Beginner

Closes the panel. On an insert slot it removes the effect and empties the slot.

### Advanced

*Advanced notes are still to be written.*

### Expert

Calls the owner's close; an insert slot's strip wires it to `chain.remove(block)` and rebuilds the slot's face.

## Minimize {#panel.minimize}

### Beginner

Folds the panel down to its header, or opens it again.

### Advanced

*Advanced notes are still to be written.*

### Expert

Toggles between full height and header-only height, keeping the edge its config names; it is chrome, so it keeps working in manual mode.

## Pop Out {#panel.popOut}

### Beginner

Opens the panel's content in its own window.

### Advanced

*Advanced notes are still to be written.*

### Expert

No current panel declares this button; the header keeps the capability for later.
