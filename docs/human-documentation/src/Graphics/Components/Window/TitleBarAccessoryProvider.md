# TitleBarAccessoryProvider

Source: [`src/Graphics/Components/Window/TitleBarAccessoryProvider.h`](src/Graphics/Components/Window/TitleBarAccessoryProvider.h)

## Design reasoning

- An effect window's browser sits in its title bar and has to follow the content into a detached OS window and back, so the content owns it and each host only places it.
