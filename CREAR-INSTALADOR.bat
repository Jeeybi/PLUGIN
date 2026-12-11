@echo off
chcp 65001 >nul
setlocal
REM ============================================================
REM  Crea el instalador RIFT-Setup-1.1.0.exe con un doble clic.
REM  Antes: compila en Release (VS Code: Build). Este archivo va en la carpeta del proyecto.
REM ============================================================
set "ROOT=%~dp0"
set "PAYLOAD=%ROOT%build\ReverseVerb_artefacts\Release\VST3"

if not exist "%PAYLOAD%\RIFT.vst3" (
  echo.
  echo  No encuentro el plugin compilado en:
  echo    %PAYLOAD%\RIFT.vst3
  echo  Compila primero en Release ^(VS Code: Release y luego Build^).
  echo.
  pause
  exit /b 1
)

call :findnsis
if not defined MAKENSIS (
  echo.
  echo  No tienes NSIS ^(el programa que crea instaladores^). Voy a instalarlo ahora con winget...
  winget install -e --id NSIS.NSIS --silent --accept-package-agreements --accept-source-agreements
  call :findnsis
)
if not defined MAKENSIS (
  echo.
  echo  No pude instalar NSIS automaticamente.
  echo  Descargalo e instalalo desde https://nsis.sourceforge.io/Download y vuelve a abrir este archivo.
  echo.
  pause
  exit /b 1
)

echo.
echo  Creando el instalador...
pushd "%ROOT%installer\windows"
"%MAKENSIS%" /DPAYLOAD="%PAYLOAD%" RIFT.nsi
if errorlevel 1 (
  echo.
  echo  Hubo un error al crear el instalador. Copia el texto de arriba y mandamelo.
  popd
  pause
  exit /b 1
)
popd

echo.
echo  LISTO. Tu instalador esta en:
echo    %ROOT%installer\windows\RIFT-Setup-1.1.0.exe
start "" explorer "%ROOT%installer\windows"
pause
exit /b 0

:findnsis
set "MAKENSIS="
if exist "%ProgramFiles(x86)%\NSIS\makensis.exe" set "MAKENSIS=%ProgramFiles(x86)%\NSIS\makensis.exe"
if exist "%ProgramFiles%\NSIS\makensis.exe" set "MAKENSIS=%ProgramFiles%\NSIS\makensis.exe"
exit /b 0
