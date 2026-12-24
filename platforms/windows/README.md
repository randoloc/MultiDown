# MultiDown para Windows 10/11

Qt 6.5+ (MSVC o MinGW) con qmake. Abre `MultiDown.pro` en Qt Creator con
tu kit de Windows y compila en Release, o por terminal:

```bat
mkdir build && cd build
qmake ..\MultiDown.pro CONFIG+=release
nmake        (MSVC)   o   mingw32-make   (MinGW)
windeployqt --qmldir ..\..\shared\qml release\MultiDown.exe
```

Motor empaquetado: crea `release\tools\` junto a `MultiDown.exe` con

- `yt-dlp.exe` (binario oficial de GitHub, se actualiza con `yt-dlp -U`)
- `ffmpeg.exe` y `ffprobe.exe` (builds de gyan.dev o BtbN)
- `node.exe` 22+ (nodejs.org)

MultiDown los busca primero en `tools\`. El icono `.ico` y los datos de
versión del ejecutable salen de `shared/assets/icon/multidown.ico`.
Cookies: Chrome/Firefox/Edge/Brave funcionan sin permisos especiales.
