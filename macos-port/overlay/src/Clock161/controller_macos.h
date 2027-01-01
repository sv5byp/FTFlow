// Read-only macOS clock integration; operating-system settings own correction.
#pragma once
#include <QObject>
#include <QMenu>
#include <QAction>
#include <QJsonObject>
#include <functional>
namespace FtClock161 {
using Completion=std::function<void(bool,bool)>;
struct Hooks {std::function<bool()>transmitting;std::function<qint64()>now;std::function<void(QString,Completion)>execute;std::function<void(QString,std::function<void(QJsonObject)>)>detailed;std::function<void()>cancel;};
inline QString currentSid(){return {};}
class Controller final:public QObject {
public:
 Controller(QMenu*features,const QString&,Hooks,QObject*parent):QObject(parent){
  setObjectName("ftflowClock161");auto menu=features->addMenu(tr("Clock synchronization"));menu->setObjectName("ftflowClockMenu161");
  auto status=menu->addAction(tr("Clock correction is managed by macOS"));status->setEnabled(false);status->setToolTip(tr("Use Date & Time in macOS System Settings. FTFlow does not change the clock or independently measure its time error."));
 }
 void poll(){}
};
}
