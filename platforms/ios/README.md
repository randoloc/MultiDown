# MultiDown para iOS (IPA)

Proyecto Qt 6 para iOS 15+. Requiere Mac con Xcode y cuenta de
desarrollador de Apple para firmar e instalar en dispositivo
(sideload/TestFlight). La App Store rechaza descargadores de YouTube.

1. Abre `MultiDown.pro` en Qt Creator con el kit iOS o genera el proyecto
   Xcode: `qmake -spec macx-ios-clang MultiDown.pro`
2. Firma con tu equipo en Xcode (bundle id `com.randolo.multidown`).
3. Archiva y exporta el `.ipa` desde Xcode Organizer.

Pendiente: el sandbox de iOS prohíbe ejecutar binarios externos, así que
el motor (yt-dlp/FFmpeg/Node) debe integrarse dentro del binario de la
app; es el trabajo principal de esta variante. Cookies solo por fichero
`cookies.txt`. Icono en `Assets.xcassets` (1024 px).

> Antes de compilar, genera los iconos desde el SVG fuente:
> `python3 ../../scripts/generar-iconos.py` (el manifiesto/catálogo exige los PNG presentes).
