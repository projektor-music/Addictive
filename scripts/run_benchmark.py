"""
Builds Addictive_Tests (Release) and runs its `bench` subcommand over tests/audio/bench_cases.json,
printing CPU as a percentage of real time per case.

Usage:
    python scripts/run_benchmark.py
    python scripts/run_benchmark.py --index 2 --repetitions 10
    python scripts/run_benchmark.py --compare
    python scripts/run_benchmark.py --compare --record

Report-only: it exits non-zero when a case cannot be run, never because a case got slower. Run it
after any change to audio code.
"""

import argparse
import subprocess
import sys

import build_release_tests

PROJECT_ROOT = build_release_tests.PROJECT_ROOT
CASES = 'tests/audio/bench_cases.json'
BASELINE = 'tests/audio/bench_baseline.json'


def main():
    parser = argparse.ArgumentParser(description='Run the Release CPU benchmark.')
    parser.add_argument('--index', type=int, help='Restrict to one bench case by its position in the "tests" array.')
    parser.add_argument('--repetitions', type=int, help='Timed renders per case; the median is reported. Defaults to 5.')
    parser.add_argument('--compare', action='store_true', help=f'Show each case against {BASELINE}.')
    parser.add_argument('--record', action='store_true', help=f'Overwrite {BASELINE} with this run.')
    args = parser.parse_args()

    exe = build_release_tests.build()

    cmd = [str(exe), 'bench', CASES]
    if args.index is not None:
        cmd += ['--index', str(args.index)]
    if args.repetitions is not None:
        cmd += ['--repetitions', str(args.repetitions)]
    if args.compare:
        cmd += ['--compare', BASELINE]
    if args.record:
        cmd += ['--record', BASELINE]

    print(f'\nRunning: {" ".join(cmd)}\n')
    result = subprocess.run(cmd, cwd=str(PROJECT_ROOT))
    sys.exit(result.returncode)


if __name__ == '__main__':
    main()
