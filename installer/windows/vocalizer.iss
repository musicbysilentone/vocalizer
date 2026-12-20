; VOCALIZER installer for Windows (Inno Setup 6)
; iscc /DVERSION=1.6.0 /DSRC=path\to\VOCALIZER.vst3 /DDOCS=path\to\docs /DOUT=dist installer\windows\vocalizer.iss

#ifndef VERSION
  #define VERSION "0.0.0"
#endif

[Setup]
AppId={{6B1E7C2A-4F3D-4E8B-9C51-5A7D2E0F8B13}
AppName=VOCALIZER
AppVersion={#VERSION}
AppVerName=VOCALIZER {#VERSION}
AppPublisher=silenTone
AppPublisherURL=https://github.com/musicbysilentone/vocalizer
AppSupportURL=https://github.com/musicbysilentone/vocalizer/issues
AppUpdatesURL=https://github.com/musicbysilentone/vocalizer/releases
DefaultDirName={autopf}\silenTone\VOCALIZER
DisableDirPage=yes
DisableProgramGroupPage=yes
PrivilegesRequired=admin
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir={#OUT}
OutputBaseFilename=VOCALIZER-{#VERSION}-Windows-Setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
UninstallDisplayName=VOCALIZER {#VERSION} (VST3)
CloseApplications=yes
VersionInfoVersion={#VERSION}
VersionInfoCompany=silenTone
VersionInfoDescription=VOCALIZER VST3 installer

[Languages]
Name: "en"; MessagesFile: "compiler:Default.isl"
Name: "cs"; MessagesFile: "compiler:Languages\Czech.isl"

[Messages]
en.WelcomeLabel2=This will install VOCALIZER {#VERSION} (VST3) into the standard VST3 folder:%n%nC:\Program Files\Common Files\VST3%n%nPlease close your DAW before you continue.
cs.WelcomeLabel2=Nainstaluje se VOCALIZER {#VERSION} (VST3) do standardní složky VST3:%n%nC:\Program Files\Common Files\VST3%n%nNež budete pokračovat, zavřete DAW.
en.FinishedLabel=VOCALIZER is installed. Open your DAW and rescan plugins - it is under the vendor silenTone. New versions: click UPDATE in the plugin's header.
cs.FinishedLabel=VOCALIZER je nainstalovaný. Otevřete DAW a znovu prohledejte pluginy - najdete ho u výrobce silenTone. Nové verze: tlačítko UPDATE v hlavičce pluginu.

[InstallDelete]
; a clean copy every time (no leftovers from older versions)
Type: filesandordirs; Name: "{commoncf64}\VST3\VOCALIZER.vst3"

[Files]
Source: "{#SRC}\*"; DestDir: "{commoncf64}\VST3\VOCALIZER.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#DOCS}\MANUAL_CS.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#DOCS}\MANUAL_EN.md"; DestDir: "{app}"; Flags: ignoreversion

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\VOCALIZER.vst3"

[Run]
Filename: "https://github.com/musicbysilentone/vocalizer/blob/main/docs/MANUAL_CS.md"; Description: "Otevřít příručku"; Flags: postinstall shellexec skipifsilent unchecked; Languages: cs
Filename: "https://github.com/musicbysilentone/vocalizer/blob/main/docs/MANUAL_EN.md"; Description: "Open the manual"; Flags: postinstall shellexec skipifsilent unchecked; Languages: en
