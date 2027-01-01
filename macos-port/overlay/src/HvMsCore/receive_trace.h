#include "../ftflow_paths.h"
#ifndef RECEIVE_TRACE_H
#define RECEIVE_TRACE_H

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>

// Called only for band transitions and input failures/recovery, on the GUI thread.
inline void WriteReceiveTrace(QString event)
{
    const QString directory = FtFlowPaths::dataRoot() + "/log";
    if (!QDir().mkpath(directory)) return;
    const QString filename = directory + "/ftflow-receive.log";
    QFile file(filename);
    if (file.size() >= 256 * 1024) {
        const QString previous = filename + ".1";
        if (QFile::exists(previous) && !QFile::remove(previous)) return;
        if (!file.rename(previous)) return;
        file.setFileName(filename);
    }
    if (!file.open(QIODevice::WriteOnly | QIODevice::Append)) return;
    event = event.left(768);
    event.replace('\n', ' ');
    event.replace('\r', ' ');
    const QByteArray line = (QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs)
                            + " r78 " + event + '\n').toUtf8();
    file.write(line);
}

#endif
