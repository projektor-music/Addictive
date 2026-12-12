# Addictive

An open-source synthesizer plugin for VST3 and CLAP hosts, with a standalone app, for Windows, macOS and Linux for hardcore sound designers. This plugin is currently just a demo, showing of the main systems of the plugin, with time more oscillators, modulators & effects will be added. You can contribute to the development of the plugin by creating [issues here](https://github.com/projektor-music/Addictive/issues) for bug reports and feature requests. You can also fill in the google form down below to provide feedback on this plugin. 

[See demo video](https://youtu.be/F270VbNfhfA)

[provide feedback on the demo](https://docs.google.com/forms/d/11Fw4wQhTevyct1shdwcEq2YZKLq4z80CtVnPrz3Ecvk)

## Download

| Platform | Installer |
|---|---|
| Windows 10 and later (x64) | [Addictive-Windows-x64.exe](https://github.com/projektor-music/Addictive/releases/latest/download/Addictive-Windows-x64.exe) |
| macOS 11 and later (Apple silicon and Intel) | [Addictive-macOS.pkg](https://github.com/projektor-music/Addictive/releases/latest/download/Addictive-macOS.pkg) |
| Debian 12, Ubuntu 22.04 and later (x86_64) | [Addictive-Linux-amd64.deb](https://github.com/projektor-music/Addictive/releases/latest/download/Addictive-Linux-amd64.deb) |
| Any Linux with glibc 2.35 or later (x86_64) | [Addictive-Linux-x86_64.tar.gz](https://github.com/projektor-music/Addictive/releases/latest/download/Addictive-Linux-x86_64.tar.gz) |

These links always fetch the newest release; earlier versions are on the [releases page](https://github.com/projektor-music/Addictive/releases).

## Installing

- **Windows:** run `Addictive-Windows-x64.exe`, and choose **More info → Run anyway** if SmartScreen warns, because the demo is not code-signed.
- **macOS:** open `Addictive-macOS.pkg`, and if macOS refuses because the demo is not notarized, choose **Open Anyway** under **System Settings → Privacy & Security**; the plugins go to `/Library/Audio/Plug-Ins` and the app to `/Applications`.
- **Linux (Debian, Ubuntu):** install the package with `sudo apt install ./Addictive-Linux-amd64.deb`.
- **Linux (any distro):** unpack `Addictive-Linux-x86_64.tar.gz` and run `./install.sh`, which copies into `~/.vst3`, `~/.clap` and `~/.local/bin`.

## Building from source

Clone with `git clone --recursive`, then run `python scripts/build_installer.py`, which builds the Release VST3, CLAP and standalone and packages them for the platform it runs on.

## Licence

Addictive is free software under the GNU Affero General Public License v3 (`LICENSE`), and the third-party code and fonts it contains are listed in `THIRD_PARTY_NOTICES.md`.
