#!/bin/sh
# Installs the Addictive tarball for the current user: the VST3 into ~/.vst3, the CLAP into ~/.clap
# and the standalone app into ~/.local/bin; with --uninstall it removes them again.
set -e

here="$(cd "$(dirname "$0")" && pwd)"
vst3_dir="$HOME/.vst3"
clap_dir="$HOME/.clap"
bin_dir="$HOME/.local/bin"

if [ "$1" = "--uninstall" ]; then
    rm -rf "$vst3_dir/Addictive.vst3" "$clap_dir/Addictive.clap" "$bin_dir/Addictive"
    echo "Addictive removed."
    exit 0
fi

mkdir -p "$vst3_dir" "$clap_dir" "$bin_dir"
rm -rf "$vst3_dir/Addictive.vst3"
cp -R "$here/Addictive.vst3" "$vst3_dir/"
cp "$here/Addictive.clap" "$clap_dir/"
cp "$here/Addictive" "$bin_dir/"
chmod +x "$bin_dir/Addictive"

echo "Addictive installed: VST3 in $vst3_dir, CLAP in $clap_dir, the app in $bin_dir."
