"""
Builds Addictive_Tests (Debug) and locates its output exe. Shared by run_screenshot_tests.py,
run_null_tests.py, and (later) run_unit_tests.py -- all three JUCE-side testing-system wrappers
build and run the same binary, just with a different subcommand.
"""

import glob
import shutil
import subprocess
import sys
from pathlib import Path

PROJECT_ROOT = Path(__file__).parent.parent
# A dedicated build dir (mirrors build_release_vst3.py's own "VST3 Release" dir) rather than
# reusing CLion's cmake-build-debug -- that dir's nested juceaide sub-build was cached with a
# different generator than the outer project on this machine, so a plain reconfigure fails with
# "generator ... does not match the generator used previously". A dedicated, freshly-configured
# dir avoids that entanglement entirely.
BUILD_DIR = PROJECT_ROOT / 'Addictive_Tests Debug'


def find_cmake() -> str:
    cmake = shutil.which('cmake')
    if cmake:
        return cmake
    matches = glob.glob(r'C:\Program Files\JetBrains\**\cmake\win\x64\bin\cmake.exe', recursive=True)
    if matches:
        print(f'Using CMake from CLion: {matches[0]}')
        return matches[0]
    sys.exit('cmake not found. Add it to PATH or install from cmake.org')


def find_test_exe() -> Path:
    """Addictive_Tests.exe's actual location depends on the build dir's generator: single-config
    generators (Ninja) honor RUNTIME_OUTPUT_DIRECTORY flatly, but multi-config generators (VS,
    both build dirs this project actually uses -- see docs/lessons.md, 2026-07-05) append a
    /<Config>/ subfolder automatically. Check both rather than assuming one fixed path."""
    bin_dir = PROJECT_ROOT / 'tests' / 'bin'
    flat = bin_dir / 'Addictive_Tests.exe'
    if flat.exists():
        return flat
    debug = bin_dir / 'Debug' / 'Addictive_Tests.exe'
    if debug.exists():
        return debug
    sys.exit(f'Addictive_Tests.exe not found under {bin_dir} (flat or Debug/). Build failed?')


def build() -> Path:
    """Reconfigures and builds Addictive_Tests in Debug, returning the exe path.

    Always reconfigures rather than reusing a stale cache: with the Visual Studio generator,
    `cmake --build <dir> --target Addictive_Tests` invokes that project's .vcxproj directly
    (bypassing the .sln), which skips the ZERO_CHECK target that would otherwise notice
    file(GLOB_RECURSE CONFIGURE_DEPENDS) picked up a newly added .cpp/.h under src/Tests/ and
    re-run cmake automatically. A stale project file silently keeps building the old source
    list -- confirmed the hard way when NullTestRunner.cpp/.h were added but never linked in
    until an explicit reconfigure. Reconfiguring every run costs a few seconds; skipping it
    risks a confusing linker error instead.
    """
    cmake = find_cmake()

    print('[1/2] Configuring Addictive_Tests build...')
    result = subprocess.run([cmake, '-G', 'Visual Studio 17 2022', '-S', str(PROJECT_ROOT), '-B', str(BUILD_DIR)])
    if result.returncode != 0:
        sys.exit('Configure failed')

    print('[2/2] Building Addictive_Tests (Debug)...')
    result = subprocess.run([cmake, '--build', str(BUILD_DIR), '--target', 'Addictive_Tests', '--config', 'Debug'])
    if result.returncode != 0:
        sys.exit('Build failed')

    return find_test_exe()
