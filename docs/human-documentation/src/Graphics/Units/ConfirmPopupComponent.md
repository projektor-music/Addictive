# ConfirmPopupComponent

Source: [`src/Graphics/Units/ConfirmPopupComponent.h`](src/Graphics/Units/ConfirmPopupComponent.h), [`src/Graphics/Units/ConfirmPopupComponent.cpp`](src/Graphics/Units/ConfirmPopupComponent.cpp)

## Purpose

A centred box asking the user to confirm one action, over a backdrop that dims and blocks the whole window beneath it.

## Design reasoning

- It exists because the developer found confirming a preset deletion through a one-entry submenu a strange usage pattern (2026-10-24).
- It is centred over a dimmed window rather than anchored under the browser, which was the developer's choice over the anchored option (2026-10-24).
- It is generic, so any later destructive action reuses it rather than growing a second dialog.
- It covers the `NavigationHost` when there is one, the same rule the parameter popup uses, because keys never reach a popup parented above the editor.
- It removes itself when answered but never deletes itself, because it is answered from inside its own button's click.

## History & evolution

- 2026-10-24: created for preset deletion.
