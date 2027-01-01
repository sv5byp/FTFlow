#include "../ftflow_paths.h"
#ifndef WORLD83_PREFERENCES_H
#define WORLD83_PREFERENCES_H
#include "world80_map.h"
#include <QSplitter>
#include <QSettings>
#include <QDir>
#include <QFileInfo>
namespace World83Preferences {
inline QString Path(){return FtFlowPaths::dataRoot()+"/settings/ftflow_map.ini";}
inline void Store(World80Map &map,QSplitter &pane,const QString &path=Path()) {
    if(!map.property("world83PreferencesReady").toBool()||map.isHidden())return;
    QDir().mkpath(QFileInfo(path).absolutePath());
    QSettings settings(path,QSettings::IniFormat);
    if(!map.property("map90Detached").toBool())settings.setValue("map/splitter",pane.saveState());
    settings.setValue("map/view",map.viewState());settings.sync();
}
inline void Restore(World80Map &map,QSplitter &pane,const QString &path=Path()) {
    QSettings settings(path,QSettings::IniFormat);
    const QByteArray splitter=settings.value("map/splitter").toByteArray();
    if(!splitter.isEmpty())pane.restoreState(splitter);
    map.restoreViewState(settings.value("map/view").toMap());
    map.setProperty("world83PreferencesReady",true);
}
inline void Bind(World80Map &map,QSplitter &pane,const QString &path=Path()) {
    // Restore after the main-window layout and its existing settings are ready.
    QTimer::singleShot(0,&map,[&map,&pane,path]() {
        Restore(map,pane,path);
        map.setViewSaveHandler([&map,&pane,path]() {Store(map,pane,path);});
    });
    QObject::connect(&pane,&QSplitter::splitterMoved,&map,[&map](int,int){map.queueViewSave();});
}
}
#endif
