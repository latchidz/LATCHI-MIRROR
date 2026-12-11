; LATCHI Mirror Original 1.1.0 — per-user Windows x64 installer, Apache-2.0.
; Only application-owned files/shortcuts/registry key; no drivers/firewall/ADB
; service/phone security changes. User diagnostics/preferences survive uninstall.
Unicode true
!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "x64.nsh"
!include "WinVer.nsh"
!include "FileFunc.nsh"
!ifndef STAGE
 !error "Pass /DSTAGE=absolute-payload-folder"
!endif
!ifndef OUTPUT
 !error "Pass /DOUTPUT=absolute-Setup.exe"
!endif
Name "LATCHI Mirror Original 1.1.0"
OutFile "${OUTPUT}"
InstallDir "$LOCALAPPDATA\Programs\LATCHI Mirror Original"
InstallDirRegKey HKCU "Software\LATCHI\MirrorOriginal" "InstallDir"
RequestExecutionLevel user
SetCompressor /SOLID lzma
SetCompressorDictSize 32
BrandingText "LATCHI Mirror Original · scrcpy-based · Apache-2.0"
VIProductVersion "1.1.0.0"
VIAddVersionKey /LANG=1033 "ProductName" "LATCHI Mirror Original"
VIAddVersionKey /LANG=1033 "FileDescription" "LATCHI Mirror Original Windows x64 Setup"
VIAddVersionKey /LANG=1033 "FileVersion" "1.1.0"
VIAddVersionKey /LANG=1033 "LegalCopyright" "LATCHI and respective open-source authors"
!define MUI_ICON "../launcher/assets/gamer-stream-original.ico"
!define MUI_UNICON "../launcher/assets/gamer-stream-original.ico"
!define MUI_ABORTWARNING
!define MUI_WELCOMEPAGE_TITLE "LATCHI Mirror Original 1.1.0"
!define MUI_WELCOMEPAGE_TEXT "Miroir Android vers Windows x64, manette UHID et repli Wi-Fi sécurisé préautorisé.$\r$\n$\r$\nLes bibliothèques nécessaires sont incluses. Aucun pilote OEM, aucune règle pare-feu, aucun paramètre de sécurité Android ne sera modifié.$\r$\n$\r$\nLe programme n'est pas signé numériquement. Aucune certification GameHub, HDMI ou performance matérielle n'est revendiquée."
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "../LICENSE"
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_RUN "$INSTDIR\LATCHI Mirror.exe"
!define MUI_FINISHPAGE_RUN_TEXT "Ouvrir LATCHI Mirror Original"
!define MUI_FINISHPAGE_SHOWREADME "$INSTDIR\START-HERE.html"
!define MUI_FINISHPAGE_SHOWREADME_TEXT "Lire le guide (arabe / français)"
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "French"
!insertmacro MUI_LANGUAGE "English"
Function .onInit
 ${IfNot} ${IsNativeAMD64}
  MessageBox MB_ICONSTOP "Cette édition nécessite Windows Intel/AMD x64 (pas Windows 32 bits ni ARM)."
  Abort
 ${EndIf}
 ${IfNot} ${AtLeastWin10}
  MessageBox MB_ICONSTOP "Windows 10 ou 11 x64 est nécessaire."
  Abort
 ${EndIf}
 SetShellVarContext current
FunctionEnd
Section "LATCHI Mirror Original" SEC_APP
 SetOutPath "$INSTDIR"
 SetOverwrite on
 ClearErrors
 File /r "${STAGE}/*"
 IfErrors 0 +3
  MessageBox MB_ICONSTOP "Installation incomplète. Fermez LATCHI Mirror puis réessayez. Aucun ancien fichier utilisateur n'a été supprimé."
  Abort
 WriteUninstaller "$INSTDIR\Uninstall.exe"
 WriteRegStr HKCU "Software\LATCHI\MirrorOriginal" "InstallDir" "$INSTDIR"
 WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\LATCHIMirrorOriginal" "DisplayName" "LATCHI Mirror Original"
 WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\LATCHIMirrorOriginal" "DisplayVersion" "1.1.0"
 WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\LATCHIMirrorOriginal" "Publisher" "LATCHI"
 WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\LATCHIMirrorOriginal" "InstallLocation" "$INSTDIR"
 WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\LATCHIMirrorOriginal" "DisplayIcon" "$INSTDIR\LATCHI Mirror.exe"
 WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\LATCHIMirrorOriginal" "UninstallString" '$\"$INSTDIR\Uninstall.exe$\"'
 WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\LATCHIMirrorOriginal" "QuietUninstallString" '$\"$INSTDIR\Uninstall.exe$\" /S'
 WriteRegDWORD HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\LATCHIMirrorOriginal" "NoModify" 1
 WriteRegDWORD HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\LATCHIMirrorOriginal" "NoRepair" 1
 ${GetSize} "$INSTDIR" "/S=0K" $0 $1 $2
 WriteRegDWORD HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\LATCHIMirrorOriginal" "EstimatedSize" $0
 CreateDirectory "$SMPROGRAMS\LATCHI Mirror Original"
 CreateShortcut "$SMPROGRAMS\LATCHI Mirror Original\LATCHI Mirror.lnk" "$INSTDIR\LATCHI Mirror.exe" "" "$INSTDIR\LATCHI Mirror.exe" 0
 CreateShortcut "$SMPROGRAMS\LATCHI Mirror Original\Guide.lnk" "$INSTDIR\START-HERE.html"
 CreateShortcut "$SMPROGRAMS\LATCHI Mirror Original\Uninstall.lnk" "$INSTDIR\Uninstall.exe"
 CreateShortcut "$DESKTOP\LATCHI Mirror Original.lnk" "$INSTDIR\LATCHI Mirror.exe" "" "$INSTDIR\LATCHI Mirror.exe" 0
SectionEnd
Section "Uninstall"
 SetShellVarContext current
 ; Generated explicit file list — NEVER recursively erase InstallDir, user
 ; LocalAppData, phone content, shared ADB state or unknown files.
 !include "${REMOVE_LIST}"
 Delete "$INSTDIR\Uninstall.exe"
 RMDir "$INSTDIR"
 Delete "$DESKTOP\LATCHI Mirror Original.lnk"
 Delete "$SMPROGRAMS\LATCHI Mirror Original\LATCHI Mirror.lnk"
 Delete "$SMPROGRAMS\LATCHI Mirror Original\Guide.lnk"
 Delete "$SMPROGRAMS\LATCHI Mirror Original\Uninstall.lnk"
 RMDir "$SMPROGRAMS\LATCHI Mirror Original"
 DeleteRegKey HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\LATCHIMirrorOriginal"
 DeleteRegKey HKCU "Software\LATCHI\MirrorOriginal"
SectionEnd
