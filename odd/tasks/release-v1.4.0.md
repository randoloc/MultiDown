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
- L3: Workflow escrito y validado (YAML OK). La subida por la conexión
  de Muse fue rechazada por GitHub (403) solo al incluir
  `.github/workflows/release.yml`: la integración no tiene permiso de
  workflows. El mismo envío sin ese fichero sí entró (commit 03f7e30).
  Falta que Randolo añada el workflow como propietario; ese commit
  dispara la compilación y la Release.
- L4: Randolo añadió el workflow como propietario (commit 4e7574d,
  2026-12-24). Corrida de GitHub Actions en curso; vigilando jobs
  iconos/Windows/macOS/Android/Release.
- L5: Corrida #1 (4e7574d) falló en 1m51s: iconos OK; macOS cancelado
  porque macos-14 fue retirado el 2026-11-02 (pasa a macos-15); Android
  falló instalando Qt porque desde Qt 6.7 el kit va bajo host all_os;
  Windows falló compilando (exit 2, log no público). Refactor: lógica a
  scripts/ci-windows.ps1, ci-macos.sh y ci-android.sh (subibles por
  Muse y disparan la corrida), workflow fino que el propietario debe
  reemplazar una vez; el script de Windows emite las últimas líneas del
  log como anotaciones visibles si vuelve a fallar.
- L6: Corrida #2 (9e6799a) falló: iconos OK; macOS cancelado sin runner
  tras 15m (capacidad arm64, error interno de GitHub); Windows y Android
  exit 2 sin causa visible (las anotaciones de Windows solo trajeron el
  banner de nmake). Ajustes: anotaciones filtradas a líneas de error en
  los tres scripts, /utf-8 para MSVC (literales con acentos/emojis) y
  QT_HOST_PATH/androiddeployqt del kit de escritorio en Android. Si
  macOS vuelve a quedarse sin runner, cambiar a macos-15-intel (línea
  del workflow, propietario): compila universal igual y Node sale x64.
- L7: Corrida #3 (94196ae): causa raíz de Windows y Android encontrada,
  Descargador.cpp:78 most vexing parse (QUrlQuery consulta(QUrl(u)) se
  lee como función en MSVC/Clang; error C2228). Corregido con llaves.
  macOS cancelado otra vez sin runner arm64 (15m): toca macos-15-intel
  en el workflow (propietario). Anotaciones de Windows afinadas y trap
  de Android/macOS con espera para que tee vacíe el log.
