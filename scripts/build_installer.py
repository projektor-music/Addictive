"""
Builds the Release VST3, CLAP and standalone and packages them into the installers of the platform it
runs on, in build/installers: an Inno Setup .exe on Windows, a .pkg on macOS, and a .tar.gz and a .deb
on Linux. GitHub Actions runs it on all three (.github/workflows/installers.yml); locally it needs Inno
Setup 6 on Windows. The file names carry no version, so the README's links to the latest release never go
stale.
"""

import plistlib
import re
import shutil
import subprocess
import sys
import tarfile
from pathlib import Path

from build_common import PROJECT_ROOT, RELEASE_BUILD_DIR, build, configure

OUTPUT_DIR = PROJECT_ROOT / 'build' / 'installers'
PACKAGING_DIR = PROJECT_ROOT / 'packaging'
ARTEFACTS = RELEASE_BUILD_DIR / 'Addictive_artefacts' / 'Release'
STAGE_DIR = RELEASE_BUILD_DIR / 'installer-stage'
TARGETS = ('Addictive_VST3', 'Addictive_CLAP', 'Addictive_Standalone')
NOTICES = ('LICENSE', 'THIRD_PARTY_NOTICES.md')


def project_version() -> str:
    """The VERSION in CMakeLists.txt's project() call, which every installer is stamped with."""
    match = re.search(r'project\(Addictive VERSION ([0-9.]+)', (PROJECT_ROOT / 'CMakeLists.txt').read_text(encoding='utf-8'))
    if not match:
        sys.exit('No project(Addictive VERSION x.y.z) in CMakeLists.txt')
    return match.group(1)


def run(command: list) -> None:
    print('>', ' '.join(str(part) for part in command), flush=True)
    subprocess.run([str(part) for part in command], check=True)


def fresh(folder: Path) -> Path:
    """`folder`, emptied, so a package never picks up a file an earlier run left behind."""
    if folder.exists():
        shutil.rmtree(folder)
    folder.mkdir(parents=True)
    return folder


def package_windows(version: str) -> None:
    iscc = shutil.which('iscc') or r'C:\Program Files (x86)\Inno Setup 6\ISCC.exe'
    if not Path(iscc).exists():
        sys.exit('Inno Setup 6 not found: install it with "winget install JRSoftware.InnoSetup"')

    run([iscc, f'/DAppVersion={version}', f'/DArtefacts={ARTEFACTS}', f'/DRepoRoot={PROJECT_ROOT}',
         f'/DOutputDir={OUTPUT_DIR}', PACKAGING_DIR / 'windows' / 'Addictive.iss'])


def package_macos(version: str) -> None:
    stage = fresh(STAGE_DIR)
    packages = fresh(stage / 'packages')
    components = (('vst3', ARTEFACTS / 'VST3' / 'Addictive.vst3', '/Library/Audio/Plug-Ins/VST3'),
                  ('clap', ARTEFACTS / 'CLAP' / 'Addictive.clap', '/Library/Audio/Plug-Ins/CLAP'),
                  ('standalone', ARTEFACTS / 'Standalone' / 'Addictive.app', '/Applications'))

    for name, bundle, location in components:
        root = fresh(stage / name / 'root')
        copy = root / bundle.name
        shutil.copytree(bundle, copy, symlinks=True)

        # Ad-hoc signed, which Apple silicon requires of every binary even when it is not notarized.
        run(['codesign', '--force', '--deep', '--sign', '-', copy])

        # Not relocatable, or the installer would overwrite a same-named bundle wherever else it finds one.
        component_plist = stage / name / 'component.plist'
        run(['pkgbuild', '--analyze', '--root', root, component_plist])
        with open(component_plist, 'rb') as file:
            entries = plistlib.load(file)
        for entry in entries:
            entry['BundleIsRelocatable'] = False
        with open(component_plist, 'wb') as file:
            plistlib.dump(entries, file)

        run(['pkgbuild', '--root', root, '--component-plist', component_plist,
             '--identifier', f'com.Projektor.Addictive.{name}', '--version', version,
             '--install-location', location, packages / f'{name}.pkg'])

    resources = fresh(stage / 'resources')
    shutil.copy(PROJECT_ROOT / 'LICENSE', resources / 'LICENSE.txt')

    distribution = stage / 'distribution.xml'
    template = (PACKAGING_DIR / 'macos' / 'distribution.xml').read_text(encoding='utf-8')
    distribution.write_text(template.replace('@VERSION@', version), encoding='utf-8')

    run(['productbuild', '--distribution', distribution, '--package-path', packages, '--resources', resources,
         OUTPUT_DIR / 'Addictive-macOS.pkg'])


