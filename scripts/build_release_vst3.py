"""
Builds Addictive_VST3 (Release) and places the bundle alone in 'VST3 Release'.
"""

import shutil

from build_common import PROJECT_ROOT, RELEASE_BUILD_DIR, build

DEPLOY_DIR = PROJECT_ROOT / 'VST3 Release'


def main():
    print('Building Addictive_VST3 (Release)...')
    build(RELEASE_BUILD_DIR, 'Addictive_VST3', 'Release')

    built_path = RELEASE_BUILD_DIR / 'Addictive_artefacts' / 'Release' / 'VST3' / 'Addictive.vst3'
    vst_path = DEPLOY_DIR / 'Addictive.vst3'

    # Emptied first, so the folder only ever holds the bundle this build produced.
    if DEPLOY_DIR.exists():
        shutil.rmtree(DEPLOY_DIR)

    shutil.copytree(built_path, vst_path)
    print(f'\nDone: {vst_path}')


if __name__ == '__main__':
    main()
