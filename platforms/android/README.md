# MultiDown para Android (APK)

Proyecto Qt 6 para Android (arm64-v8a recomendado, minSdk 26).

1. Instala Qt for Android + Android SDK/NDK y JDK 17.
2. Abre `MultiDown.pro` en Qt Creator con el kit Android y compila, o usa
   `scripts/build-apk.sh` con `QT_ANDROID` apuntando a tu kit.
3. Firma el APK/AAB con tu keystore para distribuirlo.

Pendiente para APK funcional completa: empaquetar el motor nativo
(yt-dlp, FFmpeg, Node 22) como ejecutables arm64 en `libs/arm64-v8a/`
con nombre `lib*.so`, que es la vía que Android permite ejecutar.
Cookies de navegador no accesibles en Android: usar `cookies.txt`.
El manifiesto ya declara Internet, icono adaptativo y recepción de
enlaces compartidos (`ACTION_SEND`) desde YouTube/Spotify.

> Antes de compilar, genera los iconos desde el SVG fuente:
> `python3 ../../scripts/generar-iconos.py` (el manifiesto/catálogo exige los PNG presentes).
