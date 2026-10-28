"""
Builds Addictive_Tests (Release) and locates its output exe. Used by run_benchmark.py, whose
timings only describe the shipped plugin when the code under test is optimised -- the Debug build
the other wrappers use runs several times slower and lags where the Release VST3 does not.
"""

import sys
from pathlib import Path

from build_common import PROJECT_ROOT, RELEASE_BUILD_DIR, configure, build as build_target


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
    """Reconfigures and builds Addictive_Tests in Release, in the folder build_release_vst3.py uses,
    returning the exe path.

    Always reconfigures, for the reason build_debug_tests.build() gives: building one target of a
    Visual Studio solution skips ZERO_CHECK, so a newly added source file is otherwise never linked.
    """
    print('[1/2] Configuring the Release build...')
    configure(RELEASE_BUILD_DIR)

    print('[2/2] Building Addictive_Tests (Release)...')
    build_target(RELEASE_BUILD_DIR, 'Addictive_Tests', 'Release')

    return find_test_exe()
