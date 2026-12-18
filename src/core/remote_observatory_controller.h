#pragma once

#include "backends/http_json_client.h"
#include "core/observatory_controller.h"
#include <QUrl>
#include <QWebSocket>
#include <QTimer>
#include <QBitArray>
#include <QVector>
#include <atomic>
#ifdef OAS_HAVE_WEBRTC
#include <rtc/rtc.h>
#endif

namespace oas {

class RemoteObservatoryController final : public ObservatoryController {
    Q_OBJECT
public:
    explicit RemoteObservatoryController(QUrl nodeBase, QObject *parent = nullptr);
    ~RemoteObservatoryController() override;

    bool probe(QString *error = nullptr);

    QString controlMode() const override { return "remote-node"; }
    QString endpointDescription() const override { return base_.toString(); }
    bool isRemote() const override { return true; }

    TelescopeProfile profile() const override;
    void setProfile(const TelescopeProfile &profile) override;
    QStringList cameraBackends() const override;
    QStringList mountBackends() const override;
    QStringList focuserBackends() const override;
    QStringList solverBackends() const override;
    bool selectSolver(const QString &name, QString *error = nullptr) override;
    bool loadCatalog(const QString &path, QString *error = nullptr) override;
    bool loadNeuralModel(const QString &path, QString *error = nullptr) override;

    bool connectCamera(const QString &backend,const QString &endpoint,QString *error=nullptr) override;
    bool connectGuideCamera(const QString &backend,const QString &endpoint,QString *error=nullptr) override;
    bool connectMount(const QString &backend,const QString &endpoint,QString *error=nullptr) override;
    bool connectFocuser(const QString &backend,const QString &endpoint,QString *error=nullptr) override;
    bool disconnectCamera(QString *error=nullptr) override;
    bool disconnectGuideCamera(QString *error=nullptr) override;
    bool disconnectMount(QString *error=nullptr) override;
    bool disconnectFocuser(QString *error=nullptr) override;
    bool disconnectAll(QString *error=nullptr) override;

    bool capture(const ExposureRequest &request,CameraFrame *out=nullptr,QString *error=nullptr) override;
    QString startCapture(const ExposureRequest &request,QString *error=nullptr) override;
    QString startGuideCapture(const ExposureRequest &request,QString *error=nullptr) override;
    QString startLiveView(const LiveViewRequest &request,QString *error=nullptr) override;
    QString startGuideLiveView(const LiveViewRequest &request,QString *error=nullptr) override;
    SolveResult solveLast(const SolveHint &hint={}) override;
    QString startAdaptiveSolve(const AdaptiveSolveRequest &request,QString *error=nullptr) override;
    AutofocusResult autofocus(const AutofocusRequest &request) override;
    QString startAutofocus(const AutofocusRequest &request,QString *error=nullptr) override;
    bool cancelOperation(const QString &operationId,QString *error=nullptr) override;
    QJsonObject operation(const QString &operationId,QString *error=nullptr) const override;
    QJsonArray operations(bool activeOnly=false) const override;
    FrameMotion estimateLastMotion() override;
    void requestSystemLocation() override;

    bool slewMount(const EquatorialCoord &target,QString *error=nullptr) override;
    bool abortMountMotion(QString *error=nullptr) override;
    bool syncMount(const EquatorialCoord &target,QString *error=nullptr) override;
    bool mountStatus(MountStatus &status,QString *error=nullptr) const override;
    bool focuserStatus(FocuserStatus &status,QString *error=nullptr) const override;
    bool moveFocuser(int position,QString *error=nullptr) override;
    bool haltFocuser(QString *error=nullptr) override;
    bool setMountTracking(bool enabled,TrackingRate rate=TrackingRate::Sidereal,QString *error=nullptr) override;
    bool setMountSiteTime(const ObserverLocation &site,const QDateTime &utc,QString *error=nullptr) override;
    bool parkMount(bool parked,QString *error=nullptr) override;
    bool setCurrentMountAsPark(QString *error=nullptr) override;
    bool pulseGuide(GuideDirection direction,int durationMs,QString *error=nullptr) override;
    bool manualMountSlew(int axis1Direction,int axis2Direction,int rateLevel,QString *error=nullptr) override;
    bool nudgeMountAxes(int axis1Direction,int axis2Direction,int rateLevel,int durationMs,QString *error=nullptr) override;

    GuidingStatus startGuiding() override;
    GuidingStatus stopGuiding() override;
    GuidingStatus guideUsingLastSolve() override;
    GuidingStatus guidingStatus() const override;

    void clearPolarSamples() override;
    bool addPolarSample(QString *error=nullptr) override;
    bool slewPolarRaOffset(double deltaDeg,QString *error=nullptr) override;
    PolarAlignmentResult estimatePolarAlignment() override;
    QString startPolarAlignment(const PolarAlignmentRunRequest &request, QString *error = nullptr) override;

    void clearAssistedPolarSamples() override;
    bool addAssistedPolarTargetSample(const EquatorialCoord &target, QString *error = nullptr) override;
    bool addAssistedPolarSolvedSample(QString *error = nullptr) override;
    AssistedPolarResult estimateAssistedPolarAlignment() override;
    int assistedPolarSampleCount() const override { return assistedPolarSampleCount_; }
    bool captureObservableSkyCorner(int corner, QString *error = nullptr) override;
    bool clearObservableSkyRegion(QString *error = nullptr) override;

