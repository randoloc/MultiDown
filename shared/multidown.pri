# Núcleo compartido por las 4 variantes (macOS, Windows, Android, iOS).
QT += core gui qml quick quickcontrols2 network
CONFIG += c++17
TEMPLATE = app
TARGET = MultiDown
VERSION = 1.4.0
INCLUDEPATH += $$PWD/src
SOURCES += $$PWD/src/main.cpp $$PWD/src/Descargador.cpp
HEADERS += $$PWD/src/Descargador.h
RESOURCES += $$PWD/qml.qrc
DEFINES += QT_DEPRECATED_WARNINGS
