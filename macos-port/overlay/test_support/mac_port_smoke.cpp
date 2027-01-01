// Native macOS tests. No physical radio, audio devices or clock changes.
#include <QApplication>
#include <QTemporaryDir>
#include <QFile>
#include <QMenu>
#include <QSettings>
#include <iostream>
#include <cstdlib>
#include "../src/Rtty148/E04/core198.h"
#include "../src/Rtty148/deepcw167.h"
#include "../src/Clock161/controller.h"
#include "../src/Install236/diagnostics236.h"
#include "../src/ftflow_paths.h"
static int checks=0;
static void require(bool yes,const char*message){++checks;if(!yes){std::cerr<<"FAIL "<<message<<std::endl;std::exit(1);}}
static std::vector<float> cw(const std::string&message,int wpm){
 const int unit=int(3200.*1.2/wpm);std::vector<float>a(3200,0);double phase=0;
 auto append=[&](int n,bool keyed){for(int i=0;i<n;++i){a.push_back(keyed?float(.5*std::sin(phase)):0.f);phase+=2*3.14159265358979323846*800/3200;}};
 for(char c:message){if(c==' '){append(unit*4,false);continue;}auto code=Cw165::code(c);for(char mark:code){append(unit*(mark=='-'?3:1),true);append(unit,false);}append(unit*2,false);}append(3200*4,false);return a;
}
int main(int argc,char**argv){
 QApplication app(argc,argv);require(argc==2,"model root argument");QString root=QString::fromLocal8Bit(argv[1]);
 require(FtFlowPaths::dataRoot().endsWith("Library/Application Support/FTFlow"),"normal macOS personal data directory");
 QTemporaryDir personal;require(personal.isValid(),"temporary profile");qputenv("FTFLOW_MAC_TEST_AUTOCLOSE_MS","5000");qputenv("FTFLOW_MAC_TEST_DATA_ROOT",personal.path().toUtf8());QString error;
 require(FtFlowPaths::initialize(error),"fresh profile created");QSettings prefs(personal.path()+"/settings/ms_settings",QSettings::IniFormat);require(prefs.value("ms_settings/default_mon_startup").toInt()==0,"first use audio reception disabled");require(prefs.value("ms_settings/mod_identifaer").toInt()==11,"first use FT8");
 QFile memory(personal.path()+"/settings/mac_memory_test");require(memory.open(QIODevice::WriteOnly),"personal memory writable");memory.write("PRESERVE USER MEMORY");memory.close();require(FtFlowPaths::initialize(error),"repeat initialization");require(memory.open(QIODevice::ReadOnly)&&memory.readAll()=="PRESERVE USER MEMORY","existing memory preserved");
 QMenu menu;QObject owner;FtClock161::Controller clock(&menu,personal.path(),FtClock161::Hooks(),&owner);require(menu.findChildren<QMenu*>("ftflowClockMenu161").size()==1,"macOS read-only clock menu");
 FtChecks236::Dialog diagnostics(personal.path());require(diagnostics.report->toPlainText().contains("macOS"),"native macOS diagnostics");diagnostics.start();require(diagnostics.run->isEnabled(),"read-only diagnostics complete");
 std::vector<unsigned char> legacy(16+DeepCw167::Network::Count*4,0);std::memcpy(legacy.data(),"FTDCW167",8);legacy[8]=1;legacy[12]=43;DeepCw167::Network old;require(old.load(legacy.data(),legacy.size()),"legacy CW architecture loads on native CPU");std::array<float,220>zeros{};const auto uniform=old.infer(zeros.data());bool normalized=true;for(float v:uniform)normalized=normalized&&std::abs(v-1.f/43)<1e-6;require(normalized,"portable legacy CW multiplication preserves uniform zero-weight inference");
 const auto signal=cw("CQ TEST SV5BYP CQ TEST",20);auto spectrum=E04::spectrogram(signal);require(spectrum.size()%65==0&&!spectrum.empty(),"unchanged DeepCW front-end dimensions");
 {E04::Model model(root);std::vector<float>a(signal.begin(),signal.begin()+16000);auto input=E04::spectrogram(a);require(!model.run(input).empty(),"native macOS ONNX inference");}
 for(int wpm:{15,20,25,30}){auto audio=cw("CQ TEST SV5BYP CQ TEST",wpm);E04::Decoder decoder(root);decoder.reset(false);std::string decoded;for(std::size_t i=0;i<audio.size();i+=320)decoded+=decoder.push(audio.data()+i,int(std::min(std::size_t(320),audio.size()-i)));decoded+=decoder.finalize();std::cout<<"DeepCW "<<wpm<<" WPM: "<<decoded<<std::endl;require(decoded.find("CQ TEST SV5BYP CQ TEST")!=std::string::npos,"synthetic CW message decoded completely");}
 QTemporaryDir bad;require(QFile::copy(root+"/model.onnx",bad.path()+"/model.onnx"),"temporary model copy");QFile altered(bad.path()+"/model.onnx");require(altered.open(QIODevice::Append),"alter test model");altered.write("x");altered.close();bool rejected=false;try{E04::Model m(bad.path());}catch(const std::exception&){rejected=true;}require(rejected,"model checksum rejection retained");
 std::cout<<"PASS "<<checks<<" native macOS DeepCW/profile/clock checks"<<std::endl;return 0;
}
