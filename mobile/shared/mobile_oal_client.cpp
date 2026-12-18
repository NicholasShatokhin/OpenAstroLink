#include "mobile_oal_client.h"

#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkRequest>
#include <QPointer>
#include <QtEndian>

namespace {
QString normalizedBase(const QString &input) {
    QString s = input.trimmed();
    if (s.isEmpty()) s = QStringLiteral("http://127.0.0.1:8080");
    if (!s.contains(QLatin1String("://"))) s.prepend(QLatin1String("http://"));
    while (s.endsWith(QLatin1Char('/'))) s.chop(1);
    if (s.endsWith(QLatin1String("/api/v1"))) s.chop(7);
    return s;
}

QString apiErrorMessage(const QJsonObject &root, const QString &fallback) {
    const QJsonObject error = root.value(QStringLiteral("error")).toObject();
    const QString message = error.value(QStringLiteral("message")).toString();
    return message.isEmpty() ? fallback : message;
}
}

MobileOalClient::MobileOalClient(QObject *parent)
    : QObject(parent), baseUrl_(QStringLiteral("http://127.0.0.1:8080")),
      connected_(false), busy_(false), mainCameraConnected_(false),
      guideCameraConnected_(false), mountConnected_(false), focuserConnected_(false),
      mountTracking_(false), mountSlewing_(false), mountParked_(false), mountRaDeg_(0.0),
      mountDecDeg_(0.0), focuserPosition_(0), focuserMoving_(false), serRecording_(false),
      mainFrameRevision_(0), captureFps_(0.0), previewFps_(0.0), recordFps_(0.0),
      displayFps_(0.0), previewDropped_(0), displayedFramesWindow_(0) {
    base_ = QUrl(baseUrl_);
    reconnectTimer_.setInterval(2500);
    reconnectTimer_.setSingleShot(false);
    displayFpsTimer_.setInterval(1000);
    displayFpsTimer_.setSingleShot(false);

    connect(&events_, &QWebSocket::textMessageReceived, this, &MobileOalClient::onEventText);
    connect(&video_, &QWebSocket::binaryMessageReceived, this, &MobileOalClient::onVideoBinary);
    connect(&events_, &QWebSocket::connected, this, [this]() {
        emit connectionChanged();
        setStatus(QStringLiteral("Event stream connected"));
    });
    connect(&video_, &QWebSocket::connected, this, [this]() {
        emit connectionChanged();
        videoTransport_ = QStringLiteral("websocket-oalv1");
        emit liveTelemetryChanged();
    });
    connect(&events_, &QWebSocket::disconnected, this, [this]() {
        emit connectionChanged();
        if (connected_) scheduleReconnect();
    });
    connect(&video_, &QWebSocket::disconnected, this, [this]() {
        emit connectionChanged();
        if (connected_) scheduleReconnect();
    });
    connect(&reconnectTimer_, &QTimer::timeout, this, [this]() {
        if (!connected_) { reconnectTimer_.stop(); return; }
        if (events_.state() == QAbstractSocket::UnconnectedState ||
            video_.state() == QAbstractSocket::UnconnectedState) {
            requestJson("GET", QStringLiteral("node/info"), QJsonObject(),
                        [this](bool ok, const QJsonObject &data, const QString &) {
                if (ok) openStreams(data);
            }, 3000);
        } else {
            reconnectTimer_.stop();
        }
    });
    connect(&displayFpsTimer_, &QTimer::timeout, this, [this]() {
        displayFps_ = double(displayedFramesWindow_);
        displayedFramesWindow_ = 0;
        emit liveTelemetryChanged();
    });
    displayFpsTimer_.start();
}

void MobileOalClient::setBaseUrl(const QString &url) {
    const QString n = normalizedBase(url);
    if (n == baseUrl_) return;
    baseUrl_ = n;
    base_ = QUrl(baseUrl_);
    emit baseUrlChanged();
}

QImage MobileOalClient::latestMainFrame() const {
    QMutexLocker locker(&frameMutex_);
    return mainFrame_;
}

QUrl MobileOalClient::apiUrl(const QString &path) const {
    QUrl u = base_;
    QString p = u.path();
    while (p.endsWith(QLatin1Char('/'))) p.chop(1);
    p += QStringLiteral("/api/v1/") + path;
    u.setPath(p);
    return u;
}

