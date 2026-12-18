#include "gui/main_window.h"
#include "gui/sky_map_widget.h"
#include "gui/stellarium_remote_control_client.h"
#include "core/equatorial_frames.h"
#include "core/mount_geometry.h"
#include "algorithms/bright_region_detector.h"
#include "backends/ascom_classic_mount.h"
#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QCheckBox>
#include <QColor>
#include <QComboBox>
#include <QCloseEvent>
#include <QDoubleSpinBox>
#include <QDockWidget>
#include <QFormLayout>
#include <QFrame>
#include <QGraphicsEllipseItem>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QGroupBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QMenu>
#include <QMenuBar>
#include <QPainter>
#include <QKeySequence>
#include <QPen>
#include <QPixmap>
#include <QPushButton>
#include <QSpinBox>
#include <QScrollArea>
#include <QScreen>
#include <QSettings>
#include <QStringList>
#include <QUrl>
#include <QStatusBar>
#include <QSplitter>
#include <QSizePolicy>
#include <QSignalBlocker>
#include <QStandardItemModel>
#include <QTabWidget>
#include <QTabBar>
#include <QToolBar>
#include <QTextEdit>
#include <QVBoxLayout>
#include <QTime>
#include <QDateTimeEdit>
#include <QDesktopServices>
#include <QFileInfo>
#include <QDir>
#include <QWindow>
#include <QJsonArray>
#include <QTimer>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <utility>
#include <memory>

namespace oas {
static QDoubleSpinBox *dspin(double lo,double hi,double value,int decimals=4){auto*w=new QDoubleSpinBox;w->setRange(lo,hi);w->setDecimals(decimals);w->setValue(value);return w;}
static QSpinBox *ispin(int lo,int hi,int value){auto*w=new QSpinBox;w->setRange(lo,hi);w->setValue(value);return w;}
static SkyFrame profileSkyFrame(const QString &source,const QString &label,const EquatorialCoord &center,double scaleArcsecPerPx,int widthPx,int heightPx,double rotationDeg){
    SkyFrame f;if(scaleArcsecPerPx<=0.0||widthPx<=0||heightPx<=0)return f;f.valid=true;f.source=source;f.label=label;f.center=convertEquatorialFrame(center,EquatorialFrame::J2000);f.widthDeg=scaleArcsecPerPx*double(widthPx)/3600.0;f.heightDeg=scaleArcsecPerPx*double(heightPx)/3600.0;f.rotationDeg=rotationDeg;f.widthPx=widthPx;f.heightPx=heightPx;f.measured=false;return f;
}
static void populateBackendCombo(QComboBox *combo,const QStringList &items){
    combo->clear();auto *model=qobject_cast<QStandardItemModel*>(combo->model());int firstSelectable=-1;bool nativeHeader=false,compatHeader=false;
    auto header=[&](const QString&text,bool &flag){if(flag)return;flag=true;combo->addItem(text);const int row=combo->count()-1;if(model){auto*item=model->item(row);if(item){item->setEnabled(false);item->setSelectable(false);}}};
    for(const auto &item:items){const bool native=item.startsWith("native:");if(native)header("── Detected native devices ──",nativeHeader);else header("── Compatibility / embedded ──",compatHeader);combo->addItem(item);if(firstSelectable<0)firstSelectable=combo->count()-1;}
    if(firstSelectable>=0)combo->setCurrentIndex(firstSelectable);
}
static QStringList backendComboItems(const QComboBox *combo){
    QStringList out;if(!combo)return out;
    for(int i=0;i<combo->count();++i){const QString t=combo->itemText(i);if(!t.startsWith(QStringLiteral("── ")))out<<t;}
    return out;
}
static void refreshBackendComboIfChanged(QComboBox *combo,const QStringList &items){
    if(!combo||backendComboItems(combo)==items)return;
    const QString old=combo->currentText();QSignalBlocker blocker(combo);populateBackendCombo(combo,items);
    const int i=combo->findText(old);if(i>=0)combo->setCurrentIndex(i);
}
static QImage autoStretchPreview(const QImage &input){
    if(input.isNull())return input;
    QImage rgb=input.convertToFormat(QImage::Format_RGB888);
    QImage sample=rgb.convertToFormat(QImage::Format_Grayscale8);
    if(std::max(sample.width(),sample.height())>900)sample=sample.scaled(900,900,Qt::KeepAspectRatio,Qt::FastTransformation);
    std::array<quint64,256> hist{};quint64 total=0;
    for(int y=0;y<sample.height();++y){const uchar*r=sample.constScanLine(y);for(int x=0;x<sample.width();++x){++hist[r[x]];++total;}}
    if(!total)return rgb;
    auto pct=[&](double p){quint64 target=quint64(p*double(total-1)),acc=0;for(int i=0;i<256;++i){acc+=hist[size_t(i)];if(acc>target)return i;}return 255;};
    const int lo=pct(0.01),hiPct=pct(0.995);
    // Do not invent a black preview from an almost-uniform saturated frame.
    // If there is no useful dynamic range to stretch, keep the physical display
    // level so white stays white and the exposure warning remains truthful.
    if(hiPct-lo<8||lo>=248)return rgb;
    const int hi=hiPct;const double scale=255.0/double(hi-lo);
    for(int y=0;y<rgb.height();++y){uchar*r=rgb.scanLine(y);for(int x=0;x<rgb.width();++x)for(int c=0;c<3;++c){const int v=r[3*x+c];r[3*x+c]=uchar(std::clamp(int(std::lround((v-lo)*scale)),0,255));}}
    return rgb;
}
static bool monochromeLike(const QImage &input){
    if(input.isNull())return false;
    const QImage rgb=input.convertToFormat(QImage::Format_RGB888);
    const qsizetype pixels=qsizetype(rgb.width())*rgb.height();
    const int step=std::max(1,int(std::sqrt(double(std::max<qsizetype>(1,pixels))/20000.0)));
    qsizetype tested=0,nonMono=0;
    for(int y=0;y<rgb.height();y+=step){const uchar*r=rgb.constScanLine(y);for(int x=0;x<rgb.width();x+=step){const int rr=r[3*x],gg=r[3*x+1],bb=r[3*x+2];if(std::max({rr,gg,bb})-std::min({rr,gg,bb})>4)++nonMono;++tested;}}
    return tested>0&&double(nonMono)/double(tested)<0.01;
}
static QImage blackToRedPreview(const QImage &input){
    if(input.isNull())return input;
    const QImage gray=input.convertToFormat(QImage::Format_Grayscale8);QImage out(gray.width(),gray.height(),QImage::Format_RGB888);
    for(int y=0;y<gray.height();++y){const uchar*g=gray.constScanLine(y);uchar*r=out.scanLine(y);for(int x=0;x<gray.width();++x){r[3*x]=g[x];r[3*x+1]=0;r[3*x+2]=0;}}
    return out;
}
MainWindow::MainWindow(ObservatoryController*c,QWidget*p):QMainWindow(p),c_(c){
    uiTheme_=loadUiTheme();setWindowTitle("OpenAstroSuite / OpenAstroLink");setMinimumSize(900,600);resize(1500,900);
    statusBar()->showMessage(QString("Core: %1 — %2").arg(c_->controlMode(),c_->endpointDescription()));

    // Adaptive desktop shell: navigation | main workspace | context inspector.
    // The individual workflow builders below stay independent of this shell so
    // the future QML/mobile client can continue to use the same node/core APIs.
    auto*central=new QWidget;auto*root=new QVBoxLayout(central);root->setContentsMargins(0,0,0,0);root->setSpacing(0);
    desktopSplitter_=new QSplitter(Qt::Horizontal);desktopSplitter_->setObjectName("oasDesktopSplitter");desktopSplitter_->setChildrenCollapsible(false);root->addWidget(desktopSplitter_,1);setCentralWidget(central);

    navigationPanel_=new QWidget;navigationPanel_->setObjectName("oasNavigationPanel");auto*navLayout=new QVBoxLayout(navigationPanel_);navLayout->setContentsMargins(8,8,6,8);navLayout->setSpacing(6);
    auto*navTitle=new QLabel("OpenAstroSuite");navTitle->setObjectName("oasNavigationTitle");navLayout->addWidget(navTitle);
    navigationList_=new QListWidget;navigationList_->setObjectName("oasNavigationList");navigationList_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);navLayout->addWidget(navigationList_,1);
    desktopSplitter_->addWidget(navigationPanel_);

    leftTabs_=new QTabWidget;leftTabs_->setObjectName("oasWorkspaceStack");leftTabs_->setDocumentMode(true);if(auto*bar=leftTabs_->findChild<QTabBar*>())bar->hide();leftTabs_->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
    auto*imagingPage=new QWidget;auto*imagingLayout=new QVBoxLayout(imagingPage);imagingLayout->setContentsMargins(4,4,4,4);auto*images=new QSplitter(Qt::Horizontal);images->setChildrenCollapsible(false);rawImage_=new QLabel("No camera frame");astroImage_=new QLabel("No astrometry overlay");for(auto*l:{rawImage_,astroImage_}){l->setAlignment(Qt::AlignCenter);l->setMinimumSize(160,120);l->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Ignored);l->setObjectName("oasPreviewSurface");}images->addWidget(rawImage_);images->addWidget(astroImage_);images->setStretchFactor(0,1);images->setStretchFactor(1,1);imagingLayout->addWidget(images,3);starScene_=new QGraphicsScene(this);starMapView_=new QGraphicsView(starScene_);starMapView_->setObjectName("oasStarMap");starMapView_->setMinimumHeight(120);starMapView_->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);imagingLayout->addWidget(starMapView_,1);leftTabs_->addTab(imagingPage,"Imaging");
    auto*dualPage=new QWidget;auto*dualLayout=new QVBoxLayout(dualPage);dualLayout->setContentsMargins(4,4,4,4);auto*dualImages=new QSplitter(Qt::Horizontal);dualImages->setChildrenCollapsible(false);dualMainImage_=new QLabel("Main camera — no live stream");dualGuideImage_=new QLabel("Guide camera — no live stream");for(auto*l:{dualMainImage_,dualGuideImage_}){l->setAlignment(Qt::AlignCenter);l->setMinimumSize(160,120);l->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Ignored);l->setObjectName("oasPreviewSurface");}dualImages->addWidget(dualMainImage_);dualImages->addWidget(dualGuideImage_);dualImages->setStretchFactor(0,1);dualImages->setStretchFactor(1,1);dualLayout->addWidget(dualImages,1);dualLiveStats_=new QLabel("Dual Live idle");dualLiveStats_->setWordWrap(true);dualLayout->addWidget(dualLiveStats_);leftTabs_->addTab(dualPage,"Dual Live");
    leftTabs_->addTab(buildSkyMapPanel(),"Sky Map");desktopSplitter_->addWidget(leftTabs_);

    contextPanel_=new QWidget;contextPanel_->setObjectName("oasContextPanel");auto*contextLayout=new QVBoxLayout(contextPanel_);contextLayout->setContentsMargins(6,6,6,6);contextLayout->setSpacing(4);auto*contextHeader=new QHBoxLayout;contextTitle_=new QLabel("Context");contextTitle_->setObjectName("oasContextTitle");auto*hideContext=new QPushButton("Hide ›");hideContext->setToolTip("Hide the context inspector and give the workspace more room");hideContext->setMaximumWidth(72);contextHeader->addWidget(contextTitle_,1);contextHeader->addWidget(hideContext);contextLayout->addLayout(contextHeader);
    tabs_=new QTabWidget;tabs_->setObjectName("oasContextStack");tabs_->setDocumentMode(true);if(auto*bar=tabs_->findChild<QTabBar*>())bar->hide();tabs_->addTab(makeScrollableContext(buildDevicesTab()),"Devices");tabs_->addTab(makeScrollableContext(buildLiveFinderTab()),"Live / Finder");tabs_->addTab(makeScrollableContext(buildCaptureTab()),"Capture & Solve");tabs_->addTab(makeScrollableContext(buildMountTab()),"Mount & Guide");tabs_->addTab(makeScrollableContext(buildFocusTab()),"Focus");tabs_->addTab(makeScrollableContext(buildPolarTab()),"Polar Align");tabs_->addTab(makeScrollableContext(buildSchedulerTab()),"Scheduler");tabs_->addTab(makeScrollableContext(buildOperationsTab()),"Operations");tabs_->addTab(makeScrollableContext(buildServerTab()),"OAL Server");tabs_->addTab(makeScrollableContext(buildProfileTab()),"Profile");contextLayout->addWidget(tabs_,1);desktopSplitter_->addWidget(contextPanel_);
    desktopSplitter_->setStretchFactor(0,0);desktopSplitter_->setStretchFactor(1,1);desktopSplitter_->setStretchFactor(2,0);desktopSplitter_->setSizes({185,930,385});

    auto addNav=[this](const QString&label,int contextIndex,int workspaceIndex){auto*item=new QListWidgetItem(label,navigationList_);item->setData(Qt::UserRole,contextIndex);item->setData(Qt::UserRole+1,workspaceIndex);};
    addNav("Devices",0,0);addNav("Camera · Live / Finder",1,0);addNav("Camera · Capture / Solve",2,0);addNav("Mount & Guide",3,2);addNav("Focus",4,0);addNav("Alignment",5,2);addNav("Scheduler",6,2);addNav("Operations",7,0);addNav("OAL Server",8,0);addNav("Profile",9,2);
    connect(navigationList_,&QListWidget::currentItemChanged,this,[this](QListWidgetItem*item,QListWidgetItem*){if(!item)return;selectContext(item->data(Qt::UserRole).toInt());selectWorkspace(item->data(Qt::UserRole+1).toInt());});
    connect(leftTabs_,&QTabWidget::currentChanged,this,[this](int index){if(workspaceImagingAction_){QSignalBlocker a(workspaceImagingAction_),b(workspaceDualAction_),c(workspaceSkyAction_);workspaceImagingAction_->setChecked(index==0);workspaceDualAction_->setChecked(index==1);workspaceSkyAction_->setChecked(index==2);}QSettings("OpenAstroLink","OpenAstroSuiteGui").setValue("ui/workspaceIndex",index);});
    connect(tabs_,&QTabWidget::currentChanged,this,[this](int index){if(contextTitle_)contextTitle_->setText(tabs_->tabText(index));for(int i=0;i<navigationList_->count();++i){auto*item=navigationList_->item(i);if(item->data(Qt::UserRole).toInt()==index){QSignalBlocker b(navigationList_);navigationList_->setCurrentItem(item);break;}}QSettings("OpenAstroLink","OpenAstroSuiteGui").setValue("ui/contextIndex",index);});
    connect(hideContext,&QPushButton::clicked,this,[this](){if(toggleContextAction_)toggleContextAction_->setChecked(false);if(contextPanel_)contextPanel_->hide();});

    workspaceToolbar_=addToolBar("Workspace");workspaceToolbar_->setObjectName("oasWorkspaceToolbar");workspaceToolbar_->setMovable(false);workspaceToolbar_->setFloatable(false);workspaceToolbar_->setToolButtonStyle(Qt::ToolButtonTextOnly);
    auto*workspaceGroup=new QActionGroup(this);workspaceGroup->setExclusive(true);workspaceImagingAction_=workspaceToolbar_->addAction("Imaging");workspaceDualAction_=workspaceToolbar_->addAction("Dual Live");workspaceSkyAction_=workspaceToolbar_->addAction("Sky Map");for(auto*a:{workspaceImagingAction_,workspaceDualAction_,workspaceSkyAction_}){a->setCheckable(true);workspaceGroup->addAction(a);}workspaceImagingAction_->setChecked(true);connect(workspaceImagingAction_,&QAction::triggered,this,[this](){selectWorkspace(0);});connect(workspaceDualAction_,&QAction::triggered,this,[this](){selectWorkspace(1);});connect(workspaceSkyAction_,&QAction::triggered,this,[this](){selectWorkspace(2);});workspaceToolbar_->addSeparator();
    toggleNavigationAction_=workspaceToolbar_->addAction("Navigation");toggleNavigationAction_->setCheckable(true);toggleNavigationAction_->setChecked(true);connect(toggleNavigationAction_,&QAction::toggled,this,[this](bool on){if(!workspaceOnly_&&navigationPanel_)navigationPanel_->setVisible(on);QSettings("OpenAstroLink","OpenAstroSuiteGui").setValue("ui/navigationVisible",on);});
    toggleContextAction_=workspaceToolbar_->addAction("Context");toggleContextAction_->setCheckable(true);toggleContextAction_->setChecked(true);connect(toggleContextAction_,&QAction::toggled,this,[this](bool on){if(!workspaceOnly_&&contextPanel_)contextPanel_->setVisible(on);QSettings("OpenAstroLink","OpenAstroSuiteGui").setValue("ui/contextVisible",on);});
    toggleLogAction_=workspaceToolbar_->addAction("Log");toggleLogAction_->setCheckable(true);toggleLogAction_->setChecked(true);
    compactLayoutAction_=workspaceToolbar_->addAction("Compact");compactLayoutAction_->setCheckable(true);connect(compactLayoutAction_,&QAction::toggled,this,[this](bool on){applyCompactLayout(on);});
    workspaceOnlyAction_=workspaceToolbar_->addAction("Workspace only");workspaceOnlyAction_->setCheckable(true);workspaceOnlyAction_->setShortcut(QKeySequence("Ctrl+Shift+Space"));connect(workspaceOnlyAction_,&QAction::toggled,this,[this](bool on){setWorkspaceOnly(on);});
    auto*projectorAction=workspaceToolbar_->addAction("Projector");projectorAction->setShortcut(QKeySequence(Qt::Key_F11));projectorAction->setToolTip("Fullscreen visual-observation Live View on the selected display (F11)");connect(projectorAction,&QAction::triggered,this,&MainWindow::toggleProjectorMode);
    livePresenterTimer_=new QTimer(this);livePresenterTimer_->setTimerType(Qt::PreciseTimer);livePresenterTimer_->setInterval(16);connect(livePresenterTimer_,&QTimer::timeout,this,&MainWindow::presentPendingLiveFrame);livePresenterTimer_->start();

    log_=new QTextEdit;log_->setReadOnly(true);log_->setObjectName("oasLogView");logDock_=new QDockWidget("Log / diagnostics",this);logDock_->setObjectName("oasLogDock");logDock_->setAllowedAreas(Qt::BottomDockWidgetArea|Qt::TopDockWidgetArea);logDock_->setWidget(log_);addDockWidget(Qt::BottomDockWidgetArea,logDock_);connect(toggleLogAction_,&QAction::toggled,logDock_,&QDockWidget::setVisible);connect(logDock_,&QDockWidget::visibilityChanged,this,[this](bool on){if(toggleLogAction_){QSignalBlocker b(toggleLogAction_);toggleLogAction_->setChecked(on);}QSettings("OpenAstroLink","OpenAstroSuiteGui").setValue("ui/logVisible",on);});
    navigationList_->setCurrentRow(1);
    auto*viewMenu=menuBar()->addMenu("&View");auto*themeMenu=viewMenu->addMenu("Night vision mode");auto*themeGroup=new QActionGroup(this);themeGroup->setExclusive(true);
    auto addThemeAction=[this,themeMenu,themeGroup](const QString &name,UiTheme theme){auto*a=themeMenu->addAction(name);a->setCheckable(true);a->setData(int(theme));a->setChecked(theme==uiTheme_);themeGroup->addAction(a);};
    addThemeAction("Normal",UiTheme::Normal);addThemeAction("Night Vision",UiTheme::NightVision);addThemeAction("Strict Night Mode",UiTheme::StrictNight);
    connect(themeGroup,&QActionGroup::triggered,this,[this](QAction*a){applyTheme(UiTheme(a->data().toInt()));});
    auto*cycleTheme=viewMenu->addAction("Cycle night vision mode");cycleTheme->setShortcut(QKeySequence("Ctrl+Shift+N"));connect(cycleTheme,&QAction::triggered,this,[this,themeGroup](){const UiTheme next=uiTheme_==UiTheme::Normal?UiTheme::NightVision:(uiTheme_==UiTheme::NightVision?UiTheme::StrictNight:UiTheme::Normal);applyTheme(next);for(auto*a:themeGroup->actions())a->setChecked(a->data().toInt()==int(next));});
    auto*layoutMenu=viewMenu->addMenu("Desktop layout");layoutMenu->addAction(toggleNavigationAction_);layoutMenu->addAction(toggleContextAction_);layoutMenu->addAction(toggleLogAction_);layoutMenu->addSeparator();layoutMenu->addAction(compactLayoutAction_);layoutMenu->addAction(workspaceOnlyAction_);
    restoreDesktopLayout();
    connect(c_,&ObservatoryController::logMessage,this,&MainWindow::appendLog);connect(c_,&ObservatoryController::videoFrameCaptured,this,[this](const QImage&i,const QString&role,const QJsonObject&stats){
        if(role=="main"){
            // Latest-frame GUI semantics: keep only the newest decoded preview.
            // The presenter timer paints at most once per display tick, so a
            // temporary Qt/UI stall cannot build an unbounded queue of old
            // preview frames and collapse apparent Live View FPS.
            pendingMainLiveImage_=i;pendingMainLiveStats_=stats;++pendingMainLiveSerial_;lastMainLiveStats_=stats;
        }else{
            lastGuideLiveStats_=stats;
            if(dualGuideImage_&&dualGuideImage_->isVisible()&&!i.isNull()){QImage shown=displayPreviewImage(i,false);QPainter p(&shown);p.setPen(QPen(themeColor(QColor(80,255,120)),2));const QPointF c(shown.width()/2.0,shown.height()/2.0);const int arm=std::max(24,std::min(shown.width(),shown.height())/12);p.drawLine(QPointF(c.x()-arm,c.y()),QPointF(c.x()+arm,c.y()));p.drawLine(QPointF(c.x(),c.y()-arm),QPointF(c.x(),c.y()+arm));p.end();dualGuideImage_->setPixmap(QPixmap::fromImage(shown).scaled(dualGuideImage_->size(),Qt::KeepAspectRatio,Qt::FastTransformation));}
        }
    });connect(c_,&ObservatoryController::frameCaptured,this,[this](const QImage&i,const QString&id){
        // Science/AF still frames use this path. High-rate Live View uses only
        // videoFrameCaptured + the latest-frame presenter above.
        const bool liveFrame=id.startsWith("live-");if(liveFrame)return;
        lastImage_=i;renderCameraFrame(i);const bool scienceFrame=!id.startsWith("af-preview-")&&!id.startsWith("focus-preview-");if(histogramEnabled_&&histogramEnabled_->isChecked())updateHistogram(i,scienceFrame);if(scienceFrame)appendLog("Frame: "+id);if(!pendingSolveFrameId_.isEmpty()&&pendingSolveFrameId_==id){pendingSolveFrameId_.clear();QTimer::singleShot(0,this,[this](){SolveHint h;h.raDeg=hintRa_->value();h.decDeg=hintDec_->value();h.searchRadiusDeg=hintRadius_->value();c_->solveLast(h);});}
    });connect(c_,&ObservatoryController::solveCompleted,this,[this](const QJsonObject&o){appendLog(QString("Solve: %1 RA=%2 DEC=%3 matches=%4").arg(o.value("success").toBool()?"OK":"FAIL").arg(o.value("raDeg").toDouble()).arg(o.value("decDeg").toDouble()).arg(o.value("matchedStars").toInt()));updateAstrometryOverlay();updateStarMap();refreshSkyMapContext();});connect(c_,&ObservatoryController::autofocusProgress,this,[this](const QJsonObject&o){appendLog(QString("AF pos=%1 score=%2 ±%3 stars=%4").arg(o.value("position").toInt()).arg(o.value("score").toDouble()).arg(o.value("spread").toDouble()).arg(o.value("detectedStars").toInt()));if(focuserStatus_)focuserStatus_->setText(QString("Autofocus — position %1, score %2 ±%3").arg(o.value("position").toInt()).arg(o.value("score").toDouble()).arg(o.value("spread").toDouble()));});connect(c_,&ObservatoryController::autofocusCompleted,this,[this](const QJsonObject&o){appendLog(QString("AF %1 best=%2 score=%3 — %4").arg(o.value("success").toBool()?"OK":"FAIL").arg(o.value("bestPosition").toInt()).arg(o.value("bestScore").toDouble()).arg(o.value("message").toString()));if(o.value("success").toBool()&&focusPosition_){QSignalBlocker b(focusPosition_);focusPosition_->setValue(o.value("bestPosition").toInt());focusTargetInitialized_=true;focusTargetDirty_=false;}setAutofocusBusy(false);autofocusOperationId_.clear();refreshFocuserStatus();});connect(c_,&ObservatoryController::polarSampleCountChanged,this,[this](int n){polarSamples_->setText(QString("Samples: %1").arg(n));});connect(c_,&ObservatoryController::assistedPolarSampleCountChanged,this,[this](int n){if(assistedPolarSamples_)assistedPolarSamples_->setText(QString("Assisted samples: %1").arg(n));});connect(c_,&ObservatoryController::assistedPolarAlignmentCompleted,this,[this](const QJsonObject&o){if(assistedPolarResult_)assistedPolarResult_->setText(QString("%1\nPolar axis Az %2° Alt %3°; total %4′\nAdjust altitude %5′, azimuth %6′\nRMS %7′, span %8°, confidence %9").arg(o.value("message").toString()).arg(o.value("axisAzDeg").toDouble(),0,'f',3).arg(o.value("axisAltDeg").toDouble(),0,'f',3).arg(o.value("totalErrorArcmin").toDouble(),0,'f',2).arg(o.value("altitudeAdjustmentArcmin").toDouble(),0,'f',2).arg(o.value("azimuthAdjustmentArcmin").toDouble(),0,'f',2).arg(o.value("rmsResidualArcmin").toDouble(),0,'f',2).arg(o.value("skySpanDeg").toDouble(),0,'f',1).arg(o.value("confidence").toString()));});connect(c_,&ObservatoryController::polarAlignmentCompleted,this,[this](const QJsonObject&o){polarResult_->setText(QString("%1\nAxis RA %2°, DEC %3°\nTotal %4′\nAdjust altitude %5′, azimuth %6′").arg(o.value("message").toString()).arg(o.value("axisRaDeg").toDouble()).arg(o.value("axisDecDeg").toDouble()).arg(o.value("totalErrorArcmin").toDouble()).arg(o.value("altitudeAdjustmentArcmin").toDouble()).arg(o.value("azimuthAdjustmentArcmin").toDouble()));appendLog(QString("Automatic Polar Alignment completed: total error %1 arcmin").arg(o.value("totalErrorArcmin").toDouble(),0,'f',2));});connect(c_,&ObservatoryController::sessionChanged,this,[this](const QJsonObject&o){appendLog(QString("Session %1: %2").arg(o.value("name").toString(),o.value("state").toString()));});connect(c_,&ObservatoryController::motionEstimated,this,[this](const QJsonObject&o){appendLog(QString("Motion valid=%1 dx=%2 px dy=%3 px rot=%4° inliers=%5").arg(o.value("valid").toBool()).arg(o.value("dxPx").toDouble()).arg(o.value("dyPx").toDouble()).arg(o.value("rotationDeg").toDouble()).arg(o.value("inliers").toInt()));});connect(c_,&ObservatoryController::stateChanged,this,&MainWindow::updateMountStatusFromState);connect(c_,&ObservatoryController::stateChanged,this,&MainWindow::updateFocuserStatusFromState);connect(c_,&ObservatoryController::stateChanged,this,&MainWindow::updateDeviceStatusFromState);connect(c_,&ObservatoryController::stateChanged,this,&MainWindow::updateSkyMapFromState);connect(c_,&ObservatoryController::operationChanged,this,&MainWindow::updateOperation);connect(c_,&ObservatoryController::profileChanged,this,[this](){auto p=c_->profile();if(lat_){lat_->setValue(p.observer.latitudeDeg);lon_->setValue(p.observer.longitudeDeg);elevation_->setValue(p.observer.elevationM);}if(profileMountGeometry_){const int i=profileMountGeometry_->findData(int(p.mount.type));if(i>=0)profileMountGeometry_->setCurrentIndex(i);}if(profileAxis1Sign_)profileAxis1Sign_->setCurrentIndex(p.mount.axis1Sign>=0?0:1);if(profileAxis2Sign_)profileAxis2Sign_->setCurrentIndex(p.mount.axis2Sign>=0?0:1);if(profilePierSide_){const int i=profilePierSide_->findText(p.mount.preferredPierSide);if(i>=0)profilePierSide_->setCurrentIndex(i);}if(homeAxis1_)homeAxis1_->setValue(p.mount.homeAxis1Deg);if(homeAxis2_)homeAxis2_->setValue(p.mount.homeAxis2Deg);if(parkAxis1_)parkAxis1_->setValue(p.mount.parkAxis1Deg);if(parkAxis2_)parkAxis2_->setValue(p.mount.parkAxis2Deg);if(autoPierFlip_)autoPierFlip_->setChecked(p.mount.allowAutomaticPierFlip);if(maxGotoAxisDelta_)maxGotoAxisDelta_->setValue(p.mount.maxGotoAxisDeltaDeg);if(mountInvertAxis1_){QSignalBlocker b(mountInvertAxis1_);mountInvertAxis1_->setChecked(p.mount.axis1Sign<0);}if(mountInvertAxis2_){QSignalBlocker b(mountInvertAxis2_);mountInvertAxis2_->setChecked(p.mount.axis2Sign<0);}if(mountSiteLat_){mountSiteLat_->setValue(p.observer.latitudeDeg);mountSiteLon_->setValue(p.observer.longitudeDeg);mountSiteElevation_->setValue(p.observer.elevationM);}if(mountPreferBackendSite_){QSignalBlocker b(mountPreferBackendSite_);mountPreferBackendSite_->setChecked(p.mount.preferBackendSite);}if(polarSafeEnabled_)polarSafeEnabled_->setChecked(p.polarMotionLimits.enabled);if(polarMinAz_)polarMinAz_->setValue(p.polarMotionLimits.minAzDeg);if(polarMaxAz_)polarMaxAz_->setValue(p.polarMotionLimits.maxAzDeg);if(polarMinAlt_)polarMinAlt_->setValue(p.polarMotionLimits.minAltDeg);if(polarMaxAlt_)polarMaxAlt_->setValue(p.polarMotionLimits.maxAltDeg);if(observableSkyEnabled_)observableSkyEnabled_->setChecked(p.observableSky.enabled);if(observableSkyRejectGoto_)observableSkyRejectGoto_->setChecked(p.observableSky.rejectAutomatedGoto);if(observableSkyScheduler_)observableSkyScheduler_->setChecked(p.observableSky.schedulerEligibility);if(observableSkyRecheck_)observableSkyRecheck_->setValue(p.observableSky.recheckSeconds);if(observableSkyStatus_)observableSkyStatus_->setText(QString("Az %1..%2°, Alt %3..%4°%5").arg(p.observableSky.minAzDeg,0,'f',1).arg(p.observableSky.maxAzDeg,0,'f',1).arg(p.observableSky.minAltDeg,0,'f',1).arg(p.observableSky.maxAltDeg,0,'f',1).arg(p.observableSky.enabled?" (enabled)":" (disabled)"));if(mountRa_)synchronizeMountCoordinatesFrom("j2000");refreshSkyMapContext();});applyTheme(uiTheme_,false);QTimer::singleShot(0,this,[this](){c_->refreshState();refreshMountStatus();refreshFocuserStatus();refreshSkyMapContext();for(const auto&v:c_->operations(false))updateOperation(v.toObject());});}


