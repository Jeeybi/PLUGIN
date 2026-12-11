; ==================================================================
;  RIFT - Instalador de Windows (NSIS)
;  Compilar:  makensis /DPAYLOAD=<carpeta que contiene RIFT.vst3> RIFT.nsi
; ==================================================================
Unicode true
SetCompressor /SOLID lzma
RequestExecutionLevel admin

!define APP_NAME   "RIFT"
!define APP_VER    "1.1.0"
!define APP_PUB    "Jeeybi"
!define UNINST_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\RIFT"

!ifndef PAYLOAD
  !define PAYLOAD "payload"
!endif

Name "${APP_NAME} ${APP_VER}"
OutFile "RIFT-Setup-${APP_VER}.exe"
InstallDir "$COMMONFILES64\VST3"
ShowInstDetails show
BrandingText "${APP_NAME} ${APP_VER}"

!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "nsDialogs.nsh"
!include "x64.nsh"

!define MUI_ABORTWARNING
!define MUI_LANGDLL_ALLLANGUAGES

Var ChosenLang
Var RadioEn
Var RadioEs

; ---------------- Paginas ----------------
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "$(LICENSE_FILE)"
!define MUI_DIRECTORYPAGE_TEXT_TOP "$(DIR_TOP)"
!define MUI_DIRECTORYPAGE_TEXT_DESTINATION "$(DIR_DEST)"
!insertmacro MUI_PAGE_DIRECTORY
Page custom LangPageCreate LangPageLeave
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_TITLE "$(FIN_TITLE)"
!define MUI_FINISHPAGE_TEXT "$(FIN_TEXT)"
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "Spanish"

; ---------------- Textos ----------------
LicenseLangString LICENSE_FILE ${LANG_ENGLISH} "LICENSE-en.txt"
LicenseLangString LICENSE_FILE ${LANG_SPANISH} "LICENSE-es.txt"

LangString DIR_TOP ${LANG_ENGLISH} "RIFT will be installed in the folder below (it creates a RIFT.vst3 folder inside it). Keep the default folder so your DAW finds it automatically. If you choose another folder, add it to your DAW's plugin search paths."
LangString DIR_TOP ${LANG_SPANISH} "RIFT se instalará en la carpeta de abajo (dentro se crea la carpeta RIFT.vst3). Deja la carpeta por defecto para que tu DAW lo encuentre solo. Si eliges otra carpeta, añádela a las rutas de plugins de tu DAW."
LangString DIR_DEST ${LANG_ENGLISH} "VST3 plugins folder"
LangString DIR_DEST ${LANG_SPANISH} "Carpeta de plugins VST3"

LangString LANG_TITLE ${LANG_ENGLISH} "Plugin language"
LangString LANG_TITLE ${LANG_SPANISH} "Idioma del plugin"
LangString LANG_SUB ${LANG_ENGLISH} "Choose the language RIFT will use by default."
LangString LANG_SUB ${LANG_SPANISH} "Elige el idioma que usará RIFT por defecto."
LangString LANG_TEXT ${LANG_ENGLISH} "You can change it at any time from the language selector inside the plugin."
LangString LANG_TEXT ${LANG_SPANISH} "Puedes cambiarlo cuando quieras desde el selector de idioma dentro del plugin."

LangString FIN_TITLE ${LANG_ENGLISH} "Installation complete"
LangString FIN_TITLE ${LANG_SPANISH} "Instalación completada"
LangString FIN_TEXT ${LANG_ENGLISH} "RIFT was installed. Open your DAW and rescan your plugins if it does not appear (in FL Studio: Options > Manage plugins > Find installed plugins)."
LangString FIN_TEXT ${LANG_SPANISH} "RIFT se instaló correctamente. Abre tu DAW y vuelve a buscar plugins si no aparece (en FL Studio: Options > Manage plugins > Find installed plugins)."

LangString NEED64 ${LANG_ENGLISH} "RIFT needs 64-bit Windows."
LangString NEED64 ${LANG_SPANISH} "RIFT necesita Windows de 64 bits."
LangString SEC_MAIN ${LANG_ENGLISH} "RIFT VST3 plugin"
LangString SEC_MAIN ${LANG_SPANISH} "Plugin RIFT VST3"

