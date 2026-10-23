# PresetBrowserBinding

Source: [`src/Graphics/Units/PresetBrowserBinding.h`](src/Graphics/Units/PresetBrowserBinding.h)

## Design reasoning

- The browser stays presentation only, so the binding is what turns its callbacks into controller actions.
- The name is polled on the shared watcher's timer rather than pushed, so a value changed from anywhere sets or clears the asterisk.