QWidget *MainWindow::makeScrollableContext(QWidget *content){
    auto*area=new QScrollArea;area->setObjectName("oasContextScroll");area->setWidgetResizable(true);area->setFrameShape(QFrame::NoFrame);area->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);area->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);if(content){content->setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Preferred);area->setWidget(content);}return area;
}

void MainWindow::selectWorkspace(int index,bool persist){
    if(!leftTabs_||index<0||index>=leftTabs_->count())return;leftTabs_->setCurrentIndex(index);
    if(workspaceImagingAction_){QSignalBlocker a(workspaceImagingAction_),b(workspaceDualAction_),c(workspaceSkyAction_);workspaceImagingAction_->setChecked(index==0);workspaceDualAction_->setChecked(index==1);workspaceSkyAction_->setChecked(index==2);}
    if(persist)QSettings("OpenAstroLink","OpenAstroSuiteGui").setValue("ui/workspaceIndex",index);
}

void MainWindow::selectContext(int index,bool persist){
    if(!tabs_||index<0||index>=tabs_->count())return;tabs_->setCurrentIndex(index);if(contextTitle_)contextTitle_->setText(tabs_->tabText(index));
    if(navigationList_){for(int i=0;i<navigationList_->count();++i){auto*item=navigationList_->item(i);if(item->data(Qt::UserRole).toInt()==index){QSignalBlocker b(navigationList_);navigationList_->setCurrentItem(item);break;}}}
    if(persist)QSettings("OpenAstroLink","OpenAstroSuiteGui").setValue("ui/contextIndex",index);
}

void MainWindow::applyCompactLayout(bool enabled,bool persist){
    compactLayout_=enabled;
    if(navigationPanel_){navigationPanel_->setMinimumWidth(enabled?118:155);navigationPanel_->setMaximumWidth(enabled?155:235);}
    if(contextPanel_){contextPanel_->setMinimumWidth(enabled?255:320);contextPanel_->setMaximumWidth(enabled?390:560);}
    if(workspaceToolbar_)workspaceToolbar_->setToolButtonStyle(Qt::ToolButtonTextOnly);
    if(compactLayoutAction_&&compactLayoutAction_->isChecked()!=enabled){QSignalBlocker b(compactLayoutAction_);compactLayoutAction_->setChecked(enabled);}
    if(persist)QSettings("OpenAstroLink","OpenAstroSuiteGui").setValue("ui/compactLayout",enabled);
}

void MainWindow::setWorkspaceOnly(bool enabled,bool persist){
    if(workspaceOnly_==enabled){if(persist)QSettings("OpenAstroLink","OpenAstroSuiteGui").setValue("ui/workspaceOnly",enabled);return;}
    workspaceOnly_=enabled;
    if(enabled){preWorkspaceNavVisible_=navigationPanel_&&navigationPanel_->isVisible();preWorkspaceContextVisible_=contextPanel_&&contextPanel_->isVisible();preWorkspaceLogVisible_=logDock_&&logDock_->isVisible();if(navigationPanel_)navigationPanel_->hide();if(contextPanel_)contextPanel_->hide();if(logDock_)logDock_->hide();}
    else{if(navigationPanel_)navigationPanel_->setVisible(preWorkspaceNavVisible_);if(contextPanel_)contextPanel_->setVisible(preWorkspaceContextVisible_);if(logDock_)logDock_->setVisible(preWorkspaceLogVisible_);}
    if(workspaceOnlyAction_&&workspaceOnlyAction_->isChecked()!=enabled){QSignalBlocker b(workspaceOnlyAction_);workspaceOnlyAction_->setChecked(enabled);}
    if(toggleNavigationAction_){QSignalBlocker b(toggleNavigationAction_);toggleNavigationAction_->setChecked(enabled?preWorkspaceNavVisible_:(navigationPanel_&&navigationPanel_->isVisible()));}
    if(toggleContextAction_){QSignalBlocker b(toggleContextAction_);toggleContextAction_->setChecked(enabled?preWorkspaceContextVisible_:(contextPanel_&&contextPanel_->isVisible()));}
    if(toggleLogAction_){QSignalBlocker b(toggleLogAction_);toggleLogAction_->setChecked(enabled?preWorkspaceLogVisible_:(logDock_&&logDock_->isVisible()));}
    if(persist)QSettings("OpenAstroLink","OpenAstroSuiteGui").setValue("ui/workspaceOnly",enabled);
}

void MainWindow::restoreDesktopLayout(){
    QSettings s("OpenAstroLink","OpenAstroSuiteGui");
    if(s.contains("ui/windowGeometry"))restoreGeometry(s.value("ui/windowGeometry").toByteArray());
    if(s.contains("ui/windowState"))restoreState(s.value("ui/windowState").toByteArray());
    if(desktopSplitter_&&s.contains("ui/desktopSplitter"))desktopSplitter_->restoreState(s.value("ui/desktopSplitter").toByteArray());
    const QScreen*screen=QApplication::primaryScreen();const bool compactDefault=screen&&(screen->availableGeometry().width()<1500||screen->availableGeometry().height()<850);const bool compact=s.value("ui/compactLayout",compactDefault).toBool();applyCompactLayout(compact,false);
    const bool nav=s.value("ui/navigationVisible",true).toBool(),ctx=s.value("ui/contextVisible",true).toBool(),lg=s.value("ui/logVisible",false).toBool();
    if(toggleNavigationAction_){QSignalBlocker b(toggleNavigationAction_);toggleNavigationAction_->setChecked(nav);}if(navigationPanel_)navigationPanel_->setVisible(nav);
    if(toggleContextAction_){QSignalBlocker b(toggleContextAction_);toggleContextAction_->setChecked(ctx);}if(contextPanel_)contextPanel_->setVisible(ctx);
    if(toggleLogAction_){QSignalBlocker b(toggleLogAction_);toggleLogAction_->setChecked(lg);}if(logDock_)logDock_->setVisible(lg);
    selectContext(std::clamp(s.value("ui/contextIndex",1).toInt(),0,tabs_?tabs_->count()-1:0),false);selectWorkspace(std::clamp(s.value("ui/workspaceIndex",0).toInt(),0,leftTabs_?leftTabs_->count()-1:0),false);
    preWorkspaceNavVisible_=nav;preWorkspaceContextVisible_=ctx;preWorkspaceLogVisible_=lg;
    const bool only=s.value("ui/workspaceOnly",false).toBool();if(only)setWorkspaceOnly(true,false);
}

void MainWindow::persistDesktopLayout(){
    QSettings s("OpenAstroLink","OpenAstroSuiteGui");s.setValue("ui/windowGeometry",saveGeometry());s.setValue("ui/windowState",saveState());if(desktopSplitter_)s.setValue("ui/desktopSplitter",desktopSplitter_->saveState());if(tabs_)s.setValue("ui/contextIndex",tabs_->currentIndex());if(leftTabs_)s.setValue("ui/workspaceIndex",leftTabs_->currentIndex());s.setValue("ui/compactLayout",compactLayout_);s.setValue("ui/workspaceOnly",workspaceOnly_);if(!workspaceOnly_){s.setValue("ui/navigationVisible",navigationPanel_&&navigationPanel_->isVisible());s.setValue("ui/contextVisible",contextPanel_&&contextPanel_->isVisible());s.setValue("ui/logVisible",logDock_&&logDock_->isVisible());}
}

void MainWindow::closeEvent(QCloseEvent *event){persistDesktopLayout();QMainWindow::closeEvent(event);}

QWidget *MainWindow::buildSkyMapPanel(){
    auto*w=new QWidget;auto*l=new QVBoxLayout(w);
    auto*top=new QHBoxLayout;skySearch_=new QLineEdit;skySearch_->setPlaceholderText("Find: Vega, Polaris, M31, M42 …");auto*find=new QPushButton("Find");auto*reset=new QPushButton("Reset view");top->addWidget(skySearch_,1);top->addWidget(find);top->addWidget(reset);l->addLayout(top);
    auto*options=new QHBoxLayout;skyLabels_=new QCheckBox("Labels");skyDsos_=new QCheckBox("DSO");skyConstellations_=new QCheckBox("Constellations");skySkyViewOrientation_=new QCheckBox("Sky-view orientation (E left / W right)");skyLabels_->setChecked(true);skyDsos_->setChecked(true);skyConstellations_->setChecked(true);skySkyViewOrientation_->setChecked(QSettings("OpenAstroLink","OpenAstroSuiteGui").value("skyMap/skyViewOrientation",true).toBool());options->addWidget(skyLabels_);options->addWidget(skyDsos_);options->addWidget(skyConstellations_);options->addWidget(skySkyViewOrientation_);options->addStretch();l->addLayout(options);

    auto*frames=new QGroupBox("Camera footprints / framing");auto*ff=new QGridLayout(frames);
    skyShowSolvedFrame_=new QCheckBox("Solved");skyShowSolvedFrame_->setChecked(true);
    skyShowMainFrame_=new QCheckBox("Main planned");skyShowMainFrame_->setChecked(true);
    skyShowGuideFrame_=new QCheckBox("Guide planned");skyShowGuideFrame_->setChecked(false);
    skyFrameLabels_=new QCheckBox("Frame labels");skyFrameLabels_->setChecked(true);
    skyPlannerGrid_=new QCheckBox("Mosaic planner grid");skyPlannerGrid_->setChecked(false);
    skyMainRotation_=dspin(-180.0,180.0,0.0,1);skyGuideRotation_=dspin(-180.0,180.0,0.0,1);
    ff->addWidget(skyShowSolvedFrame_,0,0);ff->addWidget(skyShowMainFrame_,0,1);ff->addWidget(skyShowGuideFrame_,0,2);ff->addWidget(skyFrameLabels_,0,3);
    ff->addWidget(new QLabel("Main PA, deg"),1,0);ff->addWidget(skyMainRotation_,1,1);ff->addWidget(new QLabel("Guide PA, deg"),1,2);ff->addWidget(skyGuideRotation_,1,3);ff->addWidget(skyPlannerGrid_,2,0,1,4);
    skyFrameInfo_=new QLabel("Frames: waiting for profile/solve context");skyFrameInfo_->setWordWrap(true);ff->addWidget(skyFrameInfo_,3,0,1,4);l->addWidget(frames);

    skyMap_=new SkyMapWidget;skyMap_->setSkyViewOrientation(skySkyViewOrientation_?skySkyViewOrientation_->isChecked():true);skyMap_->setToolTip("Live local-sky horizon map: current UTC/site, Sun/Moon/planets + bright stars/DSOs. Sky-view orientation matches an observer looking upward (east left, west right), like Stellarium; disable it for terrestrial-map orientation. Drag to pan, wheel to zoom, click to select, double-click to slew");l->addWidget(skyMap_,1);
    skySelection_=new QLabel("Select an object or click any visible sky position.");skySelection_->setWordWrap(true);skySelection_->setMinimumHeight(45);l->addWidget(skySelection_);
    auto*actions=new QGridLayout;auto*slew=new QPushButton("Slew");auto*sync=new QPushButton("Sync");auto*abort=new QPushButton("Abort slew");auto*park=new QPushButton("Park");auto*unpark=new QPushButton("Unpark");auto*schedule=new QPushButton("Use in Scheduler");actions->addWidget(slew,0,0);actions->addWidget(sync,0,1);actions->addWidget(abort,0,2);actions->addWidget(park,1,0);actions->addWidget(unpark,1,1);actions->addWidget(schedule,1,2);l->addLayout(actions);

    auto*stellarium=new QGroupBox("Stellarium frame export (Remote Control plugin)");auto*sr=new QGridLayout(stellarium);
    stellariumRemoteUrl_=new QLineEdit(QSettings("OpenAstroLink","OpenAstroSuite").value("stellarium/remoteControlUrl","http://127.0.0.1:8090").toString());
    stellariumRemoteUrl_->setPlaceholderText("http://127.0.0.1:8090");
    skyStellariumFrameSource_=new QComboBox;skyStellariumFrameSource_->addItems(QStringList{"Solved frame","Main planned frame","Guide planned frame","Mosaic envelope"});
    auto*sendStellarium=new QPushButton("Send frame");auto*hideStellarium=new QPushButton("Hide frame");
    sr->addWidget(new QLabel("Remote Control URL"),0,0);sr->addWidget(stellariumRemoteUrl_,0,1,1,3);sr->addWidget(new QLabel("Frame"),1,0);sr->addWidget(skyStellariumFrameSource_,1,1);sr->addWidget(sendStellarium,1,2);sr->addWidget(hideStellarium,1,3);l->addWidget(stellarium);

    auto findObject=[this](){if(!skyMap_->selectObjectByName(skySearch_->text())){showError("Sky Map object not found: "+skySearch_->text());return;}skyMap_->focusSelected();updateSkySelectionText();refreshSkyMapContext();};
    connect(find,&QPushButton::clicked,this,findObject);connect(skySearch_,&QLineEdit::returnPressed,this,findObject);connect(reset,&QPushButton::clicked,skyMap_,&SkyMapWidget::resetView);
    connect(skyLabels_,&QCheckBox::toggled,skyMap_,&SkyMapWidget::setShowLabels);connect(skyDsos_,&QCheckBox::toggled,skyMap_,&SkyMapWidget::setShowDsos);connect(skyConstellations_,&QCheckBox::toggled,skyMap_,&SkyMapWidget::setShowConstellations);connect(skySkyViewOrientation_,&QCheckBox::toggled,this,[this](bool enabled){if(skyMap_)skyMap_->setSkyViewOrientation(enabled);QSettings("OpenAstroLink","OpenAstroSuiteGui").setValue("skyMap/skyViewOrientation",enabled);appendLog(QString("Sky Map orientation: %1").arg(enabled?"sky-view / Stellarium (E left, W right)":"map-view (E right, W left)"));});
    connect(skyShowSolvedFrame_,&QCheckBox::toggled,skyMap_,&SkyMapWidget::setShowSolvedFrame);connect(skyShowMainFrame_,&QCheckBox::toggled,skyMap_,&SkyMapWidget::setShowMainFrame);connect(skyShowGuideFrame_,&QCheckBox::toggled,skyMap_,&SkyMapWidget::setShowGuideFrame);connect(skyFrameLabels_,&QCheckBox::toggled,skyMap_,&SkyMapWidget::setShowFrameLabels);
    connect(skyPlannerGrid_,&QCheckBox::toggled,this,[this](){refreshSkyMapContext();});connect(skyMainRotation_,qOverload<double>(&QDoubleSpinBox::valueChanged),this,[this](double v){if(mosaicRotation_&&std::abs(mosaicRotation_->value()-v)>1e-9){QSignalBlocker b(mosaicRotation_);mosaicRotation_->setValue(v);}refreshSkyMapContext();});connect(skyGuideRotation_,qOverload<double>(&QDoubleSpinBox::valueChanged),this,[this](){refreshSkyMapContext();});
    connect(skyMap_,&SkyMapWidget::selectionChanged,this,[this](const QString&,double,double){updateSkySelectionText();if(skyMap_&&skyMap_->hasSelection()&&mountRa_&&mountDec_){const auto target=skyMap_->selectedCoordinate();mountCoordinateSyncing_=true;{QSignalBlocker a(mountRa_),b(mountDec_);mountRa_->setValue(target.raDeg);mountDec_->setValue(target.decDeg);}mountCoordinateSyncing_=false;synchronizeMountCoordinatesFrom("j2000");appendLog(QString("Mount target fields copied from Sky Map: %1 — RA=%2° DEC=%3° J2000").arg(skyMap_->selectedName()).arg(target.raDeg,0,'f',6).arg(target.decDeg,0,'f',6));}refreshSkyMapContext();});
    auto slewSelected=[this](){if(!skyMap_||!skyMap_->hasSelection()){showError("Select a Sky Map target or click a sky position first");return;}const QString objectName=skyMap_->selectedName();if(objectName=="Sun"){showError("Sun is display-only in Sky Map. OAL intentionally blocks one-click Sun GOTO unless a dedicated solar-safety workflow is enabled.");return;}QString e;const auto target=skyMap_->selectedCoordinate();if(!c_->slewMount(target,&e)){showError(e.isEmpty()?"Mount GOTO rejected":e);return;}TrackingRate rate=objectName=="Moon"?TrackingRate::Lunar:TrackingRate::Sidereal;QString te;if(c_->setMountTracking(true,rate,&te)){if(mountTracking_){QSignalBlocker b(mountTracking_);mountTracking_->setChecked(true);}if(mountTrackingRate_){const int i=mountTrackingRate_->findData(objectName=="Moon"?"lunar":"sidereal");if(i>=0){QSignalBlocker b(mountTrackingRate_);mountTrackingRate_->setCurrentIndex(i);}}appendLog(QString("Sky Map GOTO: %1 — RA=%2° DEC=%3° J2000; tracking=%4").arg(objectName).arg(target.raDeg,0,'f',6).arg(target.decDeg,0,'f',6).arg(objectName=="Moon"?"lunar":"sidereal"));}else appendLog(QString("Sky Map GOTO accepted but tracking could not be enabled: %1").arg(te));};
    connect(slew,&QPushButton::clicked,this,slewSelected);connect(skyMap_,&SkyMapWidget::objectActivated,this,[slewSelected](const QString&,double,double){slewSelected();});
    connect(sync,&QPushButton::clicked,this,[this](){if(!skyMap_||!skyMap_->hasSelection()){showError("Select a Sky Map target or click a sky position first");return;}QString e;const auto target=skyMap_->selectedCoordinate();if(!c_->syncMount(target,&e))showError(e.isEmpty()?"Mount Sync rejected":e);else appendLog("Sky Map Sync: "+skyMap_->selectedName());});
    connect(abort,&QPushButton::clicked,this,[this](){QString e;if(!c_->abortMountMotion(&e))showError(e.isEmpty()?"Mount abort failed":e);else appendLog("Sky Map: mount abort requested");});
    connect(park,&QPushButton::clicked,this,[this](){QString e;if(!c_->parkMount(true,&e))showError(e.isEmpty()?"Park failed":e);else appendLog("Sky Map: park requested");});
    connect(unpark,&QPushButton::clicked,this,[this](){QString e;if(!c_->parkMount(false,&e))showError(e.isEmpty()?"Unpark failed":e);else appendLog("Sky Map: unpark requested");});
    connect(schedule,&QPushButton::clicked,this,[this](){if(!skyMap_||!skyMap_->hasSelection()){showError("Select a Sky Map target or click a sky position first");return;}if(!targetRa_||!targetDec_||!targetName_){showError("Scheduler controls are not ready yet");return;}const auto target=skyMap_->selectedCoordinate();targetName_->setText(skyMap_->selectedName());targetRa_->setValue(target.raDeg);targetDec_->setValue(target.decDeg);if(mosaicRotation_)mosaicRotation_->setValue(skyMainRotation_?skyMainRotation_->value():0.0);if(tabs_)for(int i=0;i<tabs_->count();++i)if(tabs_->tabText(i)=="Scheduler"){tabs_->setCurrentIndex(i);break;}appendLog("Scheduler target/framing set from Sky Map: "+skyMap_->selectedName());});
    connect(stellariumRemoteUrl_,&QLineEdit::editingFinished,this,[this](){QSettings("OpenAstroLink","OpenAstroSuite").setValue("stellarium/remoteControlUrl",stellariumRemoteUrl_->text().trimmed());});
    connect(sendStellarium,&QPushButton::clicked,this,[this](){SkyFrame frame;if(!skyMap_)return;switch(skyStellariumFrameSource_->currentIndex()){case 0:frame=skyMap_->solvedFrame();break;case 1:frame=skyMap_->mainPlannedFrame();break;case 2:frame=skyMap_->guidePlannedFrame();break;default:frame=skyMap_->plannerEnvelopeFrame();break;}QString e;StellariumRemoteControlClient rc;if(!rc.sendFrame(QUrl(stellariumRemoteUrl_->text().trimmed()),frame,&e)){showError("Stellarium frame export failed: "+e);return;}appendLog(QString("Stellarium frame exported: %1 %2° x %3° PA %4°").arg(frame.label).arg(frame.widthDeg,0,'f',3).arg(frame.heightDeg,0,'f',3).arg(frame.rotationDeg,0,'f',1));});
    connect(hideStellarium,&QPushButton::clicked,this,[this](){QString e;StellariumRemoteControlClient rc;if(!rc.hideFrame(QUrl(stellariumRemoteUrl_->text().trimmed()),&e))showError("Could not hide Stellarium frame: "+e);else appendLog("Stellarium FOV frame hidden");});
    skyMapTimer_=new QTimer(this);skyMapTimer_->setInterval(5000);connect(skyMapTimer_,&QTimer::timeout,this,[this](){if(!skyMap_)return;skyMap_->setUtc(QDateTime::currentDateTimeUtc());updateSkySelectionText();refreshSkyMapContext();});skyMapTimer_->start();
    return w;
}

void MainWindow::refreshSkyMapContext(){
    if(!skyMap_)return;const auto p=c_->profile();skyMap_->setObserver(p.observer);skyMap_->setUtc(QDateTime::currentDateTimeUtc());skyMap_->setObservableSkyRegion(p.observableSky);
    MountStatus st;QString e;const bool mountValid=c_->mountStatus(st,&e)&&st.coordinateValid;if(mountValid)skyMap_->setMountCoordinate(st.coordinate,true);else skyMap_->setMountCoordinate({},false);
    const auto solved=c_->lastSolvedFrame();skyMap_->setSolvedFrame(solved);if(solved.valid)skyMap_->setSolvedCoordinate(solved.center,true);else{const auto &solve=c_->lastSolve();skyMap_->setSolvedCoordinate({solve.raDeg,solve.decDeg,solve.frame},solve.success);}
    std::optional<EquatorialCoord> anchor;if(skyMap_->hasSelection())anchor=skyMap_->selectedCoordinate();else if(mountValid)anchor=st.coordinate;else if(solved.valid)anchor=solved.center;
    SkyFrame mainFrame,guideFrame;if(anchor){mainFrame=profileSkyFrame("main-profile","Main planned",*anchor,p.arcsecPerPixel(),p.sensorWidthPx,p.sensorHeightPx,skyMainRotation_?skyMainRotation_->value():0.0);guideFrame=profileSkyFrame("guide-profile","Guide planned",*anchor,p.guideArcsecPerPixel(),p.guideSensorWidthPx,p.guideSensorHeightPx,skyGuideRotation_?skyGuideRotation_->value():0.0);}skyMap_->setMainPlannedFrame(mainFrame);skyMap_->setGuidePlannedFrame(guideFrame);
    const int cols=mosaicCols_?mosaicCols_->value():3,rows=mosaicRows_?mosaicRows_->value():2;const double overlap=mosaicOverlap_?mosaicOverlap_->value():15.0;skyMap_->setPlannerMosaic(mainFrame,cols,rows,overlap,skyPlannerGrid_&&skyPlannerGrid_->isChecked());
    if(skyFrameInfo_){QStringList info;if(solved.valid)info<<QString("Solved %1° × %2° PA %3° (%4 px)").arg(solved.widthDeg,0,'f',3).arg(solved.heightDeg,0,'f',3).arg(solved.rotationDeg,0,'f',1).arg(QString("%1x%2").arg(solved.widthPx).arg(solved.heightPx));if(mainFrame.valid)info<<QString("Main profile %1° × %2° PA %3°").arg(mainFrame.widthDeg,0,'f',3).arg(mainFrame.heightDeg,0,'f',3).arg(mainFrame.rotationDeg,0,'f',1);if(guideFrame.valid)info<<QString("Guide %1° × %2° PA %3°").arg(guideFrame.widthDeg,0,'f',3).arg(guideFrame.heightDeg,0,'f',3).arg(guideFrame.rotationDeg,0,'f',1);if(skyPlannerGrid_&&skyPlannerGrid_->isChecked()&&mainFrame.valid)info<<QString("Mosaic %1×%2, overlap %3%").arg(cols).arg(rows).arg(overlap,0,'f',1);skyFrameInfo_->setText(info.isEmpty()?"Frames: no valid optical/solve context":info.join("   |   "));}
    updateSkySelectionText();
}

void MainWindow::updateSkyMapFromState(const QJsonObject&state){
    if(!skyMap_)return;const auto m=state.value("mount").toObject();if(m.isEmpty()){skyMap_->setMountCoordinate({},false);return;}const bool valid=!m.contains("coordinateValid")||m.value("coordinateValid").toBool();const auto frame=equatorialFrameFromString(m.value("coordinateFrame").toString("J2000"));skyMap_->setMountCoordinate({m.value("raDeg").toDouble(),m.value("decDeg").toDouble(),frame},valid);updateSkySelectionText();
}

void MainWindow::updateSkySelectionText(){
    if(!skySelection_||!skyMap_)return;if(!skyMap_->hasSelection()){skySelection_->setText("Select a catalogue object or click any point inside the horizon circle. Double-clicking either target sends a GOTO through the active OAL mount backend.");return;}const auto eq=skyMap_->selectedCoordinate();const auto h=skyMap_->selectedHorizontal();const double raHours=eq.raDeg/15.0;const bool custom=skyMap_->selectedKind()=="Point";const QString magnitude=custom?QString{}:QString("   mag %1").arg(skyMap_->selectedMagnitude(),0,'f',2);skySelection_->setText(QString("%1  [%2]   RA %3 h / %4°   DEC %5°   Alt %6°   Az %7°%8%9").arg(skyMap_->selectedName(),skyMap_->selectedKind()).arg(raHours,0,'f',4).arg(eq.raDeg,0,'f',5).arg(eq.decDeg,0,'f',5).arg(h.altDeg,0,'f',2).arg(h.azDeg,0,'f',2).arg(magnitude).arg(h.altDeg<0.0?"   — below horizon":""));
}

