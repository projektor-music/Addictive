"""
Builds Addictive_Standalone (Debug) and launches the exe directly.
"""

import subprocess

from build_common import DEBUG_BUILD_DIR, build

STANDALONE_EXE = DEBUG_BUILD_DIR / 'Addictive_artefacts' / 'Debug' / 'Standalone' / 'Addictive.exe'


def main():
    subprocess.run(['taskkill', '/F', '/IM', 'Addictive.exe'], capture_output=True)

    print('[1/2] Building Addictive_Standalone (Debug)...')
    build(DEBUG_BUILD_DIR, 'Addictive_Standalone', 'Debug')

    print('[2/2] Launching Standalone...')
    subprocess.Popen(
        [str(STANDALONE_EXE)],
        creationflags=subprocess.DETACHED_PROCESS | subprocess.CREATE_NEW_PROCESS_GROUP
    )


if __name__ == '__main__':
    main()
