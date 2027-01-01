// Linux CW lease: duplicate an open configured descriptor, never reopen/reconfigure.
// GPL-3.0-or-later. ioctl dependency is injectable for offline modem-line tests.
#pragma once
#include <QString>
#include <functional>
#include <mutex>
#include <fcntl.h>
#include <unistd.h>
#include <termios.h>
#include <sys/ioctl.h>
#include <cerrno>
#include <cstring>
#include <climits>
namespace NativeCw291 {
class SerialLease {
 int fd=-1,bit=0;std::mutex mutex;bool cancelled=false,released=false;std::function<void()>finished;
 std::function<int(int,unsigned long,int*)>control;
 bool failure(QString&e){e=QStringLiteral("Linux CW keying: ")+QString::fromLocal8Bit(std::strerror(errno));return false;}
public:
 explicit SerialLease(std::function<void()>done,std::function<int(int,unsigned long,int*)>io={}):finished(done),control(io){if(!control)control=[](int f,unsigned long op,int*v){return ::ioctl(f,op,v);};}
 ~SerialLease(){close();}
 bool attach(qintptr original,int line,QString&e){
  std::lock_guard<std::mutex>lock(mutex);if(fd>=0||released||cancelled){e="The Linux CW lease is already used.";return false;}
  if((line!=0&&line!=1)||original<0||original>INT_MAX){e="Select an open Linux port and DTR or RTS for CW keying.";return false;}
  termios settings{};if(tcgetattr(int(original),&settings)<0)return failure(e);
  if(line==1&&(settings.c_cflag&CRTSCTS)){e="RTS is reserved for hardware flow control. Select an unused CW line.";return false;}
  int state=0;if(control(int(original),TIOCMGET,&state)<0)return failure(e);
  fd=fcntl(int(original),F_DUPFD_CLOEXEC,0);if(fd<0)return failure(e);bit=line?TIOCM_RTS:TIOCM_DTR;
  if(control(fd,TIOCMBIC,&bit)<0){int saved=errno;::close(fd);fd=-1;errno=saved;return failure(e);}return true;
 }
 bool key(bool on,QString&e){std::lock_guard<std::mutex>lock(mutex);if(fd<0||released){e="The Linux CW keying port is closed.";return false;}if(on&&cancelled){e="CW keying was cancelled or the radio mode changed.";return false;}if(control(fd,on?TIOCMBIS:TIOCMBIC,&bit)<0)return failure(e);return true;}
 void cancel(){std::lock_guard<std::mutex>lock(mutex);cancelled=true;if(fd>=0&&!released)control(fd,TIOCMBIC,&bit);}
 void close(){std::function<void()>done;{std::lock_guard<std::mutex>lock(mutex);if(released)return;released=true;cancelled=true;if(fd>=0){control(fd,TIOCMBIC,&bit);::close(fd);fd=-1;}done=finished;finished={};}if(done)done();}
};
}
