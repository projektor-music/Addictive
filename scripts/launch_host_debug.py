"""
Builds Addictive_VST3 (Debug) and opens AudioPluginHost with the plugin loaded.
"""

import glob
import shutil
import subprocess
import sys
from pathlib import Path

PROJECT_ROOT = Path(__file__).parent.parent
BUILD_DIR    = PROJECT_ROOT / 'cmake-build-debug-visual-studio'
FILTERGRAPH  = PROJECT_ROOT / 'LoadAddictive.filtergraph'
PLUGIN_HOST  = Path(r'C:\Users\Projektor\JUCE\extras\AudioPluginHost\Builds\VisualStudio2022\x64\Debug\App\AudioPluginHost.exe')


def find_cmake() -> str:
    cmake = shutil.which('cmake')
    if cmake:
        return cmake
    matches = glob.glob(r'C:\Program Files\JetBrains\**\cmake\win\x64\bin\cmake.exe', recursive=True)
    if matches:
        print(f'Using CMake from CLion: {matches[0]}')
        return matches[0]
    sys.exit('cmake not found. Add it to PATH or install from cmake.org')


def main():
    if not PLUGIN_HOST.exists():
        sys.exit(
            f'AudioPluginHost not found at:\n  {PLUGIN_HOST}\n'
            'Build it from lib/JUCE/extras/AudioPluginHost in Visual Studio 2022 (Debug x64) first.'
        )

    cmake = find_cmake()

    subprocess.run(['taskkill', '/F', '/IM', 'AudioPluginHost.exe'], capture_output=True)

    print('[1/2] Building Addictive_VST3 (Debug)...')
    result = subprocess.run([cmake, '--build', str(BUILD_DIR), '--target', 'Addictive_VST3', '--config', 'Debug'])
    if result.returncode != 0:
        sys.exit('Build failed')

    print('[2/2] Launching AudioPluginHost...')
    subprocess.Popen(
        [str(PLUGIN_HOST), str(FILTERGRAPH)],
        creationflags=subprocess.DETACHED_PROCESS | subprocess.CREATE_NEW_PROCESS_GROUP
    )


if __name__ == '__main__':
    main()
