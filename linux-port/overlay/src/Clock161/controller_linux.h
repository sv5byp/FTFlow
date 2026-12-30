// Linux preview: observe the OS time service; never adjust the system clock.
// GPL-3.0-or-later. Windows Controller remains in controller.h unchanged.
#ifndef FTFLOW_CLOCK161_CONTROLLER_LINUX_H
#define FTFLOW_CLOCK161_CONTROLLER_LINUX_H
#include <QObject>
#include <QMenu>
#include <QAction>
#include <QProcess>
#include <QPointer>
#include <QTimer>
#include <QStandardPaths>
#include <QJsonObject>
#include <QCoreApplication>
#include <functional>
#include <memory>
#include <QVariant>
namespace FtClock161 {
using Completion=std::function<void(bool,bool)>;
struct Hooks {
 std::function<bool()> transmitting;std::function<qint64()> now;
 std::function<void(QString,Completion)> execute;
 std::function<void(QString,std::function<void(QJsonObject)>)> detailed;
 std::function<void()> cancel;
};
inline QString text(const char*s){return QCoreApplication::translate("FtClock161",s);}
inline QString currentSid(){return {};}
struct LinuxStatus {
 bool available=false,enabled=false,synchronized=false,canNtp=false;
 QString error;
};
inline LinuxStatus parseLinuxStatus(const QByteArray&bytes){
 LinuxStatus result;bool ntp=false,sync=false,can=false;
 if(bytes.size()>4096){result.error="Clock status response exceeded the size limit.";return result;}
 for(const auto&raw:bytes.split('\n')){
  const auto line=raw.trimmed();if(line.isEmpty())continue;
  const int at=line.indexOf('=');if(at<1)continue;
  const auto key=line.left(at),value=line.mid(at+1);
  if(key!="NTP"&&key!="NTPSynchronized"&&key!="CanNTP")continue;
  if(value!="yes"&&value!="no"){result.error="Invalid clock status response.";return result;}
  if(key=="NTP"){if(ntp){result.error="Duplicate clock status property.";return result;}ntp=true;result.enabled=value=="yes";}
  if(key=="NTPSynchronized"){if(sync){result.error="Duplicate clock status property.";return result;}sync=true;result.synchronized=value=="yes";}
  if(key=="CanNTP"){if(can){result.error="Duplicate clock status property.";return result;}can=true;result.canNtp=value=="yes";}
 }
 result.available=ntp&&sync&&can;
 if(!result.available)result.error="The system time service did not return all requested properties.";
 return result;
}
// Fixed read-only arguments. No shell, sudo, clock setter, or authorization request.
inline void readLinuxStatus(QObject*owner,std::function<void(LinuxStatus)>done){
 const QString program=QStandardPaths::findExecutable("timedatectl");
 if(program.isEmpty()){LinuxStatus r;r.error="timedatectl is unavailable; check the system time service.";QTimer::singleShot(0,owner,[done,r]{done(r);});return;}
 auto process=new QProcess(owner);auto timer=new QTimer(process);timer->setSingleShot(true);
 auto bytes=std::make_shared<QByteArray>();auto complete=std::make_shared<bool>(false);
 auto finish=[process,timer,bytes,complete,done](bool normal,int code){
  if(*complete)return;*complete=true;timer->stop();bytes->append(process->readAllStandardOutput());
  LinuxStatus r;
  if(process->property("clockTimeoutLinux").toBool())r.error="The system time service did not respond within five seconds.";
  else if(process->property("clockTooLargeLinux").toBool()||bytes->size()>4096)r.error="Clock status response exceeded the size limit.";
  else if(!normal||code!=0)r.error="System time status is unavailable (timedatectl or system D-Bus service failed).";
  else r=parseLinuxStatus(*bytes);
  process->deleteLater();done(r);
 };
 QObject::connect(process,&QProcess::readyReadStandardOutput,owner,[process,bytes]{auto b=process->readAllStandardOutput();if(bytes->size()+b.size()>4096){process->setProperty("clockTooLargeLinux",true);process->kill();}else bytes->append(b);});
 QObject::connect(process,&QProcess::readyReadStandardError,owner,[process]{process->readAllStandardError();});
 QObject::connect(process,QOverload<int,QProcess::ExitStatus>::of(&QProcess::finished),owner,[finish](int code,QProcess::ExitStatus s){finish(s==QProcess::NormalExit,code);});
 QObject::connect(process,&QProcess::errorOccurred,owner,[finish](QProcess::ProcessError e){if(e==QProcess::FailedToStart)finish(false,-1);});
 QObject::connect(timer,&QTimer::timeout,owner,[process]{process->setProperty("clockTimeoutLinux",true);process->kill();});
 timer->start(5000);process->start(program,{"show","--property=NTP","--property=NTPSynchronized","--property=CanNTP"});
}
inline QString linuxSummary(const LinuxStatus&s){
 if(!s.available)return text("System clock status unavailable")+": "+s.error;
 return text("Network time: ")+(s.enabled?text("enabled"):text("disabled"))+"; "+(s.synchronized?text("system reports synchronized"):text("synchronization not confirmed"));
}
class Controller final:public QObject {
 QPointer<QMenu>menu;QPointer<QAction>status,refresh;bool busy=false;
 void update(){if(busy)return;busy=true;refresh->setEnabled(false);status->setText(text("Checking system time service..."));
  readLinuxStatus(this,[this](LinuxStatus r){busy=false;if(status)status->setText(linuxSummary(r));if(refresh)refresh->setEnabled(true);});
 }
public:
 Controller(QMenu*features,const QString&,Hooks,QObject*parent):QObject(parent){
  setObjectName("ftflowClock161");menu=new QMenu(text("Clock synchronization"),features);menu->setObjectName("ftflowClockMenu161");features->addMenu(menu);
  status=menu->addAction(text("System clock status not checked"));status->setEnabled(false);
  auto managed=menu->addAction(text("Clock correction is managed by Linux"));managed->setEnabled(false);
  managed->setToolTip(text("Configure network time in your Linux system settings. This preview reads status only; it does not change the clock or enable a time service. The reported synchronized state is not an independent measurement of time error."));
  refresh=menu->addAction(text("Refresh system clock status"));refresh->setObjectName("ftflowClockRefreshLinux");
  connect(refresh,&QAction::triggered,this,[this]{update();});connect(menu,&QMenu::aboutToShow,this,[this]{update();});
 }
 ~Controller(){if(menu)delete menu.data();}
 void poll(){update();}
};
}
#endif
