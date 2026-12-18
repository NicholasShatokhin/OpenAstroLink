#include "live_frame_item.h"
#include "mobile_oal_client.h"
#include <QPainter>

LiveFrameItem::LiveFrameItem(QQuickItem *parent)
    : QQuickPaintedItem(parent), preserveAspect_(true) {
    setAntialiasing(false);
#if QT_VERSION >= QT_VERSION_CHECK(5, 9, 0)
    setRenderTarget(QQuickPaintedItem::FramebufferObject);
#endif
}

QObject *LiveFrameItem::client() const { return client_.data(); }

void LiveFrameItem::setClient(QObject *object) {
    MobileOalClient *c = qobject_cast<MobileOalClient *>(object);
    if (client_ == c) return;
    if (client_) disconnect(client_, 0, this, 0);
    client_ = c;
    if (client_) connect(client_, &MobileOalClient::mainFrameChanged, this, [this]() { update(); });
    emit clientChanged();
    update();
}

void LiveFrameItem::setPreserveAspect(bool value) {
    if (preserveAspect_ == value) return;
    preserveAspect_ = value;
    emit preserveAspectChanged();
    update();
}

void LiveFrameItem::paint(QPainter *painter) {
    painter->fillRect(boundingRect(), Qt::black);
    if (!client_) return;
    const QImage image = client_->latestMainFrame();
    if (image.isNull()) return;
    QRectF target = boundingRect();
    if (preserveAspect_) {
        QSizeF fitted = image.size();
        fitted.scale(target.size(), Qt::KeepAspectRatio);
        target = QRectF(QPointF((width() - fitted.width()) * 0.5,
                               (height() - fitted.height()) * 0.5), fitted);
    }
    painter->setRenderHint(QPainter::SmoothPixmapTransform, false);
    painter->drawImage(target, image);
    client_->notifyFramePresented();
}
