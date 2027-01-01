// macOS integration tests: real native transports, virtual audio and PTYs only.
#include <QApplication>
#include "../src/HvStylePlastique/hvstyleplastique.h"
#include "../src/HvStylePlastique/navy100.h"
#include "../src/Rtty148/modes254.h"
#include <QTemporaryDir>
#include <QSettings>
#include <QElapsedTimer>
#include <QProcess>
#include <QEventLoop>
#include <QTimer>
#include <QtWidgets>
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <vector>
#include <iostream>
#include <util.h>
#include <chrono>
#include "../src/Hv_Lib_fftw/fftw_lock.h"
#include "../src/Rtty148/rtty_window.h"
#include "../src/HvMsPlayer/libsound/genpom.h"
#include <QCryptographicHash>
#include "../src/SettingsMs/settings_ms.h"
#include "../src/CpuWidget/cpusensorhv.h"
#include "../src/Mac/mac_pcm.h"
#include <poll.h>
#include <fcntl.h>
#include <unistd.h>
#include "../src/Rtty148/cw_keying291.h"
#include "../src/Rtty148/audio_macos.h"
#ifndef FTFLOW_TRANSPORT_FAST
#define private public
#define protected public
#include "../src/HvRigControl/hvrigcontrol.h"
#undef private
#undef protected
#endif
static int checks=0,failures=0;
static void ck(bool yes,const char*name){++checks;if(!yes)++failures;printf("%s %s\n",yes?"PASS":"FAIL",name);fflush(stdout);}
static void waitMs(int ms){QElapsedTimer t;t.start();while(t.elapsed()<ms){QCoreApplication::processEvents(QEventLoop::AllEvents,5);QThread::msleep(1);}}
static QByteArray collect(int fd,int ms=100){QByteArray out;QElapsedTimer t;t.start();while(t.elapsed()<ms){char b[4096];int n=int(::read(fd,b,sizeof(b)));if(n>0)out.append(b,n);waitMs(1);}return out;}
struct Pty {int master=-1,slave=-1;char name[256]{};Pty(){ck(openpty(&master,&slave,name,nullptr,nullptr)==0,"private PTY created");fcntl(master,F_SETFL,O_NONBLOCK);}~Pty(){if(slave>=0)::close(slave);if(master>=0)::close(master);}};
#ifndef FTFLOW_TRANSPORT_FAST
static void catTests(){
 for(const QString model:{QString("FT-710"),QString("FT-DX10"),QString("IC-7300")}){
  Pty tty;::close(tty.slave);tty.slave=-1;HvRigControl rig;QStringList errors;
  QObject::connect(&rig,&HvRigControl::RadioModeError292,[&](QString s){errors<<s;});
  QString profile;for(auto combo:rig.THvRigCat->findChildren<QComboBox*>())for(int i=0;i<combo->count();++i)if(combo->itemText(i).endsWith(model))profile=combo->itemText(i);
  ck(!profile.isEmpty(),"actual radio profile found");rig.SetRigName(profile);rig.THvRigCat->StartStopPollingTimer(false);
  rig.net_active=false;rig.omnirig_active=false;rig.f_static_tx=false;rig.f_static_tx_active=false;rig.f_qrg_tx=false;rig.f_qso7tx=false;
  rig.rb_cat->setChecked(true);rig.rb_dtr2->setAutoExclusive(false);rig.rb_dtr2->setChecked(false);rig.rb_rts2->setAutoExclusive(false);rig.rb_rts2->setChecked(false);
  rig.port->setPortName(QString::fromLocal8Bit(tty.name));rig.port->setBaudRate(BAUD38400);rig.port->setFlowControl(FLOW_OFF);ck(rig.port->open(QIODevice::ReadWrite),"production serial transport opens PTY");
  ck(rig.port->nativeHandle291()>=0,"native macOS descriptor exposed");collect(tty.master,20);
  rig.THvRigCat->StartStopPollingTimer(true);rig.THvRigCat->polling_timer->stop();
  rig.SetMode(11);rig.SetPtt(true,0);auto on=collect(tty.master,450);rig.SetPtt(false,0);auto off=collect(tty.master,450);printf("CAT %s ON=%s OFF=%s\n",model.toUtf8().constData(),on.toHex().constData(),off.toHex().constData());
  if(model.startsWith("FT-")){ck(on.contains("TX1;")||on.contains("TX2;"),"Yaesu CAT PTT ON emitted over serial");ck(off.contains("TX0;"),"Yaesu CAT PTT OFF emitted over serial");}
  else{ck(on.contains(QByteArray::fromHex("1c0001")),"Icom CI-V PTT ON emitted over serial");ck(off.contains(QByteArray::fromHex("1c0000")),"Icom CI-V PTT OFF emitted over serial");}
  rig.THvRigCat->get_freq();collect(tty.master);QByteArray reply=model.startsWith("FT-")?QByteArray("FA014070000;"):QByteArray::fromHex("fefee094030000071400fd");ck(::write(tty.master,reply.data(),reply.size())==reply.size(),"virtual radio returns frequency");waitMs(100);ck(rig.curr_rig_tx_frq==14070000,"production CAT parser follows received frequency");
  rig.THvRigCat->get_mode();collect(tty.master);reply=model.startsWith("FT-")?QByteArray("MD03;"):QByteArray::fromHex("fefee0942600030001fd");::write(tty.master,reply.data(),reply.size());waitMs(100);ck(RadioMode292::cw(rig.cwMode291),"production CAT parser confirms CW readback");
  QTemporaryDir tmp;const QString settings=tmp.path()+"/cw.ini";QSettings pref(settings,QSettings::IniFormat);pref.setValue("cw/key_configured291",true);pref.setValue("cw/key_port291",1);pref.sync();
  ck(!rig.RequestRadioMode292(true,settings),"native CW cannot start with a closed keying port");ck(!rig.radioMode292.active,"failed CW preparation does not latch FT PTT");
  rig.RequestRadioMode292(false,settings);collect(tty.master,10);ck(rig.SetRttyPtt148(true),"ordinary audio CAT PTT remains usable after failed CW preparation");rig.SetRttyPtt148(false);collect(tty.master);
  rig.port->close();QString error;ck(!rig.CwOutput291(1,0,error),"closed or unprepared native CW rejected");
 }
 Pty tty;NativeCw291::SerialLease unsupported([]{});QString error;ck(!unsupported.attach(tty.slave,0,error),"PTY without modem lines is rejected rather than pretending to key");
 int bits=TIOCM_RTS,releases=0;auto ioctlFake=[&](int,unsigned long op,int*v){if(op==TIOCMGET)*v=bits;else if(op==TIOCMBIC)bits&=~*v;else if(op==TIOCMBIS)bits|=*v;else return -1;return 0;};
 NativeCw291::SerialLease lease([&]{++releases;},ioctlFake);ck(lease.attach(tty.slave,0,error),"CW lease duplicates real configured descriptor");ck(lease.key(true,error)&&(bits&TIOCM_DTR),"DTR key assertion");ck(bits&TIOCM_RTS,"DTR operation preserves unrelated RTS bit");lease.cancel();ck(!(bits&TIOCM_DTR)&&!lease.key(true,error),"cancel clears key and prevents later assertion");lease.close();lease.close();ck(releases==1,"lease release callback runs exactly once");
 termios attr{};tcgetattr(tty.slave,&attr);attr.c_cflag|=CRTSCTS;tcsetattr(tty.slave,TCSANOW,&attr);NativeCw291::SerialLease busy([]{},ioctlFake);ck(!busy.attach(tty.slave,1,error),"CW rejects RTS reserved for hardware flow control");
 qint64 now=0;bool keyed=false;int released=0;NativeCw291::Sink timing([&](bool on,QString&){keyed=on;return true;},[&]{++released;},[&]{return now;},[&](unsigned long us){now+=qint64(us)*1000;});
 std::atomic_bool stop{false};std::vector<std::int16_t>key(4800,32767);ck(timing.open(QString(),error)&&!keyed,"CW timing starts with key released");ck(timing.write(key.data(),key.size(),stop,error)&&now>=100000000,"CW timing preserves sample duration");ck(timing.drain(stop,error)&&!keyed,"CW drain releases the key");stop=true;ck(!timing.write(key.data(),key.size(),stop,error),"CW cancellation prevents further keying");timing.close();timing.close();ck(!keyed&&released==1,"CW close is idempotent and releases key ownership");
}
#endif

