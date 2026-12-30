#if defined(__linux__)
#include "updates_linux.h"
#else
#ifndef FTFLOW_UPDATES138_H
#define FTFLOW_UPDATES138_H
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QDir>
#include <QDateTime>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMenu>
#include <QMessageBox>
#include <QPointer>
#include <QProcess>
#include <QProgressDialog>
#include <QSettings>
#include <QTimer>
#include <functional>
#include "config.h"
#include "Install236/failures236.h"
#include <QFileInfo>

// The helper performs signed downloads/transactions off the UI thread.
// Its only permitted program targets are the main EXE and the updater EXE.
class FtFlowUpdates138 : public QObject {
    QWidget *window;
    std::function<bool()> idle;
    QSettings settings;
    QAction *checkAction;
    QAction *startupAction;
    QTimer pending;
    QPointer<QProcess> process;
    QPointer<QProgressDialog> progress;
    int offered=0, downloaded=0;
    QString stage;
    bool cancelled=false, committed=false;
    void discardStage() {stage.clear();downloaded=0;pending.stop();checkAction->setText(tr("Check for updates"));}
    QString helper() const { return QCoreApplication::applicationDirPath()+"/FTFlow-Update.exe"; }
    static bool marker(const QString &folder,const QString &name,const QString &token) {
        QFile file(folder+"/"+name);
        return file.open(QIODevice::WriteOnly|QIODevice::Truncate) && file.write(token.toUtf8())==token.toUtf8().size() && file.flush();
    }
    void log(const QString &message) {
        QFile file(QCoreApplication::applicationDirPath()+"/ftflow-update.log");
        if(file.open(QIODevice::Append|QIODevice::Text))file.write((QDateTime::currentDateTimeUtc().toString(Qt::ISODate)+" "+message+"\n").toUtf8());
    }
    void launch(const QStringList &arguments,int timeout,std::function<void(const QJsonObject &)> done,bool manual) {
        if(process)return;
        cancelled=false;
        auto *child=new QProcess(this); process=child;
        auto *deadline=new QTimer(child);deadline->setSingleShot(true);
        connect(deadline,&QTimer::timeout,child,[child]{child->setProperty("timeout236",true);child->kill();});
        auto finish=[this,child,deadline,done,manual,arguments](bool exited,int code){
            if(process!=child)return;
            deadline->stop();process=nullptr;
            const QByteArray output=child->readAllStandardOutput();
            const QJsonDocument document=output.size()<=16384?QJsonDocument::fromJson(output):QJsonDocument();
            const QJsonObject result=document.object();
            const bool ok=exited && code==0 && result.value("ok").toBool();
            if(progress){progress->disconnect(this);progress->close();progress->deleteLater();progress=nullptr;}
            child->deleteLater();
            if(cancelled)return;
            if(!ok){
                if(arguments.value(0)=="--arm")discardStage();
                log(QString::fromUtf8(output.left(16000)));
                QString kind="reported_failure";if(!QFileInfo(helper()).isFile())kind="helper_missing";else if(child->property("timeout236").toBool())kind="request_timeout";else if(child->error()==QProcess::FailedToStart)kind="helper_start_failed";else if(result.isEmpty())kind="invalid_response";
                const QString detail=FtChecks236::updateFailure(kind,result.value("error").toString());log(kind+": "+detail);
                if(manual){QMessageBox message(QMessageBox::Warning,tr("FTflow update"),tr("The update could not be completed. Your current version was kept.")+"\n\n"+detail,QMessageBox::Ok,window);message.setTextFormat(Qt::PlainText);message.exec();}
                checkAction->setEnabled(true);return;
            }
            done(result);
        };
        connect(child,QOverload<int,QProcess::ExitStatus>::of(&QProcess::finished),this,[finish](int code,QProcess::ExitStatus status){finish(status==QProcess::NormalExit,code);});
        connect(child,&QProcess::errorOccurred,this,[finish](QProcess::ProcessError error){if(error==QProcess::FailedToStart)finish(false,-1);});
        if(arguments.value(0)=="--prepare-progress"){
            auto buffer=new QByteArray;
            connect(child,&QProcess::readyReadStandardError,this,[this,child,buffer]{
                buffer->append(child->readAllStandardError());
                if(buffer->size()>4096){buffer->clear();return;}
                int end;
                while((end=buffer->indexOf('\n'))>=0){
                    QByteArray line=buffer->left(end).trimmed();buffer->remove(0,end+1);
                    auto fields=line.split(' ');if(fields.size()!=3||fields[0]!="FTFLOW_PROGRESS293"||!progress)continue;
                    bool a=false,b=false;qint64 received=fields[1].toLongLong(&a),total=fields[2].toLongLong(&b);
                    if(!a||!b||received<0||total< -1||total>134217728||received>134217728||(total>=0&&received>total))continue;
                    if(total>0&&received<total){progress->setRange(0,100);progress->setValue(int(received*100/total));
                        progress->setLabelText(tr("Downloading update: %1 / %2 MB").arg(received/1048576.,0,'f',1).arg(total/1048576.,0,'f',1));}
                    else {progress->setRange(0,0);progress->setLabelText(total>0?tr("Download complete. Verifying the update..."):tr("Downloading update: %1 MB").arg(received/1048576.,0,'f',1));}
                }
            });
            connect(child,&QObject::destroyed,this,[buffer]{delete buffer;});
        }
        child->setWorkingDirectory(QCoreApplication::applicationDirPath());
        child->start(helper(),arguments);deadline->start(timeout);
    }
    void offer() {
        if(!offered || !idle())return;
        pending.stop();const int revision=offered;offered=0;
        QMessageBox question(QMessageBox::Question,tr("FTflow update"),
            tr("FTflow r%1 is available. Download and install it?\n\nInstallation waits until PTT is OFF and Now/Queue are empty. The program then restarts. Settings and contacts are kept.").arg(revision),QMessageBox::Yes|QMessageBox::No,window);
        question.setDefaultButton(QMessageBox::No);
        auto *skip=new QCheckBox(tr("Skip this version"),&question);skip->setChecked(true);question.setCheckBox(skip);
        if(question.exec()!=QMessageBox::Yes){if(skip->isChecked())settings.setValue("skip_revision",revision);checkAction->setEnabled(true);return;}
        progress=new QProgressDialog(tr("Downloading and verifying the update..."),tr("Cancel"),0,0,window);
        progress->setWindowTitle(tr("FTflow update"));progress->setStyleSheet("QProgressBar { border: 1px solid #718096; background: #18212b; color: white; text-align: center; min-height: 18px; } QProgressBar::chunk { background: #27b4df; }");progress->setWindowModality(Qt::NonModal);progress->setAutoClose(false);progress->setAutoReset(false);
        connect(progress,&QProgressDialog::canceled,this,[this]{cancelled=true;if(process)process->kill();checkAction->setEnabled(true);});
        progress->show();
        launch({"--prepare-progress",QString::number(revision)},35*60*1000,[this,revision](const QJsonObject &result){
            QString folder=result.value("stage").toString();
            if(result.value("revision").toInt()!=revision || !QDir::isAbsolutePath(folder) || !QFile::exists(folder+"/update.sig")){checkAction->setEnabled(true);return;}
            stage=folder;downloaded=revision;
            checkAction->setText(tr("Install downloaded update"));checkAction->setEnabled(true);
            pending.start();tryInstall();
        },true);
    }
    void tryInstall() {
        if(stage.isEmpty() || process || !idle())return;
        pending.stop();checkAction->setEnabled(false);
        launch({"--arm",stage,QString::number(QCoreApplication::applicationPid()),QString::number(FTFLOW_REVISION)},18000,[this](const QJsonObject &result){
            const QString token=result.value("token").toString();
            if(result.value("stage").toString()!=stage || result.value("revision").toInt()!=downloaded || token.size()!=32 || !idle()){
                marker(stage,"abort.txt",token);discardStage();checkAction->setEnabled(true);return;
            }
            window->setEnabled(false);
            if(!marker(stage,"commit.txt",token)){window->setEnabled(true);marker(stage,"abort.txt",token);discardStage();checkAction->setEnabled(true);return;}
            committed=true;
            if(!window->close()){committed=false;marker(stage,"abort.txt",token);discardStage();window->setEnabled(true);checkAction->setEnabled(true);}
        },true);
    }
public:
    FtFlowUpdates138(QWidget *parent,QMenu *menu,std::function<bool()> canInstall)
        : QObject(parent),window(parent),idle(canInstall),settings(QCoreApplication::applicationDirPath()+"/settings/ftflow_updates.ini",QSettings::IniFormat) {
        setObjectName("ftflowProgramUpdates");
        menu->addSeparator();
        checkAction=menu->addAction(tr("Check for updates"));checkAction->setObjectName("ftflowCheckUpdates");
        startupAction=menu->addAction(tr("Check at startup"));startupAction->setObjectName("ftflowCheckUpdatesAtStartup");
        checkAction->setToolTip(tr("Check the official update server. If this fails, use Features > Installation and update checks to distinguish missing files, helper startup errors and network failures."));
        startupAction->setToolTip(tr("Check for a newer release when FTFlow starts. Your choice is saved. Installation still requires your acceptance and an idle station."));
        startupAction->setCheckable(true);startupAction->setChecked(settings.value("check_at_startup",true).toBool());
        connect(startupAction,&QAction::toggled,this,[this](bool checked){settings.setValue("check_at_startup",checked);settings.sync();});
        connect(checkAction,&QAction::triggered,this,[this]{check(true);});
        pending.setInterval(1000);connect(&pending,&QTimer::timeout,this,[this]{if(!stage.isEmpty())tryInstall();else offer();});
        if(startupAction->isChecked() && !qEnvironmentVariableIsSet("FTFLOW_DISABLE_UPDATE_CHECKS"))QTimer::singleShot(3000,this,[this]{if(startupAction->isChecked())check(false);});
    }
    ~FtFlowUpdates138() override {if(process){process->disconnect(this);process->kill();process->waitForFinished(1000);} }
    void check(bool manual) {
        if(process)return;
        if(!stage.isEmpty()){if(!idle()&&manual)QMessageBox::information(window,tr("FTflow update"),tr("The update is ready. Finish or clear Now/Queue and turn PTT OFF to install it."));tryInstall();return;}
        checkAction->setEnabled(false);
        launch({"--check",QString::number(FTFLOW_REVISION)},12000,[this,manual](const QJsonObject &result){
            const int revision=result.value("revision").toInt();checkAction->setEnabled(true);
            if(revision<=FTFLOW_REVISION){if(manual)QMessageBox::information(window,tr("FTflow update"),tr("You are using the latest available version."));return;}
            if(!manual && settings.value("skip_revision",0).toInt()==revision)return;
            offered=revision;pending.start();offer();
        },manual);
    }
    // Returns 0 normally, 1 when recovery has been handed off, -1 on error.
    // Called before constructing any radio/audio controller.
    static int recoverBeforeRadio() {
        const QString root=QCoreApplication::applicationDirPath();
        if(!QFile::exists(root+"/.ftflow-update-pending.txt"))return 0;
        QProcess helper;
        helper.start(root+"/FTFlow-Update.exe",{"--recover",QString::number(QCoreApplication::applicationPid()),QString::number(FTFLOW_REVISION)});
        if(helper.waitForFinished(18000) && helper.exitStatus()==QProcess::NormalExit && helper.exitCode()==0){
            const QJsonObject result=QJsonDocument::fromJson(helper.readAllStandardOutput()).object();
            const QString folder=result.value("stage").toString(),token=result.value("token").toString();
            if(result.value("ok").toBool() && QDir::isAbsolutePath(folder) && token.size()==32 && marker(folder,"commit.txt",token))return 1;
        }
        QMessageBox::critical(nullptr,tr("FTflow update"),tr("An interrupted update needs recovery. Keep the update-backups folder and restore the previous program before using the radio."));return -1;
    }
};
#endif

#endif
