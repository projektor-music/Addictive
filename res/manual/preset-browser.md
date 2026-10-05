# Preset Browser {#presetBrowser}

### Beginner

Steps through presets and opens the menu for the part of the plugin it sits on.

### Advanced

*Advanced notes are still to be written.*

### Expert

The preset list is a placeholder until the preset system exists, so the browser only reports which row was chosen and nothing loads yet.

## Previous Preset {#presetBrowser.previous}

### Beginner

Steps to the previous preset.

### Advanced

*Advanced notes are still to be written.*

### Expert

Fires the browser's `onBack`, which nothing is wired to yet.

## Next Preset {#presetBrowser.next}

### Beginner

Steps to the next preset.

### Advanced

*Advanced notes are still to be written.*

### Expert

Fires the browser's `onForward`, which nothing is wired to yet.

## Preset {#presetBrowser.preset}

### Beginner

Shows the current preset and opens the list of presets.

### Advanced

*Advanced notes are still to be written.*

### Expert

A dropdown over a stub list; choosing a row fires `onPresetSelected` with that row's id.

## Menu {#presetBrowser.menu}

### Beginner

Opens the menu: Init Preset resets this part of the plugin, and the main menu also holds the interface, console, navigation and manual settings.

### Advanced

*Advanced notes are still to be written.*

### Expert

The entries are built each time the menu opens, from whichever callbacks the owner wired:

- Init Preset, always offered.
- Reset Interface Size, main menu only, which sets the window back to 1300 by 700.
- Console, main menu only.
- Keyboard Navigation, a checkbox stored per wrapper in settings.json.
- Manual, which opens the full manual; a component header's Manual opens that component's part.
- Manual Level, main menu only, a folder of Beginner, Advanced and Expert.

## Manual {#presetBrowser.manual}

### Beginner

Opens the manual for this part of the plugin; in the main header it switches manual mode on and off instead.

### Advanced

*Advanced notes are still to be written.*

### Expert

Open this part's manual beside the controls while you work on a patch, so you can try each idea as you read it.
