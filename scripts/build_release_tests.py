"""
Builds Addictive_Tests (Release) and locates its output exe. Used by run_benchmark.py, whose
timings only describe the shipped plugin when the code under test is optimised -- the Debug build
the other wrappers use runs several times slower and lags where the Release VST3 does not.
"""

import subprocess
import sys
from pathlib import Path

from build_debug_tests import PROJECT_ROOT, find_cmake

# Its own build dir beside 'Addictive_Tests Debug', for the same reason that one exists: a dedicated,
# freshly-configured dir never inherits a cache from a different generator.
BUILD_DIR = PROJECT_ROOT / 'Addictive_Tests Release'


def find_test_exe() -> Path:
    """Single-config generators put the exe in tests/bin flatly; the Visual Studio generator appends
    a /Release/ subfolder. Check both rather than assuming one fixed path."""
    bin_dir = PROJECT_ROOT / 'tests' / 'bin'
    flat = bin_dir / 'Addictive_Tests.exe'
    if flat.exists():
        return flat
    release = bin_dir / 'Release' / 'Addictive_Tests.exe'
    if release.exists():
        return release
    sys.exit(f'Addictive_Tests.exe not found under {bin_dir} (flat or Release/). Build failed?')


def build() -> Path:
    """Reconfigures and builds Addictive_Tests in Release, returning the exe path.

    Always reconfigures, for the reason build_debug_tests.build() gives: building one target of a
    Visual Studio solution skips ZERO_CHECK, so a newly added source file is otherwise never linked.
    """
    cmake = find_cmake()

    print('[1/2] Configuring Addictive_Tests Release build...')
    result = subprocess.run([cmake, '-G', 'Visual Studio 17 2022', '-S', str(PROJECT_ROOT), '-B', str(BUILD_DIR)])
    if result.returncode != 0:
        sys.exit('Configure failed')

    print('[2/2] Building Addictive_Tests (Release)...')
    result = subprocess.run([cmake, '--build', str(BUILD_DIR), '--target', 'Addictive_Tests', '--config', 'Release'])
    if result.returncode != 0:
        sys.exit('Build failed')

    return find_test_exe()
