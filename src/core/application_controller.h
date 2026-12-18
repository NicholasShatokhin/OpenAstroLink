#pragma once
#include "algorithms/autofocus_engine.h"
#include "algorithms/adaptive_plate_solve.h"
#include "algorithms/assisted_polar_alignment.h"
#include "algorithms/guiding_engine.h"
#include "algorithms/motion_estimator.h"
#include "algorithms/planet_detector.h"
#include "algorithms/star_detector.h"
#include "algorithms/polar_alignment.h"
#include "algorithms/scheduler.h"
#include "core/equatorial_frames.h"
#include "core/interfaces.h"
#include "core/operation_manager.h"
#include "core/observatory_controller.h"
#include "core/settings.h"
#include <memory>
#include <optional>
#include <vector>
#include <deque>
#include <QThread>

#ifdef OAS_HAVE_POSITIONING
class QGeoPositionInfoSource;
#endif

namespace oas {
class OalServer;
class OalWsServer;
class StarCatalog;
class AstapSolver;
class OalDriverPluginLoader;
class StellariumTelescopeServer;

class ApplicationController final : public ObservatoryController {
    Q_OBJECT
public:
    explicit ApplicationController(QObject *parent=nullptr);
    ~ApplicationController() override;
    void shutdown();

    QString controlMode() const override { return "embedded-core"; }
    QString endpointDescription() const override { return "in-process"; }
    bool isRemote() const override { return false; }

    TelescopeProfile profile() const override{return profile_;}
    void setProfile(const TelescopeProfile &profile) override;
    QStringList cameraBackends() const override;
    QStringList mountBackends() const override;
    QStringList focuserBackends() const override;
    QStringList solverBackends() const override;
    bool selectSolver(const QString &name,QString *error=nullptr) override;
    bool loadCatalog(const QString &path,QString *error=nullptr) override;
    bool loadNeuralModel(const QString &path,QString *error=nullptr) override;

    bool connectCamera(const QString &backend,const QString &endpoint,QString *error=nullptr) override;
    bool connectGuideCamera(const QString &backend,const QString &endpoint,QString *error=nullptr) override;
    bool connectMount(const QString &backend,const QString &endpoint,QString *error=nullptr) override;
    bool connectFocuser(const QString &backend,const QString &endpoint,QString *error=nullptr) override;
    bool disconnectCamera(QString *error=nullptr) override;
    bool disconnectGuideCamera(QString *error=nullptr) override;
    bool disconnectMount(QString *error=nullptr) override;
    bool disconnectFocuser(QString *error=nullptr) override;
    bool disconnectAll(QString *error=nullptr) override;
    bool restoreConfiguredDevices(QStringList *errors=nullptr, bool refreshNative=true);
    QStringList missingAutoConnectNativeDrivers() const;
    bool nativeDiscoveryRunning() const;
    void refreshNativeDiscoveryAsync(const QStringList &driverIds={}, bool hardVendorRecovery=false);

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
    QString startMountSlew(const EquatorialCoord &target,QString *error=nullptr);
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
    GuidingStatus guidingStatus() const override{return guiding_.status();}

    void clearPolarSamples() override;
    bool addPolarSample(QString *error=nullptr) override;
    bool slewPolarRaOffset(double deltaDeg,QString *error=nullptr) override;
    PolarAlignmentResult estimatePolarAlignment() override;
    QString startPolarAlignment(const PolarAlignmentRunRequest &request, QString *error = nullptr) override;
    int polarSampleCount() const{return int(polarSamples_.size());}
    void clearAssistedPolarSamples() override;
    bool addAssistedPolarTargetSample(const EquatorialCoord &target,QString *error=nullptr) override;
    bool addAssistedPolarSolvedSample(QString *error=nullptr) override;
    AssistedPolarResult estimateAssistedPolarAlignment() override;
    int assistedPolarSampleCount() const override{return int(assistedPolarSamples_.size());}
    bool captureObservableSkyCorner(int corner,QString *error=nullptr) override;
    bool clearObservableSkyRegion(QString *error=nullptr) override;

    bool setObservationPlan(const ObservationPlan &plan,QString *error=nullptr) override;
    ObservationPlan observationPlan() const override{return scheduler_.plan();}
    bool setSessionPlan(const QString &name,const std::vector<SessionTarget> &targets,
                        QString *error=nullptr) override;
    bool startSession(QString *error=nullptr) override;
    void stopSession() override;
    SessionStatus sessionStatus() const override{return scheduler_.status();}

    Scheduler &scheduler(){return scheduler_;}
    const CameraFrame &lastFrame() const override{return lastFrame_;}
    const CameraFrame &lastGuideFrame() const override{return lastGuideFrame_;}
    const SolveResult &lastSolve() const override{return lastSolve_;}
    const SkyFrame &lastSolvedFrame() const override{return lastSolvedFrame_;}

    bool startOalServer(quint16 httpPort,bool websocketEnabled,quint16 wsPort,QString *error=nullptr) override;
    void stopOalServer() override;
    bool oalRunning() const override;
    bool startStellariumServer(quint16 port,QString *error=nullptr) override;
    void stopStellariumServer() override;
    bool stellariumRunning() const override;
    quint16 stellariumPort() const override;
    bool refreshNativeDiscovery(QString *error=nullptr) override;
    QJsonArray availableSerialPorts() const override;
    QString nativeSerialPortOverride(const QString &driverId) const override;
    bool setNativeSerialPortOverride(const QString &driverId,const QString &port,QString *error=nullptr) override;
    void refreshState() override;

