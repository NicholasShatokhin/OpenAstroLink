#pragma once

#include <QQuickPaintedItem>
#include <QPointer>

class MobileOalClient;

class LiveFrameItem : public QQuickPaintedItem {
    Q_OBJECT
    Q_PROPERTY(QObject *client READ client WRITE setClient NOTIFY clientChanged)
    Q_PROPERTY(bool preserveAspect READ preserveAspect WRITE setPreserveAspect NOTIFY preserveAspectChanged)
public:
    explicit LiveFrameItem(QQuickItem *parent = 0);
    QObject *client() const;
    void setClient(QObject *client);
    bool preserveAspect() const { return preserveAspect_; }
    void setPreserveAspect(bool value);
    void paint(QPainter *painter) override;
signals:
    void clientChanged();
    void preserveAspectChanged();
private:
    QPointer<MobileOalClient> client_;
    bool preserveAspect_;
};
