; Instalador de Formats. Lo arma GitHub solo; ver .github/workflows
Unicode true
Target amd64-unicode
SetCompressor /SOLID lzma

!ifndef VERSION
  !define VERSION "1.0.0"
!endif
!ifndef ORIGEN
  !define ORIGEN "..\descarga"
!endif

!define NOMBRE  "Formats"
!define EMPRESA "Nostalgic Plugins"
!define BUNDLE  "Formats.vst3"
!define CLAVE   "Software\Microsoft\Windows\CurrentVersion\Uninstall\NostalgicFormats"

!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "WinVer.nsh"

Name "${NOMBRE}"
OutFile "Formats-Instalador.exe"

InstallDir "$PROGRAMFILES64\${EMPRESA}\${NOMBRE}"
RequestExecutionLevel admin
ManifestDPIAware true
ShowInstDetails nevershow
ShowUninstDetails nevershow
BrandingText "${EMPRESA}"

VIProductVersion "${VERSION}.0"
VIAddVersionKey "ProductName" "${NOMBRE}"
VIAddVersionKey "CompanyName" "${EMPRESA}"
VIAddVersionKey "FileDescription" "Instalador de ${NOMBRE}"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "ProductVersion" "${VERSION}"
VIAddVersionKey "LegalCopyright" "${EMPRESA}"

!define MUI_ICON "icono.ico"
!define MUI_UNICON "icono.ico"
!define MUI_WELCOMEFINISHPAGE_BITMAP "lateral.bmp"
!define MUI_UNWELCOMEFINISHPAGE_BITMAP "lateral.bmp"
!define MUI_HEADERIMAGE
!define MUI_HEADERIMAGE_RIGHT
!define MUI_HEADERIMAGE_BITMAP "cabecera.bmp"
!define MUI_HEADERIMAGE_UNBITMAP "cabecera.bmp"
!define MUI_ABORTWARNING

!define MUI_WELCOMEPAGE_TITLE "${NOMBRE}"
!define MUI_WELCOMEPAGE_TEXT "$(BIENVENIDA)"
!define MUI_PAGE_CUSTOMFUNCTION_SHOW TextoBoton
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_TITLE "$(LISTO)"
!define MUI_FINISHPAGE_TEXT "$(FINAL)"
!define MUI_FINISHPAGE_SHOWREADME "$INSTDIR\LEEME.txt"
!define MUI_FINISHPAGE_SHOWREADME_TEXT "$(VERGUIA)"
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

!insertmacro MUI_LANGUAGE "Spanish"
!insertmacro MUI_LANGUAGE "English"

LangString BIENVENIDA ${LANG_SPANISH} "El sonido del CD, el casete, el reel to reel y el vinilo, en un solo plugin.$\r$\n$\r$\nCierra Reaper o el programa de audio que uses y presiona Instalar.$\r$\n$\r$\nEl plugin se instala en la carpeta VST3 de Windows."
LangString BIENVENIDA ${LANG_ENGLISH} "The sound of CD, cassette, reel to reel and vinyl in a single plugin.$\r$\n$\r$\nClose Reaper or your audio software, then press Install.$\r$\n$\r$\nThe plugin is installed into the standard Windows VST3 folder."
LangString LISTO ${LANG_SPANISH} "¡${NOMBRE} ya está instalado!"
LangString LISTO ${LANG_ENGLISH} "${NOMBRE} is installed!"
LangString FINAL ${LANG_SPANISH} "Abre tu programa de audio y busca ${NOMBRE} en la lista de efectos.$\r$\n$\r$\nSi en Reaper no aparece: Options > Preferences > Plug-ins > VST > Re-scan."
LangString FINAL ${LANG_ENGLISH} "Open your audio software and look for ${NOMBRE} in the effects list.$\r$\n$\r$\nIf Reaper does not show it: Options > Preferences > Plug-ins > VST > Re-scan."
LangString VERGUIA ${LANG_SPANISH} "Ver la guía de uso"
LangString VERGUIA ${LANG_ENGLISH} "Show the user guide (Spanish)"
LangString ENUSO ${LANG_SPANISH} "${NOMBRE} está abierto en otro programa.$\r$\n$\r$\nCierra Reaper o tu programa de audio y presiona Reintentar."
LangString ENUSO ${LANG_ENGLISH} "${NOMBRE} is open in another program.$\r$\n$\r$\nClose Reaper or your audio software and press Retry."
LangString VIEJO ${LANG_SPANISH} "${NOMBRE} necesita Windows 10 u 11 de 64 bits."
LangString VIEJO ${LANG_ENGLISH} "${NOMBRE} requires 64-bit Windows 10 or 11."

