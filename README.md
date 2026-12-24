# MultiDown v1.4

Descargador de música y vídeo para **YouTube, Spotify y otros sitios**,
en **Qt 6 / QML** con qmake. Pegas un enlace y MultiDown reconoce si es
una canción/vídeo suelto o una playlist completa; en playlists muestra el
progreso del archivo actual **y** el total de la lista, en audio y en vídeo.

![Icono de MultiDown](shared/assets/icon/multidown.svg)

La **M** del icono cuyo vértice central se prolonga en flecha de descarga
es la identidad de la app en las cuatro plataformas
(`shared/assets/icon/multidown.svg`). Los PNG/ICO/ICNS y los iconos de
Android/iOS se generan desde ese SVG con
`python3 scripts/generar-iconos.py` (requiere Pillow y cairosvg);
hazlo antes de compilar, sobre todo para Android e iOS.

## Variantes

| Plataforma | Carpeta | Estado |
|---|---|---|
| macOS (Monterey+) | [`platforms/macos`](platforms/macos) | ✅ Funcional y probada por el autor en MacBook Pro mid 2015 |
| Windows 10/11 | [`platforms/windows`](platforms/windows) | 🟡 Proyecto listo para compilar; pendiente primera compilación |
| Android (APK) | [`platforms/android`](platforms/android) | 🟡 Proyecto Qt listo; pendiente empaquetar motor nativo y firmar |
| iOS (IPA) | [`platforms/ios`](platforms/ios) | 🟡 Proyecto Qt listo; pendiente firma con cuenta de desarrollador |

El código es uno solo (`shared/`): interfaz QML y motor C++ que orquesta
**yt-dlp + FFmpeg + Node** como procesos externos. Cada carpeta de
plataforma solo aporta su `.pro`, manifiesto/iconos y guía de compilación.

## Funciones

- Detección automática: tema suelto, playlist de YouTube, canción o
  playlist/álbum de Spotify (sin tocar su DRM: se descarga el audio
  equivalente de YouTube).
- Formatos Audio MP3 / Audio M4A / Vídeo MP4 con calidad seleccionable,
  carátula y metadatos incrustados, carpeta de destino elegible.
- Doble barra de progreso en playlists (archivo y total), velocidad y ETA.
- Cookies del navegador para el muro anti-bot de YouTube (Safari, Chrome,
  Firefox, Brave, Edge o fichero `cookies.txt`).
- Registro de actividad limpio: solo temas, avisos explicados y resultado.
- Recuerda ajustes y lo ya descargado por carpeta (no duplica temas).
- Mix de YouTube (`list=RD…`) cortados en los primeros 50 temas.

## Requisitos del motor

- **yt-dlp actualizado** (se actualiza con `yt-dlp -U` en el binario oficial).
- **Node 22 o superior** (yt-dlp lo necesita para los retos de YouTube;
  Node 20 ya no vale). MultiDown lo localiza solo en nvm/volta/Homebrew.
- **FFmpeg + FFprobe** para convertir a MP3 e incrustar carátula.
- En Windows/Android/iOS las herramientas pueden ir empaquetadas junto a
  la app en una carpeta `tools/`; MultiDown las busca ahí primero.

Guías por plataforma en cada carpeta y notas de arquitectura en
[`docs/ARQUITECTURA.md`](docs/ARQUITECTURA.md).

Descarga contenido tuyo, libre o que tengas derecho a guardar.
