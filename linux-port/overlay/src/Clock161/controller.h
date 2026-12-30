#if defined(__linux__)
#include "controller_linux.h"
#else
// Optional FTFlow clock synchronization, explicit user opt-in. GPL-3.0-or-later.
#ifndef FTFLOW_CLOCK161_CONTROLLER_H
#define FTFLOW_CLOCK161_CONTROLLER_H
#include "policy.h"
#include "../Install236/failures236.h"
#include <QObject>
#include <QMenu>
#include <QAction>
#include <QPointer>
#include <QProcess>
#include <QTimer>
#include <QElapsedTimer>
#include <QSettings>
#include <QSignalBlocker>
#include <QJsonDocument>
#include <QJsonObject>
#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QDateTime>
#include <QMessageBox>
#include <functional>
#include <cmath>
#ifdef Q_OS_WIN
#include <windows.h>
#include <sddl.h>
#endif
namespace FtClock161 {
using Completion=std::function<void(bool,bool)>;
struct Hooks {
 std::function<bool()> transmitting;std::function<qint64()> now;
 std::function<void(QString,Completion)> execute;
 std::function<void(QString,std::function<void(QJsonObject)>)> detailed;
 std::function<void()> cancel;
};
inline QString text(const char*s){return QCoreApplication::translate("FtClock161",s);}
inline QString currentSid(){
#ifdef Q_OS_WIN
 HANDLE token=nullptr;if(!OpenProcessToken(GetCurrentProcess(),TOKEN_QUERY,&token))return {};DWORD n=0;GetTokenInformation(token,TokenUser,nullptr,0,&n);QByteArray bytes(int(n),0);bool ok=n&&GetTokenInformation(token,TokenUser,bytes.data(),n,&n);CloseHandle(token);LPWSTR sid=nullptr;if(!ok||!ConvertSidToStringSidW(reinterpret_cast<TOKEN_USER*>(bytes.data())->User.Sid,&sid))return {};QString out=QString::fromWCharArray(sid);LocalFree(sid);return out;
#else
 return {};
#endif
}
class Controller final:public QObject {
 friend class Validation161;friend class Validation173;
 Hooks hooks;QString root,settings,sid;QElapsedTimer elapsed;Schedule schedule;
 QTimer timer,watchdog,summaryTimer;QPointer<QProcess>process;QPointer<QMenu>menu;
 QPointer<QAction>automatic,nowAction,lastSync,offsetInfo;
 QJsonObject lastReport;QDateTime verifiedUtc;double measuredOffset=0;bool haveOffset=false;
 QString stateText;bool configuring=false,knownReady=false,closing=false,timedOut=false;
 qint64 now()const{return hooks.now?hooks.now():elapsed.elapsed();}
 void save(){QSettings s(settings,QSettings::IniFormat);s.setValue("auto_sync",schedule.enabled);s.sync();}
 static bool measurement(const QJsonObject&o){return o.value("ok").toBool()&&o.value("offset_ms").isDouble()&&std::isfinite(o.value("offset_ms").toDouble());}
 QString failure()const{
  const QString e=lastReport.value("error").toString();
  const QString precise=FtChecks236::clockFailure(e);if(!precise.isEmpty())return precise;
  if(e=="helper_missing")return text("FTFlow-Time.exe is missing. Windows Security may have quarantined it. Check Protection history and the reported detection before restoring or allowing any file.");
  if(e=="helper_start_failed")return text("The clock helper could not start. Check Windows Security Protection history and file permissions. Do not disable antivirus protection.");
  if(e=="helper_timeout")return text("The clock request timed out. Check internet access and Windows Security Protection history.");
  if(e=="clock_task_busy"||e=="transmitting")return text("Clock synchronization is waiting for the current task or transmission to finish.");
  if(e=="clock_task_completion_timeout")return text("Windows did not confirm completion of this clock request in time.");
  if(e=="clock_task_failed")return text("The Windows clock task reported a failure. Details are recorded in log/ftflow-clock.log.");
  if(e=="verification_measurement_failed")return text("The clock task completed, but a new internet time measurement could not be obtained.");
  return e.isEmpty()?text("The clock request was not completed or its accuracy could not be verified."):text("Clock synchronization failed: ")+e;
 }
 void summary(){
  if(offsetInfo)offsetInfo->setText(text("Clock difference: ")+(haveOffset?QString::number(measuredOffset,'f',1)+" ms":text("Not measured")));
  if(lastSync)lastSync->setText(verifiedUtc.isValid()?text("Last synchronization: %1 minutes ago").arg(qMax<qint64>(0,verifiedUtc.secsTo(QDateTime::currentDateTimeUtc()))/60):text("Last synchronization: never"));
 }
 void message(const char*s){stateText=text(s);QString detail=stateText;if(lastReport.contains("error")&&!lastReport.value("error").toString().isEmpty())detail+="\n"+failure();
  if(automatic)automatic->setToolTip(text("Optional automatic clock synchronization every 30 minutes. Your ON/OFF choice is saved. First activation may request Windows permission.")+"\n"+detail);
  if(nowAction)nowAction->setToolTip(text("Synchronize now, even when automatic synchronization is OFF. Requests wait until receive. First activation may request Windows permission.")+"\n"+detail);
 }
 void updateTimer(){if(schedule.enabled||schedule.manual||schedule.inFlight||configuring)timer.start();else timer.stop();if(nowAction){nowAction->setVisible(true);nowAction->setEnabled(!configuring&&!schedule.inFlight);}}
 void log(bool ok){QFile f(root+"/log/ftflow-clock.log");QDir().mkpath(root+"/log");if(f.size()>65536){QFile::remove(f.fileName()+".1");f.rename(f.fileName()+".1");f.setFileName(root+"/log/ftflow-clock.log");}if(f.open(QIODevice::Append|QIODevice::Text))f.write(QDateTime::currentDateTimeUtc().toString(Qt::ISODate).toUtf8()+(ok?" VERIFIED ":" NOT_VERIFIED ")+QJsonDocument(lastReport).toJson(QJsonDocument::Compact)+"\n");}
 void notifyFailure(){if(!closing)QMessageBox::warning(menu?menu->parentWidget():nullptr,text("Clock synchronization"),failure());}
 void launch(const QString&op,Completion completion){
  QPointer<Controller>g(this);Completion safe=[g,completion](bool ok,bool ready){if(g&&!g->closing)completion(ok,ready);};lastReport={};
  if(hooks.detailed){hooks.detailed(op,[g,safe](QJsonObject d){if(!g||g->closing)return;g->lastReport=d;safe(d.value("ok").toBool(),d.value("ready").toBool());});return;}
  if(hooks.execute){hooks.execute(op,safe);return;}
  if(process||sid.isEmpty()){lastReport={{"error","helper_unavailable"}};QTimer::singleShot(0,this,[safe]{safe(false,false);});return;}
  if(!QFileInfo(root+"/FTFlow-Time.exe").isFile()){lastReport={{"error","helper_missing"}};QTimer::singleShot(0,this,[safe]{safe(false,false);});return;}
  auto p=new QProcess(this);process=p;timedOut=false;
#ifdef Q_OS_WIN
  p->setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments*a){a->flags|=CREATE_NO_WINDOW;a->startupInfo->dwFlags|=STARTF_USESHOWWINDOW;a->startupInfo->wShowWindow=SW_HIDE;});
#endif
  auto finish=[this,p,safe](bool normal,int code){if(process!=p)return;watchdog.stop();QJsonParseError e;auto bytes=p->readAllStandardOutput();QJsonObject d;if(bytes.size()>16384)d={{"error","helper_output_too_large"}};else d=QJsonDocument::fromJson(bytes,&e).object();if(timedOut)d={{"error","helper_timeout"}};else if(d.isEmpty())d={{"error",p->error()==QProcess::FailedToStart?"helper_start_failed":"helper_invalid_response"}};lastReport=d;process=nullptr;p->deleteLater();safe(normal&&code==0&&e.error==QJsonParseError::NoError&&d.value("ok").toBool(),d.value("ready").toBool());};
  connect(p,QOverload<int,QProcess::ExitStatus>::of(&QProcess::finished),this,[finish](int c,QProcess::ExitStatus s){finish(s==QProcess::NormalExit,c);});connect(p,&QProcess::errorOccurred,this,[finish](QProcess::ProcessError e){if(e==QProcess::FailedToStart)finish(false,-1);});
  watchdog.start(op=="--install"?140000:110000);p->start(root+"/FTFlow-Time.exe",{op,sid});
 }
 void setup(bool notify=false){
  if(configuring||schedule.inFlight)return;configuring=true;message("Preparing clock synchronization");updateTimer();
  launch("--install",[this,notify](bool ok,bool ready){configuring=false;knownReady=ok&&ready;if(!knownReady){schedule.manual=false;schedule.setEnabled(false,now());save();if(automatic){QSignalBlocker b(automatic);automatic->setChecked(false);}message("Clock synchronization is off");log(false);if(notify)notifyFailure();}else message("Waiting for synchronization");updateTimer();poll();});
 }
