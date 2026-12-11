@echo off
chcp 65001 >nul
setlocal
REM ============================================================
REM  Instala RIFT en tu PC sin crear instalador (para probar).
REM  Cierra FL Studio antes. Pide permiso de administrador.
REM ============================================================
net session >nul 2>&1
if errorlevel 1 (
  powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
  exit /b
)

set "SRC=%~dp0build\ReverseVerb_artefacts\Release\VST3\RIFT.vst3"
set "DST=%CommonProgramFiles%\VST3\RIFT.vst3"

if not exist "%SRC%" (
  echo No encuentro el plugin compilado en: %SRC%
  echo Compila primero en Release.
  pause
  exit /b 1
)

if exist "%DST%" rmdir /s /q "%DST%"
xcopy "%SRC%" "%DST%\" /E /I /Y /Q >nul
if errorlevel 1 (
  echo Error al copiar. Cierra FL Studio y vuelve a intentar.
  pause
  exit /b 1
)
echo.
echo  Listo. RIFT instalado en:
echo    %DST%
echo  Abre FL Studio y busca el plugin ^(si no aparece: Options ^> Manage plugins ^> Find plugins^).
pause