void MobileOalClient::setBusy(bool value) {
    if (busy_ == value) return;
    busy_ = value;
    emit busyChanged();
}

void MobileOalClient::setStatus(const QString &message) {
    if (statusMessage_ == message) return;
    statusMessage_ = message;
    emit statusMessageChanged();
    emit logMessage(message);
}

void MobileOalClient::requestJson(const QByteArray &method, const QString &path,
                                  const QJsonObject &body, const JsonCallback &done,
                                  int timeoutMs) {
    QNetworkRequest req(apiUrl(path));
    req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    QNetworkReply *reply = 0;
    if (method == "GET") reply = http_.get(req);
    else {
        const QByteArray payload = QJsonDocument(body).toJson(QJsonDocument::Compact);
        if (method == "POST") reply = http_.post(req, payload);
        else reply = http_.sendCustomRequest(req, method, payload);
    }
    if (!reply) { done(false, QJsonObject(), QStringLiteral("Could not create HTTP request")); return; }

    QTimer *timer = new QTimer(reply);
    timer->setSingleShot(true);
    timer->setInterval(timeoutMs);
    connect(timer, &QTimer::timeout, reply, [reply]() { reply->abort(); });
    timer->start();

    connect(reply, &QNetworkReply::finished, this, [reply, done]() {
        const QByteArray bytes = reply->readAll();
        const QString transportError = reply->error() == QNetworkReply::NoError
            ? QString() : reply->errorString();
        QJsonParseError parseError;
        const QJsonDocument doc = QJsonDocument::fromJson(bytes, &parseError);
        const QJsonObject root = doc.isObject() ? doc.object() : QJsonObject();
        const bool envelopeOk = !root.isEmpty() && root.value(QStringLiteral("ok")).toBool(false);
        if (reply->error() != QNetworkReply::NoError || !envelopeOk) {
            QString fallback = transportError;
            if (fallback.isEmpty()) {
                fallback = parseError.error == QJsonParseError::NoError
                    ? QStringLiteral("OAL request failed") : parseError.errorString();
            }
            done(false, QJsonObject(), apiErrorMessage(root, fallback));
        } else {
            done(true, root.value(QStringLiteral("data")).toObject(), QString());
        }
        reply->deleteLater();
    });
}

void MobileOalClient::connectNode() {
    if (busy_) return;
    setBusy(true);
    setStatus(QStringLiteral("Connecting to %1 …").arg(baseUrl_));
    requestJson("GET", QStringLiteral("node/info"), QJsonObject(),
                [this](bool ok, const QJsonObject &data, const QString &error) {
        setBusy(false);
        if (!ok) {
            connected_ = false;
            closeStreams();
            setStatus(QStringLiteral("Connection failed: %1").arg(error));
            emit connectionChanged();
            return;
        }
        connected_ = true;
        nodeId_ = data.value(QStringLiteral("nodeId")).toString();
        nodeVersion_ = data.value(QStringLiteral("version")).toString();
        emit nodeInfoChanged();
        emit connectionChanged();
        openStreams(data);
        refreshState();
        setStatus(QStringLiteral("Connected to %1").arg(nodeId_.isEmpty() ? baseUrl_ : nodeId_));
    }, 5000);
}

void MobileOalClient::disconnectNode() {
    connected_ = false;
    reconnectTimer_.stop();
    closeStreams();
    setStatus(QStringLiteral("Disconnected"));
    emit connectionChanged();
}

void MobileOalClient::openStreams(const QJsonObject &nodeInfo) {
    if (!connected_ || !nodeInfo.value(QStringLiteral("wsRunning")).toBool(false)) return;
    QUrl ws = base_;
    ws.setScheme(ws.scheme() == QLatin1String("https") ? QStringLiteral("wss") : QStringLiteral("ws"));
    ws.setPort(nodeInfo.value(QStringLiteral("wsPort")).toInt(8090));
    if (events_.state() == QAbstractSocket::UnconnectedState) {
        QUrl e = ws; e.setPath(QStringLiteral("/events")); events_.open(e);
    }
    if (video_.state() == QAbstractSocket::UnconnectedState) {
        QUrl v = ws; v.setPath(QStringLiteral("/video")); video_.open(v);
    }
}