; Sin el plugin compilado no se arma el instalador
!if /FileExists "${ORIGEN}\${BUNDLE}\Contents\x86_64-win\${BUNDLE}"
!else
  !error "Falta ${BUNDLE}"
!endif

; Quita la versión anterior. Si un programa la está usando, avisa en vez de dejarla a medias
!macro QuitarPlugin PAQUETE
  ${Do}
    ${IfNot} ${FileExists} "$COMMONFILES64\VST3\${PAQUETE}\Contents\x86_64-win\${PAQUETE}"
      ${ExitDo}
    ${EndIf}
    ClearErrors
    Delete "$COMMONFILES64\VST3\${PAQUETE}\Contents\x86_64-win\${PAQUETE}"
    ${IfNot} ${FileExists} "$COMMONFILES64\VST3\${PAQUETE}\Contents\x86_64-win\${PAQUETE}"
      ${ExitDo}
    ${EndIf}
    MessageBox MB_RETRYCANCEL|MB_ICONEXCLAMATION "$(ENUSO)" /SD IDCANCEL IDRETRY +3
      SetErrorLevel 2
      Quit
  ${Loop}
  RMDir /r "$COMMONFILES64\VST3\${PAQUETE}"
!macroend

Function TextoBoton
  GetDlgItem $0 $HWNDPARENT 1
  SendMessage $0 ${WM_SETTEXT} 0 "STR:$(^InstallBtn)"
FunctionEnd

Function .onInit
  SetRegView 64
  ${IfNot} ${AtLeastWin10}
    MessageBox MB_OK|MB_ICONSTOP "$(VIEJO)" /SD IDOK
    Abort
  ${EndIf}
FunctionEnd

Function un.onInit
  SetRegView 64
FunctionEnd

Section "Plugin"
  SetShellVarContext all
  !insertmacro QuitarPlugin "${BUNDLE}"


  SetOutPath "$COMMONFILES64\VST3\${BUNDLE}"
  File /r "${ORIGEN}\${BUNDLE}\*.*"

  SetOutPath "$INSTDIR"
  File "${ORIGEN}\LEEME.txt"
  File "icono.ico"
  WriteUninstaller "$INSTDIR\Desinstalar.exe"

  WriteRegStr   HKLM "${CLAVE}" "DisplayName" "${NOMBRE}"
  WriteRegStr   HKLM "${CLAVE}" "DisplayVersion" "${VERSION}"
  WriteRegStr   HKLM "${CLAVE}" "Publisher" "${EMPRESA}"
  WriteRegStr   HKLM "${CLAVE}" "DisplayIcon" "$INSTDIR\icono.ico"
  WriteRegStr   HKLM "${CLAVE}" "UninstallString" '"$INSTDIR\Desinstalar.exe"'
  WriteRegStr   HKLM "${CLAVE}" "QuietUninstallString" '"$INSTDIR\Desinstalar.exe" /S'
  WriteRegDWORD HKLM "${CLAVE}" "EstimatedSize" 16000
  WriteRegDWORD HKLM "${CLAVE}" "NoModify" 1
  WriteRegDWORD HKLM "${CLAVE}" "NoRepair" 1
SectionEnd

Section "Uninstall"
  SetShellVarContext all
  !insertmacro QuitarPlugin "${BUNDLE}"
  Delete "$INSTDIR\LEEME.txt"
  Delete "$INSTDIR\icono.ico"
  Delete "$INSTDIR\Desinstalar.exe"
  RMDir "$INSTDIR"
  RMDir "$PROGRAMFILES64\${EMPRESA}"
  DeleteRegKey HKLM "${CLAVE}"
SectionEnd