namespace FakePA {
static std::chrono::steady_clock::time_point origin;
static PaStreamCallback*callback=nullptr;static void*user=nullptr;static std::atomic_bool running{false};static std::atomic<double>clock{0};static std::thread playback;static std::vector<short>captured;static PaDeviceInfo device{};
static PaError init(){device.name="FTFlow test output";device.maxOutputChannels=2;device.defaultLowOutputLatency=.02;return paNoError;}
static PaError term(){return paNoError;}
static PaDeviceIndex count(){return 1;}
static const PaDeviceInfo*info(PaDeviceIndex i){return i==0?&device:nullptr;}
static PaDeviceIndex defaultOutput(){return 0;}
static PaError open(PaStream**s,const PaStreamParameters*,const PaStreamParameters*out,double rate,unsigned long frames,PaStreamFlags,PaStreamCallback*cb,void*u){
 if(!out||out->device!=0||out->channelCount!=1||out->sampleFormat!=paInt16||rate!=48000||frames!=480)return paInvalidSampleRate;
 callback=cb;user=u;*s=reinterpret_cast<PaStream*>(1);clock=0;captured.clear();return paNoError;
}
static PaError start(PaStream*){running=true;origin=std::chrono::steady_clock::now();playback=std::thread([]{while(running){const double now=std::chrono::duration<double>(std::chrono::steady_clock::now()-origin).count();while(running&&clock.load()+.01<=now){short out[480];PaStreamCallbackTimeInfo t{};t.currentTime=now;t.outputBufferDacTime=clock.load();callback(nullptr,out,480,&t,0,user);captured.insert(captured.end(),out,out+480);clock=clock.load()+.01;}QThread::usleep(1000);}});return paNoError;}

static PaError abort(PaStream*){running=false;if(playback.joinable())playback.join();return paNoError;}
static PaError close(PaStream*){return paNoError;}
static PaTime time(PaStream*){return std::chrono::duration<double>(std::chrono::steady_clock::now()-origin).count();}
static PaError active(PaStream*){return running?1:0;}
static FtRtty148::MacAudioApi api(){FtRtty148::MacAudioApi a;a.initialize=init;a.terminate=term;a.count=count;a.info=info;a.defaultOutput=defaultOutput;a.open=open;a.start=start;a.abort=abort;a.close=close;a.time=time;a.active=active;return a;}
}
static void audioTests(){
 std::atomic_bool stop{false};QString error;FtRtty148::MacAudioSink sink(FakePA::api());std::vector<short>tone(12000,1234);qint64 played=0;
 ck(sink.open("FTFlow test output",error),"selected macOS output opens with exact 48k mono S16 format");sink.onPlayed([&](qint64 n){ck(n>=played,"played frames monotonic");played=n;});ck(sink.write(tone.data(),tone.size(),stop,error)&&sink.drain(stop,error),"callback drains complete PCM before completion");ck(played==12000,"last DAC frame acknowledged");sink.close();
 ck(std::count(FakePA::captured.begin(),FakePA::captured.end(),short(1234))==12000,"callback emits every submitted sample once");
 error.clear();ck(!sink.open("missing radio",error)&&!error.isEmpty(),"missing selected radio audio fails without default fallback");
 played=0;ck(sink.open("default",error),"explicit default reopens after failure");std::vector<short>longTone(96000,111);std::thread cancel([&]{QThread::msleep(30);stop=true;});QElapsedTimer elapsed;elapsed.start();ck(!sink.write(longTone.data(),longTone.size(),stop,error),"cancel interrupts a queued write");sink.close();cancel.join();ck(elapsed.elapsed()<1000,"cancel/close bounded");stop=false;
 for(int mode=0;mode<3;++mode){FtRtty148::Options o;o.sampleRate=48000;o.center=1000;o.cw=mode==2;if(mode==1){o.psk243=31;o.baud=31.25;}FtRtty148::TxPlan plan;std::string why;ck(FtRtty148::encode("TEST",o,plan,why),"actual modem message prepared");FtRtty148::Audio audio(o,plan,"default",.3,[]{return std::unique_ptr<FtRtty148::AudioSink>(new FtRtty148::MacAudioSink(FakePA::api()));});QEventLoop loop;bool finished=false,good=false;QObject::connect(&audio,&FtRtty148::Audio::prepared,&loop,[&]{ck(audio.reserve()&&audio.authorize(),"explicit TX handshake authorizes callback audio");});QObject::connect(&audio,&FtRtty148::Audio::completed,&loop,[&](QString e,bool stopped){if(!e.isEmpty())std::cerr<<e.toStdString()<<std::endl;finished=true;good=e.isEmpty()&&!stopped;loop.quit();});QTimer::singleShot(20000,&loop,[&]{audio.cancel();loop.quit();});audio.start();loop.exec();audio.wait(4000);ck(finished&&good,"complete RTTY PSK or Audio-CW message reaches macOS callback");}
}
static void pcmTests(){
 for(int bits:{16,24,32})for(int channels:{1,2}){
  const int bytes=bits/8,frames=13001;std::vector<unsigned char>source(frames*2*bytes),got;
  for(int i=0;i<frames;++i)for(int c=0;c<2;++c){std::int32_t v=(i%2?-1:1)*(1234+i+c);for(int b=0;b<bytes;++b)source[(i*2+c)*bytes+b]=std::uint32_t(v)>>(b*8);}
  unsigned long sent=0;ck(MacPcm::write(source.data(),int(source.size()),bits,2,channels,[&](const void*p,unsigned long n){const int outputBytes=bits==24?4:bytes;const auto first=static_cast<const unsigned char*>(p);got.insert(got.end(),first,first+n*channels*outputBytes);sent+=n;return paNoError;}),"bounded FT PCM converter accepts complete message");
  ck(sent==unsigned(frames),"FT PCM conversion does not truncate large messages");bool exact=true;
  for(int i=0;i<frames;++i)for(int c=0;c<channels;++c){if(bits==24){float v=0;std::memcpy(&v,got.data()+(i*channels+c)*4,4);exact=exact&&v==float((i%2?-1:1)*(1234+i+c))/8388608.f;}else exact=exact&&std::memcmp(got.data()+(i*channels+c)*bytes,source.data()+(i*2+c)*bytes,bytes)==0;}
  ck(exact,"16/24/32-bit mono/stereo FT samples retain value and order");
 }
 short one=1;ck(!MacPcm::write(&one,1,16,2,1,[](const void*,unsigned long){return paNoError;}),"partial PCM frame rejected");
 ck(!MacPcm::write(&one,2,16,1,1,[](const void*,unsigned long){return paUnanticipatedHostError;}),"CoreAudio write failure propagated");
}
static void deviceTests(){SettingsMs settings;settings.SetDevices_Drv("missing radio input","16 bit#16 bit","100","5000","0","0","2","missing radio output","1000");ck(settings.default_in_dev()=="missing radio input"&&settings.default_out_dev()=="missing radio output","unplugged saved radio devices remain selected");CpuSensorHv cpu("cpu0",0);ck(cpu.getCPULoad()>=0,"native CPU counters initialize");waitMs(30);int load=cpu.getCPULoad();ck(load>=0&&load<=100,"native per-core load stays within 0..100");}
static void modeCancelTests(){Pty tty;int bits=0;QString error;auto control=[&](int,unsigned long op,int*v){if(op==TIOCMGET)*v=bits;else if(op==TIOCMBIC)bits&=~*v;else if(op==TIOCMBIS)bits|=*v;else return -1;return 0;};auto lease=std::make_shared<NativeCw291::SerialLease>([]{},control);ck(lease->attach(tty.slave,0,error),"test keying lease attached");{HvRigControl rig;rig.cwLease291=lease;ck(lease->key(true,error),"test key asserted");rig.SetGetedMode("USB");ck(!(bits&TIOCM_DTR)&&!lease->key(true,error),"leaving CW cancels native keying immediately");}lease->close();auto second=std::make_shared<NativeCw291::SerialLease>([]{},control);ck(second->attach(tty.slave,0,error),"second test keying lease");{HvRigControl rig;rig.cwLease291=second;second->key(true,error);}ck(!(bits&TIOCM_DTR)&&!second->key(true,error),"closing radio control cancels native keying");second->close();}
static void modemTests(){GenPomFt generator;generator.initGenPomFt();for(int pattern=0;pattern<4;++pattern){bool message[100]{},word[174]{};for(int i=0;i<77;++i)message[i]=pattern==1?i%2:pattern==2?i==0:pattern==3?i==76:false;generator.encode174_91(message,word);QByteArray bits;for(bool b:word)bits.append(b?'1':'0');printf("FT_ENCODE_VECTOR %d %s\n",pattern,QCryptographicHash::hash(bits,QCryptographicHash::Sha256).toHex().constData());bool systematic=true;for(int i=0;i<77;++i)systematic=systematic&&word[i]==message[i];ck(systematic,"FT encode keeps systematic message bits");}}
static void windowTests(){printf("WINDOW_OBJECT_BYTES %zu\n",sizeof(FtRtty148::Window));for(int mode=0;mode<3;++mode){QTemporaryDir data;FtRtty148::Hooks h;h.ownCall="N0CALL";h.ownGrid="AA00";h.monitor=[](bool){};h.frequency=[]{return QString("14074000");};h.tune=[](qint64){return true;};QPointer<FtRtty148::Window> window=new FtRtty148::Window(h,data.path()+"/mode.ini",nullptr,mode==2,mode==1?31:0);Modes254::install(window,mode==2?"cw":mode==1?"psk":"rtty",[](QString){},[]{return false;});window->setAutomaticAccess175(false);window->setMonitoring(false);window->resize(1100,800);window->show();waitMs(900);auto send=window->findChild<QPushButton*>("rttySend148"),stop=window->findChild<QPushButton*>("rttyStop148");ck(window->isVisible()&&send&&stop&&send->isVisible()&&stop->isVisible(),"native RTTY PSK or CW window opens with Send and Stop visible");for(const auto name:{"topBar255","botBody173","qsoColumns208","botWaterfallSplit175","rttyRx148","rttyTx148"})if(auto part=window->findChild<QWidget*>(name)){auto g=part->geometry();printf("MODE_GEOMETRY %d %s %d,%d %dx%d visible=%d\n",mode,name,g.x(),g.y(),g.width(),g.height(),int(part->isVisible()));}
 auto bar=window->findChild<QWidget*>("topBar255");auto columns=window->findChild<QWidget*>("qsoColumns208");ck(bar&&columns&&columns->y()-bar->geometry().bottom()-1>=0&&columns->y()-bar->geometry().bottom()-1<=8,"Mac mode body follows controls without an unused vertical band");
 if(auto body=window->findChild<QWidget*>("botBody173"))if(auto layout=qobject_cast<QVBoxLayout*>(body->layout()))for(int i=0;i<layout->count();++i){auto item=layout->itemAt(i);auto part=item->widget();auto g=item->geometry();printf("BODY_ITEM %d index=%d widget=%s hidden=%d spacer=%d rect=%d,%d %dx%d minH=%d maxH=%d stretch=%d\n",mode,i,part?part->objectName().toUtf8().constData():"layout",part?int(part->isHidden()):-1,item->spacerItem()!=nullptr,g.x(),g.y(),g.width(),g.height(),item->minimumSize().height(),item->maximumSize().height(),layout->stretch(i));}
 window->grab().save(QString("../probe-logs/window-mode-%1.png").arg(mode));window->close();QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);waitMs(30);ck(window.isNull(),"native mode window completes normal delete-on-close lifecycle");if(window)delete window.data();}}

