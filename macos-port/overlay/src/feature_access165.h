#include "ftflow_paths.h"
#ifndef FTFLOW_FEATURE_ACCESS165_H
#define FTFLOW_FEATURE_ACCESS165_H
#include <QSettings>
#include <QCoreApplication>
#include <QFileInfo>
#include <QCryptographicHash>
#include <QDateTime>
namespace FeatureAccess165 {
inline qint64 duration(){return qint64(90)*86400;}
inline QString path(){return FtFlowPaths::dataRoot()+"/settings/ftflow_feature_access.ini";}
inline bool valid(qint64 issued,qint64 expires,qint64 now){return issued>0&&expires>issued&&expires-issued==duration()&&now>=issued&&now<expires;}
inline int level(const QString &file=path(),qint64 now=QDateTime::currentSecsSinceEpoch()){QSettings s(file,QSettings::IniFormat);if(s.value("revoked176",false).toBool())return 0;int l=s.value("level",0).toInt();return l>=1&&l<=2&&valid(s.value("issued_utc",0).toLongLong(),s.value("expires_utc",0).toLongLong(),now)?l:0;}
inline bool save(const QString &file,int l,qint64 issued,qint64 expires){if(l<1||l>2||expires-issued!=duration())return false;QSettings s(file,QSettings::IniFormat);s.setValue("revoked176",false);s.setValue("level",l);s.setValue("issued_utc",issued);s.setValue("expires_utc",expires);s.sync();return s.status()==QSettings::NoError;}
inline int passwordLevel(const QString &password){const QByteArray h=QCryptographicHash::hash(password.toUtf8(),QCryptographicHash::Sha256).toHex();const char *hashes[]={"6a666c5dfe7d280371fab68093ec92cfa6009ece184f2bb36c747acf6eb5f213","236161e650cf9678ece27e7f0d4246992c11b021e52008e21f81f657ccb0f3cf"};for(int i=0;i<2;++i)if(h==hashes[i])return i+1;return 0;}
inline bool reset176(const QString &file=path()){QSettings s(file,QSettings::IniFormat);s.setValue("level",0);s.setValue("issued_utc",0);s.setValue("expires_utc",0);s.setValue("revoked176",true);s.sync();return s.status()==QSettings::NoError;}
inline bool unlock(const QString &password,const QString &file=path()){if(password=="00000000")return reset176(file);int l=passwordLevel(password);qint64 now=QDateTime::currentSecsSinceEpoch();return l&&save(file,l,now,now+duration());}
}
#endif
