include(../../shared/multidown.pri)
macx {
    QMAKE_MACOSX_DEPLOYMENT_TARGET = 12.0
    QMAKE_BUNDLE = MultiDown
    QMAKE_INFO_PLIST = Info.plist
    # Icono opcional: si aún no generaste los binarios desde el SVG
    # (scripts/generar-iconos.py), la app compila igual sin icono.
    exists(../../shared/assets/icon/multidown.icns) {
        ICON = ../../shared/assets/icon/multidown.icns
    }
}
