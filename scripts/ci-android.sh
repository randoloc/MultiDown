#!/bin/bash
# Compila el APK arm64 de MultiDown y lo firma con clave de depuración
# para que se pueda instalar. Vista previa: el motor nativo de descarga
# (yt-dlp/FFmpeg/Node arm64) aún no va dentro.
# Vive fuera del workflow: los arreglos se suben sin tocar
# .github/workflows, que exige al propietario del repo.
set -euo pipefail
VERSION="${VERSION:-1.4.0}"
NDK_VERSION="${ANDROID_NDK_VERSION:-27.2.12479018}"

SDKMANAGER="$ANDROID_SDK_ROOT/cmdline-tools/latest/bin/sdkmanager"
yes | "$SDKMANAGER" --licenses > /dev/null || true
"$SDKMANAGER" "platforms;android-34" "build-tools;34.0.0" "ndk;${NDK_VERSION}"
export ANDROID_NDK_ROOT="$ANDROID_SDK_ROOT/ndk/${NDK_VERSION}"

mkdir -p build-android
cd build-android
"$QT_ROOT_DIR/bin/qmake" ../platforms/android/MultiDown.pro CONFIG+=release
make -j"$(nproc)"
make apk_install_target || true
"$QT_ROOT_DIR/bin/androiddeployqt" \
    --input android-MultiDown-deployment-settings.json \
    --output android-build \
    --android-platform android-34 \
    --jdk "$JAVA_HOME" \
    --gradle --release
cd ..

APK=$(find build-android/android-build -name "*.apk" | head -n 1)
test -n "$APK"
keytool -genkeypair -keystore debug.keystore -alias androiddebugkey \
    -storepass android -keypass android -keyalg RSA -keysize 2048 \
    -validity 10000 -dname "CN=Android Debug,O=Android,C=US"
BT="$ANDROID_SDK_ROOT/build-tools/34.0.0"
"$BT/zipalign" -f 4 "$APK" aligned.apk
"$BT/apksigner" sign --ks debug.keystore --ks-pass pass:android \
    --out "MultiDown-v${VERSION}-android-arm64-preview.apk" aligned.apk
"$BT/apksigner" verify --print-certs \
    "MultiDown-v${VERSION}-android-arm64-preview.apk"
ls -lh "MultiDown-v${VERSION}-android-arm64-preview.apk"
