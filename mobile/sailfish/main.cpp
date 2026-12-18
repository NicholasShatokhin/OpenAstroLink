#include <sailfishapp.h>
#include <QQmlContext>
#include <QQuickView>
#include <QCoreApplication>

#include "../shared/mobile_oal_client.h"
#include "../shared/live_frame_item.h"

int main(int argc, char *argv[]) {
    QGuiApplication *app = SailfishApp::application(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("OpenAstroLink"));
    QCoreApplication::setApplicationName(QStringLiteral("OpenAstroLink"));

    qmlRegisterType<LiveFrameItem>("OpenAstroLink.Mobile", 1, 0, "LiveFrame");
    MobileOalClient client;

    QQuickView *view = SailfishApp::createView();
    view->rootContext()->setContextProperty(QStringLiteral("oalClient"), &client);
    view->setSource(SailfishApp::pathTo(QStringLiteral("qml/Main.qml")));
    view->showFullScreen();
    const int rc = app->exec();
    delete view;
    delete app;
    return rc;
}
