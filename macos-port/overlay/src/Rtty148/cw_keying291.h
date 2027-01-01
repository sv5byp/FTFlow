// FTFlow native CW USB keying. GPL-3.0-or-later; no audio device is opened.
#pragma once
#include "rtty_audio.h"
#include <QElapsedTimer>
#include <mutex>
#if defined(Q_OS_WIN)
#include <windows.h>
#include <mmsystem.h>
#endif
namespace NativeCw291 {
class Sink final:public FtRtty148::AudioSink {
 std::function<bool(bool,QString&)> line;std::function<void()> release;
 std::function<qint64()> fakeNow;std::function<void(unsigned long)> fakePause;
 QElapsedTimer clock;quint64 frames=0,base=0;qint64 origin=0;bool keyed=false,opened=false,closed=false;
#if defined(Q_OS_WIN)
 bool timerPeriod=false;
#endif
 qint64 now()const{return fakeNow?fakeNow()-origin:clock.nsecsElapsed();}
 void pause(unsigned long us){if(fakePause)fakePause(us);else QThread::usleep(us);}
 bool state(bool on,QString &error){if(on==keyed)return true;if(!line||!line(on,error))return false;keyed=on;return true;}
public:
 Sink(std::function<bool(bool,QString&)> key,std::function<void()> done={},std::function<qint64()> n={},std::function<void(unsigned long)> p={}):line(key),release(done),fakeNow(n),fakePause(p){}
 ~Sink()override{close();}
 bool open(const QString&,QString &error)override{
  if(opened||closed||!line){error=QStringLiteral("CW keying output is unavailable.");return false;}
  if(!line(false,error))return false;
#if defined(Q_OS_WIN)
  if(!fakeNow){timerPeriod=timeBeginPeriod(1)==TIMERR_NOERROR;if(!timerPeriod){error=QStringLiteral("Could not prepare precise CW timing.");return false;}}
#endif
  opened=true;return true;
 }
 bool write(const std::int16_t *data,std::size_t count,const std::atomic_bool &stop,QString &error)override{
  if(!opened||closed){error=QStringLiteral("CW keying output is closed.");return false;}
  if(!clock.isValid()){clock.start();base=frames;origin=fakeNow?fakeNow():0;}
  std::size_t at=0;
  while(at<count){
   if(stop.load())return false;
   if(data[at]!=0&&data[at]!=32767){error=QStringLiteral("Invalid native CW keying data.");return false;}
   const bool on=data[at]!=0;std::size_t end=at+1;
   while(end<count&&data[end]==data[at])++end;
   const qint64 start=qint64((frames-base)*1000000000ULL/48000);
   if(now()-start>12000000){error=QStringLiteral("CW keying timing was delayed. Transmission stopped.");return false;}
   if(!state(on,error))return false;
   frames+=end-at;const qint64 until=qint64((frames-base)*1000000000ULL/48000);
   while(!stop.load()&&now()<until){const qint64 left=until-now();pause(static_cast<unsigned long>(qMax<qint64>(50,qMin<qint64>(1000,left/1000))));}
   if(stop.load())return false;
   notifyPlayed(qint64(frames));at=end;
  }
  return true;
 }
 bool drain(const std::atomic_bool &stop,QString &error)override{const bool ok=state(false,error);clock.invalidate();return ok&&!stop.load();}
 void close()override{
  if(closed)return;closed=true;QString error;if(line)line(false,error);keyed=false;opened=false;
#if defined(Q_OS_WIN)
  if(timerPeriod){timeEndPeriod(1);timerPeriod=false;}
#endif
  if(release){auto done=release;release={};done();}
 }
};
#if defined(Q_OS_WIN)
// Duplicate only an already-open configured port. Never reopen or change its DCB.
class SerialLease {
 HANDLE handle=INVALID_HANDLE_VALUE;DWORD set=0,clear=0;std::mutex mutex;bool cancelled=false,released=false;std::function<void()> finished;
public:
 explicit SerialLease(std::function<void()> done):finished(done){}
 ~SerialLease(){close();}
 bool attach(qintptr original,int line,QString &error){
  if(line!=0&&line!=1){error=QStringLiteral("Select DTR or RTS for CW keying.");return false;}
  DCB dcb{};dcb.DCBlength=sizeof(dcb);
  if(!GetCommState(reinterpret_cast<HANDLE>(original),&dcb)){error=QStringLiteral("The selected CW port is not available.");return false;}
  // ENABLE is an initial output state, not hardware flow control. Manual keying clears it before authorization.
  if((line==0&&dcb.fDtrControl>DTR_CONTROL_ENABLE)||(line==1&&(dcb.fRtsControl>RTS_CONTROL_ENABLE||dcb.fOutxCtsFlow))){error=QStringLiteral("The selected CW line is used for hardware flow control. Select an unused line.");return false;}
  if(!DuplicateHandle(GetCurrentProcess(),reinterpret_cast<HANDLE>(original),GetCurrentProcess(),&handle,0,FALSE,DUPLICATE_SAME_ACCESS)){error=QStringLiteral("Could not reserve the CW keying port.");return false;}
  set=line?SETRTS:SETDTR;clear=line?CLRRTS:CLRDTR;return true;
 }
 bool key(bool on,QString &error){std::lock_guard<std::mutex> lock(mutex);
  if(handle==INVALID_HANDLE_VALUE||released){error=QStringLiteral("The CW keying port is closed.");return false;}
  if(on&&cancelled){error=QStringLiteral("Radio mode changed or CW keying was cancelled.");return false;}
  if(!EscapeCommFunction(handle,on?set:clear)){error=QStringLiteral("CW keying failed. Check the USB connection.");return false;}return true;
 }
 void cancel(){std::lock_guard<std::mutex> lock(mutex);cancelled=true;if(handle!=INVALID_HANDLE_VALUE&&!released)EscapeCommFunction(handle,clear);}
 void close(){std::function<void()> done;{std::lock_guard<std::mutex> lock(mutex);if(released)return;released=true;cancelled=true;if(handle!=INVALID_HANDLE_VALUE){EscapeCommFunction(handle,clear);CloseHandle(handle);handle=INVALID_HANDLE_VALUE;}done=finished;finished={};}if(done)done();}
};
#endif
}

#if defined(Q_OS_MAC)
#include "cw_serial_macos.h"
#elif defined(Q_OS_LINUX)
#include "cw_serial_linux.h"
#endif