QWidget *MainWindow::buildDevicesTab(){auto*w=new QWidget;auto*l=new QVBoxLayout(w);
    auto make=[&](const QString&name,QComboBox*&combo,QLineEdit*&endpoint,QLabel*&status,const QStringList&items,auto connectCallback,auto disconnectCallback){
        auto*g=new QGroupBox(name);auto*f=new QFormLayout(g);combo=new QComboBox;populateBackendCombo(combo,items);endpoint=new QLineEdit;status=new QLabel("Disconnected");status->setWordWrap(true);auto*b=new QPushButton("Connect / reconnect");auto*d=new QPushButton("Disconnect");
        combo->setProperty("oasUserSelectionDirty",false);
        connect(combo,QOverload<int>::of(&QComboBox::activated),this,[combo](int){combo->setProperty("oasUserSelectionDirty",true);});
        connect(endpoint,&QLineEdit::textEdited,this,[combo](const QString&){combo->setProperty("oasUserSelectionDirty",true);});
        f->addRow("Backend",combo);f->addRow("Endpoint / index",endpoint);f->addRow("Status",status);f->addRow(b);f->addRow(d);
        connect(b,&QPushButton::clicked,this,[this,name,combo,endpoint,status,connectCallback](){
            const QString requestedBackend=combo->currentText();const QString requestedEndpoint=endpoint->text();combo->setProperty("oasUserSelectionDirty",true);
            QString e;if(!(c_->*connectCallback)(requestedBackend,requestedEndpoint,&e)){
                const QString reason=e.isEmpty()?QString("Unknown device connection error"):e;
                appendLog(QString("%1 connect failed: backend=%2 endpoint=%3 — %4").arg(name,requestedBackend,requestedEndpoint,reason));
                if(status){status->setText(QString("Connect failed for %1 — %2").arg(requestedBackend,reason));status->setStyleSheet(QString("color:%1").arg(themeColor(QColor(170,0,0)).name()));}
                showError(reason);return;
            }
            combo->setProperty("oasUserSelectionDirty",false);c_->refreshState();
        });
        connect(d,&QPushButton::clicked,this,[this,combo,disconnectCallback](){QString e;if(!(c_->*disconnectCallback)(&e))showError(e);else{combo->setProperty("oasUserSelectionDirty",false);c_->refreshState();}});l->addWidget(g);
    };
    make("Main camera",cameraBackend_,cameraEndpoint_,cameraDeviceStatus_,c_->cameraBackends(),&ObservatoryController::connectCamera,&ObservatoryController::disconnectCamera);cameraEndpoint_->setText("0");
    connect(cameraBackend_,&QComboBox::currentTextChanged,this,[this](const QString&b){
        const bool native=b.startsWith("native:");cameraEndpoint_->setEnabled(!native);
        if(native){cameraEndpoint_->clear();cameraEndpoint_->setPlaceholderText("Transport is owned by the native OAL driver");}
        else if(b=="opencv")cameraEndpoint_->setPlaceholderText("Video device index, e.g. 0");
        else cameraEndpoint_->setPlaceholderText("Compatibility backend endpoint / index");
    });
    if(cameraBackend_->currentText().startsWith("native:")){cameraEndpoint_->clear();cameraEndpoint_->setEnabled(false);cameraEndpoint_->setPlaceholderText("Transport is owned by the native OAL driver");}
    make("Guide camera",guideCameraBackend_,guideCameraEndpoint_,guideCameraDeviceStatus_,c_->cameraBackends(),&ObservatoryController::connectGuideCamera,&ObservatoryController::disconnectGuideCamera);guideCameraEndpoint_->setText("1");
    connect(guideCameraBackend_,&QComboBox::currentTextChanged,this,[this](const QString&b){const bool native=b.startsWith("native:");guideCameraEndpoint_->setEnabled(!native);if(native){guideCameraEndpoint_->clear();guideCameraEndpoint_->setPlaceholderText("Transport is owned by the native OAL driver");}else guideCameraEndpoint_->setPlaceholderText("Guide camera endpoint / index");});
    if(guideCameraBackend_->currentText().startsWith("native:")){guideCameraEndpoint_->clear();guideCameraEndpoint_->setEnabled(false);guideCameraEndpoint_->setPlaceholderText("Transport is owned by the native OAL driver");}
    auto*cameraHint=new QLabel("OpenCV/UVC is a compatibility backend, not a native-discovery driver. For a built-in webcam select opencv and use its video index (usually 0). Main and Guide are separate persisted roles; one physical UVC index cannot be assigned to both at once.");cameraHint->setWordWrap(true);cameraHint->setObjectName("oasMutedLabel");l->addWidget(cameraHint);
    make("Mount",mountBackend_,mountEndpoint_,mountDeviceStatus_,c_->mountBackends(),&ObservatoryController::connectMount,&ObservatoryController::disconnectMount);mountEndpoint_->setPlaceholderText("COM3, /dev/ttyUSB0, URL, or INDI host:7624/Exact Device Name");
    lastMountBackend_=mountBackend_->currentText();
    connect(mountBackend_,&QComboBox::currentTextChanged,this,[this](const QString&b){
        if(!lastMountBackend_.isEmpty())mountEndpointsByBackend_[lastMountBackend_]=mountEndpoint_->text();
        lastMountBackend_=b;
        const bool native=b.startsWith("native:");mountEndpoint_->setEnabled(!native);
        if(native){mountEndpoint_->clear();mountEndpoint_->setPlaceholderText("Transport is owned by the native OAL driver");}
        else {
            QString next=mountEndpointsByBackend_.value(b);
            if(next.isEmpty()&&(b=="synscan-app"||b=="synscan-wifi"))next="auto";
            if(next.isEmpty()&&b=="ascom-classic")next="EQMOD.Telescope";
            mountEndpoint_->setText(next);
            if(b=="indi")mountEndpoint_->setPlaceholderText("127.0.0.1:7624/Exact INDI mount device name");
            else if(b=="serial-lx200")mountEndpoint_->setPlaceholderText("/dev/ttyUSB0 or COM3");
            else if(b=="synscan-app")mountEndpoint_->setPlaceholderText("auto, or IP of PHONE/PC running SynScan Pro:11881 (not mount Wi-Fi IP)");
            else if(b=="synscan-wifi")mountEndpoint_->setPlaceholderText("auto, or mount/EQDrive Wi-Fi adapter IP[:11880] (direct UDP, no SynScan Pro)");
            else if(b=="ascom-classic")mountEndpoint_->setPlaceholderText("ASCOM Telescope ProgID, e.g. EQMOD.Telescope");
            else mountEndpoint_->setPlaceholderText("Compatibility endpoint / URL");
        }
    });
    if(mountBackend_->currentText().startsWith("native:")){mountEndpoint_->clear();mountEndpoint_->setEnabled(false);mountEndpoint_->setPlaceholderText("Transport is owned by the native OAL driver");}
    else if(mountBackend_->currentText()=="ascom-classic"&&mountEndpoint_->text().trimmed().isEmpty())mountEndpoint_->setText("EQMOD.Telescope");
    auto*ascomChooser=new QPushButton("ASCOM Chooser...");auto*ascomSetup=new QPushButton("ASCOM Properties...");
    auto updateAscomButtons=[this,ascomChooser,ascomSetup](const QString&b){const bool on=!c_->isRemote()&&b=="ascom-classic";ascomChooser->setEnabled(on);ascomSetup->setEnabled(on);};updateAscomButtons(mountBackend_->currentText());
    connect(mountBackend_,&QComboBox::currentTextChanged,this,updateAscomButtons);
    connect(ascomChooser,&QPushButton::clicked,this,[this](){QString selected,e;if(!AscomClassicMount::chooseTelescope(mountEndpoint_->text(),selected,&e)){if(!e.isEmpty())showError(e);return;}const int i=mountBackend_->findText("ascom-classic");if(i>=0)mountBackend_->setCurrentIndex(i);mountEndpoint_->setText(selected);appendLog("Classic ASCOM telescope selected: "+selected);});
    connect(ascomSetup,&QPushButton::clicked,this,[this](){QString e;if(!AscomClassicMount::setupTelescope(mountEndpoint_->text(),&e))showError(e);else appendLog("Classic ASCOM properties closed");});
    l->addWidget(ascomChooser);l->addWidget(ascomSetup);
    make("Focuser",focuserBackend_,focuserEndpoint_,focuserDeviceStatus_,c_->focuserBackends(),&ObservatoryController::connectFocuser,&ObservatoryController::disconnectFocuser);focuserEndpoint_->setPlaceholderText("Compatibility only; native Gemini appears as native:oal.gemini/... after discovery");
    connect(focuserBackend_,&QComboBox::currentTextChanged,this,[this](const QString&b){
        const bool native=b.startsWith("native:");focuserEndpoint_->setEnabled(!native);
        if(native){focuserEndpoint_->clear();focuserEndpoint_->setPlaceholderText("Transport is owned by the native OAL driver");}
        else if(b=="gemini-eaf")focuserEndpoint_->setPlaceholderText("Compatibility only: alpaca:<URL> or indi:127.0.0.1:7624/Device; native Gemini uses native:oal.gemini/...");
        else if(b=="indi")focuserEndpoint_->setPlaceholderText("127.0.0.1:7624/Exact INDI focuser device name");
        else focuserEndpoint_->setPlaceholderText("Compatibility endpoint / URL");
    });
    if(focuserBackend_->currentText().startsWith("native:")){focuserEndpoint_->clear();focuserEndpoint_->setEnabled(false);focuserEndpoint_->setPlaceholderText("Transport is owned by the native OAL driver");}

    auto*auxBox=new QGroupBox("Observatory device classes — API placeholders");auto*auxForm=new QFormLayout(auxBox);
    const std::pair<const char*,const char*> aux[]={{"Filter wheel","filter-wheel"},{"Rotator","rotator"},{"Dome / roll-off roof","dome"},{"Weather station","weather"},{"GPS / GNSS","gps"},{"Power / switch","power"},{"Cover / flat calibrator","cover-calibrator"},{"Safety monitor","safety-monitor"}};
    for(const auto &entry:aux){auto*status=new QLabel(QString("Stub only — OAL type '%1' reserved; no backend/controls yet").arg(QString::fromLatin1(entry.second)));status->setWordWrap(true);status->setObjectName("oasMutedLabel");auxForm->addRow(entry.first,status);}
    l->addWidget(auxBox);

    auto*serialBox=new QGroupBox("Native serial discovery");auto*serialForm=new QFormLayout(serialBox);
    nativeSerialDriver_=new QComboBox;nativeSerialDriver_->addItem("Gemini EAF","oal.gemini");nativeSerialDriver_->addItem("Sky-Watcher / EqMount","oal.skywatcher");nativeSerialDriver_->addItem("EQDrive native","oal.eqdrive");nativeSerialPort_=new QComboBox;
    auto reloadSerialPorts=[this](){
        const QString driverId=nativeSerialDriver_->currentData().toString();const QString selected=c_->nativeSerialPortOverride(driverId);nativeSerialPort_->clear();nativeSerialPort_->addItem("Auto — scan all serial ports",QString());int selectedIndex=0;
        for(const auto&v:c_->availableSerialPorts()){const auto p=v.toObject();const QString port=p.value("port").toString();QString label=port;const QString description=p.value("description").toString();const QString manufacturer=p.value("manufacturer").toString();if(!description.isEmpty())label+=" — "+description;else if(!manufacturer.isEmpty())label+=" — "+manufacturer;nativeSerialPort_->addItem(label,port);if(port==selected)selectedIndex=nativeSerialPort_->count()-1;}
        if(!selected.isEmpty()&&selectedIndex==0){nativeSerialPort_->addItem(selected+" — not currently present",selected);selectedIndex=nativeSerialPort_->count()-1;}nativeSerialPort_->setCurrentIndex(selectedIndex);
    };
    auto*refreshPorts=new QPushButton("Refresh serial port list");auto*applySerial=new QPushButton("Apply port & rediscover selected serial driver");
    serialForm->addRow("Driver",nativeSerialDriver_);serialForm->addRow("Serial port",nativeSerialPort_);serialForm->addRow(refreshPorts);serialForm->addRow(applySerial);l->addWidget(serialBox);
    connect(nativeSerialDriver_,&QComboBox::currentIndexChanged,this,[reloadSerialPorts](int){reloadSerialPorts();});connect(refreshPorts,&QPushButton::clicked,this,reloadSerialPorts);
    connect(applySerial,&QPushButton::clicked,this,[this,reloadSerialPorts](){const QString driverId=nativeSerialDriver_->currentData().toString();const QString port=nativeSerialPort_->currentData().toString();QString e;if(!c_->setNativeSerialPortOverride(driverId,port,&e)){showError(e);return;}auto refresh=[&](QComboBox*combo,const QStringList&items){const QString old=combo->currentText();populateBackendCombo(combo,items);const int i=combo->findText(old);if(i>=0)combo->setCurrentIndex(i);};refresh(cameraBackend_,c_->cameraBackends());refresh(guideCameraBackend_,c_->cameraBackends());refresh(mountBackend_,c_->mountBackends());refresh(focuserBackend_,c_->focuserBackends());
        // Serial selection is an explicit user choice: make the newly discovered
        // native device the visible selection instead of leaving the combo on a
        // simulated/old COM binding. Persistence is migrated in the node too.
        QComboBox*target=driverId=="oal.gemini"?focuserBackend_:mountBackend_;const QString prefix="native:"+driverId+"/";for(int i=0;i<target->count();++i)if(target->itemText(i).startsWith(prefix)){target->setCurrentIndex(i);break;}
        reloadSerialPorts();c_->refreshState();appendLog(port.isEmpty()?driverId+" serial discovery: automatic scan":driverId+" serial discovery: "+port);});
    reloadSerialPorts();

    auto*refreshDiscovery=new QPushButton("Refresh all native devices (USB / serial)");connect(refreshDiscovery,&QPushButton::clicked,this,[this](){
        QString discoveryError;if(!c_->refreshNativeDiscovery(&discoveryError)){showError(discoveryError);return;}
        auto refresh=[&](QComboBox*combo,const QStringList&items){const QString old=combo->currentText();populateBackendCombo(combo,items);const int i=combo->findText(old);if(i>=0)combo->setCurrentIndex(i);};
        refresh(cameraBackend_,c_->cameraBackends());refresh(guideCameraBackend_,c_->cameraBackends());refresh(mountBackend_,c_->mountBackends());refresh(focuserBackend_,c_->focuserBackends());c_->refreshState();appendLog("Native OAL discovery started; device lists will update when the asynchronous scan completes");
    });l->addWidget(refreshDiscovery);
    auto*d=new QPushButton("Disconnect all");connect(d,&QPushButton::clicked,this,[this](){QString e;if(!c_->disconnectAll(&e))showError(e);else c_->refreshState();});l->addWidget(d);l->addStretch();return w;
}
QWidget *MainWindow::buildLiveFinderTab(){
    auto*w=new QWidget;auto*l=new QVBoxLayout(w);
    auto*liveBox=new QGroupBox("Live View / target acquisition");auto*f=new QFormLayout(liveBox);
    liveExposure_=dspin(0.00001,10.0,0.001,5);liveGain_=ispin(0,102400,0);liveOffset_=ispin(0,65535,0);liveBin_=ispin(1,4,2);liveBits_=new QComboBox;liveBits_->addItems({"8-bit (high-rate)","16-bit"});liveCaptureFps_=dspin(0.0,1000.0,0.0,1);liveCaptureFps_->setSpecialValueText("Camera maximum");livePreviewFps_=dspin(0.0,240.0,60.0,1);livePreviewFps_->setSpecialValueText("As fast as possible");livePreviewWidth_=ispin(0,8192,1280);livePreviewWidth_->setSpecialValueText("Full frame");
    liveAutoStretch_=new QCheckBox("Auto stretch preview");liveAutoStretch_->setChecked(true);liveCrosshair_=new QCheckBox("Center crosshair");liveCrosshair_->setChecked(true);liveHighlight_=new QCheckBox("Highlight brightest region");liveHighlight_->setChecked(true);
    liveMilDot_=new QCheckBox("Mil-Dot reticle (1 mrad spacing, requires optical scale)");liveMilDot_->setChecked(false);liveAngularGrid_=new QCheckBox("Angular measurement grid (arcmin)");liveAngularGrid_->setChecked(false);
    liveDebayer_=new QCheckBox("Debayer color preview (preview only; science data stays RAW)");liveDebayer_->setChecked(false);liveRedMonoPreview_=new QCheckBox("Black→red palette for monochrome/raw preview (display only; Debayer must be off)");{QSettings settings("OpenAstroLink","OpenAstroSuiteGui");liveRedMonoPreview_->setChecked(settings.value("ui/redMonoPreview",false).toBool());}liveBayerPattern_=new QComboBox;liveBayerPattern_->addItems({"Auto from camera/driver","RGGB","BGGR","GRBG","GBRG"});
    liveRecordSer_=new QCheckBox("Record raw Live View to SER");liveRecordSer_->setChecked(false);liveSerPath_=new QLineEdit;liveSerPath_->setPlaceholderText("blank = Pictures/OpenAstroLink/SER/Live_*.ser on node");
    f->addRow("Exposure, s",liveExposure_);f->addRow("Gain",liveGain_);f->addRow("Offset",liveOffset_);f->addRow("Bin",liveBin_);f->addRow("Live bit depth",liveBits_);f->addRow("Capture FPS limit (0=max)",liveCaptureFps_);f->addRow("Preview FPS limit (0=max)",livePreviewFps_);f->addRow("Preview max width (0=full)",livePreviewWidth_);f->addRow(liveAutoStretch_);f->addRow(liveCrosshair_);f->addRow(liveMilDot_);f->addRow(liveAngularGrid_);f->addRow(liveHighlight_);f->addRow(liveDebayer_);f->addRow(liveRedMonoPreview_);f->addRow("Bayer pattern",liveBayerPattern_);f->addRow(liveRecordSer_);f->addRow("SER path on node",liveSerPath_);
    liveSerStatus_=new QLabel("SER recording: OFF");liveSerStatus_->setWordWrap(true);openSerFolderButton_=new QPushButton("Open SER folder");openSerFolderButton_->setEnabled(false);f->addRow(liveSerStatus_);f->addRow(openSerFolderButton_);
    projectorScreen_=new QComboBox;{const auto screens=QApplication::screens();for(int i=0;i<screens.size();++i){const auto*s=screens[i];projectorScreen_->addItem(QString("%1 — %2x%3").arg(s->name()).arg(s->geometry().width()).arg(s->geometry().height()),i);}}projectorButton_=new QPushButton("Fullscreen visual observation / projector (F11)");livePresentationStats_=new QLabel("Preview presentation: waiting for Live View");livePresentationStats_->setWordWrap(true);f->addRow("Projector display",projectorScreen_);f->addRow(projectorButton_);f->addRow(livePresentationStats_);
    liveViewButton_=new QPushButton("Start Live View");sceneAutofocusButton_=new QPushButton("Scene autofocus (fast tile-contrast search)");liveTargetStatus_=new QLabel("Bright target: waiting for a frame");liveTargetStatus_->setWordWrap(true);f->addRow(liveViewButton_);f->addRow(sceneAutofocusButton_);f->addRow(liveTargetStatus_);l->addWidget(liveBox);
    auto*lockBox=new QGroupBox("Image Lock / visual tracking");auto*lf=new QFormLayout(lockBox);imageLockEnable_=new QCheckBox("Auto-correct target drift with calibrated mount nudges");imageLockEnable_->setEnabled(false);imageLockCalibrate_=new QPushButton("Calibrate image→mount directions");imageLockThreshold_=ispin(2,200,12);imageLockPulseMs_=ispin(50,2000,350);imageLockGain_=dspin(0.05,1.0,0.45,2);imageLockStatus_=new QLabel("Image Lock: not calibrated. Use a stable wired/native OAL mount backend and a bright target, then calibrate while Live View is running.");imageLockStatus_->setWordWrap(true);lf->addRow(imageLockCalibrate_);lf->addRow(imageLockEnable_);lf->addRow("Correction threshold, px",imageLockThreshold_);lf->addRow("Calibration pulse, ms",imageLockPulseMs_);lf->addRow("Correction gain",imageLockGain_);lf->addRow(imageLockStatus_);l->addWidget(lockBox);
    connect(projectorButton_,&QPushButton::clicked,this,&MainWindow::toggleProjectorMode);
    connect(openSerFolderButton_,&QPushButton::clicked,this,[this](){if(lastSerPath_.isEmpty())return;QFileInfo fi(lastSerPath_);const QString dir=fi.absolutePath();if(QDir(dir).exists()){if(!QDesktopServices::openUrl(QUrl::fromLocalFile(dir)))showError("Could not open SER folder: "+dir);return;}appendLog("SER is stored on the node and this GUI cannot see that filesystem path: "+lastSerPath_);});
    connect(imageLockCalibrate_,&QPushButton::clicked,this,&MainWindow::beginImageLockCalibration);connect(imageLockEnable_,&QCheckBox::toggled,this,[this](bool on){if(on){imageLockReference_=lastBrightCenter_;imageLockLastCorrectionMs_=0;appendLog(QString("Image Lock enabled at reference x=%1 y=%2").arg(imageLockReference_.x(),0,'f',1).arg(imageLockReference_.y(),0,'f',1));}else appendLog("Image Lock disabled");});
    auto*guideLiveBox=new QGroupBox("Guide camera Live View / optical-axis alignment");auto*gf=new QFormLayout(guideLiveBox);guideLiveExposure_=dspin(0.00001,10.0,0.01,5);guideLiveGain_=ispin(0,102400,0);guideLiveBin_=ispin(1,4,1);guideLiveBits_=new QComboBox;guideLiveBits_->addItems({"8-bit (high-rate)","16-bit"});guideLiveCaptureFps_=dspin(0.0,1000.0,0.0,1);guideLiveCaptureFps_->setSpecialValueText("Camera maximum");guideLivePreviewFps_=dspin(0.0,240.0,60.0,1);guideLivePreviewFps_->setSpecialValueText("As fast as possible");guideLivePreviewWidth_=ispin(0,8192,1280);guideLivePreviewWidth_->setSpecialValueText("Full frame");guideLiveViewButton_=new QPushButton("Start Guide Live");dualLiveButton_=new QPushButton("Start Main + Guide Live");gf->addRow("Guide exposure, s",guideLiveExposure_);gf->addRow("Guide gain",guideLiveGain_);gf->addRow("Guide bin",guideLiveBin_);gf->addRow("Live bit depth",guideLiveBits_);gf->addRow("Capture FPS limit (0=max)",guideLiveCaptureFps_);gf->addRow("Preview FPS limit (0=max)",guideLivePreviewFps_);gf->addRow("Preview max width (0=full)",guideLivePreviewWidth_);gf->addRow(guideLiveViewButton_);gf->addRow(dualLiveButton_);l->addWidget(guideLiveBox);
    connect(liveViewButton_,&QPushButton::clicked,this,[this](){
        if(liveViewBusy_&&!liveViewOperationId_.isEmpty()){QString e;if(!c_->cancelOperation(liveViewOperationId_,&e))showError(e);else appendLog("Live View stop requested");return;}
        LiveViewRequest r;r.exposureSec=liveExposure_->value();r.gain=liveGain_->value();r.offset=liveOffset_?liveOffset_->value():0;r.binX=r.binY=liveBin_->value();r.targetFps=0.0;r.captureFpsLimit=liveCaptureFps_->value();r.previewFpsLimit=livePreviewFps_->value();r.bitsPerSample=liveBits_&&liveBits_->currentIndex()>0?16:8;r.previewMaxWidth=livePreviewWidth_?livePreviewWidth_->value():1280;r.debayer=liveDebayer_&&liveDebayer_->isChecked();if(liveBayerPattern_){const QString p=liveBayerPattern_->currentIndex()==0?"AUTO":liveBayerPattern_->currentText();r.bayerPattern=bayerPatternFromString(p);}r.recordSer=liveRecordSer_&&liveRecordSer_->isChecked();if(liveSerPath_)r.serPath=liveSerPath_->text().trimmed();QString e;const QString id=c_->startLiveView(r,&e);if(id.isEmpty()){showError(e);return;}liveViewOperationId_=id;setLiveViewBusy(true);if(liveSerStatus_)liveSerStatus_->setText(r.recordSer?"SER recording: ARMED / writing on node…":"SER recording: OFF");if(openSerFolderButton_)openSerFolderButton_->setEnabled(false);appendLog(QString("Live View started: %1%2").arg(id,r.recordSer?" — SER armed":""));
    });
    connect(guideLiveViewButton_,&QPushButton::clicked,this,[this](){
        if(guideLiveBusy_&&!guideLiveOperationId_.isEmpty()){QString e;if(!c_->cancelOperation(guideLiveOperationId_,&e))showError(e);else appendLog("Guide Live stop requested");return;}
        LiveViewRequest r;r.exposureSec=guideLiveExposure_->value();r.gain=guideLiveGain_->value();r.binX=r.binY=guideLiveBin_->value();r.captureFpsLimit=guideLiveCaptureFps_->value();r.previewFpsLimit=guideLivePreviewFps_->value();r.bitsPerSample=guideLiveBits_&&guideLiveBits_->currentIndex()>0?16:8;r.previewMaxWidth=guideLivePreviewWidth_?guideLivePreviewWidth_->value():1280;QString e;const QString id=c_->startGuideLiveView(r,&e);if(id.isEmpty()){showError(e);return;}guideLiveOperationId_=id;guideLiveBusy_=true;guideLiveViewButton_->setText("Stop Guide Live");appendLog("Guide Live started: "+id);
    });
    connect(dualLiveButton_,&QPushButton::clicked,this,[this](){
        if(liveViewBusy_||guideLiveBusy_){QString e;if(!liveViewOperationId_.isEmpty())c_->cancelOperation(liveViewOperationId_,&e);if(!guideLiveOperationId_.isEmpty())c_->cancelOperation(guideLiveOperationId_,&e);appendLog("Dual Live stop requested");return;}
        LiveViewRequest main;main.exposureSec=liveExposure_->value();main.gain=liveGain_->value();main.offset=liveOffset_->value();main.binX=main.binY=liveBin_->value();main.captureFpsLimit=liveCaptureFps_->value();main.previewFpsLimit=livePreviewFps_->value();main.bitsPerSample=liveBits_&&liveBits_->currentIndex()>0?16:8;main.previewMaxWidth=livePreviewWidth_?livePreviewWidth_->value():1280;main.debayer=liveDebayer_->isChecked();if(liveBayerPattern_){const QString p=liveBayerPattern_->currentIndex()==0?"AUTO":liveBayerPattern_->currentText();main.bayerPattern=bayerPatternFromString(p);}LiveViewRequest guide;guide.exposureSec=guideLiveExposure_->value();guide.gain=guideLiveGain_->value();guide.binX=guide.binY=guideLiveBin_->value();guide.captureFpsLimit=guideLiveCaptureFps_->value();guide.previewFpsLimit=guideLivePreviewFps_->value();guide.bitsPerSample=guideLiveBits_&&guideLiveBits_->currentIndex()>0?16:8;guide.previewMaxWidth=guideLivePreviewWidth_?guideLivePreviewWidth_->value():1280;QString e;const QString mid=c_->startLiveView(main,&e);if(mid.isEmpty()){showError(e);return;}liveViewOperationId_=mid;setLiveViewBusy(true);const QString gid=c_->startGuideLiveView(guide,&e);if(gid.isEmpty()){c_->cancelOperation(mid,nullptr);showError("Guide Live could not start: "+e);return;}guideLiveOperationId_=gid;guideLiveBusy_=true;guideLiveViewButton_->setText("Stop Guide Live");dualLiveButton_->setText("Stop Main + Guide Live");if(leftTabs_)leftTabs_->setCurrentIndex(1);appendLog(QString("Dual Live started: main=%1 guide=%2").arg(mid,gid));
    });
    connect(sceneAutofocusButton_,&QPushButton::clicked,this,[this](){
        if(liveViewBusy_){showError("Stop Live View before Scene autofocus so the focuser can lock the camera resource.");return;}if(autofocusBusy_){showError("Another autofocus operation is already running");return;}
        AutofocusRequest r;r.mode=AutofocusMode::Scene;r.rangeSteps=focusRange_?focusRange_->value():1600;r.coarseStep=coarseStep_?coarseStep_->value():200;r.fineStep=fineStep_?fineStep_->value():40;r.framesPerPosition=focusFrames_?focusFrames_->value():2;r.exposureSec=liveExposure_->value();r.gain=liveGain_->value();QString e;const QString id=c_->startAutofocus(r,&e);if(id.isEmpty()){showError(e);return;}autofocusOperationId_=id;setAutofocusBusy(true);appendLog("Scene autofocus started: "+id);
    });
    for(auto *overlay:{liveCrosshair_,liveMilDot_,liveAngularGrid_,liveHighlight_})connect(overlay,&QCheckBox::toggled,this,[this](bool){if(!lastImage_.isNull())renderCameraFrame(lastImage_);});
    connect(liveDebayer_,&QCheckBox::toggled,this,[this](bool enabled){if(enabled&&liveBin_&&liveBin_->value()!=1){liveBin_->setValue(1);appendLog("Live debayer enabled: bin set to 1x1 to preserve CFA color samples");}if(liveBayerPattern_)liveBayerPattern_->setEnabled(enabled);if(!lastImage_.isNull())renderCameraFrame(lastImage_);});liveBayerPattern_->setEnabled(false);connect(liveRedMonoPreview_,&QCheckBox::toggled,this,[this](bool enabled){QSettings settings("OpenAstroLink","OpenAstroSuiteGui");settings.setValue("ui/redMonoPreview",enabled);if(!lastImage_.isNull())renderCameraFrame(lastImage_);});
    auto*finderBox=new QGroupBox("Finder Alignment wizard");auto*fv=new QVBoxLayout(finderBox);finderWizardText_=new QLabel;finderWizardText_->setWordWrap(true);finderWizardButton_=new QPushButton("Start / restart finder alignment");finderWizardNextButton_=new QPushButton("Next step");finderWizardNextButton_->setEnabled(false);fv->addWidget(finderWizardText_);fv->addWidget(finderWizardButton_);fv->addWidget(finderWizardNextButton_);l->addWidget(finderBox);
    connect(finderWizardButton_,&QPushButton::clicked,this,[this](){finderWizardStep_=1;if(liveCrosshair_)liveCrosshair_->setChecked(true);if(liveAutoStretch_)liveAutoStretch_->setChecked(true);finderWizardNextButton_->setEnabled(true);updateFinderWizardText();if(!lastImage_.isNull())renderCameraFrame(lastImage_);});
    connect(finderWizardNextButton_,&QPushButton::clicked,this,[this](){finderWizardStep_=std::min(5,finderWizardStep_+1);updateFinderWizardText();if(finderWizardStep_>=5)finderWizardNextButton_->setEnabled(false);});
    finderWizardStep_=0;updateFinderWizardText();
    auto*note=new QLabel("Safety: never point an unfiltered telescope/camera at the Sun. For daylight alignment use a distant terrestrial target. Daylight QHY start: about 1 ms, gain 0; if the image is white, reduce exposure before changing focus. QHY and ZWO Live View use native continuous SDK streams where available. Capture FPS and preview FPS are independent: 0 means maximum. Native Live defaults to 8-bit high-rate readout; 16-bit remains selectable. Remote preview is a latest-only binary OALV stream, can be downscaled independently, and never throttles raw SER recording. Debayer is optional and camera-neutral: Auto uses driver CFA metadata, while RGGB/BGGR/GRBG/GBRG can be selected manually. Science FITS/RAW and SER recording remain raw/undebayered. The optional black→red palette is display-only and applies only to monochrome/raw non-debayered previews; true color preview remains color. SER is uncompressed and can become very large at full resolution/FPS. Canon DSLR Live View uses the dedicated EDSDK EVF-to-PC stream when supported; it does not record a movie and does not fire the mechanical shutter for every preview frame.");note->setWordWrap(true);l->addWidget(note);l->addStretch();return w;
}

