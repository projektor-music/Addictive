# Console {#console}

### Beginner

A window that shows the plugin's log and runs text commands. Ctrl+Shift+L opens and closes it.

### Advanced

*Advanced notes are still to be written.*

### Expert

Every command, run by `CommandInterpreter`:

- `config.<Family>.<Key>.<field> = <value>` writes a config value.
- `config.get <path>` prints a value and its type.
- `config.list [prefix]` lists the families or one family's keys.
- `help` prints the command list.
- `log.save [name]` writes the log to the logs folder.
- `manual.reload` re-reads the manual from the source folder.
- `repaint` re-lays out and repaints the editor.
- `skin.load <name>`, `skin.save <name>` and `skin.reload` load, save and reload skins.

## Menu {#console.menu}

### Beginner

Chooses how much of the log shows, and detaches the console into its own window.

### Advanced

*Advanced notes are still to be written.*

### Expert

Holds the Log Level submenu and Detach or Attach, which moves the console between a floating window and an OS window.

## Terminal {#console.terminal}

### Beginner

The log, newest lines at the bottom.

### Advanced

*Advanced notes are still to be written.*

### Expert

Mirrors the log every 100 ms, appending new lines and dropping trimmed ones so a scrolled-back view stays put.

## Command {#console.entry}

### Beginner

Type a command and press Enter to run it.

### Advanced

*Advanced notes are still to be written.*

### Expert

Up and Down browse the command history, and Tab completes the last word.

## Send {#console.send}

### Beginner

Runs the typed command.

### Advanced

*Advanced notes are still to be written.*

### Expert

Does what Enter in the command field does.
