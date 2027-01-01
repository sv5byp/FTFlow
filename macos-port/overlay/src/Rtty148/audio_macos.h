// Native CoreAudio through PortAudio for the existing RTTY/PSK/Olivia/CW worker.
// GPL-3.0-or-later. Callback never calls Qt, allocates memory or controls PTT.
#pragma once
#include "rtty_audio.h"
#include <portaudio.h>
#include <QElapsedTimer>
#include <QThread>
#include <array>
#include <cmath>
#include <mutex>
#include <cstring>
namespace FtRtty148 {
struct MacAudioApi {
 decltype(&Pa_Initialize)initialize=Pa_Initialize;decltype(&Pa_Terminate)terminate=Pa_Terminate;
 decltype(&Pa_GetDeviceCount)count=Pa_GetDeviceCount;decltype(&Pa_GetDeviceInfo)info=Pa_GetDeviceInfo;
 decltype(&Pa_GetDefaultOutputDevice)defaultOutput=Pa_GetDefaultOutputDevice;
 decltype(&Pa_OpenStream)open=Pa_OpenStream;decltype(&Pa_StartStream)start=Pa_StartStream;
 decltype(&Pa_AbortStream)abort=Pa_AbortStream;decltype(&Pa_CloseStream)close=Pa_CloseStream;
 decltype(&Pa_GetStreamTime)time=Pa_GetStreamTime;decltype(&Pa_IsStreamActive)active=Pa_IsStreamActive;
};
class MacAudioSink final:public AudioSink {
 MacAudioApi api;PaStream*stream=nullptr;bool initialized=false;std::mutex mutex;
 std::array<std::int16_t,48000>ring{};quint64 written=0,consumed=0,played=0;double tail=0;
 static int callback(const void*,void*out,unsigned long frames,const PaStreamCallbackTimeInfo*t,PaStreamCallbackFlags,void*user){
  auto self=static_cast<MacAudioSink*>(user);auto dst=static_cast<std::int16_t*>(out);std::fill(dst,dst+frames,0);
  std::lock_guard<std::mutex>lock(self->mutex);const auto n=std::min<quint64>(frames,self->written-self->consumed);
  for(quint64 i=0;i<n;++i)dst[i]=self->ring[(self->consumed+i)%self->ring.size()];self->consumed+=n;
  if(n)self->tail=t->outputBufferDacTime+double(n)/48000.;return paContinue;
 }
 bool error(PaError code,QString&e){e=QStringLiteral("macOS audio: ")+QString::fromUtf8(Pa_GetErrorText(code));return false;}
 void progress(){
  quint64 n=0;{std::lock_guard<std::mutex>lock(mutex);const double pending=std::max(0.,tail-api.time(stream))*48000.;n=consumed-std::min<quint64>(consumed,quint64(std::ceil(pending)));}
  n=std::max(played,n);if(n>played){played=n;notifyPlayed(qint64(n));}
 }
public:
 explicit MacAudioSink(MacAudioApi a=MacAudioApi()):api(a){}
 ~MacAudioSink()override{close();}
 bool open(const QString&device,QString&e)override{
  close();written=consumed=played=0;tail=0;auto result=api.initialize();if(result<0)return error(result,e);initialized=true;
  QString name=device.trimmed();PaDeviceIndex selected=paNoDevice;
  if(name.isEmpty()||name=="default"||name.startsWith("default:"))selected=api.defaultOutput();
  else{const int count=api.count();if(count<0){close();return error(count,e);}for(int i=0;i<count;++i){const auto info=api.info(i);if(info&&info->maxOutputChannels>0&&name==QString::fromUtf8(info->name)){selected=i;break;}}}
  const auto info=selected==paNoDevice?nullptr:api.info(selected);
  if(!info||info->maxOutputChannels<1){e=QStringLiteral("The selected macOS audio output is unavailable. Select the radio output in Sound Settings.");close();return false;}
  PaStreamParameters output{};output.device=selected;output.channelCount=1;output.sampleFormat=paInt16;output.suggestedLatency=info->defaultLowOutputLatency;
  result=api.open(&stream,nullptr,&output,48000,480,paClipOff,&callback,this);
  if(result<0){close();return error(result,e);}result=api.start(stream);if(result<0){close();return error(result,e);}return true;
 }
 bool write(const std::int16_t*data,std::size_t count,const std::atomic_bool&stop,QString&e)override{
  if(!stream){e="The macOS audio output is closed.";return false;}QElapsedTimer deadline;deadline.start();
  while(count&&!stop.load()){
   std::size_t n=0;{std::lock_guard<std::mutex>lock(mutex);n=std::min<std::size_t>(count,ring.size()-std::size_t(written-consumed));for(std::size_t i=0;i<n;++i)ring[(written+i)%ring.size()]=data[i];written+=n;}
   if(n){data+=n;count-=n;deadline.restart();}else{if(api.active(stream)!=1){e="The selected macOS audio output stopped.";return false;}if(deadline.elapsed()>3000){e="The macOS audio output stopped consuming samples.";return false;}QThread::msleep(2);}progress();
  }return !stop.load();
 }
 bool drain(const std::atomic_bool&stop,QString&e)override{
  if(!stream){e="The macOS audio output is closed.";return false;}QElapsedTimer deadline;deadline.start();
  while(!stop.load()){
   progress();bool done=false;{std::lock_guard<std::mutex>lock(mutex);done=consumed==written&&api.time(stream)>=tail;}if(done){played=written;notifyPlayed(qint64(played));return true;}
   if(api.active(stream)!=1){e="The macOS audio output stopped before the message finished.";return false;}
   if(deadline.elapsed()>4000){e="The macOS audio output did not finish in time.";return false;}QThread::msleep(2);
  }return false;
 }
 void close()override{if(stream){api.abort(stream);api.close(stream);stream=nullptr;}if(initialized){api.terminate();initialized=false;}}
};
}
