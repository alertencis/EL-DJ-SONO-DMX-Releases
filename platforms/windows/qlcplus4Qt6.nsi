Unicode true
; Installer of EL DJ Sono DMX, launched from the folder of the files to install
!include "MUI2.nsh"
!include "FileFunc.nsh"
!include "LogicLib.nsh"

!define APP "EL DJ Sono DMX"
!define REGKEY "Software\ELDJSonoDMX"
!define UNINSTKEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\ELDJSonoDMX"
!ifndef VERSION
  !define VERSION "1.0.0"
!endif
!ifndef SOURCE_DIR
  !define SOURCE_DIR "..\.."
!endif

!define MUI_ICON "${SOURCE_DIR}\resources\icons\qlcplus.ico"
!define MUI_UNICON "${SOURCE_DIR}\resources\icons\qlcplus.ico"

Name "${APP}"
OutFile "EL-DJ-Sono-DMX.exe"
; Own folder and registry keys: an official QLC+ on the same computer is left untouched
InstallDir "$LOCALAPPDATA\Programs\EL DJ Sono DMX"
InstallDirRegKey HKCU "${REGKEY}" "Install_Dir"
RequestExecutionLevel user

; /UPDATE: launched by the program itself, no question asked
Var Update
Function .onInit
	${GetParameters} $0
	ClearErrors
	${GetOptions} $0 "/UPDATE" $1
	${IfNot} ${Errors}
		StrCpy $Update 1
		SetAutoClose true
	${EndIf}
FunctionEnd
Function SkipIfUpdate
	${If} $Update == 1
		Abort
	${EndIf}
FunctionEnd
Function .onInstSuccess
	${If} $Update == 1
		Exec '"$INSTDIR\qlcplus.exe"'
	${EndIf}
FunctionEnd

; Nothing is replaced while a program is still running
!macro WAIT_FOR_EXIT EXE
	${If} ${FileExists} "$INSTDIR\${EXE}"
		StrCpy $0 0
		${Do}
			ClearErrors
			FileOpen $1 "$INSTDIR\${EXE}" a
			${IfNot} ${Errors}
				FileClose $1
				${Break}
			${EndIf}
			IntOp $0 $0 + 1
			${If} $0 > 60
				MessageBox MB_OK|MB_ICONSTOP "Fermez ${APP} et son éditeur de projecteurs, puis recommencez. Rien n'a été modifié." /SD IDOK
				Abort
			${EndIf}
			Sleep 500
		${Loop}
	${EndIf}
!macroend

!define MUI_PAGE_CUSTOMFUNCTION_PRE SkipIfUpdate
!insertmacro MUI_PAGE_LICENSE "${SOURCE_DIR}\platforms\windows\apache_2.0.txt"
!define MUI_PAGE_CUSTOMFUNCTION_PRE SkipIfUpdate
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "French"
!insertmacro MUI_LANGUAGE "English"

Section
	!insertmacro WAIT_FOR_EXIT qlcplus.exe
	!insertmacro WAIT_FOR_EXIT qlcplus-fixtureeditor.exe
	SetOutPath $INSTDIR
	File /r /x *.nsi *.*

	CreateDirectory "$SMPROGRAMS\${APP}"
	CreateShortCut "$SMPROGRAMS\${APP}\${APP}.lnk" "$INSTDIR\qlcplus.exe"
	; name of the versions up to 1.6.0
	Delete "$SMPROGRAMS\${APP}\Fixture Definition Editor.lnk"
	CreateShortCut "$SMPROGRAMS\${APP}\Fixture Editor ${APP}.lnk" "$INSTDIR\qlcplus-fixtureeditor.exe"

	WriteRegStr HKCU "Software\Classes\ELDJSonoDMX.Document" "" "${APP} Workspace"
	WriteRegStr HKCU "Software\Classes\ELDJSonoDMX.Document\DefaultIcon" "" "$INSTDIR\qlcplus.exe,0"
	WriteRegStr HKCU "Software\Classes\ELDJSonoDMX.Document\shell\open\command" "" '"$INSTDIR\qlcplus.exe" --open "%1"'
	; offered in "Open with", the program already used for the projects is kept
	WriteRegStr HKCU "Software\Classes\.qxw\OpenWithProgids" "ELDJSonoDMX.Document" ""

	WriteRegStr HKCU "${REGKEY}" "Install_Dir" "$INSTDIR"
	WriteRegStr HKCU "${UNINSTKEY}" "DisplayName" "${APP}"
	WriteRegStr HKCU "${UNINSTKEY}" "DisplayVersion" "${VERSION}"
	WriteRegStr HKCU "${UNINSTKEY}" "DisplayIcon" "$INSTDIR\qlcplus.exe,0"
	WriteRegStr HKCU "${UNINSTKEY}" "UninstallString" '"$INSTDIR\uninstall.exe"'
	WriteUninstaller "$INSTDIR\uninstall.exe"
SectionEnd

; The settings and the user files are kept
Section "Uninstall"
	Delete "$INSTDIR\uninstall.exe"
	Delete "$INSTDIR\qlcplus.exe"
	Delete "$INSTDIR\qlcplus-fixtureeditor.exe"
	Delete "$INSTDIR\*.dll"
	Delete "$INSTDIR\*.qm"
	Delete "$INSTDIR\Sample.qxw"
	!macro REMOVE_DIR NAME
		RMDir /r "$INSTDIR\${NAME}"
	!macroend
	!insertmacro REMOVE_DIR ColorFilters
	!insertmacro REMOVE_DIR Fixtures
	!insertmacro REMOVE_DIR Gobos
	!insertmacro REMOVE_DIR InputProfiles
	!insertmacro REMOVE_DIR Licences
	!insertmacro REMOVE_DIR Meshes
	!insertmacro REMOVE_DIR MidiTemplates
	!insertmacro REMOVE_DIR ModifiersTemplates
	!insertmacro REMOVE_DIR Plugins
	!insertmacro REMOVE_DIR RGBScripts
	!insertmacro REMOVE_DIR Web
	!insertmacro REMOVE_DIR generic
	!insertmacro REMOVE_DIR geometryloaders
	!insertmacro REMOVE_DIR iconengines
	!insertmacro REMOVE_DIR imageformats
	!insertmacro REMOVE_DIR multimedia
	!insertmacro REMOVE_DIR networkinformation
	!insertmacro REMOVE_DIR platforms
	!insertmacro REMOVE_DIR qml
	!insertmacro REMOVE_DIR qmltooling
	!insertmacro REMOVE_DIR renderers
	!insertmacro REMOVE_DIR renderplugins
	!insertmacro REMOVE_DIR sceneparsers
	!insertmacro REMOVE_DIR styles
	!insertmacro REMOVE_DIR tls
	!insertmacro REMOVE_DIR translations
	RMDir "$INSTDIR"

	RMDir /r "$SMPROGRAMS\${APP}"
	DeleteRegKey HKCU "Software\Classes\ELDJSonoDMX.Document"
	DeleteRegValue HKCU "Software\Classes\.qxw\OpenWithProgids" "ELDJSonoDMX.Document"
	DeleteRegKey HKCU "${REGKEY}"
	DeleteRegKey HKCU "${UNINSTKEY}"
SectionEnd
