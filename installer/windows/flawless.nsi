; Flawless installer for Windows (64-bit), built with NSIS (also on Linux).
;   makensis -DVERSION=0.1.0 -DDIST=<folder with VST3\> -DOUTFILE=<file> flawless.nsi
Unicode true
ManifestDPIAware true
!include "MUI2.nsh"
!include "x64.nsh"
!include "LogicLib.nsh"
!define COMPANY "Fybel Audio"
!define KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\Flawless"
Name "Flawless ${VERSION}"
OutFile "${OUTFILE}"
InstallDir "$PROGRAMFILES64\${COMPANY}\Flawless"
RequestExecutionLevel admin
SetCompressor /SOLID lzma
BrandingText "Flawless ${VERSION}"
VIProductVersion "${VERSION}.0"
VIAddVersionKey /LANG=1033 "ProductName" "Flawless"
VIAddVersionKey /LANG=1033 "CompanyName" "${COMPANY}"
VIAddVersionKey /LANG=1033 "FileDescription" "Flawless Installer"
VIAddVersionKey /LANG=1033 "FileVersion" "${VERSION}"
VIAddVersionKey /LANG=1033 "LegalCopyright" "AGPL-3.0"
!define MUI_ICON "flawless.ico"
!define MUI_UNICON "flawless.ico"
!define MUI_WELCOMEFINISHPAGE_BITMAP "welcome.bmp"
!define MUI_UNWELCOMEFINISHPAGE_BITMAP "welcome.bmp"
!define MUI_HEADERIMAGE
!define MUI_HEADERIMAGE_RIGHT
!define MUI_HEADERIMAGE_BITMAP "header.bmp"
!define MUI_ABORTWARNING
!define MUI_WELCOMEPAGE_TITLE "$(WTitle)"
!define MUI_WELCOMEPAGE_TEXT "$(WText)"
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_TITLE "$(FTitle)"
!define MUI_FINISHPAGE_TEXT "$(FText)"
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "German"
!insertmacro MUI_LANGUAGE "English"
LangString WTitle ${LANG_GERMAN} "Flawless ${VERSION} installieren"
LangString WTitle ${LANG_ENGLISH} "Install Flawless ${VERSION}"
LangString WText ${LANG_GERMAN} "Dieser Assistent installiert das Instrument Flawless als VST3 in den Standardordner, den jede DAW automatisch durchsucht.$\r$\n$\r$\nSchließe deine DAW vor der Installation."
LangString WText ${LANG_ENGLISH} "This wizard installs the instrument Flawless as a VST3 into the standard folder that every DAW scans.$\r$\n$\r$\nPlease close your DAW first."
LangString FTitle ${LANG_GERMAN} "Flawless ist installiert"
LangString FTitle ${LANG_ENGLISH} "Flawless is installed"
LangString FText ${LANG_GERMAN} "Das Plug-in liegt in$\r$\nC:\Program Files\Common Files\VST3$\r$\n$\r$\nFL Studio: Options > Manage plugins > Find installed plugins. Flawless steht dann bei den Generatoren. Zieh einen Loop oder Sound hinein und klicke auf Build."
LangString FText ${LANG_ENGLISH} "The plug-in is in$\r$\nC:\Program Files\Common Files\VST3$\r$\n$\r$\nFL Studio: Options > Manage plugins > Find installed plugins. Flawless is then listed with the generators. Drop a loop or a sound into it and click Build."
LangString SVst ${LANG_GERMAN} "VST3-Plug-in"
LangString SVst ${LANG_ENGLISH} "VST3 plug-in"
LangString Need64 ${LANG_GERMAN} "Flawless benötigt ein 64-Bit-Windows."
LangString Need64 ${LANG_ENGLISH} "Flawless needs 64-bit Windows."
Function .onInit
  ${IfNot} ${RunningX64}
    MessageBox MB_ICONSTOP "$(Need64)"
    Abort
  ${EndIf}
  SetRegView 64
  ${If} $LANGUAGE != ${LANG_GERMAN}
    StrCpy $LANGUAGE ${LANG_ENGLISH}
  ${EndIf}
FunctionEnd
Function un.onInit
  SetRegView 64
FunctionEnd
Section "!$(SVst)" S1
  SectionIn RO
  RMDir /r "$COMMONFILES64\VST3\Flawless.vst3"
  SetOutPath "$COMMONFILES64\VST3"
  File /r "${DIST}\VST3\Flawless.vst3"
  SetFileAttributes "$COMMONFILES64\VST3\Flawless.vst3\desktop.ini" SYSTEM
  SetFileAttributes "$COMMONFILES64\VST3\Flawless.vst3" SYSTEM
  SetOutPath "$INSTDIR"
  File "flawless.ico"
  WriteUninstaller "$INSTDIR\Uninstall Flawless.exe"
  WriteRegStr HKLM "${KEY}" "DisplayName" "Flawless ${VERSION}"
  WriteRegStr HKLM "${KEY}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKLM "${KEY}" "Publisher" "${COMPANY}"
  WriteRegStr HKLM "${KEY}" "DisplayIcon" "$INSTDIR\flawless.ico"
  WriteRegStr HKLM "${KEY}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKLM "${KEY}" "UninstallString" '"$INSTDIR\Uninstall Flawless.exe"'
  WriteRegDWORD HKLM "${KEY}" "NoModify" 1
  WriteRegDWORD HKLM "${KEY}" "NoRepair" 1
SectionEnd
Section "Uninstall"
  RMDir /r "$COMMONFILES64\VST3\Flawless.vst3"
  Delete "$INSTDIR\flawless.ico"
  Delete "$INSTDIR\Uninstall Flawless.exe"
  RMDir "$INSTDIR"
  RMDir "$PROGRAMFILES64\${COMPANY}"
  DeleteRegKey HKLM "${KEY}"
SectionEnd
