"""
The one place every build script configures and compiles through, so all of them share two build
folders and the same gentle CPU use.

One folder per configuration rather than one per script: a script with its own folder recompiles the
whole project that another script's folder already compiled.
"""

import glob
import os
import shutil
import subprocess
import sys
from pathlib import Path

PROJECT_ROOT = Path(__file__).parent.parent
DEBUG_BUILD_DIR = PROJECT_ROOT / 'cmake-build-debug-visual-studio'
RELEASE_BUILD_DIR = PROJECT_ROOT / 'cmake-build-release-visual-studio'

# Two hardware threads stay free for the rest of the machine while a build runs.
COMPILER_THREADS = max(1, (os.cpu_count() or 4) - 2)


def find_cmake() -> str:
    cmake = shutil.which('cmake')
    if cmake:
        return cmake
    matches = glob.glob(r'C:\Program Files\JetBrains\**\cmake\win\x64\bin\cmake.exe', recursive=True)
    if matches:
        print(f'Using CMake from CLion: {matches[0]}')
        return matches[0]
    sys.exit('cmake not found. Add it to PATH or install from cmake.org')


def _run_below_normal(command: list) -> int:
    """Runs `command` at below-normal priority, which every compiler process it starts inherits,
    so the desktop keeps the CPU whenever it asks for it."""
    flags = subprocess.BELOW_NORMAL_PRIORITY_CLASS if sys.platform == 'win32' else 0
    return subprocess.run(command, creationflags=flags).returncode


def configure(build_dir: Path) -> None:
    """Configures `build_dir`, passing the generator only when the folder has never been configured,
    so a folder CLion configured keeps its cached generator settings."""
    command = [find_cmake(), '-S', str(PROJECT_ROOT), '-B', str(build_dir)]
    if not (build_dir / 'CMakeCache.txt').exists():
        command[1:1] = ['-G', 'Visual Studio 17 2022']
    if _run_below_normal(command) != 0:
        sys.exit('Configure failed')


def build(build_dir: Path, target: str, config: str) -> None:
    """Builds `target` in `config` inside `build_dir`, configuring it first if it never was."""
    if not (build_dir / 'CMakeCache.txt').exists():
        configure(build_dir)

    # One project at a time, each compiling on COMPILER_THREADS cores, in MSBuild's own process so
    # no worker left over from an earlier normal-priority build does the compiling.
    command = [find_cmake(), '--build', str(build_dir), '--target', target, '--config', config, '--',
               '/m:1', '/nr:false', f'/p:CL_MPCount={COMPILER_THREADS}']
    if _run_below_normal(command) != 0:
        sys.exit('Build failed')
