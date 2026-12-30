// Native Linux sound output for the existing RTTY/PSK/Olivia/Audio-CW worker.
// GPL-3.0-or-later. All devices are opened only by the explicit Send handshake.
#pragma once
#include "rtty_audio.h"
#include <alsa/asoundlib.h>
#include <pulse/pulseaudio.h>
#include <QElapsedTimer>
#include <QThread>
#include <QRegularExpression>
#include <cerrno>
namespace FtRtty148 {
inline QString alsaDeviceLinux(QString name){
 const auto match=QRegularExpression("card\\s+(\\d+).*device\\s+(\\d+)",QRegularExpression::CaseInsensitiveOption).match(name);
 if(match.hasMatch())return "plughw:"+match.captured(1)+","+match.captured(2);
 if(name.startsWith("hw:"))name="plug"+name;return name;
}
class AlsaSinkLinux final:public AudioSink {
 snd_pcm_t*pcm=nullptr;qint64 submitted=0,played=0;
 bool fail(int code,QString&e){e=QStringLiteral("Linux audio: ")+QString::fromLocal8Bit(snd_strerror(code));return false;}
 void progress(){snd_pcm_sframes_t delay=0;if(pcm&&snd_pcm_delay(pcm,&delay)>=0){qint64 n=qBound<qint64>(played,submitted-qMax<qint64>(0,delay),submitted);if(n>played){played=n;notifyPlayed(n);}}}
public:
 ~AlsaSinkLinux()override{close();}
 bool open(const QString&device,QString&e)override{
  close();submitted=played=0;QString name=device.trimmed();
  if(name.isEmpty()||name.startsWith("pulse:")||name.contains("TCI")||name.contains("Flex")){e=QStringLiteral("Choose a Linux ALSA or PulseAudio output in Sound Settings.");return false;}
  // ALSA plug converts the fixed 48k mono S16 stream to the selected USB card.
  // It never falls back to another card if the requested card is unavailable.
  name=alsaDeviceLinux(name);
  int r=snd_pcm_open(&pcm,name.toUtf8().constData(),SND_PCM_STREAM_PLAYBACK,SND_PCM_NONBLOCK);
  if(r<0)return fail(r,e);
  r=snd_pcm_set_params(pcm,SND_PCM_FORMAT_S16_LE,SND_PCM_ACCESS_RW_INTERLEAVED,1,OutputSampleRate206,1,80000);
  if(r<0){close();return fail(r,e);}return true;
 }
 bool write(const std::int16_t*data,std::size_t count,const std::atomic_bool&stop,QString&e)override{
  if(!pcm){e="The Linux audio output is closed.";return false;}QElapsedTimer deadline;deadline.start();
  while(count&&!stop.load()){
   auto n=snd_pcm_writei(pcm,data,count);
   if(n>0){submitted+=n;data+=n;count-=std::size_t(n);deadline.restart();progress();continue;}
   if(n<0&&n!=-EAGAIN&&n!=-EINTR)return fail(int(n),e);
   if(deadline.elapsed()>3000){e="The Linux audio device stopped responding.";return false;}
   int r=snd_pcm_wait(pcm,20);if(r<0&&r!=-EINTR)return fail(r,e);progress();
  }return !stop.load();
 }
 bool drain(const std::atomic_bool&stop,QString&e)override{
  if(!pcm){e="The Linux audio output is closed.";return false;}QElapsedTimer deadline;deadline.start();
  while(!stop.load()){
   int r=snd_pcm_drain(pcm);if(r==0){played=submitted;notifyPlayed(played);return true;}
   if(r!=-EAGAIN&&r!=-EINTR)return fail(r,e);
   if(deadline.elapsed()>3000){e="Linux audio did not finish within three seconds.";return false;}
   progress();QThread::msleep(5);
  }return false;
 }
 void close()override{if(pcm){snd_pcm_drop(pcm);snd_pcm_close(pcm);pcm=nullptr;}}
};
class PulseSinkLinux final:public AudioSink {
 pa_mainloop*loop=nullptr;pa_context*context=nullptr;pa_stream*stream=nullptr;qint64 submitted=0,played=0;
 bool fail(QString&e){e="PulseAudio/PipeWire: "+QString::fromUtf8(pa_strerror(context?pa_context_errno(context):PA_ERR_CONNECTIONREFUSED));return false;}
 bool pump(QString&e){int result=0;if(!loop||pa_mainloop_iterate(loop,0,&result)<0)return fail(e);
  if(!context||!PA_CONTEXT_IS_GOOD(pa_context_get_state(context)))return fail(e);
  if(stream&&!PA_STREAM_IS_GOOD(pa_stream_get_state(stream)))return fail(e);return true;}
 void progress(){pa_usec_t latency=0;int negative=0;if(stream&&pa_stream_get_latency(stream,&latency,&negative)==0&&!negative){
  qint64 pending=qint64((latency*OutputSampleRate206+999999)/1000000);qint64 n=qBound<qint64>(played,submitted-pending,submitted);if(n>played){played=n;notifyPlayed(n);}
 }}
public:
 ~PulseSinkLinux()override{close();}
 bool open(const QString&device,QString&e)override{
  close();submitted=played=0;QString name=device.mid(7).trimmed();if(!device.startsWith("pulse: ")||name.isEmpty()){e="Choose a PulseAudio output in Sound Settings.";return false;}
  loop=pa_mainloop_new();if(!loop){e="Could not prepare the Linux audio event loop.";return false;}
  context=pa_context_new(pa_mainloop_get_api(loop),"FTFlow Linux preview");
  if(!context||pa_context_connect(context,nullptr,PA_CONTEXT_NOAUTOSPAWN,nullptr)<0)return fail(e);
  QElapsedTimer deadline;deadline.start();while(pa_context_get_state(context)!=PA_CONTEXT_READY){if(!pump(e))return false;if(deadline.elapsed()>5000){e="The Linux audio server did not respond.";return false;}QThread::msleep(2);}
  pa_sample_spec spec{PA_SAMPLE_S16LE,OutputSampleRate206,1};stream=pa_stream_new(context,"FTFlow transmit",&spec,nullptr);if(!stream)return fail(e);
  pa_buffer_attr attr{9600,3840,UINT32_MAX,960,UINT32_MAX};QByteArray target=name.toUtf8();
  auto flags=pa_stream_flags_t(PA_STREAM_ADJUST_LATENCY|PA_STREAM_AUTO_TIMING_UPDATE);
  if(pa_stream_connect_playback(stream,name=="default"?nullptr:target.constData(),&attr,flags,nullptr,nullptr)<0)return fail(e);
  while(pa_stream_get_state(stream)!=PA_STREAM_READY){if(!pump(e))return false;if(deadline.elapsed()>5000){e="The selected Linux output did not become ready.";return false;}QThread::msleep(2);}return true;
 }
 bool write(const std::int16_t*data,std::size_t count,const std::atomic_bool&stop,QString&e)override{
  if(!stream){e="The Linux audio output is closed.";return false;}QElapsedTimer deadline;deadline.start();
  while(count&&!stop.load()){
   if(!pump(e))return false;std::size_t available=pa_stream_writable_size(stream);if(available==std::size_t(-1))return fail(e);
   std::size_t n=std::min(count,available/2);if(n){if(pa_stream_write(stream,data,n*2,nullptr,0,PA_SEEK_RELATIVE)<0)return fail(e);submitted+=qint64(n);data+=n;count-=n;deadline.restart();}
   else{if(deadline.elapsed()>3000){e="The Linux audio server stopped consuming samples.";return false;}QThread::msleep(2);}progress();
  }return !stop.load();
 }
 bool drain(const std::atomic_bool&stop,QString&e)override{
  if(!stream){e="The Linux audio output is closed.";return false;}
  struct Done{bool ready=false,ok=false;}done;
  auto op=pa_stream_drain(stream,[](pa_stream*,int ok,void*data){auto d=static_cast<Done*>(data);d->ok=ok!=0;d->ready=true;},&done);
  if(!op)return fail(e);QElapsedTimer deadline;deadline.start();bool good=true;
  while(!done.ready&&!stop.load()){if(!pump(e)){good=false;break;}if(deadline.elapsed()>3000){e="Linux audio did not finish within three seconds.";good=false;break;}progress();QThread::msleep(2);}
  if(!done.ready)pa_operation_cancel(op);pa_operation_unref(op);
  if(!good||stop.load())return false;if(!done.ok)return fail(e);played=submitted;notifyPlayed(played);return true;
 }
 void close()override{
  if(stream){pa_stream_disconnect(stream);pa_stream_unref(stream);stream=nullptr;}
  if(context){pa_context_disconnect(context);pa_context_unref(context);context=nullptr;}
  if(loop){pa_mainloop_free(loop);loop=nullptr;}
 }
};
class LinuxSink final:public AudioSink {
 std::unique_ptr<AudioSink> backend;
public:
 bool open(const QString&device,QString&e)override{close();if(device.startsWith("pulse: "))backend.reset(new PulseSinkLinux);else backend.reset(new AlsaSinkLinux);backend->onPlayed([this](qint64 n){notifyPlayed(n);});return backend->open(device,e);}
 bool write(const std::int16_t*d,std::size_t n,const std::atomic_bool&s,QString&e)override{if(!backend){e="The Linux audio output is closed.";return false;}return backend->write(d,n,s,e);}
 bool drain(const std::atomic_bool&s,QString&e)override{if(!backend){e="The Linux audio output is closed.";return false;}return backend->drain(s,e);}
 void close()override{if(backend){backend->onPlayed({});backend->close();backend.reset();}}
 ~LinuxSink()override{close();}
};
}
