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
import subprocess
import sys

import build_debug_tests

PROJECT_ROOT = build_debug_tests.PROJECT_ROOT


def main():
    parser = argparse.ArgumentParser(description='Run the headless screenshot regression harness.')
    parser.add_argument('--key', help='Restrict to one registered key (e.g. CloseButton).')
    parser.add_argument('--details', action='store_true',
                        help='Also write new-render/diff-overlay PNGs under tests/screenshots/.')
    parser.add_argument('--approve', help='Promote a fresh render of this key to its baseline PNG.')
    args = parser.parse_args()

    exe = build_debug_tests.build()

    cmd = [str(exe), 'screenshot']
    if args.approve:
        cmd += ['--approve', args.approve]
    else:
        if args.key:
            cmd += ['--key', args.key]
        if args.details:
            cmd += ['--details']

    print(f'\nRunning: {" ".join(cmd)}\n')
    result = subprocess.run(cmd, cwd=str(PROJECT_ROOT))
    sys.exit(result.returncode)


if __name__ == '__main__':
    main()
