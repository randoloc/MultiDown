# MultiDown para macOS (Monterey+)

Qt 6.5–6.8 con qmake (Qt 6.9+ exige macOS 13). Abre `MultiDown.pro` en
Qt Creator o compila por terminal:

```bash
mkdir build && cd build
$HOME/Qt/6.8.3/macos/bin/qmake ../MultiDown.pro CONFIG+=release
make -j$(sysctl -n hw.ncpu)
open MultiDown.app
```

Motor en Monterey sin Homebrew (brew ya no compila estas herramientas ahí):

- yt-dlp oficial: `curl -L https://github.com/yt-dlp/yt-dlp/releases/latest/download/yt-dlp_macos -o /tmp/yt-dlp && chmod +x /tmp/yt-dlp && sudo mv /tmp/yt-dlp /usr/local/bin/yt-dlp`
- Node 22+: `nvm install 22`
- FFmpeg/FFprobe estáticos Intel de evermeet.cx en `/usr/local/bin/`
  (la URL real sale de su API `info/ffmpeg/release`, campo `download.zip.url`).

Con cookies de Safari, concede «Acceso total al disco» a la app que lanza
MultiDown (Qt Creator o MultiDown.app). La app avisa si falta.
