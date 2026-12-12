; Silkroute Windows installer (NSIS 3.x)
; Dibangun oleh packaging/windows/build_installer.sh dengan define:
;   STAGE      = folder hasil install (berisi silkroute_gui.exe + assets)
;   OUTFILE    = path .exe installer yang dihasilkan
;   APPVERSION = versi aplikasi, mis. 0.5.0
;   ICON       = path assets/icon.ico

Unicode true
SetCompressor /SOLID lzma

!ifndef STAGE
  !error "STAGE belum didefinisikan"
!endif
!ifndef OUTFILE
  !error "OUTFILE belum didefinisikan"
!endif
!ifndef APPVERSION
  !define APPVERSION "0.5.0"
!endif
!ifndef ICON
  !define ICON "${STAGE}\icon.ico"
!endif

!define APPNAME "Silkroute"
!define APPEXE "silkroute_gui.exe"
!define APPREG "Software\Silkroute"
!define UNINSTREG "Software\Microsoft\Windows\CurrentVersion\Uninstall\Silkroute"

Name "${APPNAME}"
BrandingText "${APPNAME} ${APPVERSION}"
OutFile "${OUTFILE}"
InstallDir "$PROGRAMFILES64\${APPNAME}"
InstallDirRegKey HKLM "${APPREG}" "Install_Dir"
RequestExecutionLevel admin
ShowInstDetails show
ShowUninstDetails show

VIProductVersion "${APPVERSION}.0"
VIAddVersionKey "ProductName" "${APPNAME}"
VIAddVersionKey "CompanyName" "Silkroute"
VIAddVersionKey "FileDescription" "${APPNAME} installer"
VIAddVersionKey "FileVersion" "${APPVERSION}"
VIAddVersionKey "ProductVersion" "${APPVERSION}"
VIAddVersionKey "LegalCopyright" "Silkroute"

!include "MUI2.nsh"

!define MUI_ICON "${ICON}"
!define MUI_UNICON "${ICON}"
!define MUI_ABORTWARNING
!define MUI_FINISHPAGE_RUN "$INSTDIR\${APPEXE}"
!define MUI_FINISHPAGE_RUN_TEXT "Jalankan ${APPNAME}"

!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

!insertmacro MUI_LANGUAGE "Indonesian"
!insertmacro MUI_LANGUAGE "English"

Section "Aplikasi ${APPNAME}" SecMain
  SectionIn RO
  SetShellVarContext all
  SetOutPath "$INSTDIR"
  File /r "${STAGE}\*.*"

  WriteUninstaller "$INSTDIR\Uninstall.exe"
  WriteRegStr HKLM "${APPREG}" "Install_Dir" "$INSTDIR"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\App Paths\${APPEXE}" "" "$INSTDIR\${APPEXE}"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\App Paths\${APPEXE}" "Path" "$INSTDIR"

  WriteRegStr HKLM "${UNINSTREG}" "DisplayName" "${APPNAME} - PCB CAD + auto-router"
  WriteRegStr HKLM "${UNINSTREG}" "DisplayVersion" "${APPVERSION}"
  WriteRegStr HKLM "${UNINSTREG}" "Publisher" "Silkroute"
  WriteRegStr HKLM "${UNINSTREG}" "DisplayIcon" "$INSTDIR\${APPEXE}"
  WriteRegStr HKLM "${UNINSTREG}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKLM "${UNINSTREG}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  WriteRegStr HKLM "${UNINSTREG}" "QuietUninstallString" '"$INSTDIR\Uninstall.exe" /S'
  WriteRegDWORD HKLM "${UNINSTREG}" "NoModify" 1
  WriteRegDWORD HKLM "${UNINSTREG}" "NoRepair" 1
SectionEnd

Section "Pintasan Start Menu" SecStartMenu
  SetShellVarContext all
  CreateDirectory "$SMPROGRAMS\${APPNAME}"
  CreateShortcut "$SMPROGRAMS\${APPNAME}\${APPNAME}.lnk" "$INSTDIR\${APPEXE}"
  CreateShortcut "$SMPROGRAMS\${APPNAME}\Uninstall ${APPNAME}.lnk" "$INSTDIR\Uninstall.exe"
SectionEnd

Section /o "Pintasan Desktop" SecDesktop
  SetShellVarContext all
  CreateShortcut "$DESKTOP\${APPNAME}.lnk" "$INSTDIR\${APPEXE}"
SectionEnd

LangString DESC_SecMain      ${LANG_INDONESIAN} "Aplikasi, aset font, dan dokumentasi."
LangString DESC_SecMain      ${LANG_ENGLISH}    "Application, font assets, and documentation."
LangString DESC_SecStartMenu ${LANG_INDONESIAN} "Tambahkan ${APPNAME} ke Start Menu."
LangString DESC_SecStartMenu ${LANG_ENGLISH}    "Add ${APPNAME} to the Start Menu."
LangString DESC_SecDesktop   ${LANG_INDONESIAN} "Tambahkan pintasan ${APPNAME} di Desktop."
LangString DESC_SecDesktop   ${LANG_ENGLISH}    "Add a ${APPNAME} shortcut to the Desktop."

!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
  !insertmacro MUI_DESCRIPTION_TEXT ${SecMain}      $(DESC_SecMain)
  !insertmacro MUI_DESCRIPTION_TEXT ${SecStartMenu} $(DESC_SecStartMenu)
  !insertmacro MUI_DESCRIPTION_TEXT ${SecDesktop}   $(DESC_SecDesktop)
!insertmacro MUI_FUNCTION_DESCRIPTION_END

Section "Uninstall"
  SetShellVarContext all

  Delete "$DESKTOP\${APPNAME}.lnk"
  Delete "$SMPROGRAMS\${APPNAME}\${APPNAME}.lnk"
  Delete "$SMPROGRAMS\${APPNAME}\Uninstall ${APPNAME}.lnk"
  RMDir "$SMPROGRAMS\${APPNAME}"

  Delete "$INSTDIR\silkroute_gui.exe"
  Delete "$INSTDIR\icon.ico"
  Delete "$INSTDIR\README.md"
  Delete "$INSTDIR\LICENSE"
  Delete "$INSTDIR\imgui.ini"
  RMDir /r "$INSTDIR\assets"
  RMDir /r "$INSTDIR\docs"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"

  DeleteRegKey HKLM "${UNINSTREG}"
  DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\App Paths\${APPEXE}"
  DeleteRegKey HKLM "${APPREG}"
  DeleteRegKey HKCU "${APPREG}"
SectionEnd
