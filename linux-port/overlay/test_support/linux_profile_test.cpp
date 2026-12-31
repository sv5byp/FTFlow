#include <QCoreApplication>
#include <QTemporaryDir>
#include <QSettings>
#include <QDebug>
#include "../src/ftflow_paths.h"
int main(int argc,char**argv){
 QCoreApplication app(argc,argv);QTemporaryDir temporary;if(!temporary.isValid())return 1;
 qputenv("XDG_DATA_HOME",temporary.path().toUtf8());QString error;
 if(!FtFlowPaths::initialize(error)){qCritical()<<error;return 2;}
 const QString root=temporary.path()+"/ftflow";
 if(FtFlowPaths::dataRoot()!=root)return 3;
 QFile settings(root+"/settings/ms_settings");if(!settings.open(QIODevice::ReadOnly)||!settings.readAll().contains("mod_identifaer=11"))return 4;settings.close();
 QFile custom(root+"/settings/ftflow_psk.ini");if(!custom.open(QIODevice::WriteOnly)||custom.write("[messages]\nF1=custom memory\n")<1)return 5;custom.close();
 if(!settings.open(QIODevice::WriteOnly)||settings.write("[ms_settings]\nmod_identifaer=13\n")<1)return 6;settings.close();
 QFile log(root+"/log/contacts.adi");if(!log.open(QIODevice::WriteOnly)||log.write("<CALL:4>W1AW<EOR>\n")<1)return 7;log.close();
 if(!FtFlowPaths::initialize(error))return 8;
 if(!settings.open(QIODevice::ReadOnly)||!settings.readAll().contains("mod_identifaer=13"))return 9;
 if(!custom.open(QIODevice::ReadOnly)||!custom.readAll().contains("custom memory"))return 10;
 if(!log.open(QIODevice::ReadOnly)||!log.readAll().contains("W1AW"))return 11;
 qInfo()<<"PASS: first-use FT8 profile and existing settings/F-memory/QSO preservation";return 0;
}
