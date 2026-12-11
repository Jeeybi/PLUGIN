#!/bin/bash
# ============================================================
#  Crea RIFT-Setup-1.1.0.pkg (solo en una Mac, con Xcode Command Line Tools)
#  Uso:  ./build-pkg.sh [carpeta_build]     (por defecto: ../../build)
# ============================================================
set -e
cd "$(dirname "$0")"
VERSION="1.1.0"
BUILD_DIR="${1:-../../build}"
VST3="$BUILD_DIR/ReverseVerb_artefacts/Release/VST3/RIFT.vst3"

if [ ! -d "$VST3" ]; then
  echo "No encuentro el plugin compilado en: $VST3"
  echo "Compila primero en Release."
  exit 1
fi

rm -rf pkgwork
mkdir -p pkgwork/root/Library/Audio/Plug-Ins/VST3
cp -R "$VST3" pkgwork/root/Library/Audio/Plug-Ins/VST3/

# Firma "ad-hoc" (necesaria en Apple Silicon). Si tienes Developer ID, usa tu identidad en su lugar.
codesign --force --deep --sign "${CODESIGN_IDENTITY:--}" pkgwork/root/Library/Audio/Plug-Ins/VST3/RIFT.vst3

pkgbuild --root pkgwork/root --identifier com.reverseverb.vst3 --version "$VERSION" \
         --install-location / pkgwork/RIFT-vst3.pkg

pkgbuild --nopayload --scripts scripts-es --identifier com.reverseverb.lang.es --version "$VERSION" \
         pkgwork/RIFT-lang-es.pkg

SIGN_ARGS=()
if [ -n "$INSTALLER_IDENTITY" ]; then SIGN_ARGS=(--sign "$INSTALLER_IDENTITY"); fi

productbuild --distribution distribution.xml --resources resources \
             --package-path pkgwork "${SIGN_ARGS[@]}" "RIFT-Setup-$VERSION.pkg"

echo "Listo: installer/mac/RIFT-Setup-$VERSION.pkg"