; ---------------- Pagina de idioma del plugin ----------------
Function LangPageCreate
    !insertmacro MUI_HEADER_TEXT "$(LANG_TITLE)" "$(LANG_SUB)"
    nsDialogs::Create 1018
    Pop $0
    ${If} $0 == error
        Abort
    ${EndIf}

    ${NSD_CreateLabel} 0 0 100% 24u "$(LANG_TEXT)"
    Pop $0

    ${NSD_CreateRadioButton} 12u 34u 90% 12u "English"
    Pop $RadioEn
    ${NSD_AddStyle} $RadioEn ${WS_GROUP}

    ${NSD_CreateRadioButton} 12u 54u 90% 12u "Español"
    Pop $RadioEs

    ${If} $LANGUAGE == ${LANG_SPANISH}
        ${NSD_Check} $RadioEs
    ${Else}
        ${NSD_Check} $RadioEn
    ${EndIf}

    nsDialogs::Show
FunctionEnd

Function LangPageLeave
    ${NSD_GetState} $RadioEs $0
    ${If} $0 == ${BST_CHECKED}
        StrCpy $ChosenLang "es"
    ${Else}
        StrCpy $ChosenLang "en"
    ${EndIf}
FunctionEnd

; ---------------- Inicio ----------------
Function .onInit
    ${IfNot} ${RunningX64}
        MessageBox MB_ICONSTOP "RIFT needs 64-bit Windows. / RIFT necesita Windows de 64 bits."
        Abort
    ${EndIf}
    SetRegView 64
    StrCpy $ChosenLang "en"
    !insertmacro MUI_LANGDLL_DISPLAY
FunctionEnd

; ---------------- Instalacion ----------------
Section "$(SEC_MAIN)" SecMain
    SectionIn RO
    SetRegView 64

    ; Plugin: <carpeta elegida>\RIFT.vst3
    SetOutPath "$INSTDIR\RIFT.vst3"
    File /r "${PAYLOAD}\RIFT.vst3\*.*"

    ; Idioma por defecto del plugin (lo lee el plugin al abrirse)
    SetShellVarContext current
    CreateDirectory "$APPDATA\RIFT"
    Delete "$APPDATA\RIFT\RIFT.settings"
    FileOpen $0 "$APPDATA\RIFT\RIFT.settings" w
    FileWrite $0 '<?xml version="1.0" encoding="UTF-8"?>$\r$\n$\r$\n<PROPERTIES>$\r$\n  <VALUE name="language" val="$ChosenLang"/>$\r$\n</PROPERTIES>$\r$\n'
    FileClose $0

    ; Desinstalador + entrada en "Aplicaciones instaladas"
    SetOutPath "$PROGRAMFILES64\RIFT"
    WriteUninstaller "$PROGRAMFILES64\RIFT\Uninstall.exe"
    WriteRegStr HKLM "Software\RIFT" "PluginDir" "$INSTDIR"

    WriteRegStr   HKLM "${UNINST_KEY}" "DisplayName" "${APP_NAME}"
    WriteRegStr   HKLM "${UNINST_KEY}" "DisplayVersion" "${APP_VER}"
    WriteRegStr   HKLM "${UNINST_KEY}" "Publisher" "${APP_PUB}"
    WriteRegStr   HKLM "${UNINST_KEY}" "UninstallString" '"$PROGRAMFILES64\RIFT\Uninstall.exe"'
    WriteRegStr   HKLM "${UNINST_KEY}" "InstallLocation" "$INSTDIR\RIFT.vst3"
    WriteRegDWORD HKLM "${UNINST_KEY}" "NoModify" 1
    WriteRegDWORD HKLM "${UNINST_KEY}" "NoRepair" 1
SectionEnd

; ---------------- Desinstalacion ----------------
Function un.onInit
    !insertmacro MUI_UNGETLANGUAGE
FunctionEnd

Section "Uninstall"
    SetRegView 64
    ReadRegStr $0 HKLM "Software\RIFT" "PluginDir"
    ${If} $0 != ""
        RMDir /r "$0\RIFT.vst3"
    ${EndIf}

    Delete "$PROGRAMFILES64\RIFT\Uninstall.exe"
    RMDir "$PROGRAMFILES64\RIFT"

    DeleteRegKey HKLM "Software\RIFT"
    DeleteRegKey HKLM "${UNINST_KEY}"
SectionEnd
