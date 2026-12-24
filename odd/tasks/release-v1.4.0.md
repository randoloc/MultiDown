# Release MultiDown v1.4.0 — Windows, macOS y APK

## Specs

- S1: "Quiero q instales en tu workspace lo necesario para q compiles una versión Windows, una macOS  , otra .apk, para q logres darme estos ficheros y también los agregues al repo en un apartado Release"

## Hallazgos previos (2026-12-24)

- El workspace de Tizón es Linux x86_64: no hay SDK de macOS ni Xcode, así
  que una `.app` de macOS no se puede compilar aquí de forma legítima;
  Windows exigiría cross-compilar Qt entero y Android un kit completo.
- La vía viable y repetible es GitHub Actions: runners nativos de
  Windows, macOS y Android compilan cada variante y el propio workflow
  publica los binarios en una Release (la conexión de Muse no sube
  binarios, pero el token del workflow sí).
- El código ya busca el motor en `tools/` junto al ejecutable y usa
  nombres `.exe` en Windows. En Android el motor nativo (yt-dlp, FFmpeg,
  Node arm64 como `lib*.so`) aún no está empaquetado: el APK compilaría
  e instalaría, pero no descargaría hasta resolver ese motor.
- Sin certificados de firma: macOS mostrará aviso de Gatekeeper y
  Windows de SmartScreen; el APK iría firmado con clave de depuración.

## Tasks

- T1 (S1): Workflow de GitHub Actions para Windows (Qt 6.8, qmake,
  windeployqt, ZIP con `MultiDown.exe`). Estado: pendiente de decisión
  de ruta. Evidencia: —
- T2 (S1): Workflow para macOS (runner macOS, qmake, macdeployqt,
  ZIP con `MultiDown.app`, deployment target 12.0 para Monterey).
  Estado: pendiente. Evidencia: —
- T3 (S1): Workflow para Android (Qt Android arm64, SDK/NDK, JDK 17,
  APK). Estado: pendiente; motor nativo sin empaquetar. Evidencia: —
- T4 (S1): Publicar Release `v1.4.0` con los tres ficheros y notas
  honestas de firma/motor. Estado: pendiente. Evidencia: —
- T5 (S1): Verificar la Release, descargar los ficheros y entregárselos
  a Randolo. Estado: pendiente. Evidencia: —

## Log

- L1: "Quiero q instales en tu workspace lo necesario para q compiles una versión Windows, una macOS  , otra .apk, para q logres darme estos ficheros y también los agregues al repo en un apartado Release"
- L2: Exploración hecha; ruta propuesta GitHub Actions, esperando el
  visto bueno de Randolo sobre ruta, falta de firma y APK sin motor.
