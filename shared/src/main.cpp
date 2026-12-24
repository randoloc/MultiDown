#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QUrl>
#include <QQuickStyle>

#include "Descargador.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("MultiDown"));
    app.setOrganizationName(QStringLiteral("Randolo"));

    // Estilo base neutro: todo el aspecto lo pone el QML (tema oscuro propio).
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    Descargador descargador;

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("descargador"),
                                             &descargador);
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed,
        &app, [] { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);
    // Con qmake el QML va en recursos (qml.qrc), no como módulo CMake.
    engine.load(QUrl(QStringLiteral("qrc:/qml/Main.qml")));

    return app.exec();
}