void MainWindow::updateFinderWizardText(){
    if(!finderWizardText_)return;QString t;
    switch(finderWizardStep_){
    case 1:t="1/5 — Acquire a distant target. Start Live View and aim the telescope at a far, contrast-rich terrestrial detail (antenna, mast, roof feature). Rough focus by hand if the entire frame is featureless.";break;
    case 2:t="2/5 — Focus the main telescope. Stop Live View, then run Scene autofocus. When it finishes, restart Live View. Scene autofocus uses image edge contrast and does not require stars.";break;
    case 3:t="3/5 — Center the main optical axis. Using the mount joystick/manual controls, put one unmistakable detail exactly under the Live View crosshair.";break;
    case 4:t="4/5 — Align the finder. Do NOT move the telescope. Adjust only the finder-scope alignment screws until the same detail is centered in the finder crosshair.";break;
    case 5:t="5/5 — Verify. Move the telescope away slightly, return to the target with the finder, and confirm the feature lands near the camera crosshair. At night, refine once on a bright star and run Star autofocus at infinity.";break;
    default:t="This wizard aligns the finder to the camera-defined optical axis. Start with a distant daylight target; no eyepiece is required.";break;
    }
    finderWizardText_->setText(t);
}

void MainWindow::renderCameraFrame(const QImage &image){
    if(image.isNull()||!rawImage_)return;
    // Diagnose completely white/black finder frames before auto-stretch. This
    // makes the common daylight failure mode obvious instead of looking like a
    // broken camera or failed autofocus.
    QImage diagnostic=image.convertToFormat(QImage::Format_Grayscale8);double rawMean=0.0;qsizetype samples=0;
    const int sampleStep=std::max(1,int(std::sqrt(double(std::max<qsizetype>(1,diagnostic.width()*diagnostic.height()))/50000.0)));
    for(int y=0;y<diagnostic.height();y+=sampleStep){const uchar*row=diagnostic.constScanLine(y);for(int x=0;x<diagnostic.width();x+=sampleStep){rawMean+=row[x];++samples;}}
    if(samples>0)rawMean/=double(samples);
    const bool frameSaturated=rawMean>250.0,frameDark=rawMean<1.0;
    QImage shown=(liveAutoStretch_&&liveAutoStretch_->isChecked())?autoStretchPreview(image):image.convertToFormat(QImage::Format_RGB888);shown=displayPreviewImage(shown,liveDebayer_&&liveDebayer_->isChecked());
    QPainter p(&shown);p.setRenderHint(QPainter::Antialiasing,true);const QPointF center(shown.width()/2.0,shown.height()/2.0);
    if(liveCrosshair_&&liveCrosshair_->isChecked()){p.setPen(QPen(themeColor(QColor(80,255,120)),std::max(1,shown.width()/1200)));const int arm=std::max(30,std::min(shown.width(),shown.height())/12);p.drawLine(QPointF(center.x()-arm,center.y()),QPointF(center.x()+arm,center.y()));p.drawLine(QPointF(center.x(),center.y()-arm),QPointF(center.x(),center.y()+arm));p.drawEllipse(center,8,8);}
    const double scaleArcsecPerPx=std::max(0.0,c_->profile().arcsecPerPixel());
    if(liveMilDot_&&liveMilDot_->isChecked()&&scaleArcsecPerPx>0.0){
        const double stepPx=206.264806247/scaleArcsecPerPx; // 1 mrad
        if(stepPx>=4.0&&stepPx<std::max(shown.width(),shown.height())*2.0){
            p.setPen(QPen(themeColor(QColor(255,190,80,180)),std::max(1,shown.width()/1600),Qt::DotLine));
            for(double x=center.x();x<shown.width();x+=stepPx)p.drawLine(QPointF(x,0),QPointF(x,shown.height()));
            for(double x=center.x()-stepPx;x>=0;x-=stepPx)p.drawLine(QPointF(x,0),QPointF(x,shown.height()));
            for(double y=center.y();y<shown.height();y+=stepPx)p.drawLine(QPointF(0,y),QPointF(shown.width(),y));
            for(double y=center.y()-stepPx;y>=0;y-=stepPx)p.drawLine(QPointF(0,y),QPointF(shown.width(),y));
            p.setPen(themeColor(QColor(255,210,100)));p.drawText(QPointF(8,18),QString("Mil-Dot: 1 mrad = %1 px").arg(stepPx,0,'f',1));
        }
    }
    if(liveAngularGrid_&&liveAngularGrid_->isChecked()&&scaleArcsecPerPx>0.0){
        const double fovArcmin=shown.width()*scaleArcsecPerPx/60.0;
        const double choices[]={0.5,1,2,5,10,20,30,60,120};double stepArcmin=choices[0];
        for(double c:choices){stepArcmin=c;if(fovArcmin/std::max(0.01,c)<=10.0)break;}
        const double stepPx=stepArcmin*60.0/scaleArcsecPerPx;
        p.setPen(QPen(themeColor(QColor(100,190,255,150)),std::max(1,shown.width()/1800),Qt::DashLine));
        for(double x=center.x();x<shown.width();x+=stepPx)p.drawLine(QPointF(x,0),QPointF(x,shown.height()));
        for(double x=center.x()-stepPx;x>=0;x-=stepPx)p.drawLine(QPointF(x,0),QPointF(x,shown.height()));
        for(double y=center.y();y<shown.height();y+=stepPx)p.drawLine(QPointF(0,y),QPointF(shown.width(),y));
        for(double y=center.y()-stepPx;y>=0;y-=stepPx)p.drawLine(QPointF(0,y),QPointF(shown.width(),y));
        p.setPen(themeColor(QColor(140,210,255)));p.drawText(QPointF(8,36),QString("Angular grid: %1′  scale=%2″/px").arg(stepArcmin,0,'g',3).arg(scaleArcsecPerPx,0,'f',3));
    }
    const BrightRegionResult brightResult=detectBrightRegion(image);const bool valid=brightResult.valid;const double contrast=brightResult.contrast;const QPointF bright=brightResult.centerPx;
    if(liveHighlight_&&liveHighlight_->isChecked()&&valid){p.setPen(QPen(themeColor(QColor(255,210,40)),2));const int r=std::max(14,std::min(shown.width(),shown.height())/40);p.drawEllipse(bright,r,r);p.drawLine(bright+QPointF(-r*1.4,0),bright+QPointF(r*1.4,0));p.drawLine(bright+QPointF(0,-r*1.4),bright+QPointF(0,r*1.4));}
    p.end();
    lastBrightCenter_=bright;lastBrightValid_=valid;lastBrightContrast_=contrast;
    lastImage_=image;
    const Qt::TransformationMode scaleMode=liveViewBusy_?Qt::FastTransformation:Qt::SmoothTransformation;
    rawImage_->setPixmap(QPixmap::fromImage(shown).scaled(rawImage_->size(),Qt::KeepAspectRatio,scaleMode));
    if(liveViewBusy_){
        if(dualMainImage_)dualMainImage_->setPixmap(QPixmap::fromImage(shown).scaled(dualMainImage_->size(),Qt::KeepAspectRatio,Qt::FastTransformation));
        updateProjectorFrame(shown,lastMainLiveStats_);
        maybeCorrectImageLock(bright,valid);
    }
    if(liveTargetStatus_){
        if(frameSaturated)liveTargetStatus_->setText(QString("Valid camera frame — exposure-quality warning: highlights are clipped / almost white (mean=%1/255). Reduce exposure first, then gain. This is NOT a camera or transport error.").arg(rawMean,0,'f',1));
        else if(frameDark)liveTargetStatus_->setText(QString("Frame is almost black (mean=%1/255). Increase Live exposure or gain.").arg(rawMean,0,'f',2));
        else if(valid){const double dx=bright.x()-center.x(),dy=bright.y()-center.y();liveTargetStatus_->setText(QString("Bright target approx: x=%1 y=%2; offset from center dx=%3 px, dy=%4 px; local contrast=%5").arg(bright.x(),0,'f',0).arg(bright.y(),0,'f',0).arg(dx,0,'f',0).arg(dy,0,'f',0).arg(contrast,0,'f',1));}
        else liveTargetStatus_->setText("Bright target: no robust bright region detected");
    }
}


void MainWindow::presentPendingLiveFrame(){
    if(pendingMainLiveSerial_==presentedMainLiveSerial_||pendingMainLiveImage_.isNull())return;
    presentedMainLiveSerial_=pendingMainLiveSerial_;
    lastMainLiveStats_=pendingMainLiveStats_;
    renderCameraFrame(pendingMainLiveImage_);
    ++livePresentWindowFrames_;
    const qint64 now=QDateTime::currentMSecsSinceEpoch();
    if(livePresentWindowStartMs_<=0)livePresentWindowStartMs_=now;
    const qint64 dt=now-livePresentWindowStartMs_;
    if(dt>=750){liveDisplayFps_=1000.0*double(livePresentWindowFrames_)/double(std::max<qint64>(1,dt));livePresentWindowFrames_=0;livePresentWindowStartMs_=now;}
    if(dualLiveStats_){auto row=[](const QString&name,const QJsonObject&o){if(o.isEmpty())return name+": idle";return QString("%1: capture %2 fps | preview %3 fps | record %4 fps | drop %5").arg(name).arg(o.value("captureFps").toDouble(),0,'f',1).arg(o.value("previewFps").toDouble(),0,'f',1).arg(o.value("recordFps").toDouble(),0,'f',1).arg(o.value("previewDropped").toVariant().toLongLong());};dualLiveStats_->setText(row("Main",lastMainLiveStats_)+"\n"+row("Guide",lastGuideLiveStats_));}
    if(livePresentationStats_){
        const double capture=lastMainLiveStats_.value("captureFps").toDouble();
        const double preview=lastMainLiveStats_.value("previewFps").toDouble();
        const double record=lastMainLiveStats_.value("recordFps").toDouble();
        const qint64 drops=lastMainLiveStats_.value("previewDropped").toVariant().toLongLong();
        QString transport=lastMainLiveStats_.value("networkTransport").toString();if(transport.isEmpty())transport=lastMainLiveStats_.value("transport").toString("local");
        livePresentationStats_->setText(QString("Capture %1 fps | encoded preview %2 fps | GUI present %3 fps | record %4 fps | preview drops %5 | %6")
            .arg(capture,0,'f',1).arg(preview,0,'f',1).arg(liveDisplayFps_,0,'f',1).arg(record,0,'f',1).arg(drops).arg(transport));
    }
}

void MainWindow::toggleProjectorMode(){
    if(projectorWindow_&&projectorWindow_->isVisible()){projectorWindow_->hide();if(projectorButton_)projectorButton_->setText("Fullscreen visual observation / projector (F11)");return;}
    if(!projectorWindow_){
        projectorWindow_=new QWidget(nullptr,Qt::Window);projectorWindow_->setWindowTitle("OpenAstroLink — Visual Observation");projectorWindow_->setStyleSheet("background:black;");
        auto*layout=new QVBoxLayout(projectorWindow_);layout->setContentsMargins(0,0,0,0);layout->setSpacing(0);
        projectorImage_=new QLabel;projectorImage_->setAlignment(Qt::AlignCenter);projectorImage_->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);projectorImage_->setStyleSheet("background:black;");
        projectorHud_=new QLabel("OpenAstroLink Visual Observation — waiting for Live View");projectorHud_->setAlignment(Qt::AlignCenter);projectorHud_->setStyleSheet("QLabel{color:#ff4848;background:#140000;padding:6px;font-size:16px;}");
        layout->addWidget(projectorImage_,1);layout->addWidget(projectorHud_,0);
        auto*esc=new QAction(projectorWindow_);esc->setShortcut(QKeySequence(Qt::Key_Escape));esc->setShortcutContext(Qt::WidgetWithChildrenShortcut);projectorWindow_->addAction(esc);connect(esc,&QAction::triggered,projectorWindow_,&QWidget::hide);
        connect(projectorWindow_,&QWidget::destroyed,this,[this](){projectorWindow_=nullptr;projectorImage_=nullptr;projectorHud_=nullptr;});
    }
    const auto screens=QApplication::screens();int idx=projectorScreen_?projectorScreen_->currentData().toInt():0;idx=std::clamp(idx,0,std::max(0,int(screens.size())-1));
    if(!screens.isEmpty()){projectorWindow_->setGeometry(screens[idx]->geometry());if(projectorWindow_->windowHandle())projectorWindow_->windowHandle()->setScreen(screens[idx]);}
    projectorWindow_->showFullScreen();projectorWindow_->raise();if(projectorButton_)projectorButton_->setText("Exit fullscreen visual observation (F11 / Esc)");
    if(!lastImage_.isNull())renderCameraFrame(lastImage_);
}

void MainWindow::updateProjectorFrame(const QImage &image,const QJsonObject &stats){
    if(!projectorWindow_||!projectorWindow_->isVisible()||!projectorImage_||image.isNull())return;
    projectorImage_->setPixmap(QPixmap::fromImage(image).scaled(projectorImage_->size(),Qt::KeepAspectRatio,Qt::FastTransformation));
    if(projectorHud_){const double capture=stats.value("captureFps").toDouble(),preview=stats.value("previewFps").toDouble();projectorHud_->setText(QString("OpenAstroLink Visual Observation   Capture %1 fps   Preview %2 fps   Display %3 fps   F11/Esc exits").arg(capture,0,'f',1).arg(preview,0,'f',1).arg(liveDisplayFps_,0,'f',1));}
}

void MainWindow::beginImageLockCalibration(){
    if(!liveViewBusy_){showError("Start Main Live View before Image Lock calibration.");return;}
    if(!lastBrightValid_){showError("Image Lock needs a robust bright target. Enable/verify Highlight brightest region first.");return;}
    const QString backend=mountBackend_?mountBackend_->currentText():QString();
    if(backend=="synscan-wifi"||backend=="synscan-app"){showError("Automatic Image Lock is intentionally disabled for the Wi-Fi/SynScan network backend until its STOP transport passes HIL. Use the stable wired/native OAL mount backend.");return;}
    QString e;
    imageLockEnable_->setChecked(false);imageLockEnable_->setEnabled(false);imageLockCalibrationState_=1;imageLockReference_=lastBrightCenter_;imageLockEastVector_={};imageLockNorthVector_={};
    if(imageLockStatus_)imageLockStatus_->setText("Image Lock calibration 1/4: nudging mount axis 1 positive…");
    const int ms=imageLockPulseMs_?imageLockPulseMs_->value():350;
    if(!c_->nudgeMountAxes(+1,0,1,ms,&e)){imageLockCalibrationState_=0;showError("Image Lock calibration could not start axis 1: "+e);return;}
    QTimer::singleShot(ms+650,this,&MainWindow::advanceImageLockCalibration);
}

void MainWindow::advanceImageLockCalibration(){
    if(imageLockCalibrationState_<=0)return;if(!lastBrightValid_){imageLockCalibrationState_=0;if(imageLockStatus_)imageLockStatus_->setText("Image Lock calibration failed: target was lost.");return;}
    const int ms=imageLockPulseMs_?imageLockPulseMs_->value():350;QString e;
    if(imageLockCalibrationState_==1){
        imageLockEastVector_=lastBrightCenter_-imageLockReference_;
        if(imageLockStatus_)imageLockStatus_->setText(QString("Image Lock calibration 2/4: axis1 response dx=%1 dy=%2 px; returning…").arg(imageLockEastVector_.x(),0,'f',1).arg(imageLockEastVector_.y(),0,'f',1));
        imageLockCalibrationState_=2;if(!c_->nudgeMountAxes(-1,0,1,ms,&e)){imageLockCalibrationState_=0;showError(e);return;}QTimer::singleShot(ms+650,this,&MainWindow::advanceImageLockCalibration);return;
    }
    if(imageLockCalibrationState_==2){
        imageLockReference_=lastBrightCenter_;imageLockCalibrationState_=3;if(imageLockStatus_)imageLockStatus_->setText("Image Lock calibration 3/4: nudging mount axis 2 positive…");
        if(!c_->nudgeMountAxes(0,+1,1,ms,&e)){imageLockCalibrationState_=0;showError(e);return;}QTimer::singleShot(ms+650,this,&MainWindow::advanceImageLockCalibration);return;
    }
    if(imageLockCalibrationState_==3){
        imageLockNorthVector_=lastBrightCenter_-imageLockReference_;imageLockCalibrationState_=4;if(imageLockStatus_)imageLockStatus_->setText(QString("Image Lock calibration 4/4: axis2 response dx=%1 dy=%2 px; returning…").arg(imageLockNorthVector_.x(),0,'f',1).arg(imageLockNorthVector_.y(),0,'f',1));
        if(!c_->nudgeMountAxes(0,-1,1,ms,&e)){imageLockCalibrationState_=0;showError(e);return;}QTimer::singleShot(ms+650,this,&MainWindow::advanceImageLockCalibration);return;
    }
    if(imageLockCalibrationState_==4){
        imageLockCalibrationState_=0;imageLockReference_=lastBrightCenter_;
        const double det=imageLockEastVector_.x()*imageLockNorthVector_.y()-imageLockNorthVector_.x()*imageLockEastVector_.y();
        const double a=std::hypot(imageLockEastVector_.x(),imageLockEastVector_.y()),b=std::hypot(imageLockNorthVector_.x(),imageLockNorthVector_.y());
        if(a<3.0||b<3.0||std::abs(det)<6.0){if(imageLockStatus_)imageLockStatus_->setText(QString("Image Lock calibration failed: movement too small/degenerate (axis1 %1 px, axis2 %2 px, det %3). Increase calibration pulse.").arg(a,0,'f',1).arg(b,0,'f',1).arg(det,0,'f',1));return;}
        imageLockEnable_->setEnabled(true);if(imageLockStatus_)imageLockStatus_->setText(QString("Image Lock calibrated: axis1=(%1,%2) px, axis2=(%3,%4) px. Enable auto-correct to lock this image position.").arg(imageLockEastVector_.x(),0,'f',1).arg(imageLockEastVector_.y(),0,'f',1).arg(imageLockNorthVector_.x(),0,'f',1).arg(imageLockNorthVector_.y(),0,'f',1));appendLog("Image Lock image→mount calibration completed");
    }
}

void MainWindow::maybeCorrectImageLock(const QPointF &brightCenter,bool valid){
    if(!imageLockEnable_||!imageLockEnable_->isChecked()||imageLockCalibrationState_!=0||imageLockCorrectionBusy_)return;
    if(!valid){if(imageLockStatus_)imageLockStatus_->setText("Image Lock paused: target lost; no mount movement sent.");return;}
    const QString backend=mountBackend_?mountBackend_->currentText():QString();if(backend=="synscan-wifi"||backend=="synscan-app"){imageLockEnable_->setChecked(false);if(imageLockStatus_)imageLockStatus_->setText("Image Lock auto-correction disabled: Wi-Fi/SynScan backend is not safety-qualified for this closed loop.");return;}
    const QPointF err=imageLockReference_-brightCenter;const double dist=std::hypot(err.x(),err.y());const int threshold=imageLockThreshold_?imageLockThreshold_->value():12;if(dist<double(threshold)){if(imageLockStatus_)imageLockStatus_->setText(QString("Image Lock HOLD: drift %1 px (threshold %2 px)").arg(dist,0,'f',1).arg(threshold));return;}
    const qint64 now=QDateTime::currentMSecsSinceEpoch();if(now-imageLockLastCorrectionMs_<900)return;
    const double det=imageLockEastVector_.x()*imageLockNorthVector_.y()-imageLockNorthVector_.x()*imageLockEastVector_.y();if(std::abs(det)<1e-6)return;
    const double axis1=(err.x()*imageLockNorthVector_.y()-imageLockNorthVector_.x()*err.y())/det;
    const double axis2=(imageLockEastVector_.x()*err.y()-err.x()*imageLockEastVector_.y())/det;
    const double gain=imageLockGain_?imageLockGain_->value():0.45;const int calMs=imageLockPulseMs_?imageLockPulseMs_->value():350;
    const int p1=std::clamp(int(std::abs(axis1)*calMs*gain),0,800),p2=std::clamp(int(std::abs(axis2)*calMs*gain),0,800);
    if(p1<40&&p2<40)return;
    imageLockCorrectionBusy_=true;imageLockLastCorrectionMs_=now;
    struct Step{int a1;int a2;int ms;};QList<Step> steps;if(p1>=40)steps.push_back({axis1>=0?1:-1,0,p1});if(p2>=40)steps.push_back({0,axis2>=0?1:-1,p2});
    auto run=std::make_shared<std::function<void(int)>>();*run=[this,steps,run,dist](int i){if(i>=steps.size()){imageLockCorrectionBusy_=false;*run={};if(imageLockStatus_)imageLockStatus_->setText(QString("Image Lock correction sent for %1 px drift; waiting for next frame.").arg(dist,0,'f',1));return;}QString e;const auto st=steps[i];if(!c_->nudgeMountAxes(st.a1,st.a2,1,st.ms,&e)){imageLockCorrectionBusy_=false;imageLockEnable_->setChecked(false);showError("Image Lock mount correction failed: "+e);return;}QTimer::singleShot(st.ms+140,this,[run,i](){(*run)(i+1);});};(*run)(0);
}