    bool setObservationPlan(const ObservationPlan &plan,QString *error=nullptr) override;
    ObservationPlan observationPlan() const override;
    bool setSessionPlan(const QString &name,const std::vector<SessionTarget> &targets,
                        QString *error=nullptr) override;
    bool startSession(QString *error=nullptr) override;
    void stopSession() override;
    SessionStatus sessionStatus() const override;

    const CameraFrame &lastFrame() const override{return lastFrame_;}
    const CameraFrame &lastGuideFrame() const override{return lastGuideFrame_;}
    const SolveResult &lastSolve() const override{return lastSolve_;}
    const SkyFrame &lastSolvedFrame() const override{return lastSolvedFrame_;}

    bool startOalServer(quint16,bool,quint16,QString *error=nullptr) override;
    void stopOalServer() override;
    bool oalRunning() const override{return true;}
    bool startStellariumServer(quint16 port,QString *error=nullptr) override;
    void stopStellariumServer() override;
    bool stellariumRunning() const override{return stellariumRunning_;}
    quint16 stellariumPort() const override{return stellariumPort_;}
    bool refreshNativeDiscovery(QString *error=nullptr) override;
    QJsonArray availableSerialPorts() const override;
    QString nativeSerialPortOverride(const QString &driverId) const override;
    bool setNativeSerialPortOverride(const QString &driverId,const QString &port,QString *error=nullptr) override;
    void refreshState() override;

private slots:
    void onWsText(const QString &message);
    void onWsBinary(const QByteArray &message);
#ifdef OAS_HAVE_WEBRTC
    void onWebRtcSignal(const QString &message);
#endif

private:
    QUrl api(const QString &path) const;
    bool accepted(const HttpJsonClient::Reply &reply,QJsonValue *data=nullptr,QString *error=nullptr) const;
    bool refreshMetadata(QString *error=nullptr) const;
    void updateBackendCatalogFromState(const QJsonObject &state) const;
    void openEventStream(const QJsonObject &nodeInfo);
    void consumeVideoPacket(const QByteArray &message,const QString &networkTransport);
#ifdef OAS_HAVE_WEBRTC
    struct WebRtcReassembly {quint64 sequence{0};quint32 totalLength{0};quint16 fragmentCount{0};QVector<QByteArray> fragments;QBitArray received;int receivedCount{0};};
    bool ensureWebRtcPeer();
    void stopWebRtcPeer();
    void sendWebRtcSignal(const QJsonObject &message);
    void handleWebRtcFragment(const QByteArray &message);
    void updateVideoFallback();
    static void rtcLocalDescriptionCallback(int pc,const char *sdp,const char *type,void *ptr);
    static void rtcLocalCandidateCallback(int pc,const char *candidate,const char *mid,void *ptr);
    static void rtcDataChannelCallback(int pc,int dc,void *ptr);
    static void rtcDataOpenCallback(int dc,void *ptr);
    static void rtcDataClosedCallback(int dc,void *ptr);
    static void rtcDataErrorCallback(int dc,const char *error,void *ptr);
    static void rtcDataMessageCallback(int dc,const char *message,int size,void *ptr);
#endif
    static SolveResult parseSolve(const QJsonObject &o);
    static AutofocusResult parseAutofocus(const QJsonObject &o);
    static GuidingStatus parseGuiding(const QJsonObject &o);
    static SessionStatus parseSession(const QJsonObject &o);
    static PolarAlignmentResult parsePolar(const QJsonObject &o);
    static QImage toQImage(const cv::Mat &image);
    bool fetchFramePreview(const QString &frameId,CameraFrame *out=nullptr,QString *error=nullptr);

    QUrl base_;
    mutable HttpJsonClient http_;
    mutable TelescopeProfile profile_;
    mutable QStringList cameraBackends_;
    mutable QStringList mountBackends_;
    mutable QStringList focuserBackends_;
    mutable QStringList solverBackends_;
    mutable bool metadataLoaded_{false};
    QWebSocket ws_;
    QWebSocket videoWs_;
#ifdef OAS_HAVE_WEBRTC
    QWebSocket webrtcWs_;
#endif
    QTimer wsReconnect_;
    QUrl wsUrl_;
    QUrl videoWsUrl_;
#ifdef OAS_HAVE_WEBRTC
    QUrl webrtcWsUrl_;
    bool webrtcAdvertised_{false};
    bool webrtcRemoteDescriptionSet_{false};
    QList<QPair<QString,QString>> webrtcPendingCandidates_;
    std::atomic_int webrtcPc_{-1};
    std::atomic_int webrtcMainDc_{-1};
    std::atomic_int webrtcGuideDc_{-1};
    std::atomic_bool webrtcMainOpen_{false};
    std::atomic_bool webrtcGuideOpen_{false};
    std::atomic_bool webrtcStopping_{false};
    WebRtcReassembly webrtcMainAssembly_;
    WebRtcReassembly webrtcGuideAssembly_;
#endif
    CameraFrame previousFrame_;
    CameraFrame lastFrame_;
    CameraFrame lastGuideFrame_;
    SolveResult lastSolve_;
    SkyFrame lastSolvedFrame_;
    GuidingStatus guiding_;
    SessionStatus session_;
    ObservationPlan pendingPlan_;
    int assistedPolarSampleCount_{0};
    bool stellariumRunning_{false};
    quint16 stellariumPort_{10000};
};

} // namespace oas
