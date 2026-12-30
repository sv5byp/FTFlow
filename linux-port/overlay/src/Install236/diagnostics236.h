#if defined(__linux__)
#include "diagnostics_linux.h"
#else
// Read-only installation checks. GPL-3.0-or-later.
#ifndef FTFLOW_DIAGNOSTICS236_H
#define FTFLOW_DIAGNOSTICS236_H
#include <QDialog>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QProcess>
#include <QTimer>
#include <QPointer>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>
#include <QOperatingSystemVersion>
#include <QSysInfo>
#include <QFileInfo>
#include <QClipboard>
#include <functional>
#include <memory>
#include <QCloseEvent>
#include "failures236.h"
#include "../hover_help226.h"
#include "../Clock161/controller.h"
#include "../config.h"
namespace FtChecks236 {
struct Facts {
 QString os,ps;bool supported=false,win7=false,win8=false,psReady=false,netReady=false;
};
inline bool recognizesWindows(int major,int minor){return major>=10||(major==6&&minor>=1&&minor<=3);}
inline Facts facts(){
 Facts f;f.os=QSysInfo::prettyProductName()+" / "+QSysInfo::currentCpuArchitecture();
#ifdef Q_OS_WIN
 const auto v=QOperatingSystemVersion::current();f.win7=v.majorVersion()==6&&v.minorVersion()==1;f.win8=v.majorVersion()==6&&(v.minorVersion()==2||v.minorVersion()==3);f.supported=recognizesWindows(v.majorVersion(),v.minorVersion());
 QSettings ps("HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\PowerShell\\3\\PowerShellEngine",QSettings::Registry64Format);f.ps=ps.value("PowerShellVersion").toString();
 const QStringList p=f.ps.split('.');f.psReady=p.value(0).toInt()>5||(p.value(0).toInt()==5&&p.value(1).toInt()>=1);
 QSettings net("HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\NET Framework Setup\\NDP\\v4\\Full",QSettings::Registry64Format);f.netReady=net.value("Release",0).toUInt()>=379893;
#endif
 return f;
}
struct Reply {QString kind,detail;QJsonObject data;bool ok=false;};
using Completion=std::function<void(Reply)>;
struct Hooks {std::function<Facts()> environment;std::function<void(QString,QStringList,int,Completion)> execute;std::function<void()> cancel;std::function<bool()> allowed;};
class Dialog:public QDialog {
 QString root;Hooks hooks;QPointer<QProcess> process;QTimer deadline;quint64 generation=0;bool busy=false,closing=false;
 void line(QString name,QString result,QString detail=QString()){
  report->appendPlainText(name+": "+result+(detail.isEmpty()?QString():"\n"+detail)+"\n");
 }
 void finish(){busy=false;run->setEnabled(true);}
 void invoke(QString file,QStringList args,int timeout,Completion done){
  if(hooks.allowed&&!hooks.allowed()){line(tr("Checks"),tr("Paused"),tr("Turn PTT OFF and finish transmission before running checks."));finish();return;}
  const quint64 token=generation;QPointer<Dialog> self(this);
  Completion safe=[self,token,done](Reply r){if(self&&!self->closing&&self->generation==token)done(r);};
  if(!QFileInfo(root+"/"+file).isFile()){Reply r;r.kind="helper_missing";QTimer::singleShot(0,this,[safe,r]{safe(r);});return;}
  if(hooks.execute){hooks.execute(root+"/"+file,args,timeout,safe);return;}
  auto p=new QProcess(this);process=p;p->setWorkingDirectory(root);p->setProcessChannelMode(QProcess::SeparateChannels);
#ifdef Q_OS_WIN
  p->setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments*a){a->flags|=CREATE_NO_WINDOW;a->startupInfo->dwFlags|=STARTF_USESHOWWINDOW;a->startupInfo->wShowWindow=SW_HIDE;});
#endif
  auto bytes=std::make_shared<QByteArray>();
  connect(p,&QProcess::readyReadStandardOutput,this,[p,bytes]{auto chunk=p->readAllStandardOutput();if(bytes->size()+chunk.size()>16384){p->setProperty("tooLarge236",true);p->kill();}else bytes->append(chunk);});
  connect(p,&QProcess::readyReadStandardError,this,[p]{p->readAllStandardError();});
  auto complete=[this,p,bytes,safe](int code,bool normal){if(process!=p)return;deadline.stop();process=nullptr;Reply r;auto tail=p->readAllStandardOutput();if(bytes->size()+tail.size()<=16384)bytes->append(tail);else p->setProperty("tooLarge236",true);QJsonParseError err;r.data=QJsonDocument::fromJson(*bytes,&err).object();
   if(p->property("timeout236").toBool())r.kind="request_timeout";else if(p->error()==QProcess::FailedToStart)r.kind="helper_start_failed";else if(p->property("tooLarge236").toBool()||err.error!=QJsonParseError::NoError||r.data.isEmpty())r.kind="invalid_response";else if(!normal||code!=0||!r.data.value("ok").toBool())r.kind="reported_failure";
   r.detail=r.data.value("error").toString();r.ok=r.kind.isEmpty();p->deleteLater();safe(r);
  };
  connect(p,QOverload<int,QProcess::ExitStatus>::of(&QProcess::finished),this,[complete](int c,QProcess::ExitStatus s){complete(c,s==QProcess::NormalExit);});
  connect(p,&QProcess::errorOccurred,this,[complete](QProcess::ProcessError e){if(e==QProcess::FailedToStart)complete(-1,false);});
  deadline.start(timeout);p->start(root+"/"+file,args);
 }
 void clockStatus(){
  invoke("FTFlow-Time.exe",{"--status",FtClock161::currentSid()},8000,[this](Reply r){
   if(!r.ok)line(tr("Clock authorization"),tr("Not confirmed"),r.kind=="helper_missing"?tr("FTFlow-Time.exe is missing. Check the full installation and any reported quarantine event."):tr("The clock helper could not confirm authorization status. Check its startup permissions and Windows components. Details: ")+r.kind+" / "+r.detail.left(1000));
   else line(tr("Clock authorization"),r.data.value("ready").toBool()?tr("Ready"):tr("Not enabled"),tr("Authorization is separate from network access. Enable clock synchronization from Features only if you want to use it; this check does not enable it."));
   invoke("FTFlow-Time.exe",{"--measure",FtClock161::currentSid()},25000,[this](Reply m){
    auto a=m.data.value("after").toObject();bool valid=m.ok&&a.value("ok").toBool()&&a.value("offset_ms").isDouble()&&std::isfinite(a.value("offset_ms").toDouble());
    if(valid)line(tr("Internet time measurement"),tr("Available"),tr("Measured difference: %1 ms. The clock was not changed.").arg(a.value("offset_ms").toDouble(),0,'f',1));
    else {QString e=clockFailure(m.detail);if(e.isEmpty())e=tr("No valid measurement was confirmed. Check PowerShell, DNS, outgoing UDP 123 and time-source agreement. A failed check does not by itself prove a firewall or antivirus block.");line(tr("Internet time measurement"),tr("Not confirmed"),e+"\n"+m.detail.left(1000));}finish();
   });
  });
 }
 void clockChecks(Facts f){if(!f.psReady||!f.netReady){line(tr("Clock network checks"),tr("Skipped"),tr("Install the missing Windows components first. No clock helper or authorization request was started."));finish();return;}clockStatus();}