QWidget *MainWindow::buildCaptureTab(){
    auto*w=new QWidget;auto*l=new QVBoxLayout(w);auto*f=new QFormLayout;
    exposure_=dspin(0.0001,3600,1,4);gain_=ispin(0,102400,0);solverBackend_=new QComboBox;solverBackend_->addItems(c_->solverBackends());catalogPath_=new QLineEdit("config/stars_example.csv");modelPath_=new QLineEdit;hintRa_=dspin(0,360,83.8221,6);hintDec_=dspin(-90,90,-5.3911,6);hintRadius_=dspin(0.1,180,20,2);
    solveBin_=ispin(1,4,2);solveStackFrames_=ispin(2,9,3);solveMinStars_=ispin(4,100,20);solveBaseExposure_=dspin(0.05,15.0,1.5,2);solveMaxExposure_=dspin(0.1,15.0,3.0,2);
    saveScience_=new QCheckBox("Save user captures as science files");saveScience_->setChecked(true);
    f->addRow("Exposure, s",exposure_);f->addRow("Gain",gain_);f->addRow(saveScience_);f->addRow("Solver",solverBackend_);f->addRow("Catalog CSV",catalogPath_);f->addRow("Neural model",modelPath_);f->addRow("Hint RA J2000, deg",hintRa_);f->addRow("Hint DEC J2000, deg",hintDec_);f->addRow("Search radius, deg",hintRadius_);
    f->addRow("Adaptive base exposure, s",solveBaseExposure_);f->addRow("Adaptive solve bin",solveBin_);f->addRow("Adaptive stack frames",solveStackFrames_);f->addRow("Adaptive max single exposure, s",solveMaxExposure_);f->addRow("Adaptive minimum stars",solveMinStars_);l->addLayout(f);
    auto*histGroup=new QGroupBox("Preview histogram / exposure assistant");auto*histLayout=new QVBoxLayout(histGroup);auto*histControls=new QFormLayout;histogramEnabled_=new QCheckBox("Compute after each received frame");histogramAutoExposure_=new QCheckBox("Auto-apply suggested exposure to next capture");histogramTarget_=dspin(3.0,40.0,18.0,1);histogramTarget_->setSuffix(" %");histControls->addRow(histogramEnabled_);histControls->addRow("Target background",histogramTarget_);histControls->addRow(histogramAutoExposure_);histLayout->addLayout(histControls);histogramView_=new QLabel("Histogram disabled");histogramView_->setAlignment(Qt::AlignCenter);histogramView_->setMinimumHeight(150);histogramView_->setObjectName("oasHistogramSurface");histogramStats_=new QLabel("Uses fixed sensor scale for linear 8/16-bit camera frames; Canon embedded-JPEG guidance remains approximate.");histogramStats_->setWordWrap(true);histogramApplyButton_=new QPushButton("Apply suggested exposure");histogramApplyButton_->setEnabled(false);histLayout->addWidget(histogramView_);histLayout->addWidget(histogramStats_);histLayout->addWidget(histogramApplyButton_);auto resetHistogramAuto=[this](){histogramAutoBestExposure_=0.0;histogramAutoBestObjective_=1.0e9;histogramAutoPreviousSignedError_=0.0;histogramAutoPreviousExposure_=0.0;histogramAutoHavePrevious_=false;histogramAutoConverged_=false;histogramAutoOutOfBandFrames_=0;histogramAutoLastGain_=gain_?gain_->value():-1;};connect(histogramEnabled_,&QCheckBox::toggled,this,[this,resetHistogramAuto](bool on){resetHistogramAuto();if(!on){histogramView_->setText("Histogram disabled");histogramView_->setPixmap(QPixmap());histogramStats_->setText("Uses fixed sensor scale for linear 8/16-bit camera frames; Canon embedded-JPEG guidance remains approximate.");histogramApplyButton_->setEnabled(false);histogramSuggestedExposure_=0.0;}else if(!lastImage_.isNull())updateHistogram(lastImage_,false);});connect(histogramAutoExposure_,&QCheckBox::toggled,this,[resetHistogramAuto](bool){resetHistogramAuto();});connect(histogramTarget_,qOverload<double>(&QDoubleSpinBox::valueChanged),this,[resetHistogramAuto](double){resetHistogramAuto();});connect(gain_,qOverload<int>(&QSpinBox::valueChanged),this,[this,resetHistogramAuto](int){if(histogramAutoExposure_&&histogramAutoExposure_->isChecked()){resetHistogramAuto();appendLog("Histogram auto exposure reset because gain changed");}});connect(histogramApplyButton_,&QPushButton::clicked,this,[this](){if(histogramSuggestedExposure_>0.0){exposure_->setValue(histogramSuggestedExposure_);appendLog(QString("Histogram suggestion applied: next exposure %1 s; ISO/gain unchanged").arg(histogramSuggestedExposure_,0,'g',5));}});l->addWidget(histGroup);
    auto*loadCatalog=new QPushButton("Load catalog");auto*loadModel=new QPushButton("Load neural model");connect(loadCatalog,&QPushButton::clicked,this,[this](){QString e;if(!c_->loadCatalog(catalogPath_->text(),&e))showError(e);});connect(loadModel,&QPushButton::clicked,this,[this](){QString e;if(!c_->loadNeuralModel(modelPath_->text(),&e))showError(e);});connect(solverBackend_,&QComboBox::currentTextChanged,this,[this](const QString&x){QString e;if(!c_->selectSolver(x,&e))showError(e);});
    captureButton_=new QPushButton("Capture");solveButton_=new QPushButton("Solve last frame");captureSolveButton_=new QPushButton("Capture + solve");adaptiveSolveButton_=new QPushButton("Adaptive urban capture + solve");motionButton_=new QPushButton("Estimate motion between last two frames");
    auto startCapture=[this](bool solveAfter){if(captureBusy_&&!captureOperationId_.isEmpty()){QString e;if(!c_->cancelOperation(captureOperationId_,&e))showError(e);else appendLog("Exposure cancellation requested");return;}ExposureRequest r;r.exposureSec=exposure_->value();r.gain=gain_->value();r.saveRaw=!saveScience_||saveScience_->isChecked();captureSolveRequested_=solveAfter;QString e;const QString id=c_->startCapture(r,&e);if(id.isEmpty()){captureSolveRequested_=false;showError(e);return;}captureOperationId_=id;setCaptureBusy(true);appendLog(QString("Exposure operation started: %1 (%2 s)").arg(id).arg(r.exposureSec));};
    connect(captureButton_,&QPushButton::clicked,this,[startCapture](){startCapture(false);});auto doSolve=[this](){SolveHint h;h.raDeg=hintRa_->value();h.decDeg=hintDec_->value();h.searchRadiusDeg=hintRadius_->value();c_->solveLast(h);};connect(solveButton_,&QPushButton::clicked,this,doSolve);connect(captureSolveButton_,&QPushButton::clicked,this,[startCapture](){startCapture(true);});
    connect(adaptiveSolveButton_,&QPushButton::clicked,this,[this](){if(adaptiveSolveBusy_&&!adaptiveSolveOperationId_.isEmpty()){QString e;if(!c_->cancelOperation(adaptiveSolveOperationId_,&e))showError(e);else appendLog("Adaptive solve cancellation requested");return;}AdaptiveSolveRequest r;r.maxSingleExposureSec=solveMaxExposure_->value();r.exposure.exposureSec=std::min(solveBaseExposure_->value(),r.maxSingleExposureSec);r.exposure.gain=gain_->value();r.exposure.binX=solveBin_->value();r.exposure.binY=solveBin_->value();r.stackFrames=solveStackFrames_->value();r.finalStackFrames=std::min(15,solveStackFrames_->value()+2);r.minStarsForSolve=solveMinStars_->value();r.maxCapturePhaseSec=120.0;r.hint.searchRadiusDeg=hintRadius_->value();MountStatus solveMount;if(c_->mountStatus(solveMount,nullptr)&&solveMount.coordinateValid){r.hint.raDeg=solveMount.coordinate.raDeg;r.hint.decDeg=solveMount.coordinate.decDeg;}else{r.hint.raDeg=hintRa_->value();r.hint.decDeg=hintDec_->value();}r.useMountHint=true;QString e;const QString id=c_->startAdaptiveSolve(r,&e);if(id.isEmpty()){showError(e);return;}adaptiveSolveOperationId_=id;setAdaptiveSolveBusy(true);appendLog(QString("Adaptive urban solve started: %1 — short frames, %2x%2 bin, mount hint preferred").arg(id).arg(r.exposure.binX));});
    connect(motionButton_,&QPushButton::clicked,this,[this](){c_->estimateLastMotion();});l->addWidget(loadCatalog);l->addWidget(loadModel);l->addWidget(captureButton_);l->addWidget(solveButton_);l->addWidget(captureSolveButton_);l->addWidget(adaptiveSolveButton_);l->addWidget(motionButton_);l->addStretch();return w;
}

void MainWindow::updateHistogram(const QImage &image,bool allowAutoApply){
    if(image.isNull()||!histogramView_||!histogramStats_)return;
    QImage gray=image.convertToFormat(QImage::Format_Grayscale8);
    if(std::max(gray.width(),gray.height())>1200)gray=gray.scaled(1200,1200,Qt::KeepAspectRatio,Qt::FastTransformation);
    std::array<quint64,256> bins{};quint64 total=0;
    for(int y=0;y<gray.height();++y){const uchar*row=gray.constScanLine(y);for(int x=0;x<gray.width();++x){++bins[row[x]];++total;}}
    if(!total)return;
    auto percentile=[&](double p){const quint64 targetCount=quint64(std::clamp(p,0.0,1.0)*double(total-1));quint64 acc=0;for(int i=0;i<256;++i){acc+=bins[size_t(i)];if(acc>targetCount)return i;}return 255;};
    const int p01=percentile(0.01),p50=percentile(0.50),p95=percentile(0.95),p99=percentile(0.99),p995=percentile(0.995);
    const double lowClip=double(bins[0]+bins[1])/double(total),highClip=double(bins[254]+bins[255])/double(total);
    const int W=560,H=170;QImage plot(W,H,QImage::Format_ARGB32_Premultiplied);plot.fill(uiTheme_==UiTheme::StrictNight?QColor(3,0,0):QColor(16,16,16));QPainter painter(&plot);painter.setRenderHint(QPainter::Antialiasing,false);
    double maxLog=1.0;for(auto n:bins)maxLog=std::max(maxLog,std::log1p(double(n)));
    painter.setPen(QPen(themeColor(QColor(170,190,220)),1));for(int i=0;i<256;++i){const double h=std::log1p(double(bins[size_t(i)]))/maxLog;const int x=int(std::lround(double(i)*(W-1)/255.0));painter.drawLine(x,H-2,x,H-2-int(std::lround(h*(H-12))));}
    const double backgroundTarget=histogramTarget_?histogramTarget_->value()/100.0:0.18;
    const int targetX=int(std::lround(std::clamp(backgroundTarget,0.0,1.0)*(W-1)));painter.setPen(QPen(themeColor(QColor(90,220,120)),1,Qt::DashLine));painter.drawLine(targetX,0,targetX,H);
    painter.setPen(QPen(themeColor(QColor(240,190,80)),1));const int medX=int(std::lround(double(p50)*(W-1)/255.0));painter.drawLine(medX,0,medX,H);painter.end();histogramView_->setPixmap(QPixmap::fromImage(plot));

    const double median=double(p50)/255.0,p95Level=double(p95)/255.0,p99Level=std::max(1.0/255.0,double(p99)/255.0),p995Level=std::max(1.0/255.0,double(p995)/255.0);
    if(!allowAutoApply){
        histogramStats_->setText(QString("Sensor-scale preview only: P1=%1%, median=%2%, P95=%3%, P99.5=%4%, clip=%5%. Live/AF frames do not change the still-capture controller.")
            .arg(100.0*p01/255.0,0,'f',1).arg(100.0*median,0,'f',1).arg(100.0*p95Level,0,'f',1).arg(100.0*p995Level,0,'f',1).arg(100.0*highClip,0,'f',2));
        histogramApplyButton_->setEnabled(false);return;
    }

    // A global median is useful for a filled deep-sky/background field, but it
    // is the wrong control signal for a small Moon/planet/daylight feature on a
    // mostly dark frame. That exact case caused the HIL controller to increase
    // exposure until the target clipped, then bounce between two exposures.
    // Detect a sparse bright-tail scene and control P99.5 instead, while keeping
    // the user's background target for ordinary filled fields.
    const bool sparseBright=(p995Level>0.20&&p995Level>std::max(0.12,median*3.8)&&p995Level>p95Level*1.7);
    const double controlTarget=sparseBright?0.62:std::clamp(backgroundTarget,0.03,0.40);
    const double controlMeasured=std::max(1.0/255.0,sparseBright?p995Level:median);
    const double current=std::max(0.0001,exposure_?exposure_->value():1.0);
    const int currentGain=gain_?gain_->value():0;
    if(histogramAutoLastGain_>=0&&currentGain!=histogramAutoLastGain_){histogramAutoBestExposure_=0.0;histogramAutoBestObjective_=1.0e9;histogramAutoHavePrevious_=false;histogramAutoConverged_=false;histogramAutoOutOfBandFrames_=0;}
    histogramAutoLastGain_=currentGain;

    const double signedError=std::log(controlMeasured/controlTarget);
    const double relativeError=std::abs(controlMeasured-controlTarget)/std::max(0.01,controlTarget);
    const double objective=std::abs(signedError)+12.0*highClip+std::max(0.0,p995Level-0.88)*4.0;
    if(histogramAutoBestExposure_<=0.0||objective<histogramAutoBestObjective_){histogramAutoBestObjective_=objective;histogramAutoBestExposure_=current;}

    const bool healthyHighlights=highClip<=0.0050&&p995Level<=0.96;
    const bool inBand=relativeError<=0.12&&healthyHighlights;
    const bool crossed=histogramAutoHavePrevious_&&((histogramAutoPreviousSignedError_<0.0&&signedError>0.0)||(histogramAutoPreviousSignedError_>0.0&&signedError<0.0));
    if(inBand){histogramAutoConverged_=true;histogramAutoBestExposure_=current;histogramAutoBestObjective_=objective;histogramAutoOutOfBandFrames_=0;}
    if(histogramAutoConverged_){
        const bool sceneChanged=relativeError>0.45||highClip>0.02||p995Level>0.985;
        histogramAutoOutOfBandFrames_=sceneChanged?histogramAutoOutOfBandFrames_+1:0;
        if(histogramAutoOutOfBandFrames_>=2){histogramAutoConverged_=false;histogramAutoBestExposure_=current;histogramAutoBestObjective_=objective;histogramAutoHavePrevious_=false;histogramAutoOutOfBandFrames_=0;appendLog("Histogram auto exposure unlocked after a persistent scene/illumination change");}
    }

    double next=current;
    if(!histogramAutoConverged_){
        double factor=std::pow(std::clamp(controlTarget/controlMeasured,0.10,10.0),0.45);
        factor=std::clamp(factor,0.65,1.60);
        // Smooth highlight protection: never use the old hard 0.5% clipping
        // threshold that made the HIL sequence alternate ~0.64s <-> ~1.43s.
        if(p995Level>0.88)factor=std::min(factor,std::clamp(std::pow(0.88/p995Level,0.55),0.68,0.99));
        if(highClip>0.005)factor=std::min(factor,std::clamp(std::pow(0.005/highClip,0.35),0.60,0.94));
        if(lowClip>0.90&&p995Level<0.12)factor=std::max(factor,1.20);
        next=std::clamp(current*factor,0.0001,3600.0);
        // When the controlled level crosses its target, bisect in log/exposure
        // space rather than overshooting back across the same boundary.
        if(crossed&&histogramAutoPreviousExposure_>0.0){
            next=std::sqrt(current*histogramAutoPreviousExposure_);
            if(std::max(current,histogramAutoPreviousExposure_)/std::max(0.0001,std::min(current,histogramAutoPreviousExposure_))<1.18&&healthyHighlights){histogramAutoConverged_=true;next=histogramAutoBestExposure_>0.0?histogramAutoBestExposure_:next;}
        }
        if(std::abs(next/current-1.0)<0.035&&healthyHighlights){histogramAutoConverged_=true;next=histogramAutoBestExposure_>0.0?histogramAutoBestExposure_:current;}
    }else if(histogramAutoBestExposure_>0.0)next=histogramAutoBestExposure_;

    histogramAutoPreviousSignedError_=signedError;histogramAutoPreviousExposure_=current;histogramAutoHavePrevious_=true;
    histogramSuggestedExposure_=next;const double delta=std::abs(histogramSuggestedExposure_/current-1.0);
    const QString mode=sparseBright?"bright-tail P99.5":"background median";
    QString advice;
    if(histogramAutoConverged_)advice=QString("AUTO LOCKED near optimum (%1 s)").arg(histogramAutoBestExposure_,0,'g',5);
    else if(highClip>0.0050)advice="highlight clipping detected — shortening smoothly";
    else if(controlMeasured<controlTarget*0.88)advice="controlled level low — increase exposure";
    else if(controlMeasured>controlTarget*1.12)advice="controlled level high — decrease exposure";
    else advice="inside acquisition band — locking exposure";
    histogramStats_->setText(QString("Sensor-scale histogram [%1]: median=%2%, P95=%3%, P99=%4%, P99.5=%5%, clip=%6%. %7. Best=%8 s; suggested=%9 s.")
        .arg(mode).arg(100.0*median,0,'f',1).arg(100.0*p95Level,0,'f',1).arg(100.0*p99Level,0,'f',1).arg(100.0*p995Level,0,'f',1).arg(100.0*highClip,0,'f',2).arg(advice).arg(histogramAutoBestExposure_,0,'g',5).arg(histogramSuggestedExposure_,0,'g',5));
    histogramApplyButton_->setEnabled(!histogramAutoConverged_&&delta>0.025);
    if(allowAutoApply&&histogramAutoExposure_&&histogramAutoExposure_->isChecked()&&!histogramAutoConverged_&&delta>0.025){exposure_->setValue(histogramSuggestedExposure_);appendLog(QString("Histogram auto exposure: next capture %1 s (%2 controller, gain=%3)").arg(histogramSuggestedExposure_,0,'g',5).arg(mode).arg(currentGain));}
    else if(allowAutoApply&&histogramAutoExposure_&&histogramAutoExposure_->isChecked()&&histogramAutoConverged_){appendLog(QString("Histogram auto exposure LOCKED at %1 s (%2); median=%3%, P99.5=%4%, clip=%5%").arg(histogramAutoBestExposure_,0,'g',5).arg(mode).arg(100.0*median,0,'f',1).arg(100.0*p995Level,0,'f',1).arg(100.0*highClip,0,'f',2));}
}

QWidget *MainWindow::buildMountTab(){
    auto*w=new QWidget;auto*outer=new QVBoxLayout(w);outer->setContentsMargins(0,0,0,0);
    auto*scroll=new QScrollArea;scroll->setWidgetResizable(true);scroll->setFrameShape(QFrame::NoFrame);
    auto*content=new QWidget;auto*l=new QVBoxLayout(content);scroll->setWidget(content);outer->addWidget(scroll);

    auto*coordsBox=new QGroupBox("Target coordinates — synchronized");auto*coords=new QGridLayout(coordsBox);
    mountRa_=dspin(0,360,83.8221,6);mountDec_=dspin(-90,90,-5.3911,6);
    mountJNowRa_=dspin(0,360,83.8221,6);mountJNowDec_=dspin(-90,90,-5.3911,6);
    mountAz_=dspin(0,360,0,6);mountAlt_=dspin(-90,90,0,6);
    mountGalL_=dspin(0,360,0,6);mountGalB_=dspin(-90,90,0,6);
    coords->addWidget(new QLabel("System"),0,0);coords->addWidget(new QLabel("Longitude / RA, deg"),0,1);coords->addWidget(new QLabel("Latitude / DEC, deg"),0,2);
    coords->addWidget(new QLabel("Equatorial J2000"),1,0);coords->addWidget(mountRa_,1,1);coords->addWidget(mountDec_,1,2);
    coords->addWidget(new QLabel("Equatorial JNow"),2,0);coords->addWidget(mountJNowRa_,2,1);coords->addWidget(mountJNowDec_,2,2);
    coords->addWidget(new QLabel("Horizontal (Az / Alt)"),3,0);coords->addWidget(mountAz_,3,1);coords->addWidget(mountAlt_,3,2);
    coords->addWidget(new QLabel("Galactic (l / b)"),4,0);coords->addWidget(mountGalL_,4,1);coords->addWidget(mountGalB_,4,2);
    mountCoordEpoch_=new QLabel;mountCoordEpoch_->setWordWrap(true);coords->addWidget(mountCoordEpoch_,5,0,1,3);l->addWidget(coordsBox);
    auto*siteTimeBox=new QGroupBox("Observatory site / time");auto*siteTime=new QGridLayout(siteTimeBox);const auto observer=c_->profile().observer;
    mountSiteLat_=dspin(-90,90,observer.latitudeDeg,6);mountSiteLon_=dspin(-180,180,observer.longitudeDeg,6);mountSiteElevation_=dspin(-500,10000,observer.elevationM,1);
    mountUseSystemUtc_=new QCheckBox("Use live system UTC for coordinate conversion / mount control");mountUseSystemUtc_->setChecked(true);mountPreferBackendSite_=new QCheckBox("For ASCOM, use mount/EQMOD site as authoritative");mountPreferBackendSite_->setChecked(c_->profile().mount.preferBackendSite);mountConversionUtc_=new QDateTimeEdit(QDateTime::currentDateTimeUtc());mountConversionUtc_->setDisplayFormat("yyyy-MM-dd HH:mm:ss 'UTC'");mountConversionUtc_->setTimeSpec(Qt::UTC);mountConversionUtc_->setEnabled(false);
    auto*saveSite=new QPushButton("Save site");auto*detectSite=new QPushButton("Auto-detect system location");auto*applySiteTime=new QPushButton("Apply site/time to mount backend");mountSiteTimeStatus_=new QLabel;mountSiteTimeStatus_->setWordWrap(true);
    siteTime->addWidget(new QLabel("Latitude"),0,0);siteTime->addWidget(mountSiteLat_,0,1);siteTime->addWidget(new QLabel("Longitude (east +)"),0,2);siteTime->addWidget(mountSiteLon_,0,3);siteTime->addWidget(new QLabel("Elevation m"),0,4);siteTime->addWidget(mountSiteElevation_,0,5);
    siteTime->addWidget(mountUseSystemUtc_,1,0,1,3);siteTime->addWidget(mountConversionUtc_,1,3,1,3);
    siteTime->addWidget(mountPreferBackendSite_,2,0,1,6);
    siteTime->addWidget(saveSite,3,0,1,2);siteTime->addWidget(detectSite,3,2,1,2);siteTime->addWidget(applySiteTime,3,4,1,2);siteTime->addWidget(mountSiteTimeStatus_,4,0,1,6);l->addWidget(siteTimeBox);
    connect(saveSite,&QPushButton::clicked,this,[this](){auto p=c_->profile();p.observer={mountSiteLat_->value(),mountSiteLon_->value(),mountSiteElevation_->value()};c_->setProfile(p);appendLog(QString("Observatory site saved: lat=%1 lon=%2 elev=%3 m").arg(p.observer.latitudeDeg,0,'f',6).arg(p.observer.longitudeDeg,0,'f',6).arg(p.observer.elevationM,0,'f',1));synchronizeMountCoordinatesFrom("j2000");});
    connect(detectSite,&QPushButton::clicked,c_,&ObservatoryController::requestSystemLocation);
    connect(applySiteTime,&QPushButton::clicked,this,[this](){ObserverLocation site{mountSiteLat_->value(),mountSiteLon_->value(),mountSiteElevation_->value()};const QDateTime utc=(mountUseSystemUtc_&&mountUseSystemUtc_->isChecked())?QDateTime::currentDateTimeUtc():mountConversionUtc_->dateTime().toUTC();QString e;if(!c_->setMountSiteTime(site,utc,&e))showError(e);else{appendLog(QString("Mount backend site/time synchronized: lat=%1 lon=%2 elev=%3m UTC=%4").arg(site.latitudeDeg,0,'f',6).arg(site.longitudeDeg,0,'f',6).arg(site.elevationM,0,'f',1).arg(utc.toString(Qt::ISODateWithMs)));refreshMountStatus();}});
    connect(mountPreferBackendSite_,&QCheckBox::toggled,this,[this](bool on){auto p=c_->profile();if(p.mount.preferBackendSite==on)return;p.mount.preferBackendSite=on;c_->setProfile(p);appendLog(on?"ASCOM site authority: backend/EQMOD -> OpenAstroLink profile":"ASCOM site authority: OpenAstroLink profile -> backend (requires writable ASCOM site properties)");});
    connect(mountUseSystemUtc_,&QCheckBox::toggled,this,[this](bool live){mountConversionUtc_->setEnabled(!live);if(live)mountConversionUtc_->setDateTime(QDateTime::currentDateTimeUtc());synchronizeMountCoordinatesFrom("j2000");});
    connect(mountConversionUtc_,&QDateTimeEdit::dateTimeChanged,this,[this](const QDateTime&){if(mountUseSystemUtc_&&!mountUseSystemUtc_->isChecked())synchronizeMountCoordinatesFrom("j2000");});
    mountClockTimer_=new QTimer(this);mountClockTimer_->setInterval(1000);connect(mountClockTimer_,&QTimer::timeout,this,[this](){const auto utc=QDateTime::currentDateTimeUtc();const auto local=QDateTime::currentDateTime();if(mountUseSystemUtc_&&mountUseSystemUtc_->isChecked())mountConversionUtc_->setDateTime(utc);const auto o=c_->profile().observer;const double lst=localSiderealTimeDeg(utc,o.longitudeDeg);if(mountSiteTimeStatus_)mountSiteTimeStatus_->setText(QString("System local: %1   UTC: %2   LST: %3° (%4 h)   site: %5°, %6°, %7 m").arg(local.toString("yyyy-MM-dd HH:mm:ss t"),utc.toString("yyyy-MM-dd HH:mm:ss")).arg(lst,0,'f',4).arg(lst/15.0,0,'f',4).arg(o.latitudeDeg,0,'f',6).arg(o.longitudeDeg,0,'f',6).arg(o.elevationM,0,'f',1));});mountClockTimer_->start();

    auto syncPair=[this](QDoubleSpinBox*a,QDoubleSpinBox*b,const QString&system){connect(a,qOverload<double>(&QDoubleSpinBox::valueChanged),this,[this,system](double){synchronizeMountCoordinatesFrom(system);});connect(b,qOverload<double>(&QDoubleSpinBox::valueChanged),this,[this,system](double){synchronizeMountCoordinatesFrom(system);});};
    syncPair(mountRa_,mountDec_,"j2000");syncPair(mountJNowRa_,mountJNowDec_,"jnow");syncPair(mountAz_,mountAlt_,"horizontal");syncPair(mountGalL_,mountGalB_,"galactic");
    synchronizeMountCoordinatesFrom("j2000");

    auto*presetRow=new QHBoxLayout;auto*polaris=new QPushButton("Polaris preset (J2000)");auto*currentPointing=new QPushButton("Use current mount pointing as target");auto*refreshTransforms=new QPushButton("Refresh coordinate transforms for current UTC");
    connect(polaris,&QPushButton::clicked,this,[this](){mountCoordinateSyncing_=true;{QSignalBlocker a(mountRa_),b(mountDec_);mountRa_->setValue(37.9545607);mountDec_->setValue(89.2641090);}mountCoordinateSyncing_=false;synchronizeMountCoordinatesFrom("j2000");appendLog("Target fields set to Polaris J2000. This does NOT Sync the mount until you press Sync explicitly.");});
    connect(currentPointing,&QPushButton::clicked,this,[this](){MountStatus st;QString e;if(!c_->mountStatus(st,&e)||!st.coordinateValid){showError(e.isEmpty()?"Mount does not currently report a valid sky coordinate":e);return;}const auto j=convertEquatorialFrame(st.coordinate,EquatorialFrame::J2000);mountCoordinateSyncing_=true;{QSignalBlocker a(mountRa_),b(mountDec_);mountRa_->setValue(j.raDeg);mountDec_->setValue(j.decDeg);}mountCoordinateSyncing_=false;synchronizeMountCoordinatesFrom("j2000");appendLog(QString("Target fields copied from current mount pointing: RA=%1 DEC=%2 J2000").arg(j.raDeg,0,'f',6).arg(j.decDeg,0,'f',6));});
    connect(refreshTransforms,&QPushButton::clicked,this,[this](){synchronizeMountCoordinatesFrom("j2000");});presetRow->addWidget(polaris);presetRow->addWidget(currentPointing);presetRow->addWidget(refreshTransforms);l->addLayout(presetRow);

    mountFrame_=new QComboBox;mountFrame_->addItem("J2000 / catalog",int(EquatorialFrame::J2000));mountFrame_->addItem("JNow / of-date",int(EquatorialFrame::JNow));
    auto*displayRow=new QHBoxLayout;displayRow->addWidget(new QLabel("Mount status equatorial display:"));displayRow->addWidget(mountFrame_);l->addLayout(displayRow);
    mountStatus_=new QLabel("Mount status: unavailable");mountStatus_->setWordWrap(true);l->addWidget(mountStatus_);auto*refresh=new QPushButton("Refresh mount status");connect(refresh,&QPushButton::clicked,this,&MainWindow::refreshMountStatus);l->addWidget(refresh);
    auto*syncWarning=new QLabel("MOUNT MODEL: native raw-axis mounts can restore the sky model automatically from a repeatable saved Home pose. Manual Sync is then optional and is best used later with a plate-solved field away from the pole to refine pointing. ASCOM owns its own coordinate model; by default OAL reads the site from ASCOM/EQMOD and uses that same location for all coordinate transforms.");syncWarning->setWordWrap(true);syncWarning->setObjectName("oasWarningLabel");l->addWidget(syncWarning);
    auto*rawGotoLimit=dspin(0.1,180.0,c_->profile().mount.maxGotoAxisDeltaDeg,1);auto*rawGotoRow=new QHBoxLayout;rawGotoRow->addWidget(new QLabel("Native max sky GOTO separation, deg"));rawGotoRow->addWidget(rawGotoLimit);rawGotoRow->addWidget(new QLabel("(true angular distance; near-pole RA motor motion may be much larger)"));l->addLayout(rawGotoRow);connect(rawGotoLimit,qOverload<double>(&QDoubleSpinBox::valueChanged),this,[this](double v){auto p=c_->profile();if(std::abs(p.mount.maxGotoAxisDeltaDeg-v)<1e-9)return;p.mount.maxGotoAxisDeltaDeg=v;c_->setProfile(p);appendLog(QString("Native sky-separation GOTO safety limit set to %1°").arg(v,0,'f',1));});
    auto*slew=new QPushButton("Slew to synchronized target");auto*sync=new QPushButton("Sync current physical pointing to synchronized target");
    connect(slew,&QPushButton::clicked,this,[this](){QString e;const EquatorialCoord t{mountRa_->value(),mountDec_->value(),EquatorialFrame::J2000};if(!c_->slewMount(t,&e))showError(e);else{appendLog(QString("Slew accepted: RA=%1°, DEC=%2° J2000").arg(t.raDeg,0,'f',6).arg(t.decDeg,0,'f',6));refreshMountStatus();}});
    connect(sync,&QPushButton::clicked,this,[this](){QString e;const EquatorialCoord t{mountRa_->value(),mountDec_->value(),EquatorialFrame::J2000};if(!c_->syncMount(t,&e))showError(e);else{appendLog(QString("Mount sync OK: RA=%1°, DEC=%2° J2000 — asserted physical pointing anchor").arg(t.raDeg,0,'f',6).arg(t.decDeg,0,'f',6));refreshMountStatus();}});l->addWidget(slew);l->addWidget(sync);
    auto*syncSolved=new QPushButton("Sync mount to last successful plate solve");connect(syncSolved,&QPushButton::clicked,this,[this](){const auto sol=c_->lastSolve();if(!sol.success){showError("No successful plate solve is available for a safe Sync");return;}QString e;EquatorialCoord t{sol.raDeg,sol.decDeg,EquatorialFrame::J2000};if(!c_->syncMount(t,&e)){showError(e);return;}mountCoordinateSyncing_=true;{QSignalBlocker a(mountRa_),b(mountDec_);mountRa_->setValue(t.raDeg);mountDec_->setValue(t.decDeg);}mountCoordinateSyncing_=false;synchronizeMountCoordinatesFrom("j2000");appendLog(QString("Mount synced to solved field: RA=%1°, DEC=%2° J2000").arg(t.raDeg,0,'f',6).arg(t.decDeg,0,'f',6));refreshMountStatus();});l->addWidget(syncSolved);
    auto*abort=new QPushButton("ABORT MOUNT MOTION");connect(abort,&QPushButton::clicked,this,[this](){QString e;if(!c_->abortMountMotion(&e))showError(e);else{appendLog("Mount abort accepted");refreshMountStatus();}});l->addWidget(abort);
    auto*trackingRow=new QHBoxLayout;mountTracking_=new QCheckBox("Tracking");mountTrackingRate_=new QComboBox;mountTrackingRate_->addItem("Sidereal / stars","sidereal");mountTrackingRate_->addItem("Lunar / Moon","lunar");mountTrackingRate_->addItem("Solar / Sun","solar");trackingRow->addWidget(mountTracking_);trackingRow->addWidget(new QLabel("Rate"));trackingRow->addWidget(mountTrackingRate_);l->addLayout(trackingRow);auto*trackMoon=new QPushButton("Track Moon — lunar rate");trackMoon->setToolTip("Enable lunar-rate tracking after a Moon GOTO, including targets sent by Stellarium");connect(trackMoon,&QPushButton::clicked,this,[this](){QString e;if(!c_->setMountTracking(true,TrackingRate::Lunar,&e)){showError(e.isEmpty()?"Could not enable lunar tracking":e);return;}if(mountTracking_){QSignalBlocker b(mountTracking_);mountTracking_->setChecked(true);}if(mountTrackingRate_){const int i=mountTrackingRate_->findData("lunar");if(i>=0){QSignalBlocker b(mountTrackingRate_);mountTrackingRate_->setCurrentIndex(i);}}appendLog("Lunar tracking enabled (Moon rate)");});l->addWidget(trackMoon);
    connect(mountTracking_,&QCheckBox::toggled,this,[this](bool v){QString e;const TrackingRate rate=trackingRateFromString(mountTrackingRate_?mountTrackingRate_->currentData().toString():"sidereal");if(!c_->setMountTracking(v,rate,&e)){QSignalBlocker b(mountTracking_);mountTracking_->setChecked(!v);showError(e);}else{appendLog(QString("Mount tracking %1 rate=%2").arg(v?"ON":"OFF",trackingRateName(rate)));refreshMountStatus();}});
    connect(mountTrackingRate_,&QComboBox::currentIndexChanged,this,[this](int){if(mountTracking_&&mountTracking_->isChecked()){QString e;const auto rate=trackingRateFromString(mountTrackingRate_->currentData().toString());if(!c_->setMountTracking(true,rate,&e))showError(e);else appendLog("Tracking rate changed to "+trackingRateName(rate));}});
    mountParked_=new QCheckBox("Parked");connect(mountParked_,&QCheckBox::toggled,this,[this](bool v){QString e;if(!c_->parkMount(v,&e)){QSignalBlocker b(mountParked_);mountParked_->setChecked(!v);showError(e);}else{appendLog(v?"Mount parking slew started":"Mount unpark/parking-stop accepted");refreshMountStatus();}});l->addWidget(mountParked_);connect(mountFrame_,&QComboBox::currentIndexChanged,this,[this](int){refreshMountStatus();});
    auto*manualBox=new QGroupBox("Manual two-axis slew");auto*manualLayout=new QVBoxLayout(manualBox);auto*rateRow=new QHBoxLayout;rateRow->addWidget(new QLabel("Rate level (1 slow — 9 fast)"));mountManualRate_=ispin(1,9,4);rateRow->addWidget(mountManualRate_);manualLayout->addLayout(rateRow);auto*pad=new QGridLayout;
    auto manualButton=[this,pad](const QString&label,int row,int col,int a1,int a2){auto*b=new QPushButton(label);b->setMinimumHeight(34);connect(b,&QPushButton::pressed,this,[this,a1,a2](){QString e;if(!c_->manualMountSlew(a1,a2,mountManualRate_?mountManualRate_->value():4,&e))showError(e);});connect(b,&QPushButton::released,this,[this](){QString e;if(!c_->manualMountSlew(0,0,0,&e))appendLog("Manual slew stop warning: "+e);});pad->addWidget(b,row,col);};
    manualButton("↖",0,0,-1,+1);manualButton("Axis 2 +",0,1,0,+1);manualButton("↗",0,2,+1,+1);manualButton("Axis 1 −",1,0,-1,0);auto*manualStop=new QPushButton("STOP");manualStop->setMinimumHeight(34);connect(manualStop,&QPushButton::clicked,this,[this](){QString e;if(!c_->manualMountSlew(0,0,0,&e))showError(e);else appendLog("Manual mount slew stopped");});pad->addWidget(manualStop,1,1);manualButton("Axis 1 +",1,2,+1,0);manualButton("↙",2,0,-1,-1);manualButton("Axis 2 −",2,1,0,-1);manualButton("↘",2,2,+1,-1);manualLayout->addLayout(pad);manualLayout->addWidget(new QLabel("Press and hold. Native raw mounts use mechanical Axis 1/2 signs from the configured installation; STOP/ABORT remain available."));l->addWidget(manualBox);
    auto*homeBox=new QGroupBox("Repeatable mechanical Home / automatic sky model");auto*homeLayout=new QGridLayout(homeBox);
    auto*autoHome=new QCheckBox("Assume saved Home on connect (auto-restore coordinate model)");autoHome->setChecked(c_->profile().mount.autoHomeSync);
    auto*homeTolerance=dspin(0.1,15.0,c_->profile().mount.homeToleranceDeg,2);
    auto*setHome=new QPushButton("Set current mechanical axes as Home");
    auto*clearHome=new QPushButton("Clear saved Home");
    auto*homeInfo=new QLabel("Use this only when the mount is in the repeatable equatorial Home pose: counterweight axis down and telescope/DEC axis toward the celestial pole. On connect, if raw axes are within the tolerance, OAL restores the sky transform automatically. A later plate solve + Sync can refine pointing without being required every startup.");homeInfo->setWordWrap(true);
    homeLayout->addWidget(autoHome,0,0,1,3);homeLayout->addWidget(new QLabel("Home match tolerance, deg"),1,0);homeLayout->addWidget(homeTolerance,1,1);homeLayout->addWidget(setHome,2,0,1,2);homeLayout->addWidget(clearHome,2,2);homeLayout->addWidget(homeInfo,3,0,1,3);
    connect(autoHome,&QCheckBox::toggled,this,[this](bool on){auto p=c_->profile();p.mount.autoHomeSync=on;c_->setProfile(p);appendLog(QString("Automatic Home coordinate restore %1").arg(on?"enabled":"disabled"));});
    connect(homeTolerance,qOverload<double>(&QDoubleSpinBox::valueChanged),this,[this](double v){auto p=c_->profile();if(std::abs(p.mount.homeToleranceDeg-v)<1e-9)return;p.mount.homeToleranceDeg=v;c_->setProfile(p);});
    connect(setHome,&QPushButton::clicked,this,[this,autoHome](){MountStatus st;QString e;if(!c_->mountStatus(st,&e)){showError(e);return;}if(!st.axes.valid){showError("This backend does not expose mechanical axis coordinates");return;}auto p=c_->profile();p.mount.homeAxis1Deg=st.axes.axis1Deg;p.mount.homeAxis2Deg=st.axes.axis2Deg;p.mount.customHome=true;p.mount.autoHomeSync=true;p.mount.parkAxis1Deg=st.axes.axis1Deg;p.mount.parkAxis2Deg=st.axes.axis2Deg;p.mount.customPark=true;c_->setProfile(p);{QSignalBlocker b(autoHome);autoHome->setChecked(true);}appendLog(QString("Mechanical Home + native Park saved together: axis1=%1°, axis2=%2°; automatic Home restore enabled for future connects").arg(st.axes.axis1Deg,0,'f',4).arg(st.axes.axis2Deg,0,'f',4));});
    connect(clearHome,&QPushButton::clicked,this,[this,autoHome](){auto p=c_->profile();p.mount.customHome=false;p.mount.autoHomeSync=false;c_->setProfile(p);{QSignalBlocker b(autoHome);autoHome->setChecked(false);}appendLog("Mechanical Home calibration cleared; automatic Home restore disabled");});
    l->addWidget(homeBox);

    auto*orientationBox=new QGroupBox("Native raw-axis orientation calibration");
    auto*orientationLayout=new QVBoxLayout(orientationBox);
    auto*orientationInfo=new QLabel("These signs apply ONLY to native raw-axis EQDrive/SynScan geometry. Classic ASCOM owns its own motor/sky mapping. The checkboxes show the CURRENT mapping state; changing them alters only the profile sign, not the HIL-qualified v9 geometry equations.");
    orientationInfo->setWordWrap(true);orientationLayout->addWidget(orientationInfo);
    mountInvertAxis1_=new QCheckBox("Invert Axis 1 mapping / tracking direction");
    mountInvertAxis2_=new QCheckBox("Invert Axis 2 mapping");
    {const auto p=c_->profile();mountInvertAxis1_->setChecked(p.mount.axis1Sign<0);mountInvertAxis2_->setChecked(p.mount.axis2Sign<0);}
    auto nativeOnly=[this](){MountStatus st;QString e;if(c_->mountStatus(st,&e)&&st.geometryType=="ascom-classic"){showError("Axis sign mapping applies only to native raw-axis mounts. ASCOM/EQMOD owns its own axis mapping; fix site/time or the ASCOM driver configuration instead.");return false;}return true;};
    connect(mountInvertAxis1_,&QCheckBox::toggled,this,[this,nativeOnly](bool inverted){if(!nativeOnly()){QSignalBlocker b(mountInvertAxis1_);mountInvertAxis1_->setChecked(c_->profile().mount.axis1Sign<0);return;}auto p=c_->profile();const int sign=inverted?-1:1;if(p.mount.axis1Sign==sign)return;p.mount.axis1Sign=sign;c_->setProfile(p);appendLog(QString("Axis 1 mapping inversion %1 (sign=%2); native sky model will be restored from Home or refined by Sync").arg(inverted?"ON":"OFF").arg(sign));});
    connect(mountInvertAxis2_,&QCheckBox::toggled,this,[this,nativeOnly](bool inverted){if(!nativeOnly()){QSignalBlocker b(mountInvertAxis2_);mountInvertAxis2_->setChecked(c_->profile().mount.axis2Sign<0);return;}auto p=c_->profile();const int sign=inverted?-1:1;if(p.mount.axis2Sign==sign)return;p.mount.axis2Sign=sign;c_->setProfile(p);appendLog(QString("Axis 2 mapping inversion %1 (sign=%2); native sky model will be restored from Home or refined by Sync").arg(inverted?"ON":"OFF").arg(sign));});
    orientationLayout->addWidget(mountInvertAxis1_);orientationLayout->addWidget(mountInvertAxis2_);l->addWidget(orientationBox);
    auto*setPark=new QPushButton("Calibrate current physical pose as persistent Home / Park");connect(setPark,&QPushButton::clicked,this,[this](){QString e;if(!c_->setCurrentMountAsPark(&e)){showError(e);return;}appendLog("Persistent park calibration stored for the active backend. To make native and ASCOM identical, calibrate each backend once at this same physical pose without moving the mount between them.");refreshMountStatus();});auto*defaultPark=new QPushButton("Clear native OAL Park calibration");connect(defaultPark,&QPushButton::clicked,this,[this](){auto p=c_->profile();p.mount.customPark=false;c_->setProfile(p);appendLog("Native OAL Park calibration cleared. ASCOM driver park, if configured, is owned by that driver and is not erased by this button.");});l->addWidget(setPark);l->addWidget(defaultPark);
    auto*gs=new QPushButton("Set guide target from last solve");auto*gu=new QPushButton("Guide using last solve");auto*gx=new QPushButton("Stop guiding");connect(gs,&QPushButton::clicked,this,[this](){c_->startGuiding();});connect(gu,&QPushButton::clicked,this,[this](){c_->guideUsingLastSolve();});connect(gx,&QPushButton::clicked,this,[this](){c_->stopGuiding();});l->addWidget(gs);l->addWidget(gu);l->addWidget(gx);l->addStretch();refreshMountStatus();return w;
}

