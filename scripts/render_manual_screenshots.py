"""
Builds Addictive_Tests (Debug) and runs its `manualshots` subcommand, which renders the manual's
pictures headlessly into res/manual/images/ with the screenshot runner.

Usage:
    python scripts/render_manual_screenshots.py

The pictures are not screenshot regression keys: nothing is compared, every run overwrites them.
Rebuild the manual PDF afterwards with scripts/build_manual_pdf.py.
"""

import subprocess
import sys

import build_debug_tests

PROJECT_ROOT = build_debug_tests.PROJECT_ROOT


def main():
    exe = build_debug_tests.build()
    cmd = [str(exe), 'manualshots', 'res/manual/images']

    print(f'\nRunning: {" ".join(cmd)}\n')
    result = subprocess.run(cmd, cwd=str(PROJECT_ROOT))
    sys.exit(result.returncode)


if __name__ == '__main__':
    main()
