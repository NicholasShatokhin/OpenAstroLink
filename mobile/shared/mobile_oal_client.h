#pragma once

#include <QObject>
#include <functional>
#include <QImage>
#include <QJsonObject>
#include <QMutex>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QTimer>
#include <QUrl>
#include <QWebSocket>

class MobileOalClient : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString baseUrl READ baseUrl WRITE setBaseUrl NOTIFY baseUrlChanged)
    Q_PROPERTY(bool connected READ connected NOTIFY connectionChanged)
    Q_PROPERTY(bool eventConnected READ eventConnected NOTIFY connectionChanged)
    Q_PROPERTY(bool videoConnected READ videoConnected NOTIFY connectionChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusMessageChanged)
    Q_PROPERTY(QString nodeId READ nodeId NOTIFY nodeInfoChanged)
    Q_PROPERTY(QString nodeVersion READ nodeVersion NOTIFY nodeInfoChanged)
    Q_PROPERTY(QString mainCameraName READ mainCameraName NOTIFY stateChanged)
    Q_PROPERTY(QString guideCameraName READ guideCameraName NOTIFY stateChanged)
    Q_PROPERTY(QString mountName READ mountName NOTIFY stateChanged)
    Q_PROPERTY(QString focuserName READ focuserName NOTIFY stateChanged)
    Q_PROPERTY(bool mainCameraConnected READ mainCameraConnected NOTIFY stateChanged)
    Q_PROPERTY(bool guideCameraConnected READ guideCameraConnected NOTIFY stateChanged)
    Q_PROPERTY(bool mountConnected READ mountConnected NOTIFY stateChanged)
    Q_PROPERTY(bool focuserConnected READ focuserConnected NOTIFY stateChanged)
    Q_PROPERTY(bool mountTracking READ mountTracking NOTIFY stateChanged)
    Q_PROPERTY(bool mountSlewing READ mountSlewing NOTIFY stateChanged)
    Q_PROPERTY(bool mountParked READ mountParked NOTIFY stateChanged)
    Q_PROPERTY(double mountRaDeg READ mountRaDeg NOTIFY stateChanged)
    Q_PROPERTY(double mountDecDeg READ mountDecDeg NOTIFY stateChanged)
    Q_PROPERTY(int focuserPosition READ focuserPosition NOTIFY stateChanged)
    Q_PROPERTY(bool focuserMoving READ focuserMoving NOTIFY stateChanged)
    Q_PROPERTY(bool liveViewRunning READ liveViewRunning NOTIFY liveViewChanged)
    Q_PROPERTY(QString liveOperationId READ liveOperationId NOTIFY liveViewChanged)
    Q_PROPERTY(bool serRecording READ serRecording NOTIFY liveViewChanged)
    Q_PROPERTY(QString lastSerPath READ lastSerPath NOTIFY liveViewChanged)
    Q_PROPERTY(qulonglong mainFrameRevision READ mainFrameRevision NOTIFY mainFrameChanged)
    Q_PROPERTY(double captureFps READ captureFps NOTIFY liveTelemetryChanged)
    Q_PROPERTY(double previewFps READ previewFps NOTIFY liveTelemetryChanged)
    Q_PROPERTY(double recordFps READ recordFps NOTIFY liveTelemetryChanged)
    Q_PROPERTY(double displayFps READ displayFps NOTIFY liveTelemetryChanged)
    Q_PROPERTY(qint64 previewDropped READ previewDropped NOTIFY liveTelemetryChanged)
    Q_PROPERTY(QString videoTransport READ videoTransport NOTIFY liveTelemetryChanged)

