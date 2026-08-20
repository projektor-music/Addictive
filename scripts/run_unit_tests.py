"""
Builds Addictive_Tests (Debug) and runs its `unittest` subcommand -- the juce::UnitTest suites.

Usage:
    python scripts/run_unit_tests.py                    # every registered suite
    python scripts/run_unit_tests.py --filter ConfigFactory     # one suite only

The unit suite was the only one of the four testing systems without a wrapper, which is why a red
CordicTests went unnoticed for weeks: a suite invoked by hand is effectively never invoked.

This is the raw wrapper tier only -- no `claude --print` layer. An agent satisfies "agent invokable"
by running this script itself and reading the output. This script just builds, runs
Addictive_Tests.exe unittest, prints its own output, and exits with its exit code -- directly usable
standalone or from CI.
"""

import argparse
import subprocess
import sys

import build_debug_tests

PROJECT_ROOT = build_debug_tests.PROJECT_ROOT


def main():
    parser = argparse.ArgumentParser(description='Run the juce::UnitTest suites.')
    parser.add_argument('--filter',
                        help="Restrict to the suite with this exact juce::UnitTest name (e.g. "
                             "'ConfigFactory', 'MenuListComponent nesting') -- the test's name, not "
                             "its category.")
    args = parser.parse_args()

    exe = build_debug_tests.build()

    cmd = [str(exe), 'unittest']
    if args.filter:
        cmd += ['--filter', args.filter]

    print(f'\nRunning: {" ".join(cmd)}\n')
    result = subprocess.run(cmd, cwd=str(PROJECT_ROOT))
    sys.exit(result.returncode)


if __name__ == '__main__':
    main()
