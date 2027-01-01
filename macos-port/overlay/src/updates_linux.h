// Linux preview has no Windows updater or executable recovery path.
#pragma once
#include <QObject>
#include <QWidget>
#include <QMenu>
#include <QAction>
#include <QMessageBox>
#include <functional>
class FtFlowUpdates138:public QObject {
 QWidget*window;
public:
 FtFlowUpdates138(QWidget*parent,QMenu*menu,std::function<bool()>):QObject(parent),window(parent){setObjectName("ftflowProgramUpdates");menu->addSeparator();auto action=menu->addAction(tr("Linux preview: manual updates"));action->setEnabled(false);action->setToolTip(tr("This experimental Linux build does not use Windows updates. Keep the Windows installation separate."));}
 void check(bool manual){if(manual)QMessageBox::information(window,tr("Linux preview"),tr("No Linux automatic-update channel has been published."));}
 static int recoverBeforeRadio(){return 0;}
};