protected:
 void closeEvent(QCloseEvent*e)override{setObjectName("closedInstallationChecks236");cancel();QDialog::closeEvent(e);}
public:
 QPlainTextEdit*report;QPushButton*run,*copy,*closeButton;
 explicit Dialog(QString path,QWidget*parent=nullptr,Hooks h=Hooks()):QDialog(parent),root(path),hooks(h){
  setObjectName("installationChecks236");setWindowTitle(tr("Installation and update checks"));resize(790,600);setWindowFlags(windowFlags()&~Qt::WindowContextHelpButtonHint);
  auto layout=new QVBoxLayout(this);auto intro=new QLabel(tr("Read-only checks for program updates and internet time. The checks do not install updates, change the clock, request administrator permission, or change antivirus/firewall settings."),this);intro->setWordWrap(true);intro->setToolTip(tr("Choose Run checks to contact the update server and time providers. Results describe observed failures; they cannot identify every antivirus or router restriction."));layout->addWidget(intro);
  report=new QPlainTextEdit(this);report->setObjectName("installationReport236");report->setReadOnly(true);report->setToolTip(tr("Results of the installation checks. Select text or use Copy report to share details. The report can contain local paths; review it before sharing."));layout->addWidget(report);
  auto row=new QHBoxLayout;run=new QPushButton(tr("Run checks"),this);copy=new QPushButton(tr("Copy report"),this);closeButton=new QPushButton(tr("Close"),this);run->setObjectName("runInstallationChecks236");run->setToolTip(tr("Check prerequisites, ask FTFlow-Update.exe only to check the latest release, read clock authorization status, and measure internet time without changing it. No update is downloaded or installed."));copy->setToolTip(tr("Copy the displayed report as plain text. Review local paths before sending it to someone else."));closeButton->setToolTip(tr("Close this window and cancel any unfinished diagnostic request."));row->addWidget(run);row->addWidget(copy);row->addStretch();row->addWidget(closeButton);layout->addLayout(row);
  connect(run,&QPushButton::clicked,this,[this]{start();});connect(copy,&QPushButton::clicked,this,[this]{QApplication::clipboard()->setText(report->toPlainText());});connect(closeButton,&QPushButton::clicked,this,&QDialog::close);
  deadline.setSingleShot(true);connect(&deadline,&QTimer::timeout,this,[this]{if(process){process->setProperty("timeout236",true);process->kill();}});new HoverHelp226(this,"installationHelp236");local();
 }
 ~Dialog(){cancel();}
 Facts local(){Facts f=hooks.environment?hooks.environment():facts();report->clear();line(tr("Operating system"),f.os,(f.win7||f.win8)?tr("Windows 7/8/8.1 compatibility requires separate testing. The current clock helper was designed for Windows 10/11. Some bundled modes may require newer Windows."):f.supported?tr("Windows version recognized. This is not a full compatibility certification."):tr("This Windows version is outside the intended Windows 7 SP1 / 8 / 8.1 / 10 / 11 targets."));
  line(tr("Windows PowerShell"),f.psReady?tr("5.1 or later found"):tr("Required component missing or too old"),tr("Detected: ")+f.ps+tr(". The optional clock function requires Windows PowerShell 5.1; Windows 7 SP1 and Windows 8.1 may need WMF 5.1. Windows 8.0 requires newer Windows for the optional clock prerequisites."));
  line(tr(".NET Framework"),f.netReady?tr("4.5.2 or later found"):tr("4.5.2 or later not confirmed"),tr("Required by the optional clock scripting components. Legacy Windows requires separate prerequisite and certificate checks."));
  line(tr("Program update helper"),QFileInfo(root+"/FTFlow-Update.exe").isFile()?tr("Present"):tr("Missing"));line(tr("Clock helper"),QFileInfo(root+"/FTFlow-Time.exe").isFile()?tr("Present"):tr("Missing"));
  line(tr("Windows trust and protection"),tr("Not certified by this check"),tr("File presence and successful connections do not prove antivirus approval or a trusted Authenticode signature. A recognized publisher certificate is still needed for code signing. Existing signed-update verification remains separate. Never disable protection just to pass these checks."));
  return f;
 }
 void start(){if(busy)return;if(hooks.allowed&&!hooks.allowed()){line(tr("Checks"),tr("Waiting"),tr("Turn PTT OFF and finish transmission first."));return;}++generation;busy=true;run->setEnabled(false);const Facts f=local();
  line(tr("Network checks"),tr("Running"),tr("Program updates use HTTPS. Internet time uses outgoing UDP 123. A failed connection may involve DNS, certificates, proxy, router, provider or local protection; no cause is assumed."));
  invoke("FTFlow-Update.exe",{"--check",QString::number(FTFLOW_REVISION)},14000,[this,f](Reply r){
   if(r.ok&&r.data.value("revision").isDouble()&&r.data.value("revision").toInt()>=0)line(tr("Program update connection"),tr("Available"),tr("Update server responded. No update was downloaded or installed."));
   else line(tr("Program update connection"),tr("Not confirmed"),updateFailure(r.ok?"invalid_response":r.kind,r.detail));clockChecks(f);
  });
 }
 void cancel(){if(closing)return;closing=true;++generation;deadline.stop();if(busy&&hooks.cancel)hooks.cancel();if(process){auto p=process.data();process=nullptr;p->disconnect(this);p->setParent(nullptr);connect(p,QOverload<int,QProcess::ExitStatus>::of(&QProcess::finished),p,&QObject::deleteLater);p->kill();if(p->state()==QProcess::NotRunning)p->deleteLater();}busy=false;}
};
}
#endif

#endif // Linux platform implementation
