#!/bin/bash
# Genera el proyecto Xcode; la firma y el .ipa se hacen en Xcode Organizer.
set -e
: "${QT_IOS:?Define QT_IOS con la ruta de tu kit Qt para iOS}"
cd "$(dirname "$0")/.."
mkdir -p build && cd build
"$QT_IOS/bin/qmake" -spec macx-ios-clang ../MultiDown.pro CONFIG+=release
echo "Abre el .xcodeproj generado, firma con tu equipo y archiva para exportar el .ipa"
