INSTALADORES DE REVERSEVERB
===========================

WINDOWS (instalador .exe)
-------------------------
Lo que hace al hacer doble clic:
  1. Elige el idioma del instalador (English / Español).
  2. Bienvenida y licencia (los textos de installer\windows\LICENSE-es.txt y LICENSE-en.txt
     son una PLANTILLA: reemplazalos por tus propios terminos antes de vender).
  3. Elegir la carpeta de instalacion (por defecto C:\Program Files\Common Files\VST3,
     que es donde FL Studio y otros DAW buscan solos). Dentro se crea RIFT.vst3.
  4. Elegir el idioma por defecto del plugin (English / Español).
  5. Instala, y crea el desinstalador (aparece en "Aplicaciones instaladas" de Windows).

Como crearlo en tu PC:
  a) Instala NSIS (gratis): https://nsis.sourceforge.io/Download
  b) Compila el plugin en Release como siempre (CMake: Build).
  c) Doble clic en installer\windows\build-installer.bat
     -> crea installer\windows\RIFT-Setup-1.1.0.exe
  d) Comprime ese .exe en un .zip: ese es el archivo para tus clientes de Windows.

MAC (instalador .pkg)
---------------------
Se crea EN UNA MAC (no se puede crear desde Windows). Dos opciones:
  - GitHub (sin tener Mac): sube el proyecto a GitHub; la pestaña Actions compila y genera
    RIFT-macOS.zip (Intel + Apple Silicon) y RIFT-Windows.zip listos para descargar.
  - En una Mac: compilar en Release y ejecutar installer/mac/build-pkg.sh

El instalador de Mac instala siempre en /Library/Audio/Plug-Ins/VST3 (es la carpeta estandar
de macOS; los instaladores de Mac normalmente no dejan elegir otra). En el paso "Personalizar"
hay una casilla "Español como idioma predeterminado" (sin marcar = inglés).

IMPORTANTE (avisos al abrir)
----------------------------
- Windows: sin firma digital, SmartScreen mostrara "Windows protegio su PC". El cliente debe pulsar
  "Mas informacion" > "Ejecutar de todas formas". Para evitarlo hace falta un certificado de firma de codigo.
- Mac: sin firma/notarizacion de Apple, macOS pedira abrirlo con clic derecho > Abrir (o en
  Ajustes > Privacidad y seguridad > "Abrir de todas formas"). Para evitarlo hace falta Apple Developer Program.
- Todavia no hay sistema de licencias dentro del plugin (claves de activacion): el instalador solo instala.