void MobileOalClient::closeStreams() {
    events_.close();
    video_.close();
    emit connectionChanged();
}

void MobileOalClient::scheduleReconnect() {
    if (!reconnectTimer_.isActive()) reconnectTimer_.start();
}

void MobileOalClient::refreshState() {
    if (!connected_) return;
    requestJson("GET", QStringLiteral("state"), QJsonObject(),
                [this](bool ok, const QJsonObject &data, const QString &error) {
        if (ok) applyState(data);
        else setStatus(QStringLiteral("State refresh failed: %1").arg(error));
    }, 4000);
}

void MobileOalClient::applyState(const QJsonObject &state) {
    mainCameraConnected_ = guideCameraConnected_ = mountConnected_ = focuserConnected_ = false;
    mainCameraName_.clear(); guideCameraName_.clear(); mountName_.clear(); focuserName_.clear();
    const QJsonArray devices = state.value(QStringLiteral("devices")).toArray();
    for (int i = 0; i < devices.size(); ++i) {
        const QJsonObject d = devices.at(i).toObject();
        if (!d.value(QStringLiteral("connected")).toBool(false)) continue;
        const QString type = d.value(QStringLiteral("type")).toString();
        const QString role = d.value(QStringLiteral("role")).toString(QStringLiteral("main"));
        const QString name = d.value(QStringLiteral("name")).toString();
        if (type == QLatin1String("camera") && role == QLatin1String("guide")) {
            guideCameraConnected_ = true; guideCameraName_ = name;
        } else if (type == QLatin1String("camera")) {
            mainCameraConnected_ = true; mainCameraName_ = name;
        } else if (type == QLatin1String("mount")) {
            mountConnected_ = true; mountName_ = name;
        } else if (type == QLatin1String("focuser")) {
            focuserConnected_ = true; focuserName_ = name;
        }
    }
    const QJsonObject mount = state.value(QStringLiteral("mount")).toObject();
    if (!mount.isEmpty()) {
        mountTracking_ = mount.value(QStringLiteral("tracking")).toBool(false);
        mountSlewing_ = mount.value(QStringLiteral("slewing")).toBool(false);
        mountParked_ = mount.value(QStringLiteral("parked")).toBool(false);
        mountRaDeg_ = mount.value(QStringLiteral("raDeg")).toDouble(0.0);
        mountDecDeg_ = mount.value(QStringLiteral("decDeg")).toDouble(0.0);
    }
    const QJsonObject focuser = state.value(QStringLiteral("focuser")).toObject();
    if (!focuser.isEmpty()) {
        focuserPosition_ = focuser.value(QStringLiteral("position")).toInt();
        focuserMoving_ = focuser.value(QStringLiteral("moving")).toBool(false);
    }
    const QJsonArray operations = state.value(QStringLiteral("operations")).toArray();
    for (int i = 0; i < operations.size(); ++i) applyOperation(operations.at(i).toObject());
    emit stateChanged();
}

void MobileOalClient::applyOperation(const QJsonObject &operation) {
    const QString kind = operation.value(QStringLiteral("kind")).toString();
    const QString id = operation.value(QStringLiteral("id")).toString();
    if (kind != QLatin1String("camera.live-view")) return;
    const QJsonObject detail = operation.value(QStringLiteral("progressDetail")).toObject();
    if (!detail.isEmpty()) {
        captureFps_ = detail.value(QStringLiteral("captureFps")).toDouble(captureFps_);
        previewFps_ = detail.value(QStringLiteral("previewFps")).toDouble(previewFps_);
        recordFps_ = detail.value(QStringLiteral("recordFps")).toDouble(recordFps_);
        previewDropped_ = qint64(detail.value(QStringLiteral("previewDropped")).toDouble(double(previewDropped_)));
        const QString transport = detail.value(QStringLiteral("transport")).toString();
        if (!transport.isEmpty()) videoTransport_ = transport;
        emit liveTelemetryChanged();
    }
    const QString state = operation.value(QStringLiteral("state")).toString();
    if (!id.isEmpty() && liveOperationId_.isEmpty() && (state == QLatin1String("running") || state == QLatin1String("queued"))) {
        liveOperationId_ = id;
        emit liveViewChanged();
    }
    if (!liveOperationId_.isEmpty() && id == liveOperationId_ &&
        (state == QLatin1String("cancelled") || state == QLatin1String("failed") || state == QLatin1String("succeeded"))) {
        const QJsonObject result = operation.value(QStringLiteral("result")).toObject();
        const QString path = result.value(QStringLiteral("serPath")).toString();
        if (!path.isEmpty()) lastSerPath_ = path;
        liveOperationId_.clear();
        serRecording_ = false;
        emit liveViewChanged();
        setStatus(lastSerPath_.isEmpty() ? QStringLiteral("Live View stopped")
                                        : QStringLiteral("SER saved: %1").arg(lastSerPath_));
    }
}

