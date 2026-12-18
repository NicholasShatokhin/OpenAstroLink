#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QCoreApplication>

#include "../shared/mobile_oal_client.h"
#include "../shared/live_frame_item.h"

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("OpenAstroLink"));
    QCoreApplication::setApplicationName(QStringLiteral("OpenAstroLink Mobile"));

    qmlRegisterType<LiveFrameItem>("OpenAstroLink.Mobile", 1, 0, "LiveFrame");
    MobileOalClient client;

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("oalClient"), &client);
    engine.loadFromModule("OpenAstroLink.Mobile.Android", "Main");
    if (engine.rootObjects().isEmpty()) return 1;
    return app.exec();
}
