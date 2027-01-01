// FTFlow serial open diagnostics. GPL-3.0-or-later.
#pragma once
#include <QCoreApplication>
#include <QString>
#include <functional>
#if defined(__linux__) || defined(__APPLE__)
#include <cerrno>
#include <cstring>
#endif
namespace SerialOpen295 {
inline QString reason(unsigned long code){
#if defined(__linux__) || defined(__APPLE__)
#if defined(__APPLE__)
 QString s=QCoreApplication::translate("HvRigControl","macOS could not open this serial port. Check its USB device path, driver and other radio applications.");
#else
 QString s=QCoreApplication::translate("HvRigControl","Linux could not open this serial port. Check its device path, dialout permissions and other radio applications.");
#endif
 if(code)s+=" "+QString::fromLocal8Bit(std::strerror(int(code)))+QCoreApplication::translate("HvRigControl"," (system error %1)").arg(code);
#else
 const char *text=code==5?"Access denied. Another application may be using this port.":
 code==32?"Port is already in use by another application.":
 (code==2||code==3)?"Port was not found. Check the USB connection and COM number.":
 (code==1167||code==31)?"Device is disconnected or its driver is unavailable.":
 "Windows could not open this port. Check the device and other radio applications.";
 QString s=QCoreApplication::translate("HvRigControl",text);
 if(code)s+=QCoreApplication::translate("HvRigControl"," (Windows error %1)").arg(code);
#endif
 return s;
}
inline QString failure(const QString &port,unsigned long code){
 return QCoreApplication::translate("HvRigControl","Cannot open %1. %2 Close other applications using this port, then retry. No PTT test has started.").arg(port,reason(code));
}
// Reconnect is an explicit action and must never fall through into a PTT test.
inline bool reconnectOnly(bool open,const QString &port,const std::function<void()> &retry){
 if(open)return false;
 if(!port.isEmpty()&&port!="None")retry();
 return true;
}
}
