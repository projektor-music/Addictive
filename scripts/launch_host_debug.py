"""
Builds Addictive_VST3 (Debug) and opens AudioPluginHost with the plugin loaded.
"""

import subprocess
import sys
from pathlib import Path

from build_common import DEBUG_BUILD_DIR, PROJECT_ROOT, build

FILTERGRAPH  = PROJECT_ROOT / 'LoadAddictive.filtergraph'
PLUGIN_HOST  = Path(r'C:\Users\Projektor\JUCE\extras\AudioPluginHost\Builds\VisualStudio2022\x64\Debug\App\AudioPluginHost.exe')


def main():
    if not PLUGIN_HOST.exists():
        sys.exit(
            f'AudioPluginHost not found at:\n  {PLUGIN_HOST}\n'
            'Build it from lib/JUCE/extras/AudioPluginHost in Visual Studio 2022 (Debug x64) first.'
        )

    subprocess.run(['taskkill', '/F', '/IM', 'AudioPluginHost.exe'], capture_output=True)

    print('[1/2] Building Addictive_VST3 (Debug)...')
    build(DEBUG_BUILD_DIR, 'Addictive_VST3', 'Debug')

    print('[2/2] Launching AudioPluginHost...')
    subprocess.Popen(
        [str(PLUGIN_HOST), str(FILTERGRAPH)],
        creationflags=subprocess.DETACHED_PROCESS | subprocess.CREATE_NEW_PROCESS_GROUP
    )


if __name__ == '__main__':
    main()
