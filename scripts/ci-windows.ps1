# Compila y empaqueta MultiDown para Windows en GitHub Actions.
# Vive fuera del workflow a propósito: así los arreglos de compilación se
# pueden subir sin tocar .github/workflows (que exige al propietario).
$ErrorActionPreference = "Stop"
if (-not $env:VERSION) { $env:VERSION = "1.4.0" }

New-Item -ItemType Directory -Force build-windows | Out-Null
Push-Location build-windows
cmd /c "qmake ..\platforms\windows\MultiDown.pro CONFIG+=release && nmake" > ..\build-windows.log 2>&1
$code = $LASTEXITCODE
Pop-Location
Get-Content build-windows.log
if ($code -ne 0) {
    # Las anotaciones sí se ven sin iniciar sesión; el log completo no.
    # Solo líneas de error: GitHub muestra como mucho 10 anotaciones.
    $errores = Select-String -Path build-windows.log `
        -Pattern 'error|fatal|U10[0-9][0-9]|LNK[0-9]+|C[0-9]{4}' |
        Select-Object -First 8
    if ($errores) {
        $errores | ForEach-Object {
            Write-Host "::error title=Compilación Windows::$($_.Line.Trim())"
        }
    } else {
        Get-Content build-windows.log -Tail 8 | ForEach-Object {
            Write-Host "::error title=Compilación Windows::$_"
        }
    }
    exit $code
}

$dist = "dist\MultiDown-windows"
New-Item -ItemType Directory -Force "$dist\tools" | Out-Null
Copy-Item "build-windows\release\MultiDown.exe" $dist
windeployqt --release --qmldir shared\qml "$dist\MultiDown.exe"
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

# Motor junto al ejecutable, donde la app lo busca primero (tools\).
Invoke-WebRequest "https://github.com/yt-dlp/yt-dlp/releases/latest/download/yt-dlp.exe" `
    -OutFile "$dist\tools\yt-dlp.exe"
Invoke-WebRequest "https://github.com/BtbN/FFmpeg-Builds/releases/download/latest/ffmpeg-master-latest-win64-gpl.zip" `
    -OutFile ffmpeg.zip
Expand-Archive ffmpeg.zip -DestinationPath ffmpeg-extract -Force
Get-ChildItem ffmpeg-extract -Recurse -Include ffmpeg.exe, ffprobe.exe |
    ForEach-Object { Copy-Item $_.FullName "$dist\tools\" }
Copy-Item (Get-Command node).Source "$dist\tools\node.exe"

foreach ($tool in "yt-dlp.exe", "ffmpeg.exe", "ffprobe.exe", "node.exe") {
    if (-not (Test-Path "$dist\tools\$tool")) {
        Write-Host "::error title=Motor Windows::Falta tools\$tool en el paquete"
        exit 1
    }
}
Get-ChildItem -Recurse $dist | Select-Object -ExpandProperty FullName
Compress-Archive -Path $dist -DestinationPath "MultiDown-v$env:VERSION-windows-x64.zip" -Force
