[Setup]
AppName=OhRightChords
AppVersion=1.0.0
AppPublisher=ohrightclass
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
DisableProgramGroupPage=yes
OutputBaseFilename=OhRightChords-Instalador-Windows
ArchitecturesInstallIn64BitMode=x64compatible
Uninstallable=yes
UninstallFilesDir={commonappdata}\OhRight\OhRightChords

[Files]
Source: "..\build\OhRightChords_artefacts\Release\VST3\OhRightChords.vst3\*"; DestDir: "{commoncf64}\VST3\OhRightChords.vst3"; Flags: recursesubdirs ignoreversion
