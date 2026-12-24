include(../../shared/multidown.pri)
ios {
    QMAKE_INFO_PLIST = Info.plist
    QMAKE_ASSET_CATALOGS += Assets.xcassets
    QMAKE_ASSET_CATALOGS_APP_ICON = AppIcon
    QMAKE_BUNDLE_IDENTIFIER = com.randolo.multidown
    QMAKE_IOS_DEPLOYMENT_TARGET = 15.0
}