    QJsonArray devicesJson() const;
    QJsonObject cameraStatusJson() const;
    bool frameById(const QString &frameId,CameraFrame &frame,QString *error=nullptr) const;
    QJsonObject stateJson() const;
    QJsonObject nodeInfoJson() const;
    QJsonArray nativeDriversJson() const;
    QJsonArray nativeDevicesJson() const;
    QJsonObject nativeCapabilitiesJson(const QString &driverId,const QString &deviceId,QString *error=nullptr) const;


signals:
    void nativeDiscoveryCompleted(const QStringList &driverIds);

private:
    void disconnectDevices(bool clearAutoConnect);
    bool ensureResourcesAvailable(const QStringList &resources,QString *error=nullptr) const;
    bool ensureMountBackendSiteTime(QString *error=nullptr);
    void commitCapturedFrame(const CameraFrame &frame,bool emitFullState=true,bool verbose=true);
    void publishOperationalPreview(const CameraFrame &frame,const QString &purpose);
    QString startLiveViewForCamera(const QString &role,const std::shared_ptr<ICamera> &camera,const LiveViewRequest &request,QString *error);
    void publishLivePreview(const QString &role,const CameraFrame &frame,const QJsonObject &stats);
    void scheduleCanonHotplugRediscovery(quint64 generation);
    bool nativeDriverHasCachedDevice(const QString &driverId) const;
    void scheduleSessionStep();
    bool currentTargetInsideObservableSky(const ObservationBlock &block,QString *reason=nullptr) const;
    bool selectObservableSchedulerBlock();
    void armScheduledSessionStart(const QString &sessionId);
    void continueSessionAfterBlockAdvance();
    void completeCurrentObservationBlock();
    void pollInterBlockPark();
    void handleSessionOperationUpdate(const QJsonObject &operation);
    void startCurrentDsoSlew();
    void startCurrentDsoSolve();
    void startCurrentDsoAutofocus();
    void startCurrentDsoCapture();
    void startCurrentPlanetarySlew();
    void startCurrentPlanetaryAcquire(const QString &step="planetary-acquire");
    void startCurrentPlanetaryAutofocus();
    void startCurrentPlanetaryCalibration();
    void startCurrentPlanetarySer();
    bool planetaryAutofocusDue(const ObservationBlock &block) const;
    bool sessionRecenterDue(const ObservationBlock &block) const;
    bool sessionAutofocusDue(const ObservationBlock &block) const;
    EquatorialCoord currentImagingTarget(const ObservationBlock &block) const;
    const DsoFitsBlock &currentImagingSettings(const ObservationBlock &block) const;
    int currentImagingFrameTarget(const ObservationBlock &block) const;
    static QImage toQImage(const cv::Mat &image);
    void emitState();
    std::shared_ptr<OalDriverPluginLoader> driverLoader_;
    std::shared_ptr<ICamera> camera_;
    std::shared_ptr<ICamera> guideCamera_;
    std::shared_ptr<IMount> mount_;
    quint64 mountNudgeGeneration_{0};
    std::shared_ptr<IFocuser> focuser_;
    std::shared_ptr<StarCatalog> catalog_;
    std::shared_ptr<IPlateSolver> solver_;
    std::shared_ptr<IPlateSolver> catalogSolver_;
    std::shared_ptr<AstapSolver> astapSolver_;
    std::shared_ptr<INeuralSolver> neuralSolver_;
    TelescopeProfile profile_;
    CameraFrame previousFrame_;
    CameraFrame lastFrame_;
    std::deque<CameraFrame> previewFrameCache_;
    CameraFrame lastGuideFrame_;
    SolveResult lastSolve_;
    SkyFrame lastSolvedFrame_;
    AutofocusEngine autofocusEngine_;
    MotionEstimator motionEstimator_;
    PlanetDetector planetDetector_;
    StarDetector starDetector_;
    AdaptivePlateSolvePreprocessor adaptiveSolvePreprocessor_;
    GuidingEngine guiding_;
    PolarAlignmentEstimator polarEstimator_;
    std::vector<PolarSample> polarSamples_;
    AssistedPolarAlignmentEstimator assistedPolarEstimator_;
    std::vector<AssistedPolarSample> assistedPolarSamples_;
    std::optional<HorizontalCoord> observableCorner1_;
    Scheduler scheduler_;
    OperationManager operations_;
    int sessionRecenterAttempt_{0};
    cv::Rect planetaryRoi_{};
    cv::Point2d planetaryLastCentroid_{};
    struct PlanetaryMountCalibration {
        bool valid{false};
        // Pixel motion produced by +RA-sky and +DEC-sky arcseconds. Columns
        // form a 2x2 response matrix used by the slow planetary mount loop.
        cv::Matx22d pixelsPerArcsec{0,0,0,0};
    } planetaryMountCalibration_;
    AppSettings settings_;
    std::unique_ptr<OalServer> oalServer_;
    std::unique_ptr<OalWsServer> oalWsServer_;
    std::unique_ptr<StellariumTelescopeServer> stellariumServer_;
#ifdef OAS_HAVE_POSITIONING
    ::QGeoPositionInfoSource *positionSource_{};
#endif
    QThread *nativeDiscoveryThread_{};
    QThread *nativeHealthThread_{};
    QTimer *nativeHealthTimer_{};
    QStringList pendingNativeDiscoveryDrivers_;
    bool pendingNativeDiscoveryAll_{false};
    bool pendingNativeDiscoveryHardRecovery_{false};
    quint64 canonHotplugGeneration_{0};
    bool shuttingDown_{false};
};
}
