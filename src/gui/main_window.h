#pragma once
class QTimer;
#include "core/observatory_controller.h"
#include "gui/theme_manager.h"
#include <QMainWindow>
#include <QHash>
#include <QPointF>

class QComboBox; class QLineEdit; class QDoubleSpinBox; class QSpinBox; class QLabel; class QTextEdit; class QListWidget; class QGraphicsScene; class QGraphicsView; class QCheckBox; class QPushButton; class QTabWidget; class QDateTimeEdit; class QSplitter; class QDockWidget; class QToolBar; class QAction; class QCloseEvent;

namespace oas {
class SkyMapWidget;
class MainWindow final : public QMainWindow {
    Q_OBJECT
public: explicit MainWindow(ObservatoryController *controller,QWidget *parent=nullptr);
protected: void closeEvent(QCloseEvent *event) override;
private:
    QWidget *buildDevicesTab(); QWidget *buildLiveFinderTab(); QWidget *buildCaptureTab(); QWidget *buildMountTab(); QWidget *buildFocusTab(); QWidget *buildPolarTab(); QWidget *buildSchedulerTab(); QWidget *buildOperationsTab(); QWidget *buildServerTab(); QWidget *buildProfileTab(); QWidget *buildSkyMapPanel();
    void appendLog(const QString&); void showError(const QString&); void updateAstrometryOverlay(); void updateStarMap(); void updateHistogram(const QImage &image,bool allowAutoApply=true); void renderCameraFrame(const QImage &image); void updateFinderWizardText();
    void applyTheme(UiTheme theme,bool persist=true); void refreshThemeDependentViews(); QImage displayPreviewImage(const QImage &image,bool debayered) const; QColor themeColor(const QColor &dayColor) const;
    void refreshMountStatus(); void refreshFocuserStatus(); void synchronizeMountCoordinatesFrom(const QString &system); void setAutofocusBusy(bool busy); void setCaptureBusy(bool busy); void setAdaptiveSolveBusy(bool busy); void setLiveViewBusy(bool busy);
    void updateMountStatusFromState(const QJsonObject &state); void updateFocuserStatusFromState(const QJsonObject &state); void updateDeviceStatusFromState(const QJsonObject &state); void updateOperation(const QJsonObject &operation); void updateSkyMapFromState(const QJsonObject &state); void refreshSkyMapContext(); void updateSkySelectionText();
    void presentPendingLiveFrame(); void toggleProjectorMode(); void updateProjectorFrame(const QImage &image,const QJsonObject &stats);
    void beginImageLockCalibration(); void advanceImageLockCalibration(); void maybeCorrectImageLock(const QPointF &brightCenter,bool valid);
    QWidget *makeScrollableContext(QWidget *content); void applyCompactLayout(bool enabled,bool persist=true); void setWorkspaceOnly(bool enabled,bool persist=true); void selectWorkspace(int index,bool persist=true); void selectContext(int index,bool persist=true); void restoreDesktopLayout(); void persistDesktopLayout();
    ObservatoryController *c_{};
    QSplitter *desktopSplitter_{}; QWidget *navigationPanel_{}; QWidget *contextPanel_{}; QListWidget *navigationList_{}; QLabel *contextTitle_{}; QDockWidget *logDock_{}; QToolBar *workspaceToolbar_{}; QAction *toggleNavigationAction_{}; QAction *toggleContextAction_{}; QAction *toggleLogAction_{}; QAction *compactLayoutAction_{}; QAction *workspaceOnlyAction_{}; QAction *workspaceImagingAction_{}; QAction *workspaceDualAction_{}; QAction *workspaceSkyAction_{}; bool compactLayout_{false}; bool workspaceOnly_{false}; bool preWorkspaceNavVisible_{true}; bool preWorkspaceContextVisible_{true}; bool preWorkspaceLogVisible_{true};
    QLabel *rawImage_{}; QLabel *astroImage_{}; QGraphicsScene *starScene_{}; QGraphicsView *starMapView_{}; QTextEdit *log_{}; QTabWidget *leftTabs_{}; SkyMapWidget *skyMap_{}; QLineEdit *skySearch_{}; QLabel *skySelection_{}; QLabel *skyFrameInfo_{}; QCheckBox *skyLabels_{}; QCheckBox *skyDsos_{}; QCheckBox *skyConstellations_{}; QCheckBox *skySkyViewOrientation_{}; QCheckBox *skyShowSolvedFrame_{}; QCheckBox *skyShowMainFrame_{}; QCheckBox *skyShowGuideFrame_{}; QCheckBox *skyFrameLabels_{}; QCheckBox *skyPlannerGrid_{}; QDoubleSpinBox *skyMainRotation_{}; QDoubleSpinBox *skyGuideRotation_{}; QComboBox *skyStellariumFrameSource_{}; QLineEdit *stellariumRemoteUrl_{}; QTimer *skyMapTimer_{};
    QImage lastImage_;
    QComboBox *cameraBackend_{}; QLineEdit *cameraEndpoint_{}; QLabel *cameraDeviceStatus_{};
    QComboBox *guideCameraBackend_{}; QLineEdit *guideCameraEndpoint_{}; QLabel *guideCameraDeviceStatus_{};
    QComboBox *mountBackend_{}; QLineEdit *mountEndpoint_{}; QLabel *mountDeviceStatus_{}; QHash<QString,QString> mountEndpointsByBackend_; QString lastMountBackend_;
    QComboBox *focuserBackend_{}; QLineEdit *focuserEndpoint_{}; QLabel *focuserDeviceStatus_{};
    QComboBox *nativeSerialDriver_{}; QComboBox *nativeSerialPort_{};
    QDoubleSpinBox *liveExposure_{}; QSpinBox *liveGain_{}; QSpinBox *liveOffset_{}; QSpinBox *liveBin_{}; QComboBox *liveBits_{}; QDoubleSpinBox *liveCaptureFps_{}; QDoubleSpinBox *livePreviewFps_{}; QSpinBox *livePreviewWidth_{};
    QCheckBox *liveAutoStretch_{}; QCheckBox *liveCrosshair_{}; QCheckBox *liveHighlight_{}; QCheckBox *liveDebayer_{}; QCheckBox *liveRedMonoPreview_{}; QCheckBox *liveMilDot_{}; QCheckBox *liveAngularGrid_{}; QCheckBox *liveRecordSer_{}; QComboBox *liveBayerPattern_{}; QLineEdit *liveSerPath_{}; QLabel *liveTargetStatus_{}; QLabel *finderWizardText_{};
    QComboBox *projectorScreen_{}; QPushButton *projectorButton_{}; QLabel *livePresentationStats_{}; QLabel *liveSerStatus_{}; QPushButton *openSerFolderButton_{};
    QCheckBox *imageLockEnable_{}; QPushButton *imageLockCalibrate_{}; QLabel *imageLockStatus_{}; QSpinBox *imageLockThreshold_{}; QSpinBox *imageLockPulseMs_{}; QDoubleSpinBox *imageLockGain_{};
    QPushButton *liveViewButton_{}; QPushButton *guideLiveViewButton_{}; QPushButton *dualLiveButton_{}; QPushButton *sceneAutofocusButton_{}; QPushButton *finderWizardButton_{}; QPushButton *finderWizardNextButton_{};
    QDoubleSpinBox *guideLiveExposure_{}; QSpinBox *guideLiveGain_{}; QSpinBox *guideLiveBin_{}; QComboBox *guideLiveBits_{}; QDoubleSpinBox *guideLiveCaptureFps_{}; QDoubleSpinBox *guideLivePreviewFps_{}; QSpinBox *guideLivePreviewWidth_{};
    QLabel *dualMainImage_{}; QLabel *dualGuideImage_{}; QLabel *dualLiveStats_{}; QJsonObject lastMainLiveStats_{}; QJsonObject lastGuideLiveStats_{};
    QWidget *projectorWindow_{}; QLabel *projectorImage_{}; QLabel *projectorHud_{}; QTimer *livePresenterTimer_{}; QImage pendingMainLiveImage_{}; QJsonObject pendingMainLiveStats_{}; quint64 pendingMainLiveSerial_{0}; quint64 presentedMainLiveSerial_{0}; qint64 livePresentWindowStartMs_{0}; int livePresentWindowFrames_{0}; double liveDisplayFps_{0.0}; QString lastSerPath_{};
    QPointF lastBrightCenter_{}; bool lastBrightValid_{false}; double lastBrightContrast_{0.0}; int imageLockCalibrationState_{0}; QPointF imageLockReference_{}; QPointF imageLockEastVector_{}; QPointF imageLockNorthVector_{}; qint64 imageLockLastCorrectionMs_{0}; bool imageLockCorrectionBusy_{false};
    bool liveViewBusy_{false}; QString liveViewOperationId_; bool guideLiveBusy_{false}; QString guideLiveOperationId_; int finderWizardStep_{0};
    UiTheme uiTheme_{UiTheme::Normal};
    QDoubleSpinBox *exposure_{}; QComboBox *solverBackend_{}; QLineEdit *catalogPath_{}; QLineEdit *modelPath_{}; QSpinBox *gain_{}; QDoubleSpinBox *hintRa_{}; QDoubleSpinBox *hintDec_{}; QDoubleSpinBox *hintRadius_{};
    QSpinBox *solveBin_{}; QSpinBox *solveStackFrames_{}; QSpinBox *solveMinStars_{}; QDoubleSpinBox *solveBaseExposure_{}; QDoubleSpinBox *solveMaxExposure_{};
    QCheckBox *saveScience_{}; QCheckBox *histogramEnabled_{}; QCheckBox *histogramAutoExposure_{}; QLabel *histogramView_{}; QLabel *histogramStats_{}; QDoubleSpinBox *histogramTarget_{}; QPushButton *histogramApplyButton_{}; double histogramSuggestedExposure_{0.0}; double histogramAutoBestExposure_{0.0}; double histogramAutoBestObjective_{1.0e9}; double histogramAutoPreviousSignedError_{0.0}; double histogramAutoPreviousExposure_{0.0}; bool histogramAutoHavePrevious_{false}; bool histogramAutoConverged_{false}; int histogramAutoOutOfBandFrames_{0}; int histogramAutoLastGain_{-1};
    QPushButton *captureButton_{}; QPushButton *captureSolveButton_{}; QPushButton *solveButton_{}; QPushButton *adaptiveSolveButton_{}; QPushButton *motionButton_{}; QTabWidget *tabs_{}; bool captureBusy_{false}; bool captureSolveRequested_{false}; QString captureOperationId_; QString pendingSolveFrameId_; bool adaptiveSolveBusy_{false}; QString adaptiveSolveOperationId_;
    QDoubleSpinBox *mountRa_{}; QDoubleSpinBox *mountDec_{}; QComboBox *mountFrame_{};
    QDoubleSpinBox *mountJNowRa_{}; QDoubleSpinBox *mountJNowDec_{}; QDoubleSpinBox *mountAz_{}; QDoubleSpinBox *mountAlt_{}; QDoubleSpinBox *mountGalL_{}; QDoubleSpinBox *mountGalB_{}; QLabel *mountCoordEpoch_{}; bool mountCoordinateSyncing_{false};
    QLabel *mountStatus_{}; QLabel *mountSiteTimeStatus_{}; QCheckBox *mountTracking_{}; QComboBox *mountTrackingRate_{}; QCheckBox *mountParked_{}; QSpinBox *mountManualRate_{}; QCheckBox *mountInvertAxis1_{}; QCheckBox *mountInvertAxis2_{}; QDoubleSpinBox *mountSiteLat_{}; QDoubleSpinBox *mountSiteLon_{}; QDoubleSpinBox *mountSiteElevation_{}; QDateTimeEdit *mountConversionUtc_{}; QCheckBox *mountUseSystemUtc_{}; QCheckBox *mountPreferBackendSite_{}; QTimer *mountClockTimer_{};
    QSpinBox *focusPosition_{}; QComboBox *focusMode_{}; QSpinBox *focusJogStep_{}; QSpinBox *focusRange_{}; QSpinBox *coarseStep_{}; QSpinBox *fineStep_{}; QSpinBox *focusFrames_{}; QDoubleSpinBox *focusExposure_{}; QSpinBox *focusGain_{}; QSpinBox *focusMinStars_{}; QLabel *focuserStatus_{};
    QPushButton *focusMoveButton_{}; QPushButton *focusHaltButton_{}; QPushButton *autofocusButton_{}; QTimer *focusMotionPollTimer_{}; bool focusTargetDirty_{false}; bool focusTargetInitialized_{false}; bool autofocusBusy_{false}; QString autofocusOperationId_;
    QDoubleSpinBox *polarStep_{}; QLabel *assistedPolarSamples_{}; QLabel *assistedPolarResult_{}; QCheckBox *observableSkyEnabled_{}; QCheckBox *observableSkyRejectGoto_{}; QCheckBox *observableSkyScheduler_{}; QSpinBox *observableSkyRecheck_{}; QLabel *observableSkyStatus_{}; QDoubleSpinBox *polarExposure_{}; QSpinBox *polarAutoSamples_{}; QCheckBox *polarReturnToStart_{}; QLabel *polarSamples_{}; QLabel *polarResult_{}; QCheckBox *polarSafeEnabled_{}; QDoubleSpinBox *polarMinAz_{}; QDoubleSpinBox *polarMaxAz_{}; QDoubleSpinBox *polarMinAlt_{}; QDoubleSpinBox *polarMaxAlt_{};
    QListWidget *operationsList_{}; QPushButton *cancelOperationButton_{};
    QLineEdit *targetName_{}; QDoubleSpinBox *targetRa_{}; QDoubleSpinBox *targetDec_{}; QDoubleSpinBox *targetExposure_{}; QSpinBox *targetRepeats_{};
    QCheckBox *targetRecenterBefore_{}; QSpinBox *targetRecenterEvery_{}; QDoubleSpinBox *targetRecenterTolerance_{};
    QCheckBox *targetAutofocusBefore_{}; QSpinBox *targetAutofocusEvery_{};
    QDoubleSpinBox *planetExposure_{}; QSpinBox *planetGain_{}; QDoubleSpinBox *planetFps_{}; QDoubleSpinBox *planetDuration_{}; QSpinBox *planetRuns_{}; QSpinBox *planetRoiW_{}; QSpinBox *planetRoiH_{};
    QCheckBox *planetAutofocusBefore_{}; QSpinBox *planetAutofocusEvery_{}; QCheckBox *planetRoiTracking_{}; QCheckBox *planetMountCorrections_{}; QComboBox *planetTrackingRate_{};
    QSpinBox *mosaicCols_{}; QSpinBox *mosaicRows_{}; QDoubleSpinBox *mosaicOverlap_{}; QDoubleSpinBox *mosaicRotation_{}; QCheckBox *mosaicSerpentine_{}; QCheckBox *mosaicRecenterEach_{}; QCheckBox *mosaicAutofocusEach_{};
    QComboBox *blockStartMode_{}; QDateTimeEdit *blockStartAt_{}; QCheckBox *blockParkAfter_{};
    QListWidget *targetList_{}; std::vector<ObservationBlock> targets_;
    QCheckBox *serverEnabled_{}; QSpinBox *serverPort_{}; QCheckBox *wsEnabled_{}; QSpinBox *wsPort_{};
    QCheckBox *stellariumEnabled_{}; QSpinBox *stellariumPort_{};
    QLineEdit *opticalDesign_{}; QDoubleSpinBox *aperture_{}; QDoubleSpinBox *obstruction_{};
    QDoubleSpinBox *focal_{}; QDoubleSpinBox *pixel_{}; QSpinBox *sensorW_{}; QSpinBox *sensorH_{};
    QLineEdit *guideScopeName_{}; QDoubleSpinBox *guideAperture_{}; QDoubleSpinBox *guideFocal_{}; QDoubleSpinBox *guidePixel_{}; QSpinBox *guideSensorW_{}; QSpinBox *guideSensorH_{};
    QDoubleSpinBox *lat_{}; QDoubleSpinBox *lon_{}; QDoubleSpinBox *elevation_{};
    QComboBox *profileMountGeometry_{}; QComboBox *profileAxis1Sign_{}; QComboBox *profileAxis2Sign_{}; QComboBox *profilePierSide_{};
    QDoubleSpinBox *homeAxis1_{}; QDoubleSpinBox *homeAxis2_{}; QDoubleSpinBox *parkAxis1_{}; QDoubleSpinBox *parkAxis2_{}; QDoubleSpinBox *maxGotoAxisDelta_{}; QCheckBox *autoPierFlip_{};
};
}
