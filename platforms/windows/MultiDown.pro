include(../../shared/multidown.pri)
win32 {
    # Icono opcional: si aún no generaste los binarios desde el SVG
    # (scripts/generar-iconos.py), la app compila igual sin icono.
    exists(../../shared/assets/icon/multidown.ico) {
        RC_ICONS = ../../shared/assets/icon/multidown.ico
    }
    QMAKE_TARGET_COMPANY = "Randolo"
    QMAKE_TARGET_PRODUCT = "MultiDown"
    QMAKE_TARGET_DESCRIPTION = "MultiDown - descargador de musica y video"
    QMAKE_TARGET_COPYRIGHT = "Copyright (c) 2026 Randolo"
}
