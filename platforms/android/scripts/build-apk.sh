#!/bin/bash
# Uso: QT_ANDROID=$HOME/Qt/6.8.3/android_arm64_v8a ./build-apk.sh
set -e
: "${QT_ANDROID:?Define QT_ANDROID con la ruta de tu kit Qt para Android}"
cd "$(dirname "$0")/.."
mkdir -p build && cd build
"$QT_ANDROID/bin/qmake" ../MultiDown.pro CONFIG+=release
make -j"$(sysctl -n hw.ncpu 2>/dev/null || nproc)"
make apk_install_target 2>/dev/null || true
"$QT_ANDROID/bin/androiddeployqt" --input android-MultiDown-deployment-settings.json \
  --output android-build --android-platform android-34 --gradle --release
echo "APK en build/android-build/build/outputs/apk/"
