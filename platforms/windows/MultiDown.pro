include(../../shared/multidown.pri)
win32 {
    # El código lleva acentos y emojis en literales: sin esto MSVC
    # interpreta el fuente en la página de códigos local y falla.
    QMAKE_CXXFLAGS += /utf-8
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