void MainWindow::synchronizeMountCoordinatesFrom(const QString &system){
    if(mountCoordinateSyncing_||!mountRa_||!mountDec_||!mountJNowRa_||!mountJNowDec_||!mountAz_||!mountAlt_||!mountGalL_||!mountGalB_)return;
    mountCoordinateSyncing_=true;const QDateTime utc=(mountUseSystemUtc_&&mountUseSystemUtc_->isChecked())?QDateTime::currentDateTimeUtc():(mountConversionUtc_?mountConversionUtc_->dateTime().toUTC():QDateTime::currentDateTimeUtc());auto observer=c_->profile().observer;if(mountSiteLat_){observer.latitudeDeg=mountSiteLat_->value();observer.longitudeDeg=mountSiteLon_->value();observer.elevationM=mountSiteElevation_->value();}EquatorialCoord j2000;
    if(system=="jnow")j2000=convertEquatorialFrame({mountJNowRa_->value(),mountJNowDec_->value(),EquatorialFrame::JNow},EquatorialFrame::J2000,utc);
    else if(system=="horizontal")j2000=horizontalToEquatorial({mountAz_->value(),mountAlt_->value()},observer,EquatorialFrame::J2000,utc);
    else if(system=="galactic")j2000=galacticToEquatorial({mountGalL_->value(),mountGalB_->value()},EquatorialFrame::J2000,utc);
    else j2000={mountRa_->value(),mountDec_->value(),EquatorialFrame::J2000};
    const auto jnow=convertEquatorialFrame(j2000,EquatorialFrame::JNow,utc);const auto hor=equatorialToHorizontal(j2000,observer,utc);const auto gal=equatorialToGalactic(j2000,utc);
    {QSignalBlocker a(mountRa_),b(mountDec_),c(mountJNowRa_),d(mountJNowDec_),e(mountAz_),f(mountAlt_),g(mountGalL_),h(mountGalB_);mountRa_->setValue(j2000.raDeg);mountDec_->setValue(j2000.decDeg);mountJNowRa_->setValue(jnow.raDeg);mountJNowDec_->setValue(jnow.decDeg);mountAz_->setValue(hor.azDeg);mountAlt_->setValue(hor.altDeg);mountGalL_->setValue(gal.lDeg);mountGalB_->setValue(gal.bDeg);}
    if(mountCoordEpoch_){const bool siteUnset=std::abs(observer.latitudeDeg)<1e-12&&std::abs(observer.longitudeDeg)<1e-12;mountCoordEpoch_->setText(QString("Conversions at %1 UTC; site lat=%2°, lon=%3°. Horizontal coordinates are time/location dependent.%4").arg(utc.toString("yyyy-MM-dd HH:mm:ss")).arg(observer.latitudeDeg,0,'f',5).arg(observer.longitudeDeg,0,'f',5).arg(siteUnset?" WARNING: observatory location is still 0,0.":""));}
    mountCoordinateSyncing_=false;
}

