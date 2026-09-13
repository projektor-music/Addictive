"""
Builds Addictive_Tests (Debug) and runs its `nulltest` subcommand, capturing audio rendering
regression results for docs/plans/2026-07-04_testing-system.md §5.

Usage:
    python scripts/run_null_tests.py tests/audio/overtone_tests.json
    python scripts/run_null_tests.py tests/audio/overtone_tests.json --index 0
    python scripts/run_null_tests.py tests/audio/overtone_tests.json --details
    python scripts/run_null_tests.py tests/audio/overtone_tests.json --approve 0
    python scripts/run_null_tests.py --write-default-preset tests/presets/some_new_preset.xml
    python scripts/run_null_tests.py --write-default-preset tests/presets/mod.xml --recipe lfo_free

This is the raw wrapper tier only -- no agent-integration layer yet (that's shared across all
four testing-system wrappers, see §9, not built yet). This script just builds, runs
Addictive_Tests.exe nulltest, prints its own output, and exits with its exit code -- directly
usable standalone or from CI.
"""

import argparse
import subprocess
import sys

import build_debug_tests

PROJECT_ROOT = build_debug_tests.PROJECT_ROOT


def main():
    parser = argparse.ArgumentParser(description='Run the headless audio rendering regression harness.')
    parser.add_argument('test_case', nargs='?', help='Path to a test-case JSON file (e.g. tests/audio/overtone_tests.json).')
    parser.add_argument('--index', type=int, help='Restrict to one test case by its position in the "tests" array.')
    parser.add_argument('--details', action='store_true',
                        help='Also write the new render as a WAV and the 10 worst-scoring windows.')
    parser.add_argument('--approve', type=int, metavar='INDEX',
                        help='Promote a fresh render of the test case at this index to its baseline WAV.')
    parser.add_argument('--recipe', metavar='NAME',
                        help='With --write-default-preset: apply a named fixture setup before saving. '
                             'A modulation fixture cannot be hand-edited afterwards -- the assignment '
                             'list serializes as a binary blob -- so the recipe drives the same calls '
                             'the interface drives and then serializes. Known: lfo_free, lfo_transport.')
    parser.add_argument('--write-default-preset', metavar='PATH',
                        help='Fixture-authoring helper: writes a fresh default-state preset to PATH.')
    args = parser.parse_args()

    if not args.write_default_preset and not args.test_case:
        parser.error('a test-case JSON file is required unless using --write-default-preset')

    exe = build_debug_tests.build()

    if args.write_default_preset:
        cmd = [str(exe), 'nulltest', '--write-default-preset', args.write_default_preset]
        if args.recipe:
            cmd += ['--recipe', args.recipe]
    else:
        cmd = [str(exe), 'nulltest', args.test_case]
        if args.approve is not None:
            cmd += ['--approve', str(args.approve)]
        else:
            if args.index is not None:
                cmd += ['--index', str(args.index)]
            if args.details:
                cmd += ['--details']

    print(f'\nRunning: {" ".join(cmd)}\n')
    result = subprocess.run(cmd, cwd=str(PROJECT_ROOT))
    sys.exit(result.returncode)


if __name__ == '__main__':
    main()
