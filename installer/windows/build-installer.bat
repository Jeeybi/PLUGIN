@echo off
REM ============================================================
REM  Crea RIFT-Setup-1.1.0.exe a partir del plugin compilado.
REM  Requisitos: haber compilado en Release (CMake: Build) y tener NSIS
REM  instalado (gratis): https://nsis.sourceforge.io/Download
REM  Uso: doble clic, o desde la carpeta del proyecto:  installer\windows\build-installer.bat
REM ============================================================
setlocal
set "ROOT=%~dp0..\.."
set "PAYLOAD=%ROOT%\build\ReverseVerb_artefacts\Release\VST3"
set "MAKENSIS=%ProgramFiles(x86)%\NSIS\makensis.exe"
if not exist "%MAKENSIS%" set "MAKENSIS=%ProgramFiles%\NSIS\makensis.exe"

if not exist "%PAYLOAD%\RIFT.vst3" (
  echo No encuentro el plugin compilado en:
  echo   %PAYLOAD%\RIFT.vst3
  echo Compila primero en Release ^(CMake: Select Variant ^> Release, luego CMake: Build^).
  pause
  exit /b 1
)
if not exist "%MAKENSIS%" (
  echo No encuentro NSIS. Instalalo desde https://nsis.sourceforge.io/Download y vuelve a intentar.
  pause
  exit /b 1
)

pushd "%~dp0"
"%MAKENSIS%" /DPAYLOAD="%PAYLOAD%" RIFT.nsi
if errorlevel 1 (
  echo Hubo un error al crear el instalador.
  popd
  pause
  exit /b 1
)
popd
echo.
echo Listo: installer\windows\RIFT-Setup-1.1.0.exe
pause