void MobileOalClient::onEventText(const QString &message) {
    const QJsonDocument doc = QJsonDocument::fromJson(message.toUtf8());
    if (!doc.isObject()) return;
    const QJsonObject root = doc.object();
    const QString type = root.value(QStringLiteral("type")).toString();
    const QJsonObject payload = root.value(QStringLiteral("payload")).toObject();
    if (type == QLatin1String("state")) applyState(payload);
    else if (type == QLatin1String("operation")) applyOperation(payload);
}

void MobileOalClient::notifyFramePresented() {
    ++displayedFramesWindow_;
}

void MobileOalClient::onVideoBinary(const QByteArray &message) {
    if (message.size() < 10 || message.left(4) != QByteArray("OALV") || quint8(message.at(4)) != 1) return;
    const quint8 role = quint8(message.at(5));
    const uchar *p = reinterpret_cast<const uchar *>(message.constData() + 6);
    const quint32 headerLength = qFromBigEndian<quint32>(p);
    if (headerLength > quint32(message.size() - 10)) return;
    const QByteArray headerBytes = message.mid(10, int(headerLength));
    const QByteArray jpeg = message.mid(10 + int(headerLength));
    const QJsonDocument headerDoc = QJsonDocument::fromJson(headerBytes);
    if (!headerDoc.isObject()) return;
    const QJsonObject stats = headerDoc.object();
    QImage frame = QImage::fromData(jpeg, "JPEG");
    if (frame.isNull()) return;

    captureFps_ = stats.value(QStringLiteral("captureFps")).toDouble(captureFps_);
    previewFps_ = stats.value(QStringLiteral("previewFps")).toDouble(previewFps_);
    recordFps_ = stats.value(QStringLiteral("recordFps")).toDouble(recordFps_);
    previewDropped_ = qint64(stats.value(QStringLiteral("previewDropped")).toDouble(double(previewDropped_)));
    videoTransport_ = QStringLiteral("websocket-oalv1");
    emit liveTelemetryChanged();

    if (role == 0) {
        {
            QMutexLocker locker(&frameMutex_);
            mainFrame_ = frame;
            ++mainFrameRevision_;
        }
        emit mainFrameChanged();
    }
}

void MobileOalClient::startLiveView(double exposureSec, int gain, int binning,
                                    double previewFps, bool recordSer) {
    if (!connected_ || busy_) return;
    setBusy(true);
    QJsonObject body;
    body.insert(QStringLiteral("exposureSec"), qMax(0.00001, exposureSec));
    body.insert(QStringLiteral("gain"), gain);
    body.insert(QStringLiteral("binX"), qMax(1, binning));
    body.insert(QStringLiteral("binY"), qMax(1, binning));
    body.insert(QStringLiteral("captureFpsLimit"), 0.0);
    body.insert(QStringLiteral("previewFpsLimit"), qMax(0.0, previewFps));
    body.insert(QStringLiteral("previewJpegQuality"), 82);
    body.insert(QStringLiteral("previewMaxWidth"), 1280);
    body.insert(QStringLiteral("recordSer"), recordSer);
    requestJson("POST", QStringLiteral("cameras/main/live-view"), body,
                [this, recordSer](bool ok, const QJsonObject &data, const QString &error) {
        setBusy(false);
        if (!ok) { setStatus(QStringLiteral("Live View failed: %1").arg(error)); return; }
        liveOperationId_ = data.value(QStringLiteral("id")).toString();
        serRecording_ = recordSer;
        lastSerPath_.clear();
        emit liveViewChanged();
        setStatus(recordSer ? QStringLiteral("Live View + SER started") : QStringLiteral("Live View started"));
    }, 10000);
}

