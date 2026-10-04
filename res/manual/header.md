# Header {#header}

### Beginner

The strip along the top switches between the four tabs and holds the main preset browser and the manual-mode button.

### Advanced

*Advanced notes are still to be written.*

### Expert

The four tab buttons call `selectTab()`, which shows exactly one tab panel and hides the other three; switching tabs changes the view and never the sound, so the tabs keep working in manual mode.

## Generate {#header.tabGenerate}

### Beginner

Shows the Generate tab, where the oscillator is built.

### Advanced

*Advanced notes are still to be written.*

### Expert

Makes the generate viewport the visible tab panel.

## Mix {#header.tabMix}

### Beginner

Shows the Mix tab, which is empty in this version.

### Advanced

*Advanced notes are still to be written.*

### Expert

Makes `mixPanel` the visible tab panel; it holds no controls yet.

## Effect {#header.tabEffect}

### Beginner

Shows the Effect tab, which is empty in this version.

### Advanced

*Advanced notes are still to be written.*

### Expert

Makes `effectPanel` the visible tab panel; it holds no controls yet.

## Assign {#header.tabAssign}

### Beginner

Shows the Assign tab, which is empty in this version.

### Advanced

*Advanced notes are still to be written.*

### Expert

Makes `matrixPanel` the visible tab panel; it holds no controls yet.

## Manual Mode {#header.manualMode}

### Beginner

Switches manual mode on and off. F1 does the same from anywhere in the window.

### Advanced

*Advanced notes are still to be written.*

### Expert

A latching button wired to `ManualModeController::setArmed()`; it is chrome, so it keeps working while manual mode is armed, and right-clicking it shows this entry.
