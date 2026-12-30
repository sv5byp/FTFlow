// Linux integration tests: real native transports, virtual audio and PTYs only.
#include <QApplication>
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
#include <pty.h>
#include <poll.h>
#include <fcntl.h>
#include <unistd.h>
#include "../src/Rtty148/cw_keying291.h"
#include "../src/Rtty148/audio_linux.h"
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
  ck(rig.port->nativeHandle291()>=0,"native Linux descriptor exposed");collect(tty.master,20);
  rig.THvRigCat->StartStopPollingTimer(true);rig.THvRigCat->polling_timer->stop();
  rig.SetMode(11);rig.SetPtt(true,0);auto on=collect(tty.master);rig.SetPtt(false,0);auto off=collect(tty.master);printf("CAT %s ON=%s OFF=%s\n",model.toUtf8().constData(),on.toHex().constData(),off.toHex().constData());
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
static void audioTests(){
 ck(FtRtty148::alsaDeviceLinux("card 2: USB Audio, device 0: Codec")=="plughw:2,0","ALSA selector label resolves to the same USB card");
 std::atomic_bool stop{false};QString error;std::vector<std::int16_t>tone(12000);for(std::size_t i=0;i<tone.size();++i)tone[i]=std::int16_t(12000*std::sin(2*3.14159265358979323846*1000*i/48000));
#ifdef FTFLOW_TRANSPORT_FAST
 std::unique_ptr<FtRtty148::AudioSink>sink(new FtRtty148::LinuxSink);
#else
 auto sink=FtRtty148::soundcardSink();
#endif
ck(sink->open("null",error),"native ALSA null PCM opens");qint64 played=0;sink->onPlayed([&](qint64 n){ck(n>=played,"played frames are monotonic");played=n;});ck(sink->write(tone.data(),tone.size(),stop,error)&&sink->drain(stop,error),"ALSA write/drain completes");ck(played==qint64(tone.size()),"ALSA confirms complete submitted message");sink->close();
 error.clear();ck(!sink->open("ftflow_nonexistent_pcm",error)&&!error.isEmpty(),"missing ALSA device fails without fallback");sink->close();
 QProcess capture;capture.start("parec",{"--device=ftflow_ci.monitor","--format=s16le","--rate=48000","--channels=1"});ck(capture.waitForStarted(2000),"virtual PulseAudio monitor capture starts");waitMs(80);
 error.clear();ck(sink->open("pulse: ftflow_ci",error),"selected PulseAudio sink opens");played=0;ck(sink->write(tone.data(),tone.size(),stop,error)&&sink->drain(stop,error),"PulseAudio message drains before completion");ck(played==qint64(tone.size()),"PulseAudio confirms completed frames");waitMs(80);capture.terminate();capture.waitForFinished(2000);auto bytes=capture.readAllStandardOutput();sink->close();
 int nonzero=0,crossings=0;short previous=0;const short*sample=reinterpret_cast<const short*>(bytes.constData());for(int i=0;i<bytes.size()/2;++i){if(std::abs(int(sample[i]))>1000)++nonzero;if(previous<0&&sample[i]>=0)++crossings;previous=sample[i];}ck(nonzero>5000&&crossings>150,"real virtual receive path observes transmitted 1kHz PCM");
 error.clear();ck(!sink->open("pulse: ftflow_missing_sink",error),"missing PulseAudio sink fails without fallback");sink->close();
 error.clear();played=0;ck(sink->open("pulse: ftflow_ci",error),"PulseAudio reopens after failure");std::vector<std::int16_t>longTone(48000*5,1000);std::thread cancel([&]{QThread::msleep(30);stop.store(true);});QElapsedTimer elapsed;elapsed.start();ck(!sink->write(longTone.data(),longTone.size(),stop,error),"cancel interrupts a queued write");sink->close();cancel.join();ck(elapsed.elapsed()<1000,"cancel/close remains bounded");stop=false;
#ifndef FTFLOW_TRANSPORT_FAST
 for(int mode=0;mode<3;++mode){FtRtty148::Options o;o.sampleRate=48000;o.center=1000;o.cw=mode==2;if(mode==1){o.psk243=31;o.baud=31.25;}FtRtty148::TxPlan plan;std::string why;ck(FtRtty148::encode("TEST",o,plan,why),"actual modem message prepared");FtRtty148::Audio audio(o,plan,"pulse: ftflow_ci",.3);QEventLoop loop;bool finished=false,good=false;QObject::connect(&audio,&FtRtty148::Audio::prepared,&loop,[&]{ck(audio.reserve()&&audio.authorize(),"existing explicit TX handshake authorizes native Linux audio");});QObject::connect(&audio,&FtRtty148::Audio::completed,&loop,[&](QString e,bool stopped){if(!e.isEmpty())std::cerr<<e.toStdString()<<std::endl;finished=true;good=e.isEmpty()&&!stopped;loop.quit();});QTimer::singleShot(20000,&loop,[&]{audio.cancel();loop.quit();});audio.start();loop.exec();audio.wait(4000);ck(finished&&good,"complete modem message reaches Linux audio output");}
#endif
}
int main(int argc,char**argv){QApplication app(argc,argv);setbuf(stdout,nullptr);
#ifndef FTFLOW_TRANSPORT_FAST
catTests();
#endif
audioTests();printf("Linux CAT/PTT/audio integration checks: %d; failures: %d; virtual devices only\n",checks,failures);return failures?1:0;}
