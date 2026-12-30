// Offline Linux DeepCW/runtime and clock tests. No radio/audio/clock mutation.
#include <QApplication>
#include <QTemporaryDir>
#include <QFile>
#include <QEventLoop>
#include <QTimer>
#include <QMenu>
#include <iostream>
#include <cstdlib>
#include "../src/Rtty148/E04/core198.h"
#include "../src/Clock161/controller.h"
#include "../src/Install236/diagnostics236.h"
static int checks=0;
static void require(bool value,const char*message){++checks;if(!value){std::cerr<<"FAIL: "<<message<<std::endl;std::exit(1);}}
static std::vector<float> cw(const std::string&message,int wpm){
 const int unit=int(3200.*1.2/wpm);std::vector<float>a(3200,0);double phase=0;
 auto append=[&](int n,bool keyed){for(int i=0;i<n;++i){a.push_back(keyed?float(.5*std::sin(phase)):0.f);phase+=2*3.14159265358979323846*800/3200;}};
 for(char c:message){if(c==' '){append(unit*4,false);continue;}auto code=Cw165::code(c);for(char mark:code){append(unit*(mark=='-'?3:1),true);append(unit,false);}append(unit*2,false);}append(3200*4,false);return a;
}
int main(int argc,char**argv){
 QApplication app(argc,argv);require(argc==2,"model root argument");const QString root=QString::fromLocal8Bit(argv[1]);
 auto status=FtClock161::parseLinuxStatus("NTP=yes\nNTPSynchronized=no\nCanNTP=yes\n");
 require(status.available&&status.enabled&&!status.synchronized&&status.canNtp,"NTP enabled is not synchronization confirmation");
 require(!FtClock161::parseLinuxStatus("NTP=yes\n").available,"incomplete status rejected");
 require(!FtClock161::parseLinuxStatus("NTP=yes\nNTPSynchronized=unknown\nCanNTP=yes\n").available,"invalid status rejected");
 require(!FtClock161::parseLinuxStatus("NTP=yes\nNTP=no\nNTPSynchronized=yes\nCanNTP=yes\n").available,"duplicate status rejected");
 require(!FtClock161::parseLinuxStatus(QByteArray(4097,'x')).available,"oversize status rejected");
 QTemporaryDir fake;require(fake.isValid(),"temporary test directory");const QByteArray oldPath=qgetenv("PATH");
 auto testProcess=[&](const QByteArray&body){QFile f(fake.path()+"/timedatectl");require(f.open(QIODevice::WriteOnly),"fake status program");f.write("#!/bin/sh\n"+body);f.close();require(f.setPermissions(QFile::ReadOwner|QFile::WriteOwner|QFile::ExeOwner),"fake executable permission");qputenv("PATH",fake.path().toLocal8Bit());QEventLoop loop;FtClock161::LinuxStatus s;int calls=0;FtClock161::readLinuxStatus(&loop,[&](FtClock161::LinuxStatus r){s=r;++calls;loop.quit();});QTimer::singleShot(8000,&loop,&QEventLoop::quit);loop.exec();qputenv("PATH",oldPath);require(calls==1,"one async completion");return s;};
 status=testProcess("[ \"$*\" = 'show --property=NTP --property=NTPSynchronized --property=CanNTP' ] || exit 5\nprintf 'NTP=yes\\nNTPSynchronized=yes\\nCanNTP=yes\\n'\n");
 require(status.available&&status.synchronized,"async read uses exact read-only arguments");
 status=testProcess("exit 1\n");require(!status.available&&!status.error.isEmpty(),"failed service reported");
 status=testProcess("exec /bin/sleep 20\n");require(!status.available&&status.error.contains("five seconds"),"bounded clock service timeout");
 QMenu features;QObject owner;FtClock161::Controller clock(&features,fake.path(),FtClock161::Hooks(),&owner);
 require(features.findChildren<QAction*>("ftflowClockRefreshLinux").size()==1,"Linux clock menu created");
 require(features.findChildren<QAction*>("ftflowClockAuto161").empty(),"Windows correction control absent on Linux");
 FtChecks236::Dialog diagnostics(fake.path());require(diagnostics.report->toPlainText().contains("Experimental Linux branch"),"Linux diagnostic dialog");
 const auto signal=cw("CQ TEST SV5BYP CQ TEST",20);auto spectrum=E04::spectrogram(signal);
 require(spectrum.size()%65==0&&!spectrum.empty(),"unchanged spectrogram dimensions");
 {E04::Model model(root);std::vector<float>shortAudio(signal.begin(),signal.begin()+16000);auto input=E04::spectrogram(shortAudio);auto output=model.run(input);require(!output.empty(),"native Linux ONNX inference");}
 for(int wpm:{15,20,25,30}){auto audio=cw("CQ TEST SV5BYP CQ TEST",wpm);E04::Decoder decoder(root);decoder.reset(false);std::string decoded;for(std::size_t i=0;i<audio.size();i+=320)decoded+=decoder.push(audio.data()+i,int(std::min(std::size_t(320),audio.size()-i)));decoded+=decoder.finalize();std::cout<<"DeepCW "<<wpm<<" WPM: "<<decoded<<std::endl;require(decoded.find("TEST")!=std::string::npos,"synthetic CW TEST recognized");}
 QTemporaryDir bad;QFile original(root+"/model.onnx");require(original.copy(bad.path()+"/model.onnx"),"copy temporary model");QFile altered(bad.path()+"/model.onnx");require(altered.open(QIODevice::Append),"alter test model");altered.write("x");altered.close();bool rejected=false;try{E04::Model model(bad.path());}catch(const std::exception&){rejected=true;}require(rejected,"model checksum validation retained");
 std::cout<<"PASS "<<checks<<" Linux checks; no physical devices or clock changes"<<std::endl;return 0;
}
