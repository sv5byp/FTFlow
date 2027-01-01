// Installed Linux data separation. GPL-3.0-or-later.
#pragma once
#include <QCoreApplication>
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QLockFile>
namespace FtFlowPaths {
inline QString assets(){
#ifdef Q_OS_MAC
 return QDir(QCoreApplication::applicationDirPath()).absoluteFilePath("../Resources");
#else
 return QCoreApplication::applicationDirPath();
#endif
}
inline QString dataRoot(){
#ifdef Q_OS_LINUX
 QString base=QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
 if(!QDir::isAbsolutePath(base))base=QDir::homePath()+"/.local/share";
 return QDir(base).filePath("ftflow");
#elif defined(Q_OS_MAC)
 const int closeMs=qEnvironmentVariableIntValue("FTFLOW_MAC_TEST_AUTOCLOSE_MS");const QString test=qEnvironmentVariable("FTFLOW_MAC_TEST_DATA_ROOT");
 if(closeMs>=1000&&closeMs<=30000&&QDir::isAbsolutePath(test))return test;
 return QDir(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)).filePath("FTFlow");
#else
 return QCoreApplication::applicationDirPath();
#endif
}
inline bool initialize(QString&error){
#if defined(Q_OS_LINUX) || defined(Q_OS_MAC)
 const QString root=dataRoot();const bool existed=QFileInfo(root).exists();
 if(!QDir().mkpath(root)){error="Cannot create the personal FTFlow data folder: "+root;return false;}
 if(!existed)QFile::setPermissions(root,QFile::ReadOwner|QFile::WriteOwner|QFile::ExeOwner);
 QLockFile lock(root+"/.initialize.lock");if(!lock.tryLock(3000)){error="Another FTFlow instance is preparing this user profile.";return false;}
 for(const char*part:{"settings","settings/database","log"})if(!QDir().mkpath(root+"/"+part)){error="Cannot create the personal FTFlow settings/log folder.";return false;}
 auto create=[&](const QString&name,const QByteArray&bytes){QString path=root+"/"+name;if(QFileInfo::exists(path))return true;QSaveFile out(path);return out.open(QIODevice::WriteOnly)&&out.write(bytes)==bytes.size()&&out.commit();};
#ifdef Q_OS_MAC
 const QByteArray firstSettings="[ms_settings]\ndefault_w=1400\ndefault_h=740\nmod_identifaer=11\ndefault_band=8\ndefault_mon_startup=0\ncom_port_name=None\ncom_port_name2=None\n";
 const QByteArray firstWaterfall="[waterfall]\nview=3D\nsurface189=true\nheight=180\n";
#else
 const QByteArray firstSettings="[ms_settings]\ndefault_w=1200\ndefault_h=800\nmod_identifaer=11\ndefault_band=8\ndefault_mon_startup=0\ncom_port_name=None\ncom_port_name2=None\n";
 const QByteArray firstWaterfall="[waterfall]\nview=3D\nsurface189=true\n";
#endif
 if(!create("settings/ms_start","def_lang=0\ndef_style=1\n")||
    !create("settings/ms_settings",firstSettings)||
    !create("settings/ftflow_waterfall.ini",firstWaterfall)){
  error="Cannot save the first-use FTFlow profile. Check free space and folder permissions.";return false;
 }
#ifdef Q_OS_MAC
 // Seed the distributed country database only when no personal copy exists.
 QFile countries(assets()+"/settings/database/cty.dat");
 if(!QFileInfo::exists(root+"/settings/database/cty.dat")&&countries.open(QIODevice::ReadOnly)&&!create("settings/database/cty.dat",countries.readAll())){error="Cannot initialize the FTFlow country database.";return false;}
#endif
 // Read-only installed help remains outside the writable profile. Existing
 // user-owned help copies/links are preserved, as are all settings and QSO logs.
 for(const char*part:{"settings/resources","help"}){
  const QString target=root+"/"+part,source=assets()+"/"+part;
  if(QFileInfo::exists(source)&&!QFileInfo::exists(target)&&!QFileInfo(target).isSymLink()&&!QFile::link(source,target)){
   error="Cannot connect installed FTFlow help resources to the user profile.";return false;
  }
 }
#else
 Q_UNUSED(error);
#endif
 return true;
}
}
