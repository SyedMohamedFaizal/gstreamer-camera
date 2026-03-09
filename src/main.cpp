#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include "StreamBackend.h"

int main(int argc, char* argv[]) {
  QGuiApplication app(argc, argv);
  app.setApplicationName("Vikra Deep Cam Desktop");
  app.setOrganizationName("Vikra");

  QQmlApplicationEngine engine;
  StreamBackend backend;
  engine.rootContext()->setContextProperty("streamBackend", &backend);

  const QUrl url(QStringLiteral("qrc:/qml/Main.qml"));
  QObject::connect(
      &engine,
      &QQmlApplicationEngine::objectCreated,
      &app,
      [url](QObject* obj, const QUrl& objUrl) {
        if (!obj && objUrl == url) {
          QCoreApplication::exit(-1);
        }
      },
      Qt::QueuedConnection);

  engine.load(url);
  return app.exec();
}