def package_linux(version: str) -> None:
    vst3 = ARTEFACTS / 'VST3' / 'Addictive.vst3'
    clap = ARTEFACTS / 'CLAP' / 'Addictive.clap'
    app = ARTEFACTS / 'Standalone' / 'Addictive'

    tarball_name = 'Addictive-Linux-x86_64'
    tarball = fresh(STAGE_DIR / tarball_name)
    shutil.copytree(vst3, tarball / vst3.name, symlinks=True)
    shutil.copy(clap, tarball)
    shutil.copy(app, tarball)
    shutil.copy(PACKAGING_DIR / 'linux' / 'install.sh', tarball)
    for notice in NOTICES:
        shutil.copy(PROJECT_ROOT / notice, tarball)
    (tarball / 'install.sh').chmod(0o755)
    (tarball / 'Addictive').chmod(0o755)

    with tarfile.open(OUTPUT_DIR / f'{tarball_name}.tar.gz', 'w:gz') as archive:
        archive.add(tarball, arcname=tarball_name)

    deb_name = f'addictive_{version}_amd64'
    deb = fresh(STAGE_DIR / deb_name)
    shutil.copytree(vst3, deb / 'usr' / 'lib' / 'vst3' / vst3.name, symlinks=True)
    (deb / 'usr' / 'lib' / 'clap').mkdir(parents=True)
    shutil.copy(clap, deb / 'usr' / 'lib' / 'clap')
    (deb / 'usr' / 'bin').mkdir(parents=True)
    shutil.copy(app, deb / 'usr' / 'bin' / 'addictive')
    docs = deb / 'usr' / 'share' / 'doc' / 'addictive'
    docs.mkdir(parents=True)
    shutil.copy(PROJECT_ROOT / 'LICENSE', docs / 'copyright')
    shutil.copy(PROJECT_ROOT / 'THIRD_PARTY_NOTICES.md', docs)

    (deb / 'DEBIAN').mkdir()
    control = (PACKAGING_DIR / 'linux' / 'control').read_text(encoding='utf-8')
    (deb / 'DEBIAN' / 'control').write_text(control.replace('@VERSION@', version), encoding='utf-8')

    # dpkg wants 755 folders and executables and 644 everything else, whatever the checkout's umask left.
    for path in deb.rglob('*'):
        path.chmod(0o755 if path.is_dir() else 0o644)
    (deb / 'usr' / 'bin' / 'addictive').chmod(0o755)

    run(['dpkg-deb', '--root-owner-group', '--build', deb, OUTPUT_DIR / 'Addictive-Linux-amd64.deb'])


def main():
    version = project_version()

    # Universal, and without the precompiled header, which only ever sped up local rebuilds.
    if sys.platform == 'darwin':
        configure(RELEASE_BUILD_DIR, ('-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64', '-DCMAKE_DISABLE_PRECOMPILE_HEADERS=ON'))

    for target in TARGETS:
        print(f'Building {target} (Release)...', flush=True)
        build(RELEASE_BUILD_DIR, target, 'Release')

    OUTPUT_DIR.mkdir(parents=True, exist_ok=True)

    if sys.platform == 'win32':
        package_windows(version)
    elif sys.platform == 'darwin':
        package_macos(version)
    elif sys.platform.startswith('linux'):
        package_linux(version)
    else:
        sys.exit(f'No installer for {sys.platform}')

    print(f'\nDone: {OUTPUT_DIR}')


if __name__ == '__main__':
    main()
