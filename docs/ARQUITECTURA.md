# Arquitectura de MultiDown

- `shared/qml/Main.qml` — interfaz única para las 4 plataformas.
- `shared/src/Descargador.{h,cpp}` — motor expuesto a QML. No descarga por
  sí mismo: orquesta yt-dlp + FFmpeg con `QProcess`, parsea su progreso
  estándar y lo convierte en dos porcentajes (archivo y playlist total).
- Spotify: títulos públicos vía oEmbed (canción) y página embed
  (playlist/álbum); audio equivalente desde YouTube. Sin DRM.
- Localización de herramientas: primero `tools/` junto al ejecutable
  (o `Contents/Resources/tools/` en el bundle de macOS), luego rutas del
  sistema, nvm/volta para Node (se elige la versión más nueva: yt-dlp
  exige Node >= 22) y PATH.
- Cookies: `--cookies-from-browser` o `--cookies fichero`. En macOS,
  Safari exige Acceso total al disco para la app que lanza MultiDown; la
  app lo comprueba al abrir y enlaza al panel exacto de Ajustes.

## Limitaciones conocidas por plataforma

- **Android:** no hay binarios oficiales de yt-dlp/Node para Android; hay
  que empaquetar builds nativos arm64 (yt-dlp como ejecutable Python
  embebido o binario, FFmpeg y Node) en `libs/<abi>/` como `lib*.so` para
  que el sistema permita ejecutarlos. Las cookies de navegador no son
  accesibles: usar fichero `cookies.txt`.
- **iOS:** el sandbox prohíbe ejecutar binarios externos y la App Store
  rechaza descargadores de YouTube. La variante iOS es para compilación
  propia (sideload/TestFlight con cuenta de desarrollador) y requiere
  integrar el motor dentro del binario; cookies solo por fichero.
- **Windows:** empaquetar `yt-dlp.exe`, `ffmpeg.exe`, `ffprobe.exe` y
  `node.exe` en `tools/` junto a `MultiDown.exe` tras `windeployqt`.
