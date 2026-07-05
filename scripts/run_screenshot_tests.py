"""
Builds Addictive_Tests (Debug) and runs its `screenshot` subcommand, capturing UI regression
results for docs/plans/2026-07-04_testing-system.md §6.

Usage:
    python scripts/run_screenshot_tests.py                    # every registered key
    python scripts/run_screenshot_tests.py --key CloseButton   # one key only
    python scripts/run_screenshot_tests.py --details           # also write new-render/diff-overlay PNGs
    python scripts/run_screenshot_tests.py --approve CloseButton

This is the raw wrapper tier only -- no agent-integration layer yet (that's shared across all
four testing-system wrappers, see §9, not built yet). This script just builds, runs
Addictive_Tests.exe screenshot, prints its own output, and exits with its exit code -- directly
usable standalone or from CI.
"""

import argparse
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
BUILD_DIR    = PROJECT_ROOT / 'Addictive_Tests Debug'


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


def main():
    parser = argparse.ArgumentParser(description='Run the headless screenshot regression harness.')
    parser.add_argument('--key', help='Restrict to one registered key (e.g. CloseButton).')
    parser.add_argument('--details', action='store_true',
                        help='Also write new-render/diff-overlay PNGs under tests/screenshots/.')
    parser.add_argument('--approve', help='Promote a fresh render of this key to its baseline PNG.')
    args = parser.parse_args()

    cmake = find_cmake()

    if not (BUILD_DIR / 'CMakeCache.txt').exists():
        print('[1/2] Configuring Addictive_Tests build (first time)...')
        result = subprocess.run([cmake, '-G', 'Visual Studio 17 2022', '-S', str(PROJECT_ROOT), '-B', str(BUILD_DIR)])
        if result.returncode != 0:
            sys.exit('Configure failed')
        print('[2/2] Building Addictive_Tests (Debug)...')
    else:
        print('[1/1] Building Addictive_Tests (Debug)...')

    result = subprocess.run([cmake, '--build', str(BUILD_DIR), '--target', 'Addictive_Tests', '--config', 'Debug'])
    if result.returncode != 0:
        sys.exit('Build failed')

    exe = find_test_exe()

    cmd = [str(exe), 'screenshot']
    if args.approve:
        cmd += ['--approve', args.approve]
    else:
        if args.key:
            cmd += ['--key', args.key]
        if args.details:
            cmd += ['--details']

    print(f'\n[2/2] Running: {" ".join(cmd)}\n')
    result = subprocess.run(cmd, cwd=str(PROJECT_ROOT))
    sys.exit(result.returncode)


if __name__ == '__main__':
    main()
