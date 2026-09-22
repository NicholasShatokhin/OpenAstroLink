#include "backends/synscan_network_mount.h"
#include "core/equatorial_frames.h"
#include "../../drivers/skywatcher/motor_controller_protocol.h"
#include <QDateTime>
#include <QElapsedTimer>
#include <QHostInfo>
#include <QNetworkDatagram>
#include <QThread>
#include <QUrl>
#include <algorithm>
#include <cmath>

namespace oas {
namespace {
constexpr double kSiderealDegPerHour=360.0/(86164.0905/3600.0);
QByteArray ba(const std::string&s){return QByteArray(s.data(),int(s.size()));}
QString replyText(const QByteArray&r){return QString::fromLatin1(r).trimmed();}
double wrap360(double x){x=std::fmod(x,360.0);return x<0?x+360.0:x;}
double wrap180(double x){x=wrap360(x);return x>180.0?x-360.0:x;}
}

SynScanNetworkMount::SynScanNetworkMount(QString e,MountGeometryConfig geometry,ObserverLocation observer)
    :endpoint_(std::move(e)),geometry_(std::move(geometry),observer){
    if(endpoint_.trimmed().isEmpty())endpoint_="auto";
}

bool SynScanNetworkMount::resolveEndpoint(QHostAddress&host,quint16&port,QString*error){
    const QString text=endpoint_.trimmed();
    if(text.isEmpty()||text.compare("auto",Qt::CaseInsensitive)==0){
        // The mount/Wi-Fi adapter itself listens on UDP/11880. Broadcast a
        // harmless firmware-version inquiry and accept only a syntactically
        // valid Motor Controller response.
        QUdpSocket probe;if(!probe.bind(QHostAddress::AnyIPv4,0,QUdpSocket::ShareAddress)){if(error)*error="Could not bind direct SynScan Wi-Fi discovery socket: "+probe.errorString();return false;}
        const QByteArray q=ba(oal::skywatcher_mc::getVersion(1));probe.writeDatagram(q,QHostAddress::Broadcast,11880);
        // A few EQDrive/SynScan adapters filter broadcast replies; send the
        // same read-only query to the two common AP gateway addresses too.
        probe.writeDatagram(q,QHostAddress("192.168.4.1"),11880);probe.writeDatagram(q,QHostAddress("192.168.0.1"),11880);
        QElapsedTimer timer;timer.start();while(timer.elapsed()<2200){if(!probe.waitForReadyRead(180))continue;while(probe.hasPendingDatagrams()){const auto dg=probe.receiveDatagram();const std::string r=dg.data().toStdString();if(oal::skywatcher_mc::isNormalResponse(r)&&oal::skywatcher_mc::responsePayload(r).size()>=4){host=dg.senderAddress();port=11880;return true;}}}
        if(error)*error="No direct SynScan/EQDrive Wi-Fi Motor Controller found on UDP 11880. Connect this computer to the mount/EQDrive Wi-Fi network or enter the adapter IP explicitly (for example 192.168.4.1).";return false;
    }
    QUrl u=text.contains("://")?QUrl(text):QUrl("udp://"+text);if(!u.isValid()||u.host().isEmpty()){if(error)*error="Direct SynScan Wi-Fi endpoint must be auto or the mount/EQDrive Wi-Fi adapter IP[:11880]";return false;}port=quint16(u.port(11880));host=QHostAddress(u.host());if(host.isNull()){const auto info=QHostInfo::fromName(u.host());for(const auto&a:info.addresses())if(a.protocol()==QAbstractSocket::IPv4Protocol){host=a;break;}}if(host.isNull()){if(error)*error="Could not resolve mount/EQDrive Wi-Fi adapter host: "+u.host();return false;}return true;
}

void SynScanNetworkMount::quietDrain(int quietMs){
    if(socket_.state()!=QAbstractSocket::BoundState)return;
    QElapsedTimer t;t.start();
    while(socket_.hasPendingDatagrams())socket_.receiveDatagram();
    while(t.elapsed()<quietMs){
        const int remain=quietMs-int(t.elapsed());
        if(!socket_.waitForReadyRead(std::min(20,std::max(1,remain))))continue;
        while(socket_.hasPendingDatagrams())socket_.receiveDatagram();
    }
}

bool SynScanNetworkMount::exchange(const QByteArray&command,QByteArray&reply,int timeoutMs,QString*error){
    std::lock_guard<std::recursive_mutex> guard(ioMutex_);
    if(state_!=ConnectionState::Connected||socket_.state()!=QAbstractSocket::BoundState){if(error)*error="Direct SynScan Wi-Fi mount is not connected";return false;}
    // Motor Controller replies have no transaction IDs. After a timeout, wait
    // for a short quiet interval and discard late datagrams before issuing the
    // next request, otherwise an old generic '=' ACK can be consumed by the
    // following status/motion transaction.
    if(transportDesynced_){quietDrain(110);transportDesynced_=false;}
    while(socket_.state()==QAbstractSocket::BoundState&&socket_.hasPendingDatagrams())socket_.receiveDatagram();
    if(socket_.writeDatagram(command,host_,port_)!=command.size()){transportDesynced_=true;if(error)*error="Direct SynScan Wi-Fi UDP send failed: "+socket_.errorString();return false;}
    QElapsedTimer timer;timer.start();reply.clear();while(timer.elapsed()<timeoutMs){if(!socket_.waitForReadyRead(std::min(80,std::max(1,timeoutMs-int(timer.elapsed())))))continue;while(socket_.state()==QAbstractSocket::BoundState&&socket_.hasPendingDatagrams()){const auto dg=socket_.receiveDatagram();if(dg.senderAddress()!=host_||dg.senderPort()!=port_)continue;reply=dg.data();if(reply.contains('\r')||reply.startsWith('=')||reply.startsWith('!'))break;}if(!reply.isEmpty())break;}
    if(reply.isEmpty()){transportDesynced_=true;if(error)*error=QString("Direct SynScan Wi-Fi UDP timeout to %1:%2 for %3").arg(host_.toString()).arg(port_).arg(QString::fromLatin1(command.toHex(' ')));return false;}
    const std::string r=reply.toStdString();if(oal::skywatcher_mc::isErrorResponse(r)){if(error)*error=QString("Motor Controller rejected command %1: %2").arg(QString::fromLatin1(command).trimmed(),replyText(reply));return false;}if(!oal::skywatcher_mc::isNormalResponse(r)){transportDesynced_=true;if(error)*error="Invalid Motor Controller reply: "+replyText(reply);return false;}transportDesynced_=false;return true;
}

bool SynScanNetworkMount::axisQuery(char opcode,int axis,QByteArray&payload,QString*error,int timeoutMs){
    QByteArray r;QString last;
    // A late generic command ACK has an empty payload. Query replies must have
    // a payload, so retry once after marking the stream desynchronised rather
    // than letting a stale ACK poison position/status parsing.
    for(int attempt=0;attempt<2;++attempt){
        QString e;if(!exchange(ba(oal::skywatcher_mc::command(opcode,axis)),r,timeoutMs,&e)){last=e;continue;}
        payload=QByteArray::fromStdString(oal::skywatcher_mc::responsePayload(r.toStdString()));
        if(!payload.isEmpty()){if(error)error->clear();return true;}
        transportDesynced_=true;last=QString("Empty/stale Motor Controller reply for axis %1 query %2").arg(axis).arg(QChar(opcode));
    }
    if(error)*error=last;return false;
}
bool SynScanNetworkMount::axisCommand(char opcode,int axis,const QByteArray&payload,QString*error,int timeoutMs){QByteArray r;return exchange(ba(oal::skywatcher_mc::command(opcode,axis,payload.toStdString())),r,timeoutMs,error);}

bool SynScanNetworkMount::sendEmergencyStopAxisBurst(int axis,int rounds,QString*error){
    if(host_.isNull()||port_==0){if(error)*error="Direct SynScan Wi-Fi emergency STOP has no resolved mount endpoint";return false;}
    QUdpSocket emergency;
    if(!emergency.bind(QHostAddress::AnyIPv4,0,QUdpSocket::ShareAddress)){if(error)*error="Could not bind out-of-band emergency STOP socket: "+emergency.errorString();return false;}
    const QByteArray stop=ba(oal::skywatcher_mc::instantStop(axis));
    bool sent=false;rounds=std::clamp(rounds,1,12);
    for(int i=0;i<rounds;++i){if(emergency.writeDatagram(stop,host_,port_)==stop.size())sent=true;QThread::msleep(12);}
    if(!sent&&error)*error=QString("Could not transmit out-of-band emergency STOP for axis %1").arg(axis);else if(error)error->clear();
    return sent;
}

bool SynScanNetworkMount::sendEmergencyStopBurst(int rounds,QString*error){
    if(host_.isNull()||port_==0){if(error)*error="Direct SynScan Wi-Fi emergency STOP has no resolved mount endpoint";return false;}
    QUdpSocket emergency;
    if(!emergency.bind(QHostAddress::AnyIPv4,0,QUdpSocket::ShareAddress)){if(error)*error="Could not bind out-of-band emergency STOP socket: "+emergency.errorString();return false;}
    const QByteArray stop1=ba(oal::skywatcher_mc::instantStop(1));
    const QByteArray stop2=ba(oal::skywatcher_mc::instantStop(2));
    bool sent1=false,sent2=false;rounds=std::clamp(rounds,1,12);
    // Critical invariant: every round sends BOTH axes before any ACK/status wait.
    for(int i=0;i<rounds;++i){if(emergency.writeDatagram(stop1,host_,port_)==stop1.size())sent1=true;if(emergency.writeDatagram(stop2,host_,port_)==stop2.size())sent2=true;QThread::msleep(12);}
    if((!sent1||!sent2)&&error)*error=QString("Emergency STOP burst transmit failure: axis1=%1 axis2=%2").arg(sent1).arg(sent2);else if(error)error->clear();
    return sent1&&sent2;
}

bool SynScanNetworkMount::connectDevice(QString*error){
    std::lock_guard<std::recursive_mutex> guard(ioMutex_);
    state_=ConnectionState::Connecting;if(!resolveEndpoint(host_,port_,error)){state_=ConnectionState::Error;return false;}if(!socket_.bind(QHostAddress::AnyIPv4,0,QUdpSocket::ShareAddress)){if(error)*error="Could not bind direct SynScan Wi-Fi UDP client: "+socket_.errorString();state_=ConnectionState::Error;return false;}state_=ConnectionState::Connected;
    QByteArray v1,v2,a1,a2,b;if(!axisQuery('e',1,v1,error)||!axisQuery('e',2,v2,error)||!axisQuery('a',1,a1,error)||!axisQuery('a',2,a2,error)){disconnectDevice();state_=ConnectionState::Error;return false;}
    auto c1=oal::skywatcher_mc::decodeU24(a1.toStdString()),c2=oal::skywatcher_mc::decodeU24(a2.toStdString());if(!c1||!c2||*c1==0||*c2==0){if(error)*error="Direct Wi-Fi mount returned invalid counts-per-revolution";disconnectDevice();state_=ConnectionState::Error;return false;}countsPerRev1_=*c1;countsPerRev2_=*c2;if(axisQuery('b',1,b,nullptr)){auto t=oal::skywatcher_mc::decodeU24(b.toStdString());if(t)timerFreq_=*t;}firmware1_=QString::fromLatin1(v1);firmware2_=QString::fromLatin1(v2);
    // UDP/11880 is a transport for the same Sky-Watcher Motor Controller
    // command set used by native EQDrive serial.  Do not reinterpret axis
    // polarity here: the same controller counts must represent the same physical
    // mechanical angles on both transports.
    // Initialization changes controller state, so do it only after an explicit
    // user connect, never during discovery.
    for(int axis=1;axis<=2;++axis){QByteArray fs;if(axisQuery('f',axis,fs,nullptr)){auto st=oal::skywatcher_mc::parseStatus((QByteArray("=")+fs+"\r").toStdString());if(st.valid&&!st.initialized)axisCommand('F',axis,{},nullptr);}}
    // Direct UDP/11880 is the same Motor Controller protocol as native EQDrive.
    // Capture the user's actual startup polar-Home pose instead of guessing a
    // firmware-specific DEC offset. This pose becomes mechanical 0°,0°.
    qint32 h1=0,h2=0;bool rr=false,gg=false,ii=false;
    if(!readAxis(1,h1,rr,gg,ii,error)||!readAxis(2,h2,rr,gg,ii,error)){disconnectDevice();state_=ConnectionState::Error;return false;}
    sessionHomeCounts1_=h1;sessionHomeCounts2_=h2;sessionHomeValid_=true;
    parked_=false;alignmentSource_.clear();homeAlignmentNote_.clear();
    tryAutoHomeSync(nullptr);
    return true;
}
void SynScanNetworkMount::disconnectDevice(){std::lock_guard<std::recursive_mutex> guard(ioMutex_);state_=ConnectionState::Disconnected;socket_.close();parked_=false;trackingRequested_=false;sessionHomeValid_=false;manualDirection1_=manualDirection2_=0;manualRate1_=manualRate2_=0;transportDesynced_=false;}

bool SynScanNetworkMount::readAxis(int axis,qint32&position,bool&running,bool&gotoMode,bool&initialized,QString*error,int timeoutMs){QByteArray p,s;if(!axisQuery('j',axis,p,error,timeoutMs)||!axisQuery('f',axis,s,error,timeoutMs))return false;auto pos=oal::skywatcher_mc::decodePosition((QByteArray("=")+p+"\r").toStdString());auto st=oal::skywatcher_mc::parseStatus((QByteArray("=")+s+"\r").toStdString());if(!pos||!st.valid){if(error)*error="Could not parse direct Motor Controller axis state";return false;}position=*pos;running=st.running;gotoMode=st.gotoMode;initialized=st.initialized;return true;}
double SynScanNetworkMount::axisDeltaDeg(int axis,qint32 from,qint32 to)const{const double cpr=axis==1?countsPerRev1_:countsPerRev2_;if(cpr<=0)return 0;return double(qint64(to)-qint64(from))*360.0/cpr;}
MechanicalAxes SynScanNetworkMount::axesFromEncoder(qint32 p1,qint32 p2)const{
    if(countsPerRev1_==0||countsPerRev2_==0||!sessionHomeValid_)return {};
    // One public mechanical coordinate system only: the controller counts
    // captured at direct-MC connect are the user's physical polar Home/Park and
    // therefore map to Axis1=0°, Axis2=0°. No guessed quarter-turn offset.
    const double a1=(double(qint64(p1)-qint64(sessionHomeCounts1_))*360.0)/double(countsPerRev1_);
    const double a2=(double(qint64(p2)-qint64(sessionHomeCounts2_))*360.0)/double(countsPerRev2_);
    return {wrap180(a1),wrap180(a2),true};
}

void SynScanNetworkMount::configureGeometry(const MountGeometryConfig &c,const ObserverLocation &o){std::lock_guard<std::recursive_mutex> guard(ioMutex_);geometry_.configure(c,o);parked_=false;if(!geometry_.synced()&&state_==ConnectionState::Connected)tryAutoHomeSync(nullptr);}

bool SynScanNetworkMount::tryAutoHomeSync(QString *error){
    std::lock_guard<std::recursive_mutex> guard(ioMutex_);
    if(!geometry_.config().autoHomeSync)return false;
    qint32 p1=0,p2=0;bool r=false,g=false,i=false;QString e;
    if(!readAxis(1,p1,r,g,i,&e)||!readAxis(2,p2,r,g,i,&e)){if(error)*error=e;return false;}
    const auto axes=axesFromEncoder(p1,p2);
    const double h1=geometry_.config().customHome?geometry_.config().homeAxis1Deg:0.0;
    const double h2=geometry_.config().customHome?geometry_.config().homeAxis2Deg:0.0;
    const double tol=std::clamp(geometry_.config().homeToleranceDeg,0.1,15.0);
    const double d1=std::abs(wrap180(axes.axis1Deg-h1)),d2=std::abs(wrap180(axes.axis2Deg-h2));
    if(d1>tol||d2>tol){homeAlignmentNote_=QString("Direct Wi-Fi Home not applied: dAxis1=%1deg dAxis2=%2deg tolerance=%3deg").arg(d1,0,'f',4).arg(d2,0,'f',4).arg(tol,0,'f',2);if(error)*error=homeAlignmentNote_;return false;}
    if(!geometry_.syncHome(axes,QDateTime::currentDateTimeUtc(),&e)){if(error)*error=e;return false;}
    alignmentSource_=geometry_.config().customHome?"synscan-wifi-saved-home":"synscan-wifi-zero-home";
    homeAlignmentNote_=QString("Direct Wi-Fi Home accepted: axes=(%1,%2)").arg(axes.axis1Deg,0,'f',4).arg(axes.axis2Deg,0,'f',4);
    if(error)error->clear();return true;
}

bool SynScanNetworkMount::status(MountStatus&s,QString*error){std::lock_guard<std::recursive_mutex> guard(ioMutex_);qint32 p1=0,p2=0;bool r1=false,r2=false,g1=false,g2=false,i1=false,i2=false;if(!readAxis(1,p1,r1,g1,i1,error,250)||!readAxis(2,p2,r2,g2,i2,error,250))return false;const auto axes=axesFromEncoder(p1,p2);s.connection=state_;s.axes=axes;s.geometryType=mountGeometryTypeName(geometry_.config().type);s.slewing=(r1&&g1)||(r2&&g2);s.tracking=trackingRequested_||(r1&&!g1);s.parked=parked_;s.diagnostics["alignmentSource"]=alignmentSource_.isEmpty()?(geometry_.synced()?"restored":"unsynced"):alignmentSource_;s.diagnostics["axis1ControllerCounts"]=int(p1);s.diagnostics["axis2ControllerCounts"]=int(p2);s.diagnostics["axis1HomeZeroCounts"]=int(sessionHomeCounts1_);s.diagnostics["axis2HomeZeroCounts"]=int(sessionHomeCounts2_);s.diagnostics["startupHomeCaptured"]=sessionHomeValid_;s.diagnostics["nativeCoordinateModelVersion"]=geometry_.config().nativeCoordinateModelVersion;s.diagnostics["motorControllerTransport"]="udp-11880-wire-identical-to-native-eqdrive";s.diagnostics["transportSerialized"]=true;s.diagnostics["emergencyStopOutOfBand"]=true;s.diagnostics["countsPerRev1"]=int(countsPerRev1_);s.diagnostics["countsPerRev2"]=int(countsPerRev2_);s.diagnostics["timerFreq"]=int(timerFreq_);s.diagnostics["lastGotoAxis1DeltaDeg"]=lastGotoDelta1Deg_;s.diagnostics["lastGotoAxis2DeltaDeg"]=lastGotoDelta2Deg_;s.diagnostics["lastGotoAxis1Counts"]=int(lastGotoCounts1_);s.diagnostics["lastGotoAxis2Counts"]=int(lastGotoCounts2_);s.diagnostics["lastGotoAxis1Forward"]=lastGotoForward1_;s.diagnostics["lastGotoAxis2Forward"]=lastGotoForward2_;s.diagnostics["firmwareAxis1"]=firmware1_;s.diagnostics["firmwareAxis2"]=firmware2_;if(!homeAlignmentNote_.isEmpty())s.diagnostics["homeAlignmentNote"]=homeAlignmentNote_;EquatorialCoord sky;if(geometry_.skyFromAxes(axes,sky,QDateTime::currentDateTimeUtc(),nullptr)){s.coordinate=sky;s.coordinateValid=true;}else{s.coordinate={0,0,EquatorialFrame::J2000};s.coordinateValid=false;}s.pierSide=geometry_.pierSide();s.diagnostics["pierSide"]=s.pierSide;return true;}

bool SynScanNetworkMount::stopAxis(int axis,QString*error){return axisCommand('K',axis,{},error,500);}
bool SynScanNetworkMount::instantStopAxis(int axis,QString*error){
    // Safety first: transmit STOP out-of-band before attempting the ordinary
    // request/ACK path.  Even if the persistent UDP transaction is wedged, the
    // motor controller has already received several stop datagrams.
    QString burstError;const bool burstSent=sendEmergencyStopAxisBurst(axis,5,&burstError);
    QString last;
    for(int attempt=0;attempt<2;++attempt){QByteArray r;QString e;if(exchange(ba(oal::skywatcher_mc::instantStop(axis)),r,260,&e)){if(error)error->clear();return true;}last=e;QThread::msleep(20);}
    if(error)*error=!last.isEmpty()?last:(burstSent?QString("Axis %1 emergency STOP transmitted but acknowledgement unavailable").arg(axis):burstError);return burstSent;
}
bool SynScanNetworkMount::waitStopped(int axis,int timeoutMs,QString*error){
    QElapsedTimer t;t.start();QString last;
    while(t.elapsed()<timeoutMs){qint32 p=0;bool running=false,g=false,i=false;QString e;if(readAxis(axis,p,running,g,i,&e,180)){if(!running){if(error)error->clear();return true;}}else last=e;QThread::msleep(30);}
    if(error)*error=last.isEmpty()?QString("Axis %1 did not stop in time").arg(axis):QString("Axis %1 stop could not be confirmed: %2").arg(axis).arg(last);return false;
}
bool SynScanNetworkMount::confirmedStopAxis(int axis,int timeoutMs,QString*error){
    QString last;
    for(int attempt=0;attempt<2;++attempt){QString e;instantStopAxis(axis,&e);if(waitStopped(axis,timeoutMs,&e)){if(axis==1){manualDirection1_=0;manualRate1_=0;}else{manualDirection2_=0;manualRate2_=0;}if(error)error->clear();return true;}last=e;sendEmergencyStopAxisBurst(axis,3,nullptr);}
    if(error)*error=last.isEmpty()?QString("Axis %1 emergency STOP was sent but stop state could not be confirmed").arg(axis):last;return false;
}

bool SynScanNetworkMount::gotoAxisDelta(int axis,double deltaDeg,QString*error){
    if(std::abs(deltaDeg)<1e-5)return true;
    const double cpr=axis==1?countsPerRev1_:countsPerRev2_;
    if(cpr<=0){if(error)*error="Invalid axis scale";return false;}
    qint32 before=0;bool wasRunning=false,wasGoto=false,initialized=false;
    if(!readAxis(axis,before,wasRunning,wasGoto,initialized,error))return false;
    const auto plan=oal::skywatcher_mc::makeGotoPlan(deltaDeg,cpr);
    if(!plan){if(error)*error="Could not construct Motor Controller GOTO plan";return false;}
    if(axis==1){lastGotoDelta1Deg_=deltaDeg;lastGotoCounts1_=plan->counts;lastGotoForward1_=plan->forward;}
    else{lastGotoDelta2Deg_=deltaDeg;lastGotoCounts2_=plan->counts;lastGotoForward2_=plan->forward;}
    if(!stopAxis(axis,nullptr)||!waitStopped(axis,2500,error))return false;
    QByteArray r;
    const auto send=[&](const std::string&cmd){return exchange(ba(cmd),r,1800,error);};
    // Use the exact same shared Motor Controller GOTO plan as native EQDrive:
    // mode -> target increment -> deceleration breakpoint -> start.
    if(!send(oal::skywatcher_mc::setMotionMode(axis,true,false,plan->forward)))return false;
    if(!send(oal::skywatcher_mc::setGotoIncrement(axis,plan->counts)))return false;
    if(!send(oal::skywatcher_mc::setBrakeIncrement(axis,plan->brakeCounts)))return false;
    if(!send(oal::skywatcher_mc::startMotion(axis)))return false;

    // Do not report a GOTO as accepted merely because all command replies were
    // syntactically valid. Some EQDrive/SynScan-compatible controllers can
    // acknowledge a sequence while the axis remains stopped. Require either a
    // running GOTO state or a real encoder change shortly after :J.
    QElapsedTimer verify;verify.start();
    while(verify.elapsed()<900){
        QThread::msleep(60);
        qint32 now=before;bool running=false,gotoMode=false,init=false;
        QString probeError;
        if(!readAxis(axis,now,running,gotoMode,init,&probeError))continue;
        if((running&&gotoMode)||std::abs(qint64(now)-qint64(before))>=2)return true;
    }
    if(error)*error=QString("Axis %1 accepted the direct Wi-Fi GOTO command sequence but did not start moving; check controller mode/park state and native motion encoding").arg(axis);
    return false;
}
bool SynScanNetworkMount::setManualRate(int axis,int direction,int rateLevel,QString*error){
    direction=std::clamp(direction,-1,1);rateLevel=std::clamp(rateLevel,0,9);
    int &remembered=axis==1?manualDirection1_:manualDirection2_;int &rememberedRate=axis==1?manualRate1_:manualRate2_;
    if(direction==0||rateLevel==0){sendEmergencyStopAxisBurst(axis,6,nullptr);return confirmedStopAxis(axis,420,error);}
    if(remembered==direction&&rememberedRate==rateLevel)return true;
    const double cpr=axis==1?double(countsPerRev1_):double(countsPerRev2_);
    if(cpr<=0||timerFreq_==0){if(error)*error="Direct Wi-Fi mount did not report timer/axis scale required for manual slew";return false;}
    static const double mult[10]={0,1,8,16,32,64,128,400,600,800};
    const double rateDegPerHour=mult[rateLevel]*kSiderealDegPerHour;
    const quint32 period=quint32(std::clamp(std::round(double(timerFreq_)*360.0/(cpr*rateDegPerHour/3600.0)),6.0,double(0xFFFFFF)));
    // Manual control is latency-sensitive. Do not perform the old 2.5 s
    // stop-and-wait sequence on every button press. Issue an instant stop,
    // program continuous mode/period, start, then verify the post-condition.
    // Verification is essential over UDP because a late ACK can otherwise be
    // mistaken for the reply to a lost motion/stop packet.
    sendEmergencyStopAxisBurst(axis,3,nullptr);
    const auto sendReliable=[&](const std::string&cmd,QString &last){for(int attempt=0;attempt<2;++attempt){QByteArray r;QString e;if(exchange(ba(cmd),r,220,&e))return true;last=e;QThread::msleep(20);}return false;};
    QString last;
    const auto mode=oal::skywatcher_mc::setMotionMode(axis,false,rateLevel>=7,direction>0);
    for(int sequence=0;sequence<1;++sequence){
        if(!sendReliable(mode,last)||!sendReliable(oal::skywatcher_mc::setStepPeriod(axis,period),last)||!sendReliable(oal::skywatcher_mc::startMotion(axis),last))continue;
        QElapsedTimer verify;verify.start();
        while(verify.elapsed()<360){qint32 p=0;bool running=false,gotoMode=false,init=false;QString e;if(readAxis(axis,p,running,gotoMode,init,&e,120)&&running&&!gotoMode){remembered=direction;rememberedRate=rateLevel;if(error)error->clear();return true;}last=e;QThread::msleep(45);}
        instantStopAxis(axis,nullptr);
    }
    sendEmergencyStopAxisBurst(axis,5,nullptr);confirmedStopAxis(axis,320,nullptr);if(error)*error=last.isEmpty()?QString("Axis %1 manual slew command was acknowledged but motion did not start").arg(axis):last;return false;
}
bool SynScanNetworkMount::slewTo(const EquatorialCoord&t,QString*error){std::lock_guard<std::recursive_mutex> guard(ioMutex_);if(parked_){if(error)*error="Direct Wi-Fi mount is parked in OpenAstroLink; unpark it first";return false;}qint32 p1=0,p2=0;bool r=false,g=false,i=false;if(!readAxis(1,p1,r,g,i,error)||!readAxis(2,p2,r,g,i,error))return false;const auto current=axesFromEncoder(p1,p2);MechanicalAxes target;if(!geometry_.axesForSky(t,current,target,QDateTime::currentDateTimeUtc(),error))return false;const double d1=wrap180(target.axis1Deg-current.axis1Deg),d2=wrap180(target.axis2Deg-current.axis2Deg);trackingRequested_=false;if(!gotoAxisDelta(1,d1,error)){abortMotion(nullptr);return false;}if(!gotoAxisDelta(2,d2,error)){abortMotion(nullptr);return false;}return true;}
bool SynScanNetworkMount::abortMotion(QString*error){
    // Never wait for axis-1 acknowledgement before telling axis 2 to stop.
    // The out-of-band burst reaches both motors first, even while the normal
    // command socket is desynchronised or status polling is timing out.
    QString burstError;const bool burst=sendEmergencyStopBurst(7,&burstError);
    std::lock_guard<std::recursive_mutex> guard(ioMutex_);
    manualDirection1_=manualDirection2_=0;manualRate1_=manualRate2_=0;trackingRequested_=false;transportDesynced_=true;
    QString e1,e2;const bool a=waitStopped(1,520,&e1),b=waitStopped(2,520,&e2);
    if(!a)sendEmergencyStopAxisBurst(1,4,nullptr);if(!b)sendEmergencyStopAxisBurst(2,4,nullptr);
    if(!a||!b){if(error)*error=QString("Emergency STOP sent to both axes but confirmation failed: axis1=%1; axis2=%2").arg(e1.isEmpty()?QStringLiteral("unconfirmed"):e1).arg(e2.isEmpty()?QStringLiteral("unconfirmed"):e2);return false;}
    if(!burst&&error)*error=burstError;else if(error)error->clear();return true;
}
bool SynScanNetworkMount::syncTo(const EquatorialCoord&t,QString*error){std::lock_guard<std::recursive_mutex> guard(ioMutex_);qint32 p1=0,p2=0;bool r=false,g=false,i=false;if(!readAxis(1,p1,r,g,i,error)||!readAxis(2,p2,r,g,i,error))return false;const auto axes=axesFromEncoder(p1,p2);const auto utc=QDateTime::currentDateTimeUtc();const auto jnow=convertEquatorialFrame(t,EquatorialFrame::JNow,utc);if(geometry_.config().nativeCoordinateModelVersion>=4&&geometry_.config().type==MountGeometryType::GermanEquatorial&&std::abs(jnow.decDeg)>80.0){const double h1=geometry_.config().customHome?geometry_.config().homeAxis1Deg:0.0,h2=geometry_.config().customHome?geometry_.config().homeAxis2Deg:0.0;const double tol=std::clamp(geometry_.config().homeToleranceDeg,0.1,15.0);if(std::abs(wrap180(axes.axis1Deg-h1))<=tol&&std::abs(wrap180(axes.axis2Deg-h2))<=tol){const bool ok=geometry_.syncHome(axes,utc,error);if(ok)alignmentSource_="synscan-wifi-polar-home-sync";return ok;}}const bool ok=geometry_.sync(t,axes,utc,error);if(ok)alignmentSource_="synscan-wifi-manual-sync";return ok;}
bool SynScanNetworkMount::setTracking(bool enabled,TrackingRate rate,QString*error){std::lock_guard<std::recursive_mutex> guard(ioMutex_);if(!enabled){trackingRequested_=false;return stopAxis(1,error);}if(countsPerRev1_==0||timerFreq_==0){if(error)*error="Direct Wi-Fi mount did not report the timer/axis scale required for tracking";return false;}if(!stopAxis(1,nullptr)||!waitStopped(1,2500,error))return false;const double cpr=countsPerRev1_;const double trackingDegPerHour=rate==TrackingRate::Lunar?14.492052:rate==TrackingRate::Solar?15.0:kSiderealDegPerHour;const quint32 period=quint32(std::clamp(std::round(double(timerFreq_)*360.0/(cpr*trackingDegPerHour/3600.0)),6.0,double(0xFFFFFF)));QByteArray r;auto send=[&](const std::string&cmd){return exchange(ba(cmd),r,1800,error);}; // low-speed continuous slew mode: payload 10/11
    const int axisDirection=geometry_.trackingAxis1Direction();if(axisDirection==0){if(error)*error="This geometry requires two-axis tracking; direct rate-vector tracking is not implemented yet";return false;}const std::string mode=oal::skywatcher_mc::setMotionMode(1,false,false,axisDirection>0);if(!send(mode)||!send(oal::skywatcher_mc::setStepPeriod(1,period))||!send(oal::skywatcher_mc::startMotion(1)))return false;trackingRequested_=true;return true;}
bool SynScanNetworkMount::park(bool enabled,QString*error){
    std::lock_guard<std::recursive_mutex> guard(ioMutex_);
    if(!enabled){parked_=false;return true;}
    qint32 p1=0,p2=0;bool r=false,g=false,i=false;if(!readAxis(1,p1,r,g,i,error)||!readAxis(2,p2,r,g,i,error))return false;const auto current=axesFromEncoder(p1,p2);const auto target=geometry_.parkAxes();const double d1=wrap180(target.axis1Deg-current.axis1Deg),d2=wrap180(target.axis2Deg-current.axis2Deg);trackingRequested_=false;if(!gotoAxisDelta(1,d1,error)){abortMotion(nullptr);return false;}if(!gotoAxisDelta(2,d2,error)){abortMotion(nullptr);return false;}parked_=true;return true;
}
bool SynScanNetworkMount::pulseGuide(GuideDirection,int,QString*error){if(error)*error="Direct SynScan/EQDrive Wi-Fi pulse guide is not enabled until native tracking direction is HIL-qualified";return false;}
bool SynScanNetworkMount::manualSlew(int a1,int a2,int rate,QString*error){
    a1=std::clamp(a1,-1,1);a2=std::clamp(a2,-1,1);rate=std::clamp(rate,0,9);
    if(a1==0&&a2==0){
        // Button release is a safety command. Blast both STOP packets before
        // acquiring the ordinary transaction lock or waiting for any reply.
        QString burstError;const bool burst=sendEmergencyStopBurst(7,&burstError);
        std::lock_guard<std::recursive_mutex> guard(ioMutex_);
        trackingRequested_=false;manualDirection1_=manualDirection2_=0;manualRate1_=manualRate2_=0;transportDesynced_=true;
        QString e1,e2;const bool s1=waitStopped(1,480,&e1),s2=waitStopped(2,480,&e2);
        if(!s1)sendEmergencyStopAxisBurst(1,4,nullptr);if(!s2)sendEmergencyStopAxisBurst(2,4,nullptr);
        if(!s1||!s2){if(error)*error=QString("Emergency manual STOP sent to both axes but confirmation failed: axis1=%1; axis2=%2").arg(e1.isEmpty()?QStringLiteral("unconfirmed"):e1).arg(e2.isEmpty()?QStringLiteral("unconfirmed"):e2);return false;}
        if(!burst&&error)*error=burstError;else if(error)error->clear();return true;
    }
    std::lock_guard<std::recursive_mutex> guard(ioMutex_);trackingRequested_=false;
    QString e;const int desiredRate1=a1==0?0:rate,desiredRate2=a2==0?0:rate;
    if(a1!=manualDirection1_||desiredRate1!=manualRate1_){if(!setManualRate(1,a1,desiredRate1,&e)){abortMotion(nullptr);if(error)*error=e;return false;}}
    if(a2!=manualDirection2_||desiredRate2!=manualRate2_){if(!setManualRate(2,a2,desiredRate2,&e)){abortMotion(nullptr);if(error)*error=e;return false;}}
    return true;
}
}
