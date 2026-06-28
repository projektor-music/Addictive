"""
Builds Addictive_VST3 (Release) and reports the output path.
"""

import glob
import shutil
import subprocess
import sys
from pathlib import Path

PROJECT_ROOT = Path(__file__).parent.parent
BUILD_DIR    = PROJECT_ROOT / 'VST3 Release'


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

    # Key off CMakeCache.txt, not the directory: an empty/partial 'VST3 Release' folder can
    # exist without ever having been configured (e.g. a previous configure aborted), which
    # would otherwise skip configuration and fail the build with "missing CMakeCache.txt".
    if not (BUILD_DIR / 'CMakeCache.txt').exists():
        print('[1/2] Configuring Release build (first time)...')
        result = subprocess.run([cmake, '-G', 'Visual Studio 17 2022', '-S', str(PROJECT_ROOT), '-B', str(BUILD_DIR)])
        if result.returncode != 0:
            sys.exit('Configure failed')
        print('[2/2] Building Addictive_VST3 (Release)...')
    else:
        print('[1/1] Building Addictive_VST3 (Release)...')

    result = subprocess.run([cmake, '--build', str(BUILD_DIR), '--target', 'Addictive_VST3', '--config', 'Release'])
    if result.returncode != 0:
        sys.exit('Build failed')

    vst_path = BUILD_DIR / 'Addictive_artefacts' / 'Release' / 'VST3' / 'Addictive.vst3'
    print(f'\nDone: {vst_path}')


if __name__ == '__main__':
    main()
