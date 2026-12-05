# Addictive

An additive synthesizer plugin for VST3 and CLAP hosts, with a standalone app, for Windows, macOS and Linux.

## Installing

Installers for each platform are attached to every release on the GitHub releases page.

- **Windows:** run `Addictive-<version>-Windows-x64.exe`, and choose **More info → Run anyway** if SmartScreen warns, because the demo is not code-signed.
- **macOS:** right-click `Addictive-<version>-macOS.pkg` and choose **Open**, because the demo is not notarized; the plugins go to `/Library/Audio/Plug-Ins` and the app to `/Applications`.
- **Linux (Debian, Ubuntu):** install `addictive_<version>_amd64.deb` with `sudo apt install ./addictive_<version>_amd64.deb`.
- **Linux (any distro):** unpack `Addictive-<version>-Linux-x86_64.tar.gz` and run `./install.sh`, which copies into `~/.vst3`, `~/.clap` and `~/.local/bin`.

## Building from source

Clone with `git clone --recursive`, then run `python scripts/build_installer.py`, which builds the Release VST3, CLAP and standalone and packages them for the platform it runs on.

## Licence

Addictive is free software under the GNU Affero General Public License v3 (`LICENSE`), and the third-party code and fonts it contains are listed in `THIRD_PARTY_NOTICES.md`.
