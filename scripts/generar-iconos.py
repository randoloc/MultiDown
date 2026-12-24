#!/usr/bin/env python3
"""Genera todos los iconos binarios de MultiDown desde el SVG fuente.

El repositorio guarda solo el SVG (texto) para que la identidad tenga una
única fuente de verdad; los PNG/.ico/.icns y los mipmaps de Android/iOS se
generan con este script antes de compilar, sobre todo para Android e iOS,
cuyos manifiestos exigen el PNG ya presente. En macOS y Windows el icono
es opcional en el .pro, pero generarlo da el icono real de la app.

Uso:  python3 scripts/generar-iconos.py
Requiere Pillow y un rasterizador SVG: cairosvg, rsvg-convert o inkscape.
Instalación típica:  pip install pillow cairosvg
"""

import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

RAIZ = Path(__file__).resolve().parent.parent
SVG = RAIZ / "shared" / "assets" / "icon" / "multidown.svg"
ICONOS = RAIZ / "shared" / "assets" / "icon"
TAMANOS_PNG = (16, 32, 48, 64, 128, 256, 512, 1024)
# Densidades Android: carpeta mipmap -> lado del icono en píxeles.
MIPMAPS = {
    "mipmap-mdpi": 48,
    "mipmap-hdpi": 72,
    "mipmap-xhdpi": 96,
    "mipmap-xxhdpi": 144,
    "mipmap-xxxhdpi": 192,
}


def rasterizar_1024(destino: Path) -> None:
    """Pasa el SVG a un PNG de 1024 con la primera herramienta disponible."""
    try:
        import cairosvg

        cairosvg.svg2png(
            url=str(SVG), write_to=str(destino),
            output_width=1024, output_height=1024,
        )
        return
    except ImportError:
        pass
    if shutil.which("rsvg-convert"):
        subprocess.run(
            ["rsvg-convert", "-w", "1024", "-h", "1024",
             str(SVG), "-o", str(destino)],
            check=True,
        )
        return
    if shutil.which("inkscape"):
        subprocess.run(
            ["inkscape", str(SVG), "--export-type=png",
             "--export-width=1024", "--export-height=1024",
             f"--export-filename={destino}"],
            check=True,
        )
        return
    sys.exit(
        "Falta un rasterizador SVG. Instala uno, por ejemplo:\n"
        "  pip install pillow cairosvg"
    )


def main() -> None:
    try:
        from PIL import Image
    except ImportError:
        sys.exit("Falta Pillow. Instálalo con:  pip install pillow cairosvg")

    if not SVG.exists():
        sys.exit(f"No encuentro el SVG fuente: {SVG}")

    with tempfile.TemporaryDirectory() as tmp:
        base_png = Path(tmp) / "multidown-1024.png"
        rasterizar_1024(base_png)
        base = Image.open(base_png).convert("RGBA")

        def guardar(tamano: int, ruta: Path) -> None:
            ruta.parent.mkdir(parents=True, exist_ok=True)
            base.resize((tamano, tamano), Image.LANCZOS).save(ruta)
            print(f"  {ruta.relative_to(RAIZ)}")

        print("Generando iconos de MultiDown desde el SVG:")
        for tamano in TAMANOS_PNG:
            guardar(tamano, ICONOS / f"multidown-{tamano}.png")

        # Windows: un solo .ico con varios tamaños dentro.
        base.save(
            ICONOS / "multidown.ico",
            sizes=[(t, t) for t in (16, 32, 48, 64, 128, 256)],
        )
        print(f"  {(ICONOS / 'multidown.ico').relative_to(RAIZ)}")

        # macOS: Pillow escribe .icns; si fallara, en un Mac también vale
        # iconutil sobre un .iconset hecho con los PNG de arriba.
        try:
            base.save(ICONOS / "multidown.icns")
            print(f"  {(ICONOS / 'multidown.icns').relative_to(RAIZ)}")
        except Exception as error:  # noqa: BLE001 - se avisa y se sigue
            print(f"  AVISO: no pude generar el .icns ({error}). "
                  "En macOS puedes crearlo con iconutil.")

        # Android: icono normal y redondo por densidad.
        res = RAIZ / "platforms" / "android" / "res"
        for carpeta, tamano in MIPMAPS.items():
            guardar(tamano, res / carpeta / "ic_launcher.png")
            guardar(tamano, res / carpeta / "ic_launcher_round.png")

        # iOS: AppIcon de 1024 que declara Contents.json.
        guardar(
            1024,
            RAIZ / "platforms" / "ios" / "Assets.xcassets"
            / "AppIcon.appiconset" / "icon-1024.png",
        )

    print("Listo. Ya puedes compilar cualquier variante.")


if __name__ == "__main__":
    main()
