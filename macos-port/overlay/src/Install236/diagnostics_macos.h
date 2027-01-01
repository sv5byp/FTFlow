// macOS preview diagnostics. Read-only; no Windows updater or clock executables.
// GPL-3.0-or-later.
#ifndef FTFLOW_DIAGNOSTICS236_MACOS_H
#define FTFLOW_DIAGNOSTICS236_MACOS_H
#include <QDialog>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QApplication>
#include <QClipboard>
#include <QSysInfo>
#include <QFileInfo>
#include "../Clock161/controller.h"
#include "../ftflow_paths.h"
namespace FtChecks236 {
struct Facts {QString os,ps;bool supported=false,win7=false,win8=false,psReady=false,netReady=false;};
struct Reply {QString kind,detail;QJsonObject data;bool ok=false;};
using Completion=std::function<void(Reply)>;
struct Hooks {std::function<Facts()> environment;std::function<void(QString,QStringList,int,Completion)> execute;std::function<void()> cancel;std::function<bool()> allowed;};
class Dialog:public QDialog {
 QString root;Hooks hooks;bool busy=false;
 void line(const QString&name,const QString&result){report->appendPlainText(name+": "+result+"\n");}
public:
 QPlainTextEdit*report;QPushButton*run,*copy,*closeButton;
 explicit Dialog(QString path,QWidget*parent=nullptr,Hooks h=Hooks()):QDialog(parent),root(FtFlowPaths::assets()),hooks(h){
  setObjectName("installationChecks236");setWindowTitle(tr("macOS installation checks"));resize(790,600);
  auto layout=new QVBoxLayout(this);auto intro=new QLabel(tr("Read-only macOS preview checks. No clock changes, updates, or administrator requests are performed."),this);intro->setWordWrap(true);layout->addWidget(intro);
  report=new QPlainTextEdit(this);report->setReadOnly(true);report->setObjectName("installationReport236");layout->addWidget(report);
  auto row=new QHBoxLayout;run=new QPushButton(tr("Run checks"),this);copy=new QPushButton(tr("Copy report"),this);closeButton=new QPushButton(tr("Close"),this);
  row->addWidget(run);row->addWidget(copy);row->addStretch();row->addWidget(closeButton);layout->addLayout(row);
  connect(run,&QPushButton::clicked,this,[this]{start();});connect(copy,&QPushButton::clicked,this,[this]{QApplication::clipboard()->setText(report->toPlainText());});connect(closeButton,&QPushButton::clicked,this,&QDialog::close);local();
 }
 Facts local(){Facts f;f.os=QSysInfo::prettyProductName()+" / "+QSysInfo::currentCpuArchitecture();report->clear();line(tr("Operating system"),f.os);line(tr("Build"),tr("Experimental macOS branch; not a published macOS release."));
  line(tr("DeepCW model"),QFileInfo(root+"/decoders/e04/model.onnx").isFile()?tr("Present; SHA-256 is checked when the decoder loads"):tr("Missing"));
  line(tr("DeepCW macOS runtime"),QFileInfo(root+"/decoders/e04/runtime/libonnxruntime.1.20.1.dylib").isFile()?tr("Present; SHA-256 is checked when the decoder loads"):tr("Missing"));
  line(tr("Automatic program updates"),tr("The Windows update mechanism is unavailable in this macOS preview."));return f;
 }
 void start(){if(busy)return;if(hooks.allowed&&!hooks.allowed()){line(tr("Checks"),tr("Finish transmission first."));return;}local();busy=true;run->setEnabled(false);
  line(tr("Clock correction"),tr("Managed by macOS; no clock changes or independent time-error measurement were performed."));busy=false;run->setEnabled(true);
 }
 void cancel(){}
};
}
#endif