void MobileOalClient::stopLiveView() {
    if (liveOperationId_.isEmpty() || busy_) return;
    const QString operationId = liveOperationId_;
    setBusy(true);
    requestJson("POST", QStringLiteral("operations/%1/cancel").arg(operationId), QJsonObject(),
                [this](bool ok, const QJsonObject &data, const QString &error) {
        setBusy(false);
        if (!ok) { setStatus(QStringLiteral("Stop Live View failed: %1").arg(error)); return; }
        Q_UNUSED(data);
        setStatus(QStringLiteral("Stopping Live View …"));
        pollLiveOperationFinal(operationId, 20);
    }, 12000);
}

void MobileOalClient::pollLiveOperationFinal(const QString &operationId, int attemptsLeft) {
    if (operationId.isEmpty() || attemptsLeft <= 0 || liveOperationId_ != operationId) return;
    QTimer::singleShot(250, this, [this, operationId, attemptsLeft]() {
        requestJson("GET", QStringLiteral("operations/%1").arg(operationId), QJsonObject(),
                    [this, operationId, attemptsLeft](bool ok, const QJsonObject &data, const QString &) {
            if (!ok || liveOperationId_ != operationId) return;
            const QString state = data.value(QStringLiteral("state")).toString();
            applyOperation(data);
            if (state != QLatin1String("cancelled") && state != QLatin1String("failed") &&
                state != QLatin1String("succeeded"))
                pollLiveOperationFinal(operationId, attemptsLeft - 1);
        }, 3000);
    });
}

void MobileOalClient::abortMount() {
    requestJson("POST", QStringLiteral("mounts/main/abort"), QJsonObject(),
                [this](bool ok, const QJsonObject &, const QString &error) {
        setStatus(ok ? QStringLiteral("Mount STOP sent") : QStringLiteral("Mount STOP failed: %1").arg(error));
    }, 4000);
}

void MobileOalClient::manualSlew(int axis1Direction, int axis2Direction, int rateLevel) {
    QJsonObject body;
    body.insert(QStringLiteral("axis1Direction"), qBound(-1, axis1Direction, 1));
    body.insert(QStringLiteral("axis2Direction"), qBound(-1, axis2Direction, 1));
    body.insert(QStringLiteral("rateLevel"), qBound(0, rateLevel, 9));
    requestJson("POST", QStringLiteral("mounts/main/manual-slew"), body,
                [this](bool ok, const QJsonObject &, const QString &error) {
        if (!ok) setStatus(QStringLiteral("Manual slew failed: %1").arg(error));
    }, 4000);
}

void MobileOalClient::stopManualSlew() { manualSlew(0, 0, 0); }

void MobileOalClient::setTracking(bool enabled, const QString &rate) {
    QJsonObject body; body.insert(QStringLiteral("enabled"), enabled); body.insert(QStringLiteral("rate"), rate);
    requestJson("POST", QStringLiteral("mounts/main/tracking"), body,
                [this](bool ok, const QJsonObject &, const QString &error) {
        if (!ok) setStatus(QStringLiteral("Tracking change failed: %1").arg(error)); else refreshState();
    }, 5000);
}

void MobileOalClient::parkMount(bool parked) {
    QJsonObject body; body.insert(QStringLiteral("parked"), parked);
    requestJson("POST", QStringLiteral("mounts/main/park"), body,
                [this](bool ok, const QJsonObject &, const QString &error) {
        if (!ok) setStatus(QStringLiteral("Park command failed: %1").arg(error)); else refreshState();
    }, 10000);
}

void MobileOalClient::moveFocusRelative(int delta) {
    QJsonObject body; body.insert(QStringLiteral("delta"), delta);
    requestJson("POST", QStringLiteral("focusers/main/move-relative"), body,
                [this](bool ok, const QJsonObject &, const QString &error) {
        if (!ok) setStatus(QStringLiteral("Focus move failed: %1").arg(error)); else refreshState();
    }, 10000);
}

void MobileOalClient::haltFocuser() {
    requestJson("POST", QStringLiteral("focusers/main/halt"), QJsonObject(),
                [this](bool ok, const QJsonObject &, const QString &error) {
        if (!ok) setStatus(QStringLiteral("Focuser halt failed: %1").arg(error)); else refreshState();
    }, 5000);
}