public:
    explicit MobileOalClient(QObject *parent = 0);

    QString baseUrl() const { return baseUrl_; }
    void setBaseUrl(const QString &url);
    bool connected() const { return connected_; }
    bool eventConnected() const { return events_.state() == QAbstractSocket::ConnectedState; }
    bool videoConnected() const { return video_.state() == QAbstractSocket::ConnectedState; }
    bool busy() const { return busy_; }
    QString statusMessage() const { return statusMessage_; }
    QString nodeId() const { return nodeId_; }
    QString nodeVersion() const { return nodeVersion_; }
    QString mainCameraName() const { return mainCameraName_; }
    QString guideCameraName() const { return guideCameraName_; }
    QString mountName() const { return mountName_; }
    QString focuserName() const { return focuserName_; }
    bool mainCameraConnected() const { return mainCameraConnected_; }
    bool guideCameraConnected() const { return guideCameraConnected_; }
    bool mountConnected() const { return mountConnected_; }
    bool focuserConnected() const { return focuserConnected_; }
    bool mountTracking() const { return mountTracking_; }
    bool mountSlewing() const { return mountSlewing_; }
    bool mountParked() const { return mountParked_; }
    double mountRaDeg() const { return mountRaDeg_; }
    double mountDecDeg() const { return mountDecDeg_; }
    int focuserPosition() const { return focuserPosition_; }
    bool focuserMoving() const { return focuserMoving_; }
    bool liveViewRunning() const { return !liveOperationId_.isEmpty(); }
    QString liveOperationId() const { return liveOperationId_; }
    bool serRecording() const { return serRecording_; }
    QString lastSerPath() const { return lastSerPath_; }
    qulonglong mainFrameRevision() const { return mainFrameRevision_; }
    double captureFps() const { return captureFps_; }
    double previewFps() const { return previewFps_; }
    double recordFps() const { return recordFps_; }
    double displayFps() const { return displayFps_; }
    qint64 previewDropped() const { return previewDropped_; }
    QString videoTransport() const { return videoTransport_; }

    QImage latestMainFrame() const;
    void notifyFramePresented();

    Q_INVOKABLE void connectNode();
    Q_INVOKABLE void disconnectNode();
    Q_INVOKABLE void refreshState();
    Q_INVOKABLE void startLiveView(double exposureSec, int gain, int binning,
                                   double previewFps, bool recordSer);
    Q_INVOKABLE void stopLiveView();
    Q_INVOKABLE void abortMount();
    Q_INVOKABLE void manualSlew(int axis1Direction, int axis2Direction, int rateLevel);
    Q_INVOKABLE void stopManualSlew();
    Q_INVOKABLE void setTracking(bool enabled, const QString &rate);
    Q_INVOKABLE void parkMount(bool parked);
    Q_INVOKABLE void moveFocusRelative(int delta);
    Q_INVOKABLE void haltFocuser();

signals:
    void baseUrlChanged();
    void connectionChanged();
    void busyChanged();
    void statusMessageChanged();
    void nodeInfoChanged();
    void stateChanged();
    void liveViewChanged();
    void mainFrameChanged();
    void liveTelemetryChanged();
    void logMessage(const QString &message);

private slots:
    void onEventText(const QString &message);
    void onVideoBinary(const QByteArray &message);

private:
    typedef std::function<void(bool, const QJsonObject &, const QString &)> JsonCallback;
    void requestJson(const QByteArray &method, const QString &path, const QJsonObject &body,
                     const JsonCallback &done, int timeoutMs = 10000);
    QUrl apiUrl(const QString &path) const;
    void openStreams(const QJsonObject &nodeInfo);
    void closeStreams();
    void applyState(const QJsonObject &state);
    void applyOperation(const QJsonObject &operation);
    void setBusy(bool value);
    void setStatus(const QString &message);
    void scheduleReconnect();
    void pollLiveOperationFinal(const QString &operationId, int attemptsLeft);

    QString baseUrl_;
    QUrl base_;
    QNetworkAccessManager http_;
    QWebSocket events_;
    QWebSocket video_;
    QTimer reconnectTimer_;
    QTimer displayFpsTimer_;
    bool connected_;
    bool busy_;
    QString statusMessage_;
    QString nodeId_;
    QString nodeVersion_;
    QString mainCameraName_;
    QString guideCameraName_;
    QString mountName_;
    QString focuserName_;
    bool mainCameraConnected_;
    bool guideCameraConnected_;
    bool mountConnected_;
    bool focuserConnected_;
    bool mountTracking_;
    bool mountSlewing_;
    bool mountParked_;
    double mountRaDeg_;
    double mountDecDeg_;
    int focuserPosition_;
    bool focuserMoving_;
    QString liveOperationId_;
    bool serRecording_;
    QString lastSerPath_;
    mutable QMutex frameMutex_;
    QImage mainFrame_;
    qulonglong mainFrameRevision_;
    double captureFps_;
    double previewFps_;
    double recordFps_;
    double displayFps_;
    qint64 previewDropped_;
    QString videoTransport_;
    int displayedFramesWindow_;
};
