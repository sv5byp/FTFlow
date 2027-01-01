#include "../ftflow_paths.h"
// FTFlow Auto Call exclusions. GPL-3.0-or-later.
#ifndef AUTO_CALL_EXCLUSIONS285_H
#define AUTO_CALL_EXCLUSIONS285_H
#include <QStringList>
#include <QSet>
#include <QSettings>
#include <QCoreApplication>
#include <QRegularExpression>
namespace AutoCallExclusions285 {
inline QString text(const char *en,const char *el){QSettings s(FtFlowPaths::dataRoot()+"/settings/ms_start",QSettings::IniFormat);return QString::fromUtf8(s.value("def_lang",0).toInt()==16?el:en);}
inline QString normalized(QString s){s=s.trimmed().toUpper();s.remove('<');s.remove('>');return s;}
struct Policy {
 QSet<QString> calls,countries;
 bool blocked(const QString &call,const QString &base,const QString &country)const {
  return calls.contains(normalized(call))||calls.contains(normalized(base))||countries.contains(country.trimmed());
 }
 QStringList callList()const{QStringList out=calls.values();out.sort();return out;}
 QStringList countryList()const{QStringList out=countries.values();out.sort();return out;}
};
}
#endif
