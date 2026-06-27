"""
Builds Addictive_Standalone (Debug) and launches the exe directly.
"""

import glob
import shutil
import subprocess
import sys
from pathlib import Path

PROJECT_ROOT   = Path(__file__).parent.parent
BUILD_DIR      = PROJECT_ROOT / 'cmake-build-debug-visual-studio'
STANDALONE_EXE = BUILD_DIR / 'Addictive_artefacts' / 'Debug' / 'Standalone' / 'Addictive.exe'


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
    cmake = find_cmake()

    subprocess.run(['taskkill', '/F', '/IM', 'Addictive.exe'], capture_output=True)

    print('[1/2] Building Addictive_Standalone (Debug)...')
    result = subprocess.run([cmake, '--build', str(BUILD_DIR), '--target', 'Addictive_Standalone', '--config', 'Debug'])
    if result.returncode != 0:
        sys.exit('Build failed')

    print('[2/2] Launching Standalone...')
    subprocess.Popen(
        [str(STANDALONE_EXE)],
        creationflags=subprocess.DETACHED_PROCESS | subprocess.CREATE_NEW_PROCESS_GROUP
    )


if __name__ == '__main__':
    main()