public:
 Controller(QMenu*features,const QString&path,Hooks h,QObject*parent):QObject(parent),hooks(std::move(h)),root(path),settings(path+"/settings/ftflow_clock.ini"),sid(currentSid()){
  setObjectName("ftflowClock161");elapsed.start();menu=new QMenu(text("Clock synchronization"),features);menu->setObjectName("ftflowClockMenu161");menu->setToolTipsVisible(true);features->addMenu(menu);
  automatic=menu->addAction(text("Automatic every 30 minutes"));automatic->setObjectName("ftflowClockAuto161");automatic->setCheckable(true);
  nowAction=menu->addAction(text("Synchronize now"));nowAction->setObjectName("ftflowClockNow161");menu->addSeparator();
  offsetInfo=menu->addAction(text("Clock difference: Not measured"));offsetInfo->setObjectName("ftflowClockOffset173");offsetInfo->setEnabled(false);
  lastSync=menu->addAction(text("Last synchronization: never"));lastSync->setObjectName("ftflowClockLast173");lastSync->setEnabled(false);
  QSettings s(settings,QSettings::IniFormat);
  if(!s.contains("last_verified_utc")){QFile history(root+"/log/ftflow-clock.log");if(history.open(QIODevice::ReadOnly)){if(history.size()>65536)history.seek(history.size()-65536);auto lines=history.readAll().split('\n');for(auto i=lines.crbegin();i!=lines.crend();++i){int at=i->indexOf(" VERIFIED ");if(at<0)continue;auto report=QJsonDocument::fromJson(i->mid(at+10)).object(),after=report.value("after").toObject();QDateTime date=QDateTime::fromString(QString::fromUtf8(i->left(at)),Qt::ISODate);if(date.isValid()&&report.value("ok").toBool()&&measurement(after)&&std::abs(after.value("offset_ms").toDouble())<=100){s.setValue("last_verified_utc",date.toUTC().toString(Qt::ISODateWithMs));s.setValue("last_measured_offset_ms",after.value("offset_ms").toDouble());s.sync();break;}}}}
  schedule.setEnabled(s.value("auto_sync",false).toBool(),now());automatic->setChecked(schedule.enabled);verifiedUtc=QDateTime::fromString(s.value("last_verified_utc").toString(),Qt::ISODateWithMs);if(!verifiedUtc.isValid())verifiedUtc=QDateTime::fromString(s.value("last_verified_utc").toString(),Qt::ISODate);bool valid=false;double offset=s.value("last_measured_offset_ms").toDouble(&valid);if(s.contains("last_measured_offset_ms")&&valid&&std::isfinite(offset)){measuredOffset=offset;haveOffset=true;}summary();
  timer.setInterval(5000);summaryTimer.setInterval(1000);summaryTimer.start();watchdog.setSingleShot(true);connect(&timer,&QTimer::timeout,this,[this]{poll();});connect(&summaryTimer,&QTimer::timeout,this,[this]{if(menu&&menu->isVisible())summary();});connect(menu,&QMenu::aboutToShow,this,[this]{summary();nowAction->setVisible(true);});
  connect(&watchdog,&QTimer::timeout,this,[this]{if(process){timedOut=true;process->kill();}});
  connect(automatic,&QAction::toggled,this,[this](bool on){schedule.setEnabled(on,now());save();if(on)setup(true);else{message("Clock synchronization is off");updateTimer();}});
  connect(nowAction,&QAction::triggered,this,[this]{schedule.request();if(knownReady){updateTimer();poll();}else setup(true);});message(schedule.enabled?"Waiting for synchronization":"Clock synchronization is off");updateTimer();if(schedule.enabled)QTimer::singleShot(0,this,[this]{setup(false);});
 }
 ~Controller(){closing=true;timer.stop();summaryTimer.stop();watchdog.stop();if(hooks.cancel)hooks.cancel();if(process){auto p=process.data();process=nullptr;p->disconnect(this);p->setParent(nullptr);connect(p,QOverload<int,QProcess::ExitStatus>::of(&QProcess::finished),p,&QObject::deleteLater);p->kill();if(p->state()==QProcess::NotRunning)p->deleteLater();}if(menu)delete menu.data();}
 void poll(){if(closing||configuring)return;const bool busy=hooks.transmitting&&hooks.transmitting();if(busy&&(schedule.manual||(schedule.enabled&&now()>=schedule.due)))message("Waiting for receive");const bool manual=schedule.manual;if(!schedule.begin(now(),busy))return;message("Synchronizing in the background");updateTimer();launch("--run",[this,manual](bool ok,bool ready){knownReady=ready;schedule.complete(now());auto after=lastReport.value("after").toObject(),before=lastReport.value("before").toObject();auto measured=measurement(after)?after:before;if(measurement(measured)){measuredOffset=measured.value("offset_ms").toDouble();haveOffset=true;QSettings s(settings,QSettings::IniFormat);s.setValue("last_measured_offset_ms",measuredOffset);}
   const bool verified=ok&&measurement(after)&&std::abs(after.value("offset_ms").toDouble())<=100;if(verified){verifiedUtc=QDateTime::currentDateTimeUtc();QSettings s(settings,QSettings::IniFormat);s.setValue("last_verified_utc",verifiedUtc.toString(Qt::ISODateWithMs));message("Clock synchronized and verified");}else message("Clock accuracy not verified");summary();log(verified);updateTimer();if(!verified&&manual)notifyFailure();});}
};
}
#endif

#endif // Linux platform implementation
