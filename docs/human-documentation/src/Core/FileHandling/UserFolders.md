# UserFolders

Source: [`src/Core/FileHandling/UserFolders.h`](src/Core/FileHandling/UserFolders.h)

The one place that names where user-created files live: `Documents/Addictive/Skins` and `Documents/Addictive/Logs`.

## Why Documents and not AppData

- A skin or a saved log is something the user made and may want to find, share or hand-edit, so it belongs in Documents; `settings.json` stays in AppData because it is a hidden preference, not content.
