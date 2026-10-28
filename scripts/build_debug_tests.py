"""
Builds Addictive_Tests (Debug) and locates its output exe. Shared by run_screenshot_tests.py,
run_null_tests.py and run_unit_tests.py -- all three build and run the same binary, just with a
different subcommand.
"""

import sys
from pathlib import Path

from build_common import DEBUG_BUILD_DIR, PROJECT_ROOT, configure, build as build_target


def find_test_exe() -> Path:
    """Addictive_Tests.exe's actual location depends on the build dir's generator: single-config
    generators (Ninja) honor RUNTIME_OUTPUT_DIRECTORY flatly, but multi-config generators (VS --
    see docs/lessons.md, 2026-07-05) append a /<Config>/ subfolder automatically. Check both rather
    than assuming one fixed path."""
    bin_dir = PROJECT_ROOT / 'tests' / 'bin'
    flat = bin_dir / 'Addictive_Tests.exe'
    if flat.exists():
        return flat
    debug = bin_dir / 'Debug' / 'Addictive_Tests.exe'
    if debug.exists():
        return debug
    sys.exit(f'Addictive_Tests.exe not found under {bin_dir} (flat or Debug/). Build failed?')


def build() -> Path:
    """Reconfigures and builds Addictive_Tests in Debug, in the folder the Debug launch scripts use,
    returning the exe path.

    Always reconfigures rather than reusing a stale cache: with the Visual Studio generator,
    `cmake --build <dir> --target Addictive_Tests` invokes that project's .vcxproj directly
    (bypassing the .sln), which skips the ZERO_CHECK target that would otherwise notice
    file(GLOB_RECURSE CONFIGURE_DEPENDS) picked up a newly added .cpp/.h under src/Tests/ and
    re-run cmake automatically. A stale project file silently keeps building the old source
    list -- confirmed the hard way when NullTestRunner.cpp/.h were added but never linked in
    until an explicit reconfigure. Reconfiguring every run costs a few seconds; skipping it
    risks a confusing linker error instead.
    """
    print('[1/2] Configuring the Debug build...')
    configure(DEBUG_BUILD_DIR)

    print('[2/2] Building Addictive_Tests (Debug)...')
    build_target(DEBUG_BUILD_DIR, 'Addictive_Tests', 'Debug')

    return find_test_exe()
