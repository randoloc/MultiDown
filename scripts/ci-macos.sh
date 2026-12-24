#!/bin/bash
# Compila y empaqueta MultiDown.app universal (Intel + Apple Silicon).
# Vive fuera del workflow: los arreglos se suben sin tocar
# .github/workflows, que exige al propietario del repo.
set -euo pipefail
VERSION="${VERSION:-1.4.0}"

mkdir -p build-macos
cd build-macos
qmake ../platforms/macos/MultiDown.pro CONFIG+=release \
    QMAKE_APPLE_DEVICE_ARCHS="x86_64 arm64"
make -j3
cd ..

APP=build-macos/MultiDown.app
macdeployqt "$APP" -qmldir=shared/qml -verbose=1

# Motor dentro del bundle, donde la app lo busca (Resources/tools).
mkdir -p "$APP/Contents/Resources/tools"
curl -L --fail -o "$APP/Contents/Resources/tools/yt-dlp" \
    https://github.com/yt-dlp/yt-dlp/releases/latest/download/yt-dlp_macos
curl -L --fail -o "$APP/Contents/Resources/tools/ffmpeg" \
    https://github.com/eugeneware/ffmpeg-static/releases/latest/download/ffmpeg-darwin-x64
curl -L --fail -o "$APP/Contents/Resources/tools/ffprobe" \
    https://github.com/eugeneware/ffprobe-static/releases/latest/download/ffprobe-darwin-x64
cp "$(command -v node)" "$APP/Contents/Resources/tools/node"
chmod +x "$APP/Contents/Resources/tools/"*

# Firma ad-hoc: sin ella macOS en Apple Silicon ni abre la app. No
# sustituye la firma de Apple; Gatekeeper seguirá avisando la 1ª vez.
codesign --force --deep --sign - "$APP"
find "$APP/Contents/Resources/tools" -type f -exec ls -lh {} \;
ditto -c -k --keepParent "$APP" "MultiDown-v${VERSION}-macos.zip"
