include(../../shared/multidown.pri)
android {
    ANDROID_PACKAGE_SOURCE_DIR = $$PWD
    ANDROID_MIN_SDK_VERSION = 26
    ANDROID_TARGET_SDK_VERSION = 34
    # Los binarios nativos del motor van en libs/<abi>/ como lib*.so
    # ejecutables (ver README de esta carpeta).
    ANDROID_EXTRA_LIBS += $$files($$PWD/libs/$$ANDROID_TARGET_ARCH/*.so)
}
