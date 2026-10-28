"""
Builds Addictive_VST3 (Release) and reports the output path.
"""

from build_common import RELEASE_BUILD_DIR, build


def main():
    print('Building Addictive_VST3 (Release)...')
    build(RELEASE_BUILD_DIR, 'Addictive_VST3', 'Release')

    vst_path = RELEASE_BUILD_DIR / 'Addictive_artefacts' / 'Release' / 'VST3' / 'Addictive.vst3'
    print(f'\nDone: {vst_path}')


if __name__ == '__main__':
    main()