QWidget *MainWindow::buildFocusTab(){
    auto*w=new QWidget;auto*l=new QVBoxLayout(w);auto*f=new QFormLayout;focusPosition_=ispin(0,200000,20000);connect(focusPosition_,qOverload<int>(&QSpinBox::valueChanged),this,[this](int){focusTargetDirty_=true;});focusMode_=new QComboBox;focusMode_->addItems({"stars","scene","planet","bahtinov"});focusRange_=ispin(100,50000,1600);coarseStep_=ispin(1,10000,200);fineStep_=ispin(1,5000,40);focusFrames_=ispin(1,30,3);focusExposure_=dspin(0.0001,30.0,0.05,4);focusGain_=ispin(0,102400,100);focusMinStars_=ispin(1,100,3);
    f->addRow("Target position",focusPosition_);f->addRow("AF mode",focusMode_);f->addRow("AF starting exposure, s (Scene/Planet auto-meter)",focusExposure_);f->addRow("AF gain",focusGain_);f->addRow("Minimum stars (star mode)",focusMinStars_);f->addRow("Range",focusRange_);f->addRow("Coarse step",coarseStep_);f->addRow("Fine step",fineStep_);f->addRow("Frames / point",focusFrames_);l->addLayout(f);auto*sceneNote=new QLabel("Scene mode uses structured contrast. Planet mode auto-detects a Moon/planet ROI and scores limb + surface detail on a fixed sensor scale. Both auto-meter before the sweep and then keep exposure fixed.");sceneNote->setWordWrap(true);l->addWidget(sceneNote);
    focuserStatus_=new QLabel("Focuser status: unavailable");focuserStatus_->setWordWrap(true);l->addWidget(focuserStatus_);
    auto*refresh=new QPushButton("Refresh focuser status");connect(refresh,&QPushButton::clicked,this,&MainWindow::refreshFocuserStatus);l->addWidget(refresh);
    auto*jogBox=new QGroupBox("Manual focus jog");auto*jogLayout=new QHBoxLayout(jogBox);focusJogStep_=ispin(1,10000,50);jogLayout->addWidget(new QLabel("Step"));jogLayout->addWidget(focusJogStep_);
    auto*jogMinusCoarse=new QPushButton("−−");auto*jogMinus=new QPushButton("−");auto*jogStop=new QPushButton("STOP");auto*jogPlus=new QPushButton("+");auto*jogPlusCoarse=new QPushButton("++");
    auto jog=[this](int multiplier){if(autofocusBusy_){showError("Cancel autofocus before manual focus jog");return;}FocuserStatus st;QString e;if(!c_->focuserStatus(st,&e)){showError(e);return;}const int delta=multiplier*(focusJogStep_?focusJogStep_->value():50);const int target=std::max(0,st.position+delta);if(!c_->moveFocuser(target,&e)){showError(e);return;}appendLog(QString("Focus jog: %1 -> %2 (%3%4)").arg(st.position).arg(target).arg(delta>=0?"+":"").arg(delta));if(focusMotionPollTimer_)focusMotionPollTimer_->start();};
    connect(jogMinusCoarse,&QPushButton::clicked,this,[jog](){jog(-10);});connect(jogMinus,&QPushButton::clicked,this,[jog](){jog(-1);});connect(jogPlus,&QPushButton::clicked,this,[jog](){jog(+1);});connect(jogPlusCoarse,&QPushButton::clicked,this,[jog](){jog(+10);});connect(jogStop,&QPushButton::clicked,this,[this](){QString e;if(!c_->haltFocuser(&e))showError(e);else appendLog("Manual focuser STOP");});
    for(auto*b:{jogMinusCoarse,jogMinus,jogStop,jogPlus,jogPlusCoarse}){b->setMinimumHeight(34);jogLayout->addWidget(b);}l->addWidget(jogBox);
    focusMoveButton_=new QPushButton("Move focuser");connect(focusMoveButton_,&QPushButton::clicked,this,[this](){QString e;const int p=focusPosition_->value();if(!c_->moveFocuser(p,&e))showError(e);else{focusTargetInitialized_=true;focusTargetDirty_=false;appendLog(QString("Focuser move accepted: %1").arg(p));refreshFocuserStatus();if(focusMotionPollTimer_)focusMotionPollTimer_->start();}});
    focusHaltButton_=new QPushButton("HALT focuser");connect(focusHaltButton_,&QPushButton::clicked,this,[this](){QString e;if(!c_->haltFocuser(&e))showError(e);else{appendLog("Focuser halt accepted");refreshFocuserStatus();}});
    focusMotionPollTimer_=new QTimer(this);focusMotionPollTimer_->setInterval(200);connect(focusMotionPollTimer_,&QTimer::timeout,this,[this](){if(!focuserStatus_)return;FocuserStatus st;QString e;if(!c_->focuserStatus(st,&e)){focusMotionPollTimer_->stop();return;}QString t=QString("Actual position: %1   Moving: %2").arg(st.position).arg(st.moving?"YES":"NO");if(st.temperatureC)t+=QString("   Temperature: %1 °C").arg(*st.temperatureC,0,'f',1);focuserStatus_->setText(t);if(focusPosition_&&!focusTargetDirty_){QSignalBlocker b(focusPosition_);focusPosition_->setValue(st.position);focusTargetInitialized_=true;}if(!st.moving)focusMotionPollTimer_->stop();});
    autofocusButton_=new QPushButton("Run autofocus");connect(autofocusButton_,&QPushButton::clicked,this,[this](){if(liveViewBusy_){showError("Stop Live View before starting autofocus; both operations require the main-camera lock.");return;}if(autofocusBusy_&&!autofocusOperationId_.isEmpty()){QString e;if(!c_->cancelOperation(autofocusOperationId_,&e))showError(e);else appendLog("Autofocus cancellation requested");return;}AutofocusRequest r;r.mode=focusMode_->currentText()=="scene"?AutofocusMode::Scene:focusMode_->currentText()=="planet"?AutofocusMode::Planet:focusMode_->currentText()=="bahtinov"?AutofocusMode::Bahtinov:AutofocusMode::Stars;r.rangeSteps=focusRange_->value();r.coarseStep=coarseStep_->value();r.fineStep=fineStep_->value();r.framesPerPosition=focusFrames_->value();r.exposureSec=focusExposure_->value();r.gain=focusGain_->value();r.minStars=focusMinStars_->value();r.autoPlanetRoi=(r.mode==AutofocusMode::Planet);QString e;auto id=c_->startAutofocus(r,&e);if(id.isEmpty()){showError(e);return;}autofocusOperationId_=id;setAutofocusBusy(true);appendLog("Autofocus operation started: "+id+" — camera and focuser locked");});
    l->addWidget(focusMoveButton_);l->addWidget(focusHaltButton_);l->addWidget(autofocusButton_);l->addStretch();return w;
}
QWidget *MainWindow::buildPolarTab(){
    auto*w=new QWidget;auto*l=new QVBoxLayout(w);const auto profile=c_->profile();
    auto*safe=new QGroupBox("Optional Polar-alignment safe sky region");auto*sf=new QFormLayout(safe);polarSafeEnabled_=new QCheckBox("Restrict Polar Alignment motion to this safe sky region");polarSafeEnabled_->setChecked(profile.polarMotionLimits.enabled);polarMinAz_=dspin(0,360,profile.polarMotionLimits.minAzDeg,1);polarMaxAz_=dspin(0,360,profile.polarMotionLimits.maxAzDeg,1);polarMinAlt_=dspin(-10,90,profile.polarMotionLimits.minAltDeg,1);polarMaxAlt_=dspin(-10,90,profile.polarMotionLimits.maxAltDeg,1);sf->addRow(polarSafeEnabled_);sf->addRow("Minimum azimuth, deg",polarMinAz_);sf->addRow("Maximum azimuth, deg",polarMaxAz_);sf->addRow("Minimum altitude, deg",polarMinAlt_);sf->addRow("Maximum altitude, deg",polarMaxAlt_);auto*apply=new QPushButton("Apply safe region");sf->addRow(apply);auto*safeNote=new QLabel("Optional. Leave this unchecked for an unrestricted mount/sky. Enable it for balconies, roofs, walls or other obstructions. Azimuth min > max means a wrapped interval through north (for example 300..60). When enabled, OAL samples the complete requested RA slew path, not only the destination, and rejects motion if any intermediate point leaves the allowed region.");safeNote->setWordWrap(true);sf->addRow(safeNote);l->addWidget(safe);
    auto updatePolarSafeControls=[this](){const bool on=polarSafeEnabled_->isChecked();polarMinAz_->setEnabled(on);polarMaxAz_->setEnabled(on);polarMinAlt_->setEnabled(on);polarMaxAlt_->setEnabled(on);};updatePolarSafeControls();connect(polarSafeEnabled_,&QCheckBox::toggled,this,[updatePolarSafeControls](bool){updatePolarSafeControls();});
    connect(apply,&QPushButton::clicked,this,[this](){if(polarMinAlt_->value()>polarMaxAlt_->value()){showError("Polar safe-region minimum altitude must not exceed maximum altitude");return;}auto p=c_->profile();p.polarMotionLimits.enabled=polarSafeEnabled_->isChecked();p.polarMotionLimits.minAzDeg=polarMinAz_->value();p.polarMotionLimits.maxAzDeg=polarMaxAz_->value();p.polarMotionLimits.minAltDeg=polarMinAlt_->value();p.polarMotionLimits.maxAltDeg=polarMaxAlt_->value();c_->setProfile(p);appendLog(QString("Polar safe region saved: %1 Az=%2..%3 Alt=%4..%5").arg(p.polarMotionLimits.enabled?"ON":"OFF").arg(p.polarMotionLimits.minAzDeg).arg(p.polarMotionLimits.maxAzDeg).arg(p.polarMotionLimits.minAltDeg).arg(p.polarMotionLimits.maxAltDeg));});
    polarStep_=dspin(-60,60,15,2);polarExposure_=dspin(0.001,30.0,1.0,3);polarAutoSamples_=ispin(2,5,3);polarReturnToStart_=new QCheckBox("Return to starting sky coordinate after measurement");polarSamples_=new QLabel("Samples: 0");polarResult_=new QLabel("No estimate");polarResult_->setWordWrap(true);
    auto*autoBox=new QGroupBox("Automatic Polar Alignment");auto*af=new QFormLayout(autoBox);af->addRow("RA step between solves, deg",polarStep_);af->addRow("Plate-solve exposure, s",polarExposure_);af->addRow("Solved positions",polarAutoSamples_);af->addRow(polarReturnToStart_);auto*runAuto=new QPushButton("Run automatic alignment");af->addRow(runAuto);auto*autoNote=new QLabel("Works with or without a safe-region constraint. OAL performs capture/solve → RA slew → capture/solve (2–5 positions) and estimates the polar-axis error. If the optional safe sky region is enabled, the complete sequence is preflighted and any path that leaves the allowed Az/Alt region is rejected before motion.");autoNote->setWordWrap(true);af->addRow(autoNote);l->addWidget(autoBox);
    connect(runAuto,&QPushButton::clicked,this,[this](){PolarAlignmentRunRequest r;r.raStepDeg=polarStep_->value();r.sampleCount=polarAutoSamples_->value();r.exposure.exposureSec=polarExposure_->value();r.exposure.binX=2;r.exposure.binY=2;r.searchRadiusDeg=20.0;r.returnToStart=polarReturnToStart_->isChecked();QString e;const QString id=c_->startPolarAlignment(r,&e);if(id.isEmpty())showError(e);else appendLog("Automatic Polar Alignment started: "+id);});
    auto*manual=new QGroupBox("Manual / diagnostic samples");auto*ml=new QVBoxLayout(manual);auto*clear=new QPushButton("Clear samples");auto*add=new QPushButton("Add last solved field");auto*slew=new QPushButton("Slew RA by step (safe-region aware)");auto*estimate=new QPushButton("Estimate RA axis");connect(clear,&QPushButton::clicked,c_,&ObservatoryController::clearPolarSamples);connect(add,&QPushButton::clicked,this,[this](){QString e;if(!c_->addPolarSample(&e))showError(e);});connect(slew,&QPushButton::clicked,this,[this](){QString e;if(!c_->slewPolarRaOffset(polarStep_->value(),&e))showError(e);else appendLog(QString("Polar-alignment RA slew accepted: %1 deg").arg(polarStep_->value()));});connect(estimate,&QPushButton::clicked,this,[this](){auto r=c_->estimatePolarAlignment();polarResult_->setText(QString("%1\nAxis RA %2°, DEC %3°\nTotal %4′\nAdjust altitude %5′, azimuth %6′").arg(r.message).arg(r.axisRaDeg).arg(r.axisDecDeg).arg(r.totalErrorArcmin).arg(r.altitudeAdjustmentArcmin).arg(r.azimuthAdjustmentArcmin));});ml->addWidget(new QLabel("Manual workflow: solve current field → Add sample → RA slew → solve → Add sample. When the optional safe region is enabled the complete slew path is constrained. Use at least two, preferably three positions."));ml->addWidget(clear);ml->addWidget(add);ml->addWidget(slew);ml->addWidget(estimate);l->addWidget(manual);l->addWidget(polarSamples_);l->addWidget(polarResult_);
    auto*assisted=new QGroupBox("Assisted Polar Alignment — manual recenter");auto*al=new QVBoxLayout(assisted);auto*gotoSelected=new QPushButton("GOTO selected Sky Map target");auto*recordTarget=new QPushButton("Record centred selected target");auto*recordSolved=new QPushButton("Record centred plate-solved field");auto*estimateAssisted=new QPushButton("Estimate polar correction");auto*clearAssisted=new QPushButton("Clear assisted samples");assistedPolarSamples_=new QLabel("Assisted samples: 0");assistedPolarResult_=new QLabel("No assisted estimate");assistedPolarResult_->setWordWrap(true);auto*anote=new QLabel("Workflow: select a visible object on Sky Map → GOTO → manually centre it with the mount joystick → Record centred target. Repeat for several separated targets. Plate-solved centred fields can be recorded instead. OAL fits mount-reported versus real local Alt/Az directions and estimates signed altitude/azimuth polar-axis corrections; wider sample span improves confidence.");anote->setWordWrap(true);al->addWidget(anote);al->addWidget(gotoSelected);al->addWidget(recordTarget);al->addWidget(recordSolved);al->addWidget(estimateAssisted);al->addWidget(clearAssisted);al->addWidget(assistedPolarSamples_);al->addWidget(assistedPolarResult_);l->addWidget(assisted);connect(gotoSelected,&QPushButton::clicked,this,[this](){if(!skyMap_||!skyMap_->hasSelection()){showError("Select a Sky Map target first");return;}QString e;if(!c_->slewMount(skyMap_->selectedCoordinate(),&e))showError(e);else appendLog("Assisted polar GOTO: "+skyMap_->selectedName());});connect(recordTarget,&QPushButton::clicked,this,[this](){if(!skyMap_||!skyMap_->hasSelection()){showError("Select the object that you manually centred");return;}QString e;if(!c_->addAssistedPolarTargetSample(skyMap_->selectedCoordinate(),&e))showError(e);});connect(recordSolved,&QPushButton::clicked,this,[this](){QString e;if(!c_->addAssistedPolarSolvedSample(&e))showError(e);});connect(clearAssisted,&QPushButton::clicked,c_,&ObservatoryController::clearAssistedPolarSamples);connect(estimateAssisted,&QPushButton::clicked,this,[this](){const auto r=c_->estimateAssistedPolarAlignment();if(!r.success&&assistedPolarResult_)assistedPolarResult_->setText(r.message);});
    auto*obs=new QGroupBox("Observable Sky Region — visibility/planning, not mechanical safety");auto*of=new QFormLayout(obs);observableSkyEnabled_=new QCheckBox("Enable visible-sky rectangle");observableSkyRejectGoto_=new QCheckBox("Reject automated GOTO outside region");observableSkyScheduler_=new QCheckBox("Use region for Scheduler target eligibility");observableSkyRecheck_=ispin(5,3600,30);observableSkyStatus_=new QLabel("Not calibrated");observableSkyStatus_->setWordWrap(true);const auto op=c_->profile().observableSky;observableSkyEnabled_->setChecked(op.enabled);observableSkyRejectGoto_->setChecked(op.rejectAutomatedGoto);observableSkyScheduler_->setChecked(op.schedulerEligibility);observableSkyRecheck_->setValue(op.recheckSeconds);auto*c1=new QPushButton("Capture first visible corner from current pointing");auto*c2=new QPushButton("Capture opposite corner and save rectangle");auto*applyObs=new QPushButton("Apply Observable Sky policy");auto*clearObs=new QPushButton("Clear / disable region");of->addRow(observableSkyEnabled_);of->addRow(observableSkyRejectGoto_);of->addRow(observableSkyScheduler_);of->addRow("Scheduler recheck, s",observableSkyRecheck_);of->addRow(c1);of->addRow(c2);of->addRow(applyObs);of->addRow(clearObs);of->addRow(observableSkyStatus_);auto*onote=new QLabel("Move with the normal manual joystick until the image reaches one visible edge, capture corner 1, then move to the opposite edge and capture corner 2. The resulting Alt/Az rectangle is drawn on Sky Map. Manual joystick remains unrestricted; the raw-axis mechanical guard is the separate hard-safety layer.");onote->setWordWrap(true);of->addRow(onote);l->addWidget(obs);connect(c1,&QPushButton::clicked,this,[this](){QString e;if(!c_->captureObservableSkyCorner(1,&e))showError(e);else if(observableSkyStatus_)observableSkyStatus_->setText("Corner 1 captured; move to opposite corner");});connect(c2,&QPushButton::clicked,this,[this](){QString e;if(!c_->captureObservableSkyCorner(2,&e))showError(e);else{observableSkyEnabled_->setChecked(true);refreshSkyMapContext();}});connect(clearObs,&QPushButton::clicked,this,[this](){QString e;if(!c_->clearObservableSkyRegion(&e))showError(e);else refreshSkyMapContext();});connect(applyObs,&QPushButton::clicked,this,[this](){auto p=c_->profile();p.observableSky.enabled=observableSkyEnabled_->isChecked();p.observableSky.rejectAutomatedGoto=observableSkyRejectGoto_->isChecked();p.observableSky.schedulerEligibility=observableSkyScheduler_->isChecked();p.observableSky.recheckSeconds=observableSkyRecheck_->value();c_->setProfile(p);refreshSkyMapContext();appendLog("Observable Sky policy saved");});l->addStretch();return w;
}
QWidget *MainWindow::buildSchedulerTab(){
    auto*w=new QWidget;auto*l=new QVBoxLayout(w);
    auto*dsoBox=new QGroupBox("DSO FITS / RAW settings (also used per mosaic tile)");auto*f=new QFormLayout(dsoBox);
    targetName_=new QLineEdit("M42");targetRa_=dspin(0,360,83.8221,6);targetDec_=dspin(-90,90,-5.3911,6);auto*useCurrent=new QPushButton("Use current telescope pointing (J2000)");
    targetExposure_=dspin(0.001,3600,30,3);targetRepeats_=ispin(1,10000,10);targetRecenterBefore_=new QCheckBox("Solve/recenter before first science frame");targetRecenterBefore_->setChecked(true);targetRecenterEvery_=ispin(0,10000,0);targetRecenterTolerance_=dspin(0.1,120.0,2.0,2);targetAutofocusBefore_=new QCheckBox("Autofocus before first science frame");targetAutofocusBefore_->setChecked(true);targetAutofocusEvery_=ispin(0,10000,0);
    f->addRow("Name",targetName_);f->addRow("RA J2000",targetRa_);f->addRow("DEC J2000",targetDec_);f->addRow(useCurrent);f->addRow("Science exposure, s",targetExposure_);f->addRow("Science frames",targetRepeats_);f->addRow(targetRecenterBefore_);f->addRow("Recenter every N frames (0=off)",targetRecenterEvery_);f->addRow("Recenter tolerance, arcmin",targetRecenterTolerance_);f->addRow(targetAutofocusBefore_);f->addRow("Autofocus every N frames (0=off)",targetAutofocusEvery_);l->addWidget(dsoBox);

    auto*planetBox=new QGroupBox("Planetary high-speed SER settings");auto*pf=new QFormLayout(planetBox);
    planetExposure_=dspin(0.00005,10.0,0.005,6);planetGain_=ispin(0,10000,100);planetFps_=dspin(0.0,1000.0,0.0,1);planetFps_->setSpecialValueText("Camera maximum");planetDuration_=dspin(0.5,86400.0,120.0,1);planetRuns_=ispin(1,10000,5);planetRoiW_=ispin(0,10000,640);planetRoiH_=ispin(0,10000,480);planetAutofocusBefore_=new QCheckBox("Planetary autofocus before first SER");planetAutofocusBefore_->setChecked(true);planetAutofocusEvery_=ispin(0,10000,0);planetRoiTracking_=new QCheckBox("Track target by moving hardware ROI");planetRoiTracking_->setChecked(true);planetMountCorrections_=new QCheckBox("Allow calibrated mount corrections when ROI drifts far from sensor centre (HIL-sensitive)");planetMountCorrections_->setChecked(false);planetTrackingRate_=new QComboBox;planetTrackingRate_->addItems(QStringList{"sidereal","lunar","solar"});
    pf->addRow("Exposure, s",planetExposure_);pf->addRow("Gain",planetGain_);pf->addRow("Capture FPS limit (0=max)",planetFps_);pf->addRow("SER duration, s",planetDuration_);pf->addRow("SER runs",planetRuns_);pf->addRow("ROI width (0=auto)",planetRoiW_);pf->addRow("ROI height (0=auto)",planetRoiH_);pf->addRow("Tracking rate",planetTrackingRate_);pf->addRow(planetAutofocusBefore_);pf->addRow("Autofocus every N SER runs (0=off)",planetAutofocusEvery_);pf->addRow(planetRoiTracking_);pf->addRow(planetMountCorrections_);l->addWidget(planetBox);

    auto*mosaicBox=new QGroupBox("Mosaic FITS block");auto*mf=new QFormLayout(mosaicBox);mosaicCols_=ispin(1,100,3);mosaicRows_=ispin(1,100,2);mosaicOverlap_=dspin(0,90,15,1);mosaicRotation_=dspin(-180,180,0,1);mosaicSerpentine_=new QCheckBox("Serpentine tile order (shorter slews)");mosaicSerpentine_->setChecked(true);mosaicRecenterEach_=new QCheckBox("Solve/recenter at the start of every tile");mosaicRecenterEach_->setChecked(true);mosaicAutofocusEach_=new QCheckBox("Autofocus at the start of every tile");mosaicAutofocusEach_->setChecked(false);mf->addRow("Columns",mosaicCols_);mf->addRow("Rows",mosaicRows_);mf->addRow("Overlap, %",mosaicOverlap_);mf->addRow("Sensor/grid rotation, deg",mosaicRotation_);mf->addRow(mosaicSerpentine_);mf->addRow(mosaicRecenterEach_);mf->addRow(mosaicAutofocusEach_);l->addWidget(mosaicBox);
    auto refreshPlanner=[this](){refreshSkyMapContext();};connect(mosaicCols_,qOverload<int>(&QSpinBox::valueChanged),this,[refreshPlanner](int){refreshPlanner();});connect(mosaicRows_,qOverload<int>(&QSpinBox::valueChanged),this,[refreshPlanner](int){refreshPlanner();});connect(mosaicOverlap_,qOverload<double>(&QDoubleSpinBox::valueChanged),this,[refreshPlanner](double){refreshPlanner();});connect(mosaicRotation_,qOverload<double>(&QDoubleSpinBox::valueChanged),this,[this](double v){if(skyMainRotation_&&std::abs(skyMainRotation_->value()-v)>1e-9){QSignalBlocker b(skyMainRotation_);skyMainRotation_->setValue(v);}refreshSkyMapContext();});

    auto*timingBox=new QGroupBox("Selected block calendar / inter-block policy");auto*tf=new QFormLayout(timingBox);blockStartMode_=new QComboBox;blockStartMode_->addItems({"After previous / when calendar is armed","At date/time"});blockStartAt_=new QDateTimeEdit(QDateTime::currentDateTime().addSecs(60));blockStartAt_->setCalendarPopup(true);blockStartAt_->setDisplayFormat("yyyy-MM-dd HH:mm:ss t");blockStartAt_->setEnabled(false);blockParkAfter_=new QCheckBox("Park mount after this block while waiting for the next event");tf->addRow("Start",blockStartMode_);tf->addRow("Date/time",blockStartAt_);tf->addRow(blockParkAfter_);l->addWidget(timingBox);connect(blockStartMode_,qOverload<int>(&QComboBox::currentIndexChanged),this,[this](int i){blockStartAt_->setEnabled(i==1);if(i==1&&blockStartAt_->dateTime()<=QDateTime::currentDateTime())blockStartAt_->setDateTime(QDateTime::currentDateTime().addSecs(60));});

    auto*note=new QLabel("v0.2.10.50 calendar scheduler: every block has its own optional UTC start time and park-after policy. The calendar is persisted on the node and can contain events months ahead. Mosaic tile centres are derived from the optical profile/main-sensor FOV and overlap. A running exposure is not resumed mid-frame after a crash; the calendar itself is restored.");note->setWordWrap(true);l->addWidget(note);
    targetList_=new QListWidget;l->addWidget(targetList_);

    auto applyCommon=[this](ObservationBlock &b){b.name=targetName_->text();b.coordinate={targetRa_->value(),targetDec_->value(),EquatorialFrame::J2000};b.startAtUtc=blockStartMode_->currentIndex()==1?blockStartAt_->dateTime().toUTC():QDateTime{};b.parkAfter=blockParkAfter_->isChecked();b.autoUnparkBefore=true;};
    auto fillDso=[this](DsoFitsBlock &d){d.exposure.exposureSec=targetExposure_->value();d.exposure.saveRaw=true;d.frameCount=targetRepeats_->value();d.recenter.beforeFirstFrame=targetRecenterBefore_->isChecked();d.recenter.everyNFrames=targetRecenterEvery_->value();d.recenter.toleranceArcmin=targetRecenterTolerance_->value();d.autofocus.beforeFirstFrame=targetAutofocusBefore_->isChecked();d.autofocus.everyNFrames=targetAutofocusEvery_->value();};
    auto makeDso=[applyCommon,fillDso](){ObservationBlock b;applyCommon(b);b.mode=ObservationMode::DsoFits;fillDso(b.dso);return b;};
    auto makePlanet=[this,applyCommon](){ObservationBlock b;applyCommon(b);b.mode=ObservationMode::PlanetarySer;b.planetary.stream.exposureSec=planetExposure_->value();b.planetary.stream.gain=planetGain_->value();b.planetary.stream.targetFps=0.0;b.planetary.stream.captureFpsLimit=planetFps_->value();b.planetary.stream.bitsPerSample=8;b.planetary.stream.previewFpsLimit=60.0;b.planetary.serRuns=planetRuns_->value();b.planetary.durationSec=planetDuration_->value();b.planetary.roiWidth=planetRoiW_->value();b.planetary.roiHeight=planetRoiH_->value();b.planetary.autofocus.beforeFirstRun=planetAutofocusBefore_->isChecked();b.planetary.autofocus.everyNRuns=planetAutofocusEvery_->value();b.planetary.autofocus.request.mode=AutofocusMode::Planet;b.planetary.autofocus.request.exposureSec=planetExposure_->value();b.planetary.autofocus.request.gain=planetGain_->value();b.planetary.tracking.allowRoiShift=planetRoiTracking_->isChecked();b.planetary.tracking.mountCorrections=planetMountCorrections_->isChecked();b.planetary.trackingRate=trackingRateFromString(planetTrackingRate_->currentText());return b;};
    auto makeMosaic=[this,applyCommon,fillDso](){ObservationBlock b;applyCommon(b);b.mode=ObservationMode::MosaicFits;b.mosaic.columns=mosaicCols_->value();b.mosaic.rows=mosaicRows_->value();b.mosaic.overlapPercent=mosaicOverlap_->value();b.mosaic.rotationDeg=mosaicRotation_->value();b.mosaic.serpentine=mosaicSerpentine_->isChecked();b.mosaic.recenterEachTile=mosaicRecenterEach_->isChecked();b.mosaic.autofocusEachTile=mosaicAutofocusEach_->isChecked();fillDso(b.mosaic.tile);return b;};
    auto formatBlock=[](const ObservationBlock&b){const QString when=b.startAtUtc.isValid()?b.startAtUtc.toLocalTime().toString("yyyy-MM-dd HH:mm"):"after previous";const QString park=b.parkAfter?" PARK":"";if(b.mode==ObservationMode::DsoFits)return QString("%1  DSO %2 RA %3 DEC %4  %5s x%6%7").arg(when,b.name).arg(b.coordinate.raDeg).arg(b.coordinate.decDeg).arg(b.dso.exposure.exposureSec).arg(b.dso.frameCount).arg(park);if(b.mode==ObservationMode::MosaicFits)return QString("%1  MOSAIC %2 %3x%4 overlap %5%  tile %6s x%7%8").arg(when,b.name).arg(b.mosaic.columns).arg(b.mosaic.rows).arg(b.mosaic.overlapPercent).arg(b.mosaic.tile.exposure.exposureSec).arg(b.mosaic.tile.frameCount).arg(park);const double pfps=b.planetary.stream.captureFpsLimit>0?b.planetary.stream.captureFpsLimit:b.planetary.stream.targetFps;return QString("%1  SER %2 %3s @%4 x%5 ROI %6x%7%8").arg(when,b.name).arg(b.planetary.durationSec).arg(pfps>0?QString::number(pfps,'g',4)+" fps":"camera max").arg(b.planetary.serRuns).arg(b.planetary.roiWidth).arg(b.planetary.roiHeight).arg(park);};
    auto refreshList=[this,formatBlock](){const int row=targetList_->currentRow();targetList_->clear();for(const auto&b:targets_)targetList_->addItem(formatBlock(b));if(!targets_.empty())targetList_->setCurrentRow(std::clamp(row,0,int(targets_.size())-1));};
    auto loadDso=[this](const DsoFitsBlock&d){targetExposure_->setValue(d.exposure.exposureSec);targetRepeats_->setValue(d.frameCount);targetRecenterBefore_->setChecked(d.recenter.beforeFirstFrame);targetRecenterEvery_->setValue(d.recenter.everyNFrames);targetRecenterTolerance_->setValue(d.recenter.toleranceArcmin);targetAutofocusBefore_->setChecked(d.autofocus.beforeFirstFrame);targetAutofocusEvery_->setValue(d.autofocus.everyNFrames);};
    auto loadBlock=[this,loadDso](const ObservationBlock&b){targetName_->setText(b.name);targetRa_->setValue(b.coordinate.raDeg);targetDec_->setValue(b.coordinate.decDeg);blockStartMode_->setCurrentIndex(b.startAtUtc.isValid()?1:0);if(b.startAtUtc.isValid())blockStartAt_->setDateTime(b.startAtUtc.toLocalTime());blockParkAfter_->setChecked(b.parkAfter);if(b.mode==ObservationMode::DsoFits)loadDso(b.dso);else if(b.mode==ObservationMode::MosaicFits){loadDso(b.mosaic.tile);mosaicCols_->setValue(b.mosaic.columns);mosaicRows_->setValue(b.mosaic.rows);mosaicOverlap_->setValue(b.mosaic.overlapPercent);mosaicRotation_->setValue(b.mosaic.rotationDeg);mosaicSerpentine_->setChecked(b.mosaic.serpentine);mosaicRecenterEach_->setChecked(b.mosaic.recenterEachTile);mosaicAutofocusEach_->setChecked(b.mosaic.autofocusEachTile);}else{planetExposure_->setValue(b.planetary.stream.exposureSec);planetGain_->setValue(b.planetary.stream.gain);planetFps_->setValue(b.planetary.stream.captureFpsLimit>0?b.planetary.stream.captureFpsLimit:b.planetary.stream.targetFps);planetDuration_->setValue(b.planetary.durationSec);planetRuns_->setValue(b.planetary.serRuns);planetRoiW_->setValue(b.planetary.roiWidth);planetRoiH_->setValue(b.planetary.roiHeight);planetAutofocusBefore_->setChecked(b.planetary.autofocus.beforeFirstRun);planetAutofocusEvery_->setValue(b.planetary.autofocus.everyNRuns);planetRoiTracking_->setChecked(b.planetary.tracking.allowRoiShift);planetMountCorrections_->setChecked(b.planetary.tracking.mountCorrections);planetTrackingRate_->setCurrentText(trackingRateName(b.planetary.trackingRate));}};
    connect(targetList_,&QListWidget::currentRowChanged,this,[this,loadBlock](int row){if(row>=0&&row<int(targets_.size()))loadBlock(targets_[size_t(row)]);});
    connect(useCurrent,&QPushButton::clicked,this,[this](){MountStatus st;QString e;if(!c_->mountStatus(st,&e)||!st.coordinateValid){showError(e.isEmpty()?"Mount does not currently report a valid sky coordinate":e);return;}const auto j=convertEquatorialFrame(st.coordinate,EquatorialFrame::J2000);targetRa_->setValue(j.raDeg);targetDec_->setValue(j.decDeg);appendLog(QString("Scheduler target set from current mount pointing: RA=%1 DEC=%2 J2000").arg(j.raDeg,0,'f',6).arg(j.decDeg,0,'f',6));});

    auto*buttons=new QGridLayout;auto*addDso=new QPushButton("Add DSO");auto*addPlanet=new QPushButton("Add planetary SER");auto*addMosaic=new QPushButton("Add mosaic");auto*update=new QPushButton("Update selected");auto*del=new QPushButton("Delete selected");auto*clear=new QPushButton("Clear calendar");auto*up=new QPushButton("Move up");auto*down=new QPushButton("Move down");auto*save=new QPushButton("Save calendar on node");auto*startPlan=new QPushButton("Arm / start calendar");auto*stop=new QPushButton("Stop calendar");buttons->addWidget(addDso,0,0);buttons->addWidget(addPlanet,0,1);buttons->addWidget(addMosaic,0,2);buttons->addWidget(update,1,0);buttons->addWidget(del,1,1);buttons->addWidget(clear,1,2);buttons->addWidget(up,2,0);buttons->addWidget(down,2,1);buttons->addWidget(save,3,0,1,3);buttons->addWidget(startPlan,4,0,1,2);buttons->addWidget(stop,4,2);l->addLayout(buttons);
    connect(addDso,&QPushButton::clicked,this,[this,makeDso,refreshList](){targets_.push_back(makeDso());refreshList();targetList_->setCurrentRow(int(targets_.size())-1);});connect(addPlanet,&QPushButton::clicked,this,[this,makePlanet,refreshList](){targets_.push_back(makePlanet());refreshList();targetList_->setCurrentRow(int(targets_.size())-1);});connect(addMosaic,&QPushButton::clicked,this,[this,makeMosaic,refreshList](){targets_.push_back(makeMosaic());refreshList();targetList_->setCurrentRow(int(targets_.size())-1);});
    connect(update,&QPushButton::clicked,this,[this,makeDso,makePlanet,makeMosaic,refreshList](){const int row=targetList_->currentRow();if(row<0||row>=int(targets_.size())){showError("Select a scheduler block to update");return;}const auto old=targets_[size_t(row)];ObservationBlock b=old.mode==ObservationMode::DsoFits?makeDso():old.mode==ObservationMode::MosaicFits?makeMosaic():makePlanet();b.id=old.id;targets_[size_t(row)]=b;refreshList();targetList_->setCurrentRow(row);});
    connect(del,&QPushButton::clicked,this,[this,refreshList](){const int row=targetList_->currentRow();if(row<0||row>=int(targets_.size()))return;targets_.erase(targets_.begin()+row);refreshList();});connect(clear,&QPushButton::clicked,this,[this,refreshList](){targets_.clear();refreshList();});connect(up,&QPushButton::clicked,this,[this,refreshList](){const int row=targetList_->currentRow();if(row<=0||row>=int(targets_.size()))return;std::swap(targets_[size_t(row)],targets_[size_t(row-1)]);refreshList();targetList_->setCurrentRow(row-1);});connect(down,&QPushButton::clicked,this,[this,refreshList](){const int row=targetList_->currentRow();if(row<0||row+1>=int(targets_.size()))return;std::swap(targets_[size_t(row)],targets_[size_t(row+1)]);refreshList();targetList_->setCurrentRow(row+1);});
    auto saveCalendar=[this](){ObservationPlan p;p.name="GUI observing calendar";p.blocks=targets_;QString e;if(!c_->setObservationPlan(p,&e)){showError(e.isEmpty()?"Add at least one observation block":e);return false;}appendLog(QString("Observation calendar saved on node: %1 block(s)").arg(targets_.size()));return true;};connect(save,&QPushButton::clicked,this,[saveCalendar](){saveCalendar();});connect(startPlan,&QPushButton::clicked,this,[this,saveCalendar](){if(!saveCalendar())return;QString e;if(!c_->startSession(&e))showError(e);else appendLog("Observation calendar armed; each block will honor its own start time");});connect(stop,&QPushButton::clicked,this,[this](){c_->stopSession();});
    targets_=c_->observationPlan().blocks;refreshList();return w;
}
QWidget *MainWindow::buildOperationsTab(){auto*w=new QWidget;auto*l=new QVBoxLayout(w);operationsList_=new QListWidget;l->addWidget(operationsList_);auto*refresh=new QPushButton("Refresh operations");cancelOperationButton_=new QPushButton("Cancel selected operation");connect(refresh,&QPushButton::clicked,this,[this](){for(const auto&v:c_->operations(false))updateOperation(v.toObject());});connect(cancelOperationButton_,&QPushButton::clicked,this,[this](){auto*item=operationsList_?operationsList_->currentItem():nullptr;if(!item)return;QString e;const QString id=item->data(Qt::UserRole).toString();if(!c_->cancelOperation(id,&e))showError(e);});l->addWidget(refresh);l->addWidget(cancelOperationButton_);l->addStretch();return w;}
QWidget *MainWindow::buildServerTab(){auto*w=new QWidget;auto*l=new QVBoxLayout(w);
    if(c_->isRemote()){auto*info=new QLabel(QString("This GUI is a thin client. Observatory algorithms and hardware control execute on:\n%1\n\nThe node service owns its HTTP/WebSocket lifecycle. Stellarium bridge settings below are applied remotely to that node.").arg(c_->endpointDescription()));info->setWordWrap(true);l->addWidget(info);}
    else {serverEnabled_=new QCheckBox("Enable OAL HTTP server");serverPort_=ispin(1,65535,8080);wsEnabled_=new QCheckBox("Enable event WebSocket");wsPort_=ispin(1,65535,8090);auto*f=new QFormLayout;f->addRow(serverEnabled_);f->addRow("HTTP port",serverPort_);f->addRow(wsEnabled_);f->addRow("WebSocket port",wsPort_);l->addLayout(f);auto*apply=new QPushButton("Apply OAL server settings");connect(apply,&QPushButton::clicked,this,[this](){if(!serverEnabled_->isChecked()){c_->stopOalServer();appendLog("OAL server stopped");return;}QString e;if(!c_->startOalServer(serverPort_->value(),wsEnabled_->isChecked(),wsPort_->value(),&e))showError(e);});l->addWidget(apply);}
    auto*sg=new QGroupBox("Stellarium Telescope Control bridge");auto*sf=new QFormLayout(sg);stellariumEnabled_=new QCheckBox("Enable Stellarium TCP bridge");stellariumPort_=ispin(1,65535,10000);stellariumEnabled_->setChecked(c_->stellariumRunning());if(c_->stellariumPort())stellariumPort_->setValue(c_->stellariumPort());sf->addRow(stellariumEnabled_);sf->addRow("TCP port",stellariumPort_);auto*sa=new QPushButton("Apply Stellarium settings");sf->addRow(sa);connect(sa,&QPushButton::clicked,this,[this](){if(!stellariumEnabled_->isChecked()){c_->stopStellariumServer();appendLog("Stellarium bridge stopped");return;}QString e;if(!c_->startStellariumServer(quint16(stellariumPort_->value()),&e))showError(e);else appendLog(QString("Stellarium bridge listening on TCP %1").arg(stellariumPort_->value()));});l->addWidget(sg);
    auto*note=new QLabel("Stellarium's standard Telescope Control protocol provides mount position and GOTO. Sky Map can additionally export one selected OAL camera/planner footprint at a time through Stellarium's optional Remote Control HTTP plugin (default port 8090). Camera, focuser, autofocus, polar alignment and sessions remain controlled through OpenAstroLink.");note->setWordWrap(true);l->addWidget(note);l->addStretch();return w;}
