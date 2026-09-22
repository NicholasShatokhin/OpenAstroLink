#include "backends/opencv_camera.h"
#include <QDateTime>
#include <QElapsedTimer>
#include <QThread>
#include <QStringList>
#include <algorithm>
#include <opencv2/imgproc.hpp>

namespace oas {
bool OpenCvCamera::connectDevice(QString *error) {
    disconnectDevice();
    state_=ConnectionState::Connecting;
    backendLabel_.clear();

    struct Candidate { int api; const char *label; };
#ifdef Q_OS_WIN
    // CAP_ANY commonly resolves to MSMF on Windows. Some integrated UVC
    // cameras report open() success through MSMF but never deliver a usable
    // frame, while the same device works through DirectShow (and vice versa).
    // Validate a real frame before declaring the OAL device connected.
    const Candidate candidates[]={{cv::CAP_MSMF,"MSMF"},{cv::CAP_DSHOW,"DirectShow"},{cv::CAP_ANY,"auto"}};
#else
    const Candidate candidates[]={{cv::CAP_ANY,"auto"}};
#endif
    QStringList failures;
    for(const auto &candidate:candidates){
        if(!capture_.open(index_,candidate.api)){
            failures<<QString("%1: open failed").arg(candidate.label);
            continue;
        }
        cv::Mat probe;
        bool readable=false;
        // Integrated Windows cameras, especially through MSMF, can open
        // successfully before their asynchronous pipeline has delivered the
        // first frame. Use a bounded wall-clock warm-up instead of a handful
        // of back-to-back reads, which produced false connection failures on
        // otherwise valid UVC devices.
        QElapsedTimer warmup;warmup.start();
        while(!readable&&warmup.elapsed()<1800){
            readable=capture_.read(probe)&&!probe.empty();
            if(!readable)QThread::msleep(40);
        }
        if(readable){
            QString actual;
            try{actual=QString::fromStdString(capture_.getBackendName());}catch(...){ }
            backendLabel_=actual.isEmpty()?QString::fromLatin1(candidate.label):actual;
            state_=ConnectionState::Connected;
            if(error)error->clear();
            return true;
        }
        failures<<QString("%1: opened but produced no frame after %2 ms").arg(candidate.label).arg(warmup.elapsed());
        capture_.release();
    }
    state_=ConnectionState::Error;
    if(error)*error=QString("Cannot open/read OpenCV camera index %1 (%2)").arg(index_).arg(failures.join("; "));
    return false;
}
void OpenCvCamera::disconnectDevice(){capture_.release();backendLabel_.clear();state_=ConnectionState::Disconnected;}
bool OpenCvCamera::capture(const ExposureRequest &r, CameraFrame &f, QString *error){
    if(state_!=ConnectionState::Connected){if(error)*error="Camera disconnected";return false;}
    capture_.set(cv::CAP_PROP_EXPOSURE,r.exposureSec);
    capture_.set(cv::CAP_PROP_GAIN,r.gain);
    cv::Mat img; if(!capture_.read(img)||img.empty()){if(error)*error="OpenCV read failed";return false;}
    const int binX = std::max(1, r.binX);
    const int binY = std::max(1, r.binY);
    if (binX > 1 || binY > 1) {
        const int outW = std::max(1, img.cols / binX);
        const int outH = std::max(1, img.rows / binY);
        cv::Mat binned;
        cv::resize(img, binned, cv::Size(outW, outH), 0.0, 0.0, cv::INTER_AREA);
        img = std::move(binned);
    }
    f.id=QString("uvc-%1").arg(QDateTime::currentDateTimeUtc().toString("yyyyMMddTHHmmsszzz"));f.image=img;f.capturedUtc=QDateTime::currentDateTimeUtc();f.exposureSec=r.exposureSec;f.gain=r.gain;f.binX=binX;f.binY=binY;f.source=id();return true;
}
QSize OpenCvCamera::sensorSize() const{return {static_cast<int>(capture_.get(cv::CAP_PROP_FRAME_WIDTH)),static_cast<int>(capture_.get(cv::CAP_PROP_FRAME_HEIGHT))};}
}