static void complexTests(){const double _Complex z=3.+4.*I;ck(creal(z)==3.&&cimag(z)==4.&&std::abs(cabs(z)-5.)<1e-12,"Darwin C99 complex components and magnitude");auto c=conj(z);ck(creal(c)==3.&&cimag(c)==-4.,"Darwin C99 conjugation");auto e=cexp(I*3.14159265358979323846);ck(std::abs(creal(e)+1.)<1e-12&&std::abs(cimag(e))<1e-12,"Darwin complex exponential");fftw_complex input[16]{},output[16]{};input[0]=1.;auto plan=HvFftwPlanComplex(16,input,output,FFTW_FORWARD,FFTW_ESTIMATE);ck(plan!=nullptr,"native C99 FFTW plan");fftw_execute(plan);bool correct=true;for(auto v:output)correct=correct&&std::abs(creal(v)-1.)<1e-12&&std::abs(cimag(v))<1e-12;ck(correct,"native C99 complex FFT impulse response");HvFftwDestroyPlan(plan);}
int main(int argc,char**argv){QApplication app(argc,argv);Navy100::Prepare(false);QApplication::setStyle(new HvStylePlastique(true));app.setQuitOnLastWindowClosed(false);setbuf(stdout,nullptr);QTimer::singleShot(0,&app,[&]{catTests();audioTests();pcmTests();deviceTests();modeCancelTests();modemTests();complexTests();windowTests();printf("macOS CAT/PTT/audio checks: %d; failures: %d; private PTY and injected PortAudio only\n",checks,failures);app.exit(failures?1:0);});return app.exec();}
