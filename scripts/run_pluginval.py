"""
Builds Addictive_VST3 (Release) and runs pluginval against it.

Usage:
    python scripts/run_pluginval.py

Dependencies:
    pluginval -- Tracktion's automated VST3 validator, not bundled with this project.
                 Download the prebuilt binary from:
                     https://github.com/Tracktion/pluginval/releases
                 and add its folder to PATH (found via shutil.which).

This is the raw wrapper tier only -- no agent-integration layer yet (that's shared
across all four testing-system wrappers, see docs/plans/2026-07-04_testing-system.md
§9, not built yet). This script just builds, validates, prints pluginval's own output,
and exits with pluginval's own exit code -- directly usable standalone or from CI.
"""

import shutil
import subprocess
import sys

import build_release_vst3

STRICTNESS_LEVEL = 5


def find_pluginval() -> str:
    exe = shutil.which('pluginval')
    if exe:
        return exe
    sys.exit(
        'pluginval not found.\n'
        '  Download the prebuilt binary from:\n'
        '    https://github.com/Tracktion/pluginval/releases\n'
        '  and add its folder to PATH.'
    )


def main():
    # Resolve pluginval before the build, so a missing tool fails fast rather than
    # after paying for a full Release build.
    pluginval = find_pluginval()

    build_release_vst3.main()
    vst_path = (build_release_vst3.RELEASE_BUILD_DIR / 'Addictive_artefacts' / 'Release'
                / 'VST3' / 'Addictive.vst3')

    print(f'\nRunning pluginval (strictness level {STRICTNESS_LEVEL})...')
    result = subprocess.run(
        [pluginval, '--strictness-level', str(STRICTNESS_LEVEL), '--validate', str(vst_path)]
    )

    print('\npluginval: all checks passed.' if result.returncode == 0
          else f'\npluginval: failed (exit code {result.returncode}).')

    sys.exit(result.returncode)


if __name__ == '__main__':
    main()