QWidget *MainWindow::buildProfileTab(){auto*w=new QWidget;auto*l=new QVBoxLayout(w);auto p=c_->profile();
    auto*mainBox=new QGroupBox("Main imaging optical train");auto*f=new QFormLayout(mainBox);opticalDesign_=new QLineEdit(p.opticalDesign);aperture_=dspin(1,5000,p.apertureMm,2);obstruction_=dspin(0,5000,p.centralObstructionMm,2);focal_=dspin(1,100000,p.focalLengthMm,3);pixel_=dspin(0.1,100,p.pixelSizeUm,3);sensorW_=ispin(1,100000,p.sensorWidthPx);sensorH_=ispin(1,100000,p.sensorHeightPx);f->addRow("Optical design",opticalDesign_);f->addRow("Aperture / primary mirror mm",aperture_);f->addRow("Central obstruction mm",obstruction_);f->addRow("Effective focal length mm",focal_);f->addRow("Main camera pixel μm",pixel_);f->addRow("Main sensor width",sensorW_);f->addRow("Main sensor height",sensorH_);l->addWidget(mainBox);
    auto*guideBox=new QGroupBox("Guide optical train");auto*gf=new QFormLayout(guideBox);guideScopeName_=new QLineEdit(p.guideScopeName);guideAperture_=dspin(1,2000,p.guideApertureMm,2);guideFocal_=dspin(1,10000,p.guideFocalLengthMm,2);guidePixel_=dspin(0.1,100,p.guidePixelSizeUm,3);guideSensorW_=ispin(1,100000,p.guideSensorWidthPx);guideSensorH_=ispin(1,100000,p.guideSensorHeightPx);gf->addRow("Guide scope name",guideScopeName_);gf->addRow("Guide aperture mm",guideAperture_);gf->addRow("Guide focal length mm",guideFocal_);gf->addRow("Guide camera pixel μm",guidePixel_);gf->addRow("Guide sensor width",guideSensorW_);gf->addRow("Guide sensor height",guideSensorH_);l->addWidget(guideBox);
    auto*siteBox=new QGroupBox("Observatory location");auto*sf=new QFormLayout(siteBox);lat_=dspin(-90,90,p.observer.latitudeDeg,6);lon_=dspin(-180,180,p.observer.longitudeDeg,6);elevation_=dspin(-500,10000,p.observer.elevationM,1);sf->addRow("Latitude",lat_);sf->addRow("Longitude",lon_);sf->addRow("Elevation m",elevation_);l->addWidget(siteBox);
    auto*mountBox=new QGroupBox("Mount geometry / mechanical coordinates");auto*mf=new QFormLayout(mountBox);profileMountGeometry_=new QComboBox;profileMountGeometry_->addItem("German Equatorial (GEM)",int(MountGeometryType::GermanEquatorial));profileMountGeometry_->addItem("Fork Equatorial",int(MountGeometryType::ForkEquatorial));profileMountGeometry_->addItem("Alt-Azimuth",int(MountGeometryType::AltAzimuth));profileMountGeometry_->addItem("Alt-Azimuth + derotator",int(MountGeometryType::AltAzimuthDerotator));profileMountGeometry_->addItem("Equatorial platform",int(MountGeometryType::EquatorialPlatform));profileMountGeometry_->addItem("Custom two-axis",int(MountGeometryType::CustomTwoAxis));{const int i=profileMountGeometry_->findData(int(p.mount.type));if(i>=0)profileMountGeometry_->setCurrentIndex(i);}profileAxis1Sign_=new QComboBox;profileAxis1Sign_->addItem("+1 / normal",1);profileAxis1Sign_->addItem("-1 / reversed",-1);profileAxis1Sign_->setCurrentIndex(p.mount.axis1Sign>=0?0:1);profileAxis2Sign_=new QComboBox;profileAxis2Sign_->addItem("+1 / normal",1);profileAxis2Sign_->addItem("-1 / reversed",-1);profileAxis2Sign_->setCurrentIndex(p.mount.axis2Sign>=0?0:1);profilePierSide_=new QComboBox;profilePierSide_->addItems(QStringList{"east","west"});{const int i=profilePierSide_->findText(p.mount.preferredPierSide);if(i>=0)profilePierSide_->setCurrentIndex(i);}homeAxis1_=dspin(-360,360,p.mount.homeAxis1Deg,4);homeAxis2_=dspin(-360,360,p.mount.homeAxis2Deg,4);parkAxis1_=dspin(-360,360,p.mount.parkAxis1Deg,4);parkAxis2_=dspin(-360,360,p.mount.parkAxis2Deg,4);autoPierFlip_=new QCheckBox("Allow automatic pier flip (experimental)");autoPierFlip_->setChecked(p.mount.allowAutomaticPierFlip);maxGotoAxisDelta_=dspin(0.1,180.0,p.mount.maxGotoAxisDeltaDeg,1);mf->addRow("Geometry",profileMountGeometry_);mf->addRow("Axis 1 sign",profileAxis1Sign_);mf->addRow("Axis 2 sign",profileAxis2Sign_);mf->addRow("GEM pier branch after Sync",profilePierSide_);mf->addRow("Home axis 1 deg",homeAxis1_);mf->addRow("Home axis 2 deg",homeAxis2_);mf->addRow("Park axis 1 deg",parkAxis1_);mf->addRow("Park axis 2 deg",parkAxis2_);mf->addRow("Native max sky GOTO separation, deg",maxGotoAxisDelta_);mf->addRow(autoPierFlip_);l->addWidget(mountBox);
    auto*save=new QPushButton("Save profile");connect(save,&QPushButton::clicked,this,[this](){auto p=c_->profile();p.opticalDesign=opticalDesign_->text();p.apertureMm=aperture_->value();p.centralObstructionMm=obstruction_->value();p.focalLengthMm=focal_->value();p.pixelSizeUm=pixel_->value();p.sensorWidthPx=sensorW_->value();p.sensorHeightPx=sensorH_->value();p.guideScopeName=guideScopeName_->text();p.guideApertureMm=guideAperture_->value();p.guideFocalLengthMm=guideFocal_->value();p.guidePixelSizeUm=guidePixel_->value();p.guideSensorWidthPx=guideSensorW_->value();p.guideSensorHeightPx=guideSensorH_->value();p.observer={lat_->value(),lon_->value(),elevation_->value()};p.mount.type=MountGeometryType(profileMountGeometry_->currentData().toInt());p.mount.axis1Sign=profileAxis1Sign_->currentData().toInt();p.mount.axis2Sign=profileAxis2Sign_->currentData().toInt();p.mount.preferredPierSide=profilePierSide_->currentText();p.mount.homeAxis1Deg=homeAxis1_->value();p.mount.homeAxis2Deg=homeAxis2_->value();p.mount.parkAxis1Deg=parkAxis1_->value();p.mount.parkAxis2Deg=parkAxis2_->value();p.mount.allowAutomaticPierFlip=autoPierFlip_->isChecked();p.mount.maxGotoAxisDeltaDeg=maxGotoAxisDelta_?maxGotoAxisDelta_->value():15.0;c_->setProfile(p);appendLog(QString("Profile saved: main f/%1, %2 arcsec/px; guide f/%3, %4 arcsec/px").arg(p.focalRatio(),0,'f',2).arg(p.arcsecPerPixel(),0,'f',3).arg(p.guideFocalRatio(),0,'f',2).arg(p.guideArcsecPerPixel(),0,'f',3));});auto*systemLocation=new QPushButton("Use system location");connect(systemLocation,&QPushButton::clicked,c_,&ObservatoryController::requestSystemLocation);l->addWidget(save);l->addWidget(systemLocation);l->addStretch();return w;}
void MainWindow::refreshMountStatus(){
    if(!mountStatus_)return;
    MountStatus st;QString e;
    if(!c_->mountStatus(st,&e)){mountStatus_->setText("Mount status: unavailable"+(e.isEmpty()?QString():" — "+e));return;}
    const auto displayFrame=mountFrame_?EquatorialFrame(mountFrame_->currentData().toInt()):EquatorialFrame::J2000;
    const auto shown=st.coordinateValid?convertEquatorialFrame(st.coordinate,displayFrame):st.coordinate;
    QString text;
    if(st.coordinateValid)text=QString("RA %1°   DEC %2°   [%3]\n").arg(shown.raDeg,0,'f',6).arg(shown.decDeg,0,'f',6).arg(equatorialFrameName(displayFrame));
    else text="Sky coordinates: not synced yet\n";
    text+=QString("Geometry: %1   Tracking: %2   Slewing: %3   Parked: %4   Pier: %5")
        .arg(st.geometryType).arg(st.tracking?"ON":"OFF").arg(st.slewing?"YES":"NO").arg(st.parked?"YES":"NO").arg(st.pierSide);
    if(st.axes.valid)text+=QString("\nMechanical axes: Axis1=%1°   Axis2=%2°").arg(st.axes.axis1Deg,0,'f',6).arg(st.axes.axis2Deg,0,'f',6);
    if(!st.diagnostics.isEmpty()){const auto d=st.diagnostics;text+=QString("\nBackend diagnostics: alignmentMode=%1 trackingRate=%2 backendSite=(%3,%4,%5m) backendUTC=%6")
        .arg(d.value("alignmentMode").toInt(-1)).arg(d.value("trackingRate").toInt(-1)).arg(d.value("siteLatitude").toDouble(999.0),0,'f',6).arg(d.value("siteLongitude").toDouble(999.0),0,'f',6).arg(d.value("siteElevation").toDouble(-99999.0),0,'f',1).arg(d.value("utcDate").toString("n/a"));}
    mountStatus_->setText(text);
    if(mountTracking_){QSignalBlocker b(mountTracking_);mountTracking_->setChecked(st.tracking);}
    if(mountParked_){QSignalBlocker b(mountParked_);mountParked_->setChecked(st.parked);}
}
void MainWindow::updateMountStatusFromState(const QJsonObject&state){
    if(!mountStatus_)return;auto m=state.value("mount").toObject();if(m.isEmpty())return;
    const bool tracking=m.value("tracking").toBool();const bool parked=m.value("parked").toBool();
    const bool coordinateValid=!m.contains("coordinateValid")||m.value("coordinateValid").toBool();
    const auto sourceFrame=equatorialFrameFromString(m.value("coordinateFrame").toString("J2000"));
    const auto displayFrame=mountFrame_?EquatorialFrame(mountFrame_->currentData().toInt()):EquatorialFrame::J2000;
    const EquatorialCoord source{m.value("raDeg").toDouble(),m.value("decDeg").toDouble(),sourceFrame};
    const auto shown=coordinateValid?convertEquatorialFrame(source,displayFrame):source;
    QString text;
    if(coordinateValid)text=QString("RA %1°   DEC %2°   [%3]\n").arg(shown.raDeg,0,'f',6).arg(shown.decDeg,0,'f',6).arg(equatorialFrameName(displayFrame));
    else text="Sky coordinates: not synced yet\n";
    text+=QString("Geometry: %1   Tracking: %2   Slewing: %3   Parked: %4   Pier: %5")
        .arg(m.value("geometryType").toString("unknown")).arg(tracking?"ON":"OFF").arg(m.value("slewing").toBool()?"YES":"NO").arg(parked?"YES":"NO").arg(m.value("pierSide").toString("unknown"));
    const bool axesValid=m.value("axesValid").toBool(m.contains("axis1Deg")&&m.contains("axis2Deg"));
    if(axesValid)text+=QString("\nMechanical axes: Axis1=%1°   Axis2=%2°").arg(m.value("axis1Deg").toDouble(),0,'f',6).arg(m.value("axis2Deg").toDouble(),0,'f',6);
    const auto d=m.value("diagnostics").toObject();if(!d.isEmpty())text+=QString("\nBackend diagnostics: alignmentMode=%1 trackingRate=%2 backendSite=(%3,%4,%5m) backendUTC=%6")
        .arg(d.value("alignmentMode").toInt(-1)).arg(d.value("trackingRate").toInt(-1)).arg(d.value("siteLatitude").toDouble(999.0),0,'f',6).arg(d.value("siteLongitude").toDouble(999.0),0,'f',6).arg(d.value("siteElevation").toDouble(-99999.0),0,'f',1).arg(d.value("utcDate").toString("n/a"));
    mountStatus_->setText(text);
    if(mountTracking_){QSignalBlocker b(mountTracking_);mountTracking_->setChecked(tracking);}
    if(mountParked_){QSignalBlocker b(mountParked_);mountParked_->setChecked(parked);}
}
void MainWindow::refreshFocuserStatus(){
    if(!focuserStatus_)return;
    FocuserStatus st;QString e;
    if(!c_->focuserStatus(st,&e)){
        focuserStatus_->setText("Focuser status: unavailable"+(e.isEmpty()?QString():" — "+e));
        if(focusMotionPollTimer_)focusMotionPollTimer_->stop();
        return;
    }
    QString text=QString("Actual position: %1   Moving: %2").arg(st.position).arg(st.moving?"YES":"NO");
    if(st.temperatureC)text+=QString("   Temperature: %1 °C").arg(*st.temperatureC,0,'f',1);
    focuserStatus_->setText(text);
    if(focusPosition_&&!focusTargetDirty_){
        QSignalBlocker blocker(focusPosition_);
        focusPosition_->setValue(st.position);
        focusTargetInitialized_=true;
    }
    if(focusMotionPollTimer_){
        if(st.moving){if(!focusMotionPollTimer_->isActive())focusMotionPollTimer_->start();}
        else focusMotionPollTimer_->stop();
    }
}
void MainWindow::updateFocuserStatusFromState(const QJsonObject&state){if(!focuserStatus_)return;auto f=state.value("focuser").toObject();if(f.isEmpty()){focuserStatus_->setText("Focuser status: unavailable");return;}const int actual=f.value("position").toInt();QString t=QString("Actual position: %1   Moving: %2").arg(actual).arg(f.value("moving").toBool()?"YES":"NO");if(f.contains("temperatureC"))t+=QString("   Temperature: %1 °C").arg(f.value("temperatureC").toDouble(),0,'f',1);focuserStatus_->setText(t);if(focusPosition_&&!focusTargetDirty_){QSignalBlocker b(focusPosition_);focusPosition_->setValue(actual);focusTargetInitialized_=true;}}
void MainWindow::setCaptureBusy(bool busy){captureBusy_=busy;if(captureButton_)captureButton_->setText(busy?"Cancel exposure":"Capture");if(captureSolveButton_)captureSolveButton_->setEnabled(!busy);if(busy)statusBar()->showMessage("Exposure queued/running — camera locked by operation; GUI and mount remain responsive");else statusBar()->showMessage(QString("Core: %1 — %2").arg(c_->controlMode(),c_->endpointDescription()));}
void MainWindow::setAdaptiveSolveBusy(bool busy){adaptiveSolveBusy_=busy;if(adaptiveSolveButton_)adaptiveSolveButton_->setText(busy?"Cancel adaptive solve":"Adaptive urban capture + solve");if(captureButton_)captureButton_->setEnabled(!busy);if(captureSolveButton_)captureSolveButton_->setEnabled(!busy);if(solveButton_)solveButton_->setEnabled(!busy);if(busy)statusBar()->showMessage("Adaptive plate solve running — camera + solver locked; short frames are registered/stacked as needed");else statusBar()->showMessage(QString("Core: %1 — %2").arg(c_->controlMode(),c_->endpointDescription()));}
void MainWindow::setLiveViewBusy(bool busy){liveViewBusy_=busy;if(liveViewButton_)liveViewButton_->setText(busy?"Stop Live View":"Start Live View");if(dualLiveButton_)dualLiveButton_->setText((busy||guideLiveBusy_)?"Stop Main + Guide Live":"Start Main + Guide Live");if(sceneAutofocusButton_)sceneAutofocusButton_->setEnabled(!busy&&!autofocusBusy_);if(captureButton_)captureButton_->setEnabled(!busy);if(captureSolveButton_)captureSolveButton_->setEnabled(!busy);if(adaptiveSolveButton_)adaptiveSolveButton_->setEnabled(!busy);if(liveRecordSer_)liveRecordSer_->setEnabled(!busy);if(liveSerPath_)liveSerPath_->setEnabled(!busy);if(busy){livePresentWindowStartMs_=QDateTime::currentMSecsSinceEpoch();livePresentWindowFrames_=0;liveDisplayFps_=0.0;statusBar()->showMessage("Main Live View running — acquisition/SER are decoupled from latest-frame GUI preview; mount/focuser controls remain available");}else statusBar()->showMessage(QString("Core: %1 — %2").arg(c_->controlMode(),c_->endpointDescription()));}
void MainWindow::setAutofocusBusy(bool busy){autofocusBusy_=busy;if(autofocusButton_)autofocusButton_->setText(busy?"Cancel autofocus":"Run autofocus");if(sceneAutofocusButton_)sceneAutofocusButton_->setEnabled(!busy&&!liveViewBusy_);if(focusMoveButton_)focusMoveButton_->setEnabled(!busy);if(busy)statusBar()->showMessage("Autofocus running — camera and focuser locked; mount controls remain available");else statusBar()->showMessage(QString("Core: %1 — %2").arg(c_->controlMode(),c_->endpointDescription()));}
void MainWindow::updateDeviceStatusFromState(const QJsonObject&state){
    // Native devices can appear after the GUI connected (USB hot-plug, serial
    // reset recovery, delayed vendor-SDK enumeration). Keep the comboboxes in
    // lock-step with the node catalogue carried by each state event instead of
    // freezing the list that happened to exist at GUI startup.
    refreshBackendComboIfChanged(cameraBackend_,c_->cameraBackends());
    refreshBackendComboIfChanged(guideCameraBackend_,c_->cameraBackends());
    refreshBackendComboIfChanged(mountBackend_,c_->mountBackends());
    refreshBackendComboIfChanged(focuserBackend_,c_->focuserBackends());
    struct Ui{QString type;QString role;QComboBox*backend;QLineEdit*endpoint;QLabel*status;};
    const Ui ui[]={{"camera","main",cameraBackend_,cameraEndpoint_,cameraDeviceStatus_},{"camera","guide",guideCameraBackend_,guideCameraEndpoint_,guideCameraDeviceStatus_},{"mount","main",mountBackend_,mountEndpoint_,mountDeviceStatus_},{"focuser","main",focuserBackend_,focuserEndpoint_,focuserDeviceStatus_}};
    const auto devices=state.value("devices").toArray();
    for(const auto &x:ui){if(!x.status)continue;QJsonObject found;for(const auto&v:devices){auto o=v.toObject();const QString role=o.value("role").toString("main");if(o.value("type").toString()==x.type&&role==x.role&&o.value("connected").toBool()){found=o;break;}}if(found.isEmpty()){x.status->setText("Disconnected");x.status->setStyleSheet(QString("color:%1").arg(themeColor(QColor(170,0,0)).name()));continue;}const QString backend=found.value("backend").toString();const QString endpoint=found.value("endpoint").toString();const QString name=found.value("name").toString();const bool preservePendingSelection=x.backend&&x.backend->property("oasUserSelectionDirty").toBool();if(preservePendingSelection&&x.backend->currentText()!=backend){x.status->setText(QString("Still connected — %1 (%2). Selected %3 is not applied.").arg(name,backend,x.backend->currentText()));x.status->setStyleSheet(QString("color:%1").arg(themeColor(QColor(170,100,0)).name()));}else{x.status->setText(QString("Connected — %1 (%2)").arg(name,backend));x.status->setStyleSheet(QString("color:%1").arg(themeColor(QColor(0,136,0)).name()));}if(!preservePendingSelection){if(x.backend){int i=x.backend->findText(backend);if(i>=0)x.backend->setCurrentIndex(i);}if(x.endpoint&&!endpoint.isNull())x.endpoint->setText(endpoint);}}
}
void MainWindow::updateOperation(const QJsonObject&o){if(o.isEmpty())return;const QString id=o.value("id").toString();if(id.isEmpty())return;const QString state=o.value("state").toString();const QString kind=o.value("kind").toString();const int pct=int(o.value("progress").toDouble()*100.0);QStringList locks;for(const auto&v:o.value("resourceLocks").toArray())locks<<v.toString();const QString text=QString("%1  %2  %3  %4%  [%5]").arg(kind,id,state).arg(pct).arg(locks.join(","));if(operationsList_){QListWidgetItem*item=nullptr;for(int i=0;i<operationsList_->count();++i)if(operationsList_->item(i)->data(Qt::UserRole).toString()==id){item=operationsList_->item(i);break;}if(!item){item=new QListWidgetItem(operationsList_);item->setData(Qt::UserRole,id);}item->setText(text);}
    if(kind=="camera.live-view"&&(state=="queued"||state=="running")&&liveViewOperationId_.isEmpty()){liveViewOperationId_=id;setLiveViewBusy(true);}
    if(id==liveViewOperationId_&&(state=="succeeded"||state=="failed"||state=="cancelled")){
        const auto result=o.value("result").toObject();const QString serPath=result.value("serPath").toString();const qint64 frames=result.value("recordFrames").toVariant().toLongLong();
        if(state=="failed")appendLog("Live View failed: "+o.value("problem").toObject().value("message").toString());else appendLog("Live View stopped");
        if(!serPath.isEmpty()){lastSerPath_=serPath;if(liveSerStatus_)liveSerStatus_->setText(QString("SER saved: %1 frames — %2").arg(frames).arg(serPath));if(openSerFolderButton_){QFileInfo fi(serPath);openSerFolderButton_->setEnabled(QDir(fi.absolutePath()).exists());}appendLog(QString("SER file ready: %1 frames → %2").arg(frames).arg(serPath));}
        else if(liveSerStatus_)liveSerStatus_->setText("SER recording: OFF");
        setLiveViewBusy(false);liveViewOperationId_.clear();
    }
    if(kind=="camera.guide.live-view"&&(state=="queued"||state=="running")&&guideLiveOperationId_.isEmpty()){guideLiveOperationId_=id;guideLiveBusy_=true;if(guideLiveViewButton_)guideLiveViewButton_->setText("Stop Guide Live");if(dualLiveButton_)dualLiveButton_->setText("Stop Main + Guide Live");}
    if(id==guideLiveOperationId_&&(state=="succeeded"||state=="failed"||state=="cancelled")){if(state=="failed")appendLog("Guide Live failed: "+o.value("problem").toObject().value("message").toString());else appendLog("Guide Live stopped");guideLiveBusy_=false;guideLiveOperationId_.clear();if(guideLiveViewButton_)guideLiveViewButton_->setText("Start Guide Live");if(dualLiveButton_)dualLiveButton_->setText(liveViewBusy_?"Stop Main + Guide Live":"Start Main + Guide Live");}
    if(kind=="camera.exposure"&&(state=="queued"||state=="running")&&captureOperationId_.isEmpty()){captureOperationId_=id;setCaptureBusy(true);}
    if(id==captureOperationId_&&(state=="succeeded"||state=="failed"||state=="cancelled")){const bool solveAfter=captureSolveRequested_;if(state=="failed")appendLog("Exposure failed: "+o.value("problem").toObject().value("message").toString());else if(state=="cancelled")appendLog("Exposure cancelled");else{const QString science=o.value("result").toObject().value("scienceFilePath").toString();if(!science.isEmpty())appendLog("Science/original file: "+science);}setCaptureBusy(false);captureOperationId_.clear();captureSolveRequested_=false;if(state=="succeeded"&&solveAfter){const QString frameId=o.value("result").toObject().value("frameId").toString();if(!frameId.isEmpty()&&c_->lastFrame().id==frameId)QTimer::singleShot(0,this,[this](){SolveHint h;h.raDeg=hintRa_->value();h.decDeg=hintDec_->value();h.searchRadiusDeg=hintRadius_->value();c_->solveLast(h);});else pendingSolveFrameId_=frameId;}}
    if(kind=="solver.adaptive"&&(state=="queued"||state=="running")&&adaptiveSolveOperationId_.isEmpty()){adaptiveSolveOperationId_=id;setAdaptiveSolveBusy(true);}
    if(id==adaptiveSolveOperationId_&&(state=="succeeded"||state=="failed"||state=="cancelled")){if(state=="failed")appendLog("Adaptive solve failed: "+o.value("problem").toObject().value("message").toString());else if(state=="cancelled")appendLog("Adaptive solve cancelled");else{auto r=o.value("result").toObject();appendLog(QString("Adaptive solve OK: attempt data retained, effective exposure %1 s, registered frames %2").arg(r.value("effectiveExposureSec").toDouble()).arg(r.value("registeredFrames").toInt()));}setAdaptiveSolveBusy(false);adaptiveSolveOperationId_.clear();}
    if(kind=="autofocus.run"&&(state=="queued"||state=="running")&&autofocusOperationId_.isEmpty()){autofocusOperationId_=id;setAutofocusBusy(true);}
    if(id==autofocusOperationId_&&(state=="succeeded"||state=="failed"||state=="cancelled")){setAutofocusBusy(false);autofocusOperationId_.clear();}
}
QColor MainWindow::themeColor(const QColor &dayColor) const { return isStrictNight(uiTheme_)?strictNightMappedColor(dayColor):dayColor; }
QImage MainWindow::displayPreviewImage(const QImage &image,bool debayered) const {
    if(image.isNull())return image;
    if(liveRedMonoPreview_&&liveRedMonoPreview_->isChecked()&&!debayered&&monochromeLike(image))return blackToRedPreview(image);
    return image.convertToFormat(QImage::Format_RGB888);
}
void MainWindow::refreshThemeDependentViews(){
    const bool night=uiTheme_!=UiTheme::Normal;
    const QString previewStyle=night?QStringLiteral("background:#020000;color:#9e2e2e;border:1px solid #3c0b0b"):QStringLiteral("background:#111;color:#bbb;border:1px solid #444");
    for(auto*l:{rawImage_,astroImage_,dualMainImage_,dualGuideImage_})if(l)l->setStyleSheet(previewStyle);
    if(starMapView_)starMapView_->setStyleSheet(night?QStringLiteral("background:#020000;border:1px solid #3c0b0b"):QStringLiteral("background:#050510"));
    if(histogramView_)histogramView_->setStyleSheet(night?QStringLiteral("background:#020000;color:#9e2e2e;border:1px solid #3c0b0b"):QStringLiteral("background:#101010;color:#bbb;border:1px solid #444"));
    for(auto*l:findChildren<QLabel*>(QStringLiteral("oasWarningLabel")))l->setStyleSheet(QString("color:%1;font-weight:bold").arg(themeColor(QColor(170,68,0)).name()));
    for(auto*l:findChildren<QLabel*>(QStringLiteral("oasMutedLabel")))l->setStyleSheet(QString("color:%1").arg(themeColor(QColor(119,119,119)).name()));
    if(skyMap_)skyMap_->setNightVisionMode(night,isStrictNight(uiTheme_));
    if(!lastImage_.isNull())renderCameraFrame(lastImage_);
    if(histogramEnabled_&&histogramEnabled_->isChecked()&&!lastImage_.isNull())updateHistogram(lastImage_,false);
    if(c_){updateAstrometryOverlay();updateStarMap();}
}
void MainWindow::applyTheme(UiTheme theme,bool persist){
    uiTheme_=theme;if(qApp)oas::applyUiTheme(*qApp,theme);if(persist)saveUiTheme(theme);refreshThemeDependentViews();statusBar()->showMessage(QString("%1 — Core: %2 — %3").arg(uiThemeName(theme),c_->controlMode(),c_->endpointDescription()),5000);
}
void MainWindow::appendLog(const QString&s){log_->append(QTime::currentTime().toString("HH:mm:ss ")+s);}void MainWindow::showError(const QString&s){appendLog("ERROR: "+s);QMessageBox::warning(this,"OpenAstroSuite",s);}void MainWindow::updateAstrometryOverlay(){if(lastImage_.isNull())return;QImage o=lastImage_.copy();QPainter p(&o);p.setPen(QPen(themeColor(QColor(Qt::green)),2));for(const auto&s:c_->lastSolve().imageStars)p.drawEllipse(QPointF(s.positionPx.x,s.positionPx.y),6,6);p.setPen(themeColor(QColor(Qt::yellow)));p.drawText(12,24,QString("RA %1  DEC %2  PA %3  matches %4").arg(c_->lastSolve().raDeg,0,'f',5).arg(c_->lastSolve().decDeg,0,'f',5).arg(c_->lastSolve().rotationDeg,0,'f',2).arg(c_->lastSolve().matchedStars));astroImage_->setPixmap(QPixmap::fromImage(o).scaled(astroImage_->size(),Qt::KeepAspectRatio,Qt::SmoothTransformation));}void MainWindow::updateStarMap(){starScene_->clear();starScene_->setSceneRect(0,0,600,200);starScene_->addRect(starScene_->sceneRect(),QPen(themeColor(QColor(Qt::darkBlue))),QBrush(uiTheme_==UiTheme::Normal?QColor(3,3,16):QColor(3,0,0)));if(c_->lastFrame().image.empty())return;double sx=600.0/c_->lastFrame().image.cols,sy=200.0/c_->lastFrame().image.rows;for(const auto&s:c_->lastSolve().imageStars){double r=std::clamp(2.0+std::log1p(s.flux),2.0,8.0);starScene_->addEllipse(s.positionPx.x*sx-r,s.positionPx.y*sy-r,2*r,2*r,QPen(themeColor(QColor(Qt::white))),QBrush(themeColor(QColor(Qt::white))));}auto*t=starScene_->addText(QString("Solved center RA %1° DEC %2°").arg(c_->lastSolve().raDeg,0,'f',4).arg(c_->lastSolve().decDeg,0,'f',4));t->setDefaultTextColor(themeColor(QColor(Qt::cyan)));t->setPos(8,8);}
} // namespace oas
