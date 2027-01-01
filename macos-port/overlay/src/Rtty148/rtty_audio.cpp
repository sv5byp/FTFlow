#include "rtty_audio.h"
#include <QElapsedTimer>
#if defined(Q_OS_WIN)
#include <windows.h>
#include <mmsystem.h>
#endif
#if defined(Q_OS_MAC)
#include "audio_macos.h"
#elif defined(Q_OS_LINUX)
#include "audio_linux.h"
#endif
namespace FtRtty148 {
#if defined(Q_OS_WIN)
class WaveSink final:public AudioSink {
 HWAVEOUT output=nullptr;HANDLE changed=nullptr;WAVEHDR headers[4]{};std::vector<std::int16_t> storage[4];int next=0;bool prepared[4]{};qint64 ends[4]{},submitted=0,played=0;
 void collectPlayed(){qint64 confirmed=played;
  for(int i=0;i<4;++i)if(ends[i]&&(headers[i].dwFlags&WHDR_DONE)&&!(headers[i].dwFlags&WHDR_INQUEUE))confirmed=std::max(confirmed,ends[i]);
  if(confirmed>played){played=confirmed;notifyPlayed(played);}
 }
 static QString explain(MMRESULT r){wchar_t text[MAXERRORLENGTH]{};waveOutGetErrorTextW(r,text,MAXERRORLENGTH);return QString::fromWCharArray(text);}
 bool waitFree(int i,const std::atomic_bool &stop,QString &error){QElapsedTimer deadline;deadline.start();
  while(headers[i].dwFlags&WHDR_INQUEUE){if(stop.load())return false;if(deadline.elapsed()>3000){error=QStringLiteral("The audio device stopped responding.");return false;}WaitForSingleObject(changed,20);}
  if(stop.load())return false;collectPlayed();return true;
 }
public:
 ~WaveSink()override{close();}
 bool open(const QString &device,QString &error)override{
  UINT id=WAVE_MAPPER;
  if(device!=QStringLiteral("Primary Sound Driver")){
   std::vector<UINT> matches;
   for(UINT i=0;i<waveOutGetNumDevs();++i){WAVEOUTCAPSW caps{};if(waveOutGetDevCapsW(i,&caps,sizeof(caps))!=MMSYSERR_NOERROR)continue;QString name=QString::fromWCharArray(caps.szPname);
    if(device==name||(name.size()==MAXPNAMELEN-1&&device.startsWith(name)))matches.push_back(i);
   }
   if(matches.size()!=1){error=matches.empty()?QStringLiteral("The selected output soundcard is unavailable. Check Sound Settings."):QStringLiteral("More than one output soundcard has this name. Choose an unambiguous output device in Sound Settings.");return false;}id=matches[0];
  }
  WAVEFORMATEX format{};format.wFormatTag=WAVE_FORMAT_PCM;format.nChannels=1;format.nSamplesPerSec=OutputSampleRate206;format.wBitsPerSample=16;format.nBlockAlign=2;format.nAvgBytesPerSec=OutputSampleRate206*2;
  changed=CreateEventW(nullptr,FALSE,FALSE,nullptr);if(!changed){error=QStringLiteral("Could not prepare the audio device.");return false;}
  MMRESULT r=waveOutOpen(&output,id,&format,reinterpret_cast<DWORD_PTR>(changed),0,CALLBACK_EVENT);
  if(r!=MMSYSERR_NOERROR){error=explain(r);return false;}
  // Prepared fixed-size buffers remain owned until reset/unprepare/close.
  // An exhausted queue stops naturally; old audio cannot loop during a stall.
  for(int i=0;i<4;++i){storage[i].resize(960);headers[i].lpData=reinterpret_cast<char*>(storage[i].data());headers[i].dwBufferLength=1920;
   r=waveOutPrepareHeader(output,&headers[i],sizeof(WAVEHDR));if(r!=MMSYSERR_NOERROR){error=explain(r);return false;}prepared[i]=true;}
  return true;
 }
 bool write(const std::int16_t *data,std::size_t count,const std::atomic_bool &stop,QString &error)override{
  while(count){if(!waitFree(next,stop,error))return false;std::size_t n=std::min(count,storage[next].size());std::copy(data,data+n,storage[next].begin());headers[next].dwBufferLength=DWORD(n*2);
   MMRESULT r=waveOutWrite(output,&headers[next],sizeof(WAVEHDR));if(r!=MMSYSERR_NOERROR){error=explain(r);return false;}submitted+=qint64(n);ends[next]=submitted;data+=n;count-=n;next=(next+1)%4;}
  return true;
 }
 bool drain(const std::atomic_bool &stop,QString &error)override{for(int i=0;i<4;++i)if(!waitFree(i,stop,error))return false;return true;}
 void close()override{
  if(output){waveOutReset(output);for(int i=0;i<4;++i)if(prepared[i]){waveOutUnprepareHeader(output,&headers[i],sizeof(WAVEHDR));prepared[i]=false;}waveOutClose(output);output=nullptr;}
  if(changed){CloseHandle(changed);changed=nullptr;}
 }
};
std::unique_ptr<AudioSink> soundcardSink(){return std::unique_ptr<AudioSink>(new WaveSink);}
#elif defined(Q_OS_MAC)
std::unique_ptr<AudioSink> soundcardSink(){return std::unique_ptr<AudioSink>(new MacAudioSink);}
#elif defined(Q_OS_LINUX)
std::unique_ptr<AudioSink> soundcardSink(){return std::unique_ptr<AudioSink>(new LinuxSink);}
#else
class UnsupportedSink final:public AudioSink {
public:bool open(const QString&,QString&e)override{e=QStringLiteral("RTTY audio is currently available in the Windows build.");return false;}
 bool write(const std::int16_t*,std::size_t,const std::atomic_bool&,QString&)override{return false;}
 bool drain(const std::atomic_bool&,QString&)override{return false;}void close()override{}
};
std::unique_ptr<AudioSink> soundcardSink(){return std::unique_ptr<AudioSink>(new UnsupportedSink);}
#endif
bool Audio::replaceText193(const QString &text,QString &error,int stop){
 QMutexLocker lock(&queue193);if(!accepting193||cancelled.load()){error=QStringLiteral("The message is finishing. Send a new message after PTT OFF.");return false;}
 if(stream244){std::string why;if(!stream244->setText(text.toUtf8().toStdString(),why,stop)){error=QString::fromStdString(why);return false;}draft193=text;return true;}
 if(text.left(locked193)!=draft193.left(locked193)){error=QStringLiteral("Already committed characters are locked. Edit the remaining text.");return false;}
 int base246=cwBaseChars246_;bool epoch246=options.cw&&cwIdle246_&&generator193;if(epoch246)base246+=QString::fromStdString(plan.normalized).replace("\r\n","\n").size();QString segment246=text.mid(base246);if(epoch246&&segment246.trimmed().isEmpty()){draft193=text;return true;}TxPlan replacement;std::string why;if(!encode(segment246.toUtf8().toStdString(),options,replacement,why)){error=QString::fromStdString(why);return false;}
 QString normal=QString::fromStdString(replacement.normalized).replace("\r\n","\n");
 QString expected244=segment246;if(options.cw&&options.cwDisplayLines244){while(expected244.endsWith(' '))expected244.chop(1);}else if(options.cw)expected244=segment246.trimmed();if(normal!=expected244||(options.cw&&!options.cwDisplayLines244&&text.startsWith(' '))){error=QStringLiteral("Use uppercase text and single CW word spaces while transmitting.");return false;}
 if(epoch246){cwPastEnds246_=cwEnds246();cwBaseFrames246_+=generator193->frames();cwBaseChars246_=base246;generator193.reset(new Generator(options,replacement,gain.load()));cwIdle246_=false;}else if(generator193&&!generator193->replace193(replacement)){error=QStringLiteral("This character has already reached the audio queue. Edit after it.");return false;}
 plan=replacement;draft193=text;return true;
}
bool Audio::setCwSpeed241(double value,QString&error){QMutexLocker lock(&queue193);if(!options.cw||!std::isfinite(value)||value<5||value>50){error=QStringLiteral("CW speed must be from 5 to 50 WPM.");return false;}if(!accepting193||cancelled.load()){error=QStringLiteral("The message is finishing. The speed applies to the next message.");return false;}if(generator193){if(!generator193->setCwSpeed241(value)){error=QStringLiteral("The requested speed would exceed the 175-second message limit.");return false;}options.wpm=value;}else{Options next=options;next.wpm=value;TxPlan replacement;std::string why;if(!encode(draft193.toUtf8().toStdString(),next,replacement,why)){error=QString::fromStdString(why);return false;}options=next;plan=replacement;}return true;}
void Audio::run(){
 if(native291)QThread::currentThread()->setPriority(QThread::HighPriority);
 QString error;bool stopped=false;auto sink=factory();
 if(!sink||!sink->open(device,error)){if(sink)sink->close();emit completed(error.isEmpty()?QStringLiteral("Could not open the output soundcard."):error,false);return;}
 if(cancelled.load()){sink->close();emit completed(QString(),true);return;}
 phase.store(1);emit prepared();QElapsedTimer handshake;handshake.start();
 while(!cancelled.load()&&phase.load()!=3){
  if(handshake.elapsed()>(phase.load()==1?3000:10000)){int expected=phase.load();if(expected!=3&&phase.compare_exchange_strong(expected,4))break;}
  authorized.tryAcquire(1,20);
 }
 if(phase.load()!=3||cancelled.load()){phase.store(4);sink->close();emit completed(cancelled.load()?QString():QStringLiteral("Transmission was not authorized."),true);return;}
 {QMutexLocker lock(&queue193);if(!stream244)generator193.reset(new Generator(options,plan,gain.load()));}std::int16_t buffer[960];QElapsedTimer elapsed;elapsed.start();qint64 notified=0;
 // Report completed driver buffers, never generated or merely queued samples.
 sink->onPlayed([&](qint64 frames){if(cancelled.load())return;QMutexLocker lock(&queue193);frames=std::min(frames,qint64(rsidFrames246_+(stream244?stream244->position():cwBaseFrames246_+generator193->frames())));if(frames>notified){notified=frames;emit progress(frames,stream244?0:qint64(generator193->frames()));}});
 while(!cancelled.load()){
  if(!stream244&&!everHeldCw246()&&elapsed.elapsed()>180000){error=QStringLiteral("The transmission time limit was reached.");break;}
  std::size_t n;bool idleCw246=false;{QMutexLocker lock(&queue193);
   if(rsid246_&&!rsid246_->done()){n=0;while(n<960&&!rsid246_->done())buffer[n++]=std::int16_t(std::llround(rsid246_->next()*gain.load()*32767.));}else if(stream244){stream244->setGain(gain.load());n=stream244->read(buffer,960);}else{generator193->setGain213(gain.load());n=generator193->read(buffer,960,native291);}
   if(!n){if(options.cw&&cwHold246_){cwIdle246_=idleCw246=true;}else{accepting193=false;break;}}else cwIdle246_=false;
   // Conservatively lock the whole character touched by this buffer. UI edits
   // cannot retract generated or submitted audio, even before playback ends.
   if(stream244)locked193=stream244->committed();else{auto ends=generator193->characterEnds241();auto at=std::lower_bound(ends.begin(),ends.end(),generator193->position());
   locked193=qMin(draft193.size(),cwBaseChars246_+int(at-ends.begin())+1);}
  }
  if(idleCw246){if(!sink->drain(cancelled,error)){if(!cancelled.load()&&error.isEmpty())error=QStringLiteral("CW audio did not finish.");break;}QThread::msleep(10);continue;}
  if(!sink->write(buffer,n,cancelled,error)){if(!cancelled.load()&&error.isEmpty())error=QStringLiteral("The audio output failed.");break;}
 }
 stopped=cancelled.load();if(!stopped&&error.isEmpty()&&!sink->drain(cancelled,error)&&!cancelled.load()&&error.isEmpty())error=QStringLiteral("The audio output did not finish.");stopped=cancelled.load();{QMutexLocker lock(&queue193);accepting193=false;}if(!stopped&&error.isEmpty())emit progress(qint64(rsidFrames246_+(stream244?stream244->position():cwBaseFrames246_+generator193->frames())),stream244?0:qint64(generator193->frames()));phase.store(4);sink->onPlayed({});sink->close();
 emit completed(error,stopped);
}
}
