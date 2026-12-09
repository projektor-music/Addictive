"""
The one place every build script configures and compiles through, so all of them share two build
folders and the same gentle CPU use.

One folder per configuration rather than one per script: a script with its own folder recompiles the
whole project that another script's folder already compiled.
"""

import glob
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

PROJECT_ROOT = Path(__file__).parent.parent

# Visual Studio on Windows; Ninja Multi-Config on macOS and Linux, which keeps the same Release/ artefact folders.
ON_WINDOWS = sys.platform == 'win32'
GENERATOR = 'Visual Studio 17 2022' if ON_WINDOWS else 'Ninja Multi-Config'
DEBUG_BUILD_DIR = PROJECT_ROOT / ('cmake-build-debug-visual-studio' if ON_WINDOWS else 'cmake-build-debug-ninja')
RELEASE_BUILD_DIR = PROJECT_ROOT / ('cmake-build-release-visual-studio' if ON_WINDOWS else 'cmake-build-release-ninja')

# A compiler or linker error line from MSVC, GCC, Clang or CMake, which GitHub Actions is shown as an annotation.
ERROR_LINE = re.compile(r': (fatal )?error\b|undefined reference|^ld: |CMake Error', re.IGNORECASE)


def _compiler_threads() -> int:
    """All but two cores on a desktop, every core on a CI runner, and one on the macOS runner, whose 7 GB
    ran three compiles at once five times slower than one."""
    cores = os.cpu_count() or 4
    if not os.environ.get('GITHUB_ACTIONS'):
        return max(1, cores - 2)
    return 1 if sys.platform == 'darwin' else cores


COMPILER_THREADS = _compiler_threads()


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
    so the desktop keeps the CPU whenever it asks for it; on GitHub Actions its first ten error lines
    also become annotations, which anyone can read without the run's log."""
    options = {'creationflags': subprocess.BELOW_NORMAL_PRIORITY_CLASS} if ON_WINDOWS else {'preexec_fn': lambda: os.nice(10)}

    if not os.environ.get('GITHUB_ACTIONS'):
        return subprocess.run(command, **options).returncode

    process = subprocess.Popen(command, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors='replace', **options)
    errors = []

    for line in process.stdout:
        # Flushed per line, or Python holds the last 8 KB back from the live log while quiet files compile.
        sys.stdout.write(line)
        sys.stdout.flush()
        if ERROR_LINE.search(line) and len(errors) < 10 and line.strip() not in errors:
            errors.append(line.strip())

    code = process.wait()

    if code != 0:
        for error in errors:
            print('::error::' + error.replace('%', '%25').replace('\r', '%0D').replace('\n', '%0A'), flush=True)

    return code


def configure(build_dir: Path, extra_arguments: tuple = ()) -> None:
    """Configures `build_dir` with `extra_arguments` (such as -D options), passing the generator only
    when the folder has never been configured, so a folder CLion configured keeps its cached generator settings."""
    command = [find_cmake(), '-S', str(PROJECT_ROOT), '-B', str(build_dir), *extra_arguments]
    if not (build_dir / 'CMakeCache.txt').exists():
        command[1:1] = ['-G', GENERATOR]
    if _run_below_normal(command) != 0:
        sys.exit('Configure failed')


def build(build_dir: Path, target: str, config: str) -> None:
    """Builds `target` in `config` inside `build_dir`, configuring it first if it never was."""
    if not (build_dir / 'CMakeCache.txt').exists():
        configure(build_dir)

    command = [find_cmake(), '--build', str(build_dir), '--target', target, '--config', config]

    # One project at a time, each compiling on COMPILER_THREADS cores, in MSBuild's own process so
    # no worker left over from an earlier normal-priority build does the compiling.
    if ON_WINDOWS:
        command += ['--', '/m:1', '/nr:false', f'/p:CL_MPCount={COMPILER_THREADS}']
    else:
        command += ['--parallel', str(COMPILER_THREADS)]

    if _run_below_normal(command) != 0:
        sys.exit('Build failed')
