; The Windows installer, compiled by scripts/build_installer.py, which passes AppVersion, Artefacts
; (the Release artefact folder), RepoRoot and OutputDir with /D.

#ifndef AppVersion
  #error Compile through scripts/build_installer.py, which defines AppVersion, Artefacts, RepoRoot and OutputDir.
#endif

[Setup]
; The AppId is the installer's permanent identity, so upgrades and the uninstaller find earlier installs; it never changes.
AppId={{C7B049C5-29B6-4389-9F89-17CFB51F5367}
AppName=Addictive
AppVersion={#AppVersion}
AppPublisher=Projektor
AppPublisherURL=https://github.com/projektor-music/Addictive
DefaultDirName={autopf}\Addictive
DefaultGroupName=Addictive
DisableProgramGroupPage=yes
LicenseFile={#RepoRoot}\LICENSE
OutputDir={#OutputDir}
OutputBaseFilename=Addictive-{#AppVersion}-Windows-x64
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
UninstallDisplayName=Addictive {#AppVersion}

[Types]
Name: "full"; Description: "Everything"
Name: "custom"; Description: "Choose formats"; Flags: iscustom

[Components]
Name: "vst3"; Description: "VST3 plugin"; Types: full custom
Name: "clap"; Description: "CLAP plugin"; Types: full custom
Name: "standalone"; Description: "Standalone app"; Types: full custom

[Files]
Source: "{#Artefacts}\VST3\Addictive.vst3\*"; DestDir: "{commoncf64}\VST3\Addictive.vst3"; Components: vst3; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#Artefacts}\CLAP\Addictive.clap"; DestDir: "{commoncf64}\CLAP"; Components: clap; Flags: ignoreversion
Source: "{#Artefacts}\Standalone\Addictive.exe"; DestDir: "{app}"; Components: standalone; Flags: ignoreversion
Source: "{#RepoRoot}\LICENSE"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#RepoRoot}\THIRD_PARTY_NOTICES.md"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{group}\Addictive"; Filename: "{app}\Addictive.exe"; Components: standalone
Name: "{group}\Uninstall Addictive"; Filename: "{uninstallexe}"
