// Faithful C++ port of e04/deepcw-engine reference (MIT); see third_party/e04.
#pragma once
#include <QLibrary>
#include <QString>
#include <QDir>
#include <QFile>
#include <QCryptographicHash>
#include <array>
#include <vector>
#include <complex>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#ifdef _WIN32
#include <windows.h>
#ifndef _stdcall
#define _stdcall __stdcall
#endif
#ifndef _Frees_ptr_opt_
#define _Frees_ptr_opt_
#endif
#endif
#include "../cw165.h"
#include "onnxruntime_c_api.h"
namespace E04 {
using Row=std::array<float,42>;
struct Span {char c;int start,end;};
struct Lane {std::string text;bool prepend=false;};
inline Row softmaxLog(Row r){float peak=*std::max_element(r.begin(),r.end()),sum=0;for(float x:r)sum+=std::exp(x-peak);float z=peak+std::log(sum);for(float &x:r)x-=z;return r;}
inline Lane lane(const std::vector<Span>&s,int begin,int end,bool leading){Lane o;o.prepend=leading;bool pending=false;for(int i=begin;i<end;++i){if(s[i].c==' '){if(o.text.empty())o.prepend=true;else pending=true;}else{if(pending)o.text+=' ';pending=false;o.text+=s[i].c;}}return o;}
class Stitcher {
 static float smooth(double t){t=std::max(0.,std::min(1.,t));return float(t*t*(3-2*t));}
 std::vector<Row>sums;std::vector<float>weights;
 int base=0,covered=0,frozen=0,committed=0,previous=0,blanks=0,guard=67;bool have=false;
public:
 std::string draft;std::vector<Span>last;double lastSignalMs239=-1;
 void reset(bool review){*this=Stitcher();guard=review?117:67;}
 int context()const{return std::max(0,frozen-133);}int window(int end)const{return std::max(context(),int(std::ceil((end-38400)/96.)));}
 void add(int start,const std::vector<Row>&logits,bool final){int n=int(logits.size()),end=start+n;if(!n){if(final)frozen=covered;return;}if(end-base>int(weights.size())){sums.resize(end-base,Row{});weights.resize(end-base,0);}std::vector<Row>p;for(auto r:logits)p.push_back(softmaxLog(r));
  for(int i=std::max(0,frozen-start);i<n;++i){Row d=p[i];for(int k=0;k<41;++k){if(i)d[k]=std::max(d[k],p[i-1][k]);if(i+1<n)d[k]=std::max(d[k],p[i+1][k]);}d=softmaxLog(d);float w=std::max(.001f,(start==0?1.f:smooth(i/((3200./96)*2)))*(final?1.f:smooth((n-1-i)/(3200./96))));int row=start+i-base;if(row<0)throw std::runtime_error("e04 posterior index");for(int k=0;k<42;++k)sums[row][k]+=w*d[k];weights[row]+=w;}
  covered=std::max(covered,end);frozen=final?covered:std::max(frozen,end-guard);
 }
 Lane take(bool final=false){last.clear();draft.clear();int start=committed;if(covered<=start)return Lane();std::vector<int>arg(covered-start),indices;for(int f=start;f<covered;++f){int row=f-base;Row r{};r.fill(-30);r[41]=0;if(weights[row]>0)for(int k=0;k<42;++k)r[k]=sums[row][k]/weights[row];arg[f-start]=int(std::max_element(r.begin(),r.end())-r.begin());}indices=arg;
  int prev=previous==1?-2:previous==2?40:-1;for(int f=0;f<int(indices.size());){if(indices[f]!=41){prev=indices[f++];continue;}int run=f;while(f<int(indices.size())&&indices[f]==41)++f;int following=f<int(indices.size())?indices[f]:-1;int len=f-run+(run==0?blanks:0);if(len>=67&&prev!=-1&&prev!=40&&following>=0&&following!=40)std::fill(indices.begin()+run,indices.begin()+f,40);}
  static const char chars[]=",./0123456789?ABCDEFGHIJKLMNOPQRSTUVWXYZ ";std::vector<Span>s;int pi=-1;for(int f=0;f<int(indices.size());++f){int k=indices[f];if(k==41){pi=-1;continue;}if(k==pi){if(!s.empty())s.back().end=f+start;continue;}pi=k;s.push_back({chars[k],f+start,f+start});}
  for(const auto&span:s)if(span.c!=' ')lastSignalMs239=std::max(lastSignalMs239,(span.end+1)*30.);
  bool starts=!have||previous==2;int count=0;for(int i=0;i<int(s.size());++i){if(!final&&s[i].end+1>=frozen)break;if(s[i].c!=' ')count=i+1;}Lane out;if(count){out=lane(s,0,count,starts);have=true;committed=s[count-1].end+1;previous=1;blanks=0;last.assign(s.begin(),s.begin()+count);}
  int next=covered;for(int i=count;i<int(s.size());++i)if(s[i].c!=' '){next=s[i].start;break;}int release=std::min(final?covered:frozen,next)-1;int ps=previous,bs=blanks;for(int f=committed;f<release;++f){if(arg[f-start]==40){ps=2;bs=0;}else ++bs;}if(release>committed){previous=ps;blanks=bs;committed=release;}
  int drop=std::min(committed-base,int(weights.size()));if(drop>0){sums.erase(sums.begin(),sums.begin()+drop);weights.erase(weights.begin(),weights.begin()+drop);base+=drop;}
  std::vector<Span>pending;for(int i=count;i<int(s.size());++i)if(s[i].end>=committed)pending.push_back(s[i]);auto d=lane(pending,0,int(pending.size()),!have||previous==2);draft=(d.prepend&&have&&!d.text.empty()?" ":"")+d.text;return out;
 }
 int rows()const{return int(weights.size());}
};
inline void fft(std::array<std::complex<double>,256>&a){for(int i=1,j=0;i<256;++i){int bit=128;for(;j&bit;bit>>=1)j^=bit;j^=bit;if(i<j)std::swap(a[i],a[j]);}for(int len=2;len<=256;len<<=1){std::complex<double>wlen=std::polar(1.,-2*3.14159265358979323846/len);for(int i=0;i<256;i+=len){std::complex<double>w=1;for(int j=0;j<len/2;++j){auto u=a[i+j],v=a[i+j+len/2]*w;a[i+j]=u+v;a[i+j+len/2]=u-v;w*=wlen;}}}}
inline std::vector<float> spectrogram(const std::vector<float>&audio){int n=int(audio.size());if(n<256)throw std::runtime_error("e04 short audio");int frames=1+n/48;std::vector<float>s(frames*65);std::array<float,256>w;for(int i=0;i<256;++i)w[i]=float(.5-.5*std::cos(2*3.14159265358979323846*i/256));for(int f=0;f<frames;++f){std::array<std::complex<double>,256>a;for(int i=0;i<256;++i){int j=f*48+i-128;if(j<0)j=-j;else if(j>=n)j=2*n-2-j;a[i]=float(audio[j]*w[i]);}fft(a);for(int k=32;k<=96;++k)s[f*65+k-32]=float(std::abs(a[k]));}auto sorted=s;std::sort(sorted.begin(),sorted.end());double noise=std::max({double(sorted[std::size_t(std::floor(.9*(sorted.size()-1)))])/std::sqrt(-2*std::log(.1)),double(sorted.back())*.001,1e-5});float scale=float(noise);for(float &v:s)v=std::log1p(v/scale);return s;}
// Platform binding only: the preprocessing, network and streaming math are unchanged.
#ifdef _WIN32
inline const char* runtimeFile198(){return "runtime/onnxruntime.dll";}
inline const char* runtimeHash198(){return "bf0927ca8efb68ad67f6cad3851641dc78e21a687a3fd959ae262d3252e9fa0a";}
inline std::wstring modelPath198(const QString&p){return p.toStdWString();}
#elif defined(__APPLE__)
#include "runtime_macos_hash.h"
inline const char* runtimeFile198(){return "runtime/libonnxruntime.1.20.1.dylib";}
inline const char* runtimeHash198(){return FTFLOW_MAC_ORT_SHA256;}
inline std::string modelPath198(const QString&p){return QFile::encodeName(p).toStdString();}
#else
inline const char* runtimeFile198(){return "runtime/libonnxruntime.so.1.20.1";}
inline const char* runtimeHash198(){return "a5faaf78a37590d3fe640f887620e74f6022d34550172b91ad2131bf0ad77d64";}
inline std::string modelPath198(const QString&p){return QFile::encodeName(p).toStdString();}
#endif
class Model {
 QLibrary lib;const OrtApi*api=nullptr;OrtEnv*env=nullptr;OrtSession*session=nullptr;OrtMemoryInfo*memory=nullptr;
 void check(OrtStatus*s){if(!s)return;std::string e=api->GetErrorMessage(s);api->ReleaseStatus(s);throw std::runtime_error(e);}
public:
 explicit Model(const QString&root):lib(QDir(root).filePath(runtimeFile198())){auto verify=[&](const QString&name,const char*hash){QFile f(QDir(root).filePath(name));if(!f.open(QIODevice::ReadOnly)||QCryptographicHash::hash(f.readAll(),QCryptographicHash::Sha256).toHex()!=hash)throw std::runtime_error("e04 companion missing or altered; extract the complete ZIP.");};verify("model.onnx","cd5ee38106348ad86a8f2d40ef1ce7dccea0d7f7fbfd0f2dee0fd1a8a28773ae");verify(runtimeFile198(),runtimeHash198());if(!lib.load())throw std::runtime_error("e04 runtime missing: "+lib.errorString().toStdString());auto get=reinterpret_cast<const OrtApiBase*(ORT_API_CALL*)()>(lib.resolve("OrtGetApiBase"));if(!get||(api=get()->GetApi(ORT_API_VERSION))==nullptr)throw std::runtime_error("e04 runtime API unavailable");try{check(api->CreateEnv(ORT_LOGGING_LEVEL_ERROR,"FTFlow-e04",&env));OrtSessionOptions*opts=nullptr;check(api->CreateSessionOptions(&opts));try{check(api->SetIntraOpNumThreads(opts,1));check(api->SetInterOpNumThreads(opts,1));check(api->AddSessionConfigEntry(opts,"session.intra_op.allow_spinning","0"));auto path=modelPath198(QDir(root).filePath("model.onnx"));check(api->CreateSession(env,path.c_str(),opts,&session));}catch(...){api->ReleaseSessionOptions(opts);throw;}api->ReleaseSessionOptions(opts);check(api->CreateCpuMemoryInfo(OrtArenaAllocator,OrtMemTypeDefault,&memory));}catch(...){cleanup();throw;}}
 ~Model(){cleanup();}void cleanup(){if(memory){api->ReleaseMemoryInfo(memory);memory=nullptr;}if(session){api->ReleaseSession(session);session=nullptr;}if(env){api->ReleaseEnv(env);env=nullptr;}}
 std::vector<Row> run(std::vector<float>&input){int64_t shape[]={1,1,int64_t(input.size()/65),65};OrtValue*in=nullptr,*out=nullptr;OrtTensorTypeAndShapeInfo*info=nullptr;try{check(api->CreateTensorWithDataAsOrtValue(memory,input.data(),input.size()*sizeof(float),shape,4,ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT,&in));const char*names[]={"spectrogram"},*outputs[]={"log_probs"};check(api->Run(session,nullptr,names,&in,1,outputs,1,&out));check(api->GetTensorTypeAndShape(out,&info));size_t dims=0;check(api->GetDimensionsCount(info,&dims));if(dims!=3)throw std::runtime_error("e04 shape mismatch");int64_t d[3];check(api->GetDimensions(info,d,3));if(d[0]!=1||d[2]!=42||d[1]<1||d[1]>500)throw std::runtime_error("e04 output bounds");float*data=nullptr;check(api->GetTensorMutableData(out,reinterpret_cast<void**>(&data)));std::vector<Row>r;r.resize(std::size_t(d[1]));for(int i=0;i<d[1];++i)for(int k=0;k<42;++k){float x=data[i*42+k];if(!std::isfinite(x))throw std::runtime_error("e04 nonfinite output");r[i][k]=x;}api->ReleaseTensorTypeAndShapeInfo(info);api->ReleaseValue(out);api->ReleaseValue(in);return r;}catch(...){if(info)api->ReleaseTensorTypeAndShapeInfo(info);if(out)api->ReleaseValue(out);if(in)api->ReleaseValue(in);throw;}}
};
class Decoder {
 Model model;Stitcher stitch;std::vector<float>audio;int base=0,total=0,next=6400;bool have=false,word=false;double previousMs=-1;std::vector<double>speeds;
public:
 std::string draft;double lastSignalMs239=-1,wpm=0;int maxAudio=0,maxRows=0;
 explicit Decoder(const QString&root):model(root){}void reset(bool review){stitch.reset(review);audio.clear();base=total=0;next=6400;have=false;word=false;draft.clear();lastSignalMs239=-1;wpm=0;previousMs=-1;speeds.clear();}
 std::string window(int start,int end,bool final){int begin=start*96-base;if(begin<0||end-base>int(audio.size()))throw std::runtime_error("e04 audio bounds");std::vector<float>x(audio.begin()+begin,audio.begin()+end-base);auto s=spectrogram(x);auto logits=model.run(s);stitch.add(start,logits,final);auto lane=stitch.take(final);for(auto span:stitch.last){if(span.c==' '){word=true;continue;}auto code=Cw165::code(span.c);double units=word?7:3;for(std::size_t i=0;i<code.size();++i){if(i)units+=1;units+=code[i]=='-'?3:1;}double now=span.end*30.;if(previousMs>=0&&!code.empty()&&now>previousMs){double value=1200*units/(now-previousMs);if(value>=8&&value<=60){speeds.push_back(value);if(speeds.size()>16)speeds.erase(speeds.begin());if(speeds.size()>=6){auto a=speeds;std::sort(a.begin(),a.end());wpm=std::max(5.,std::min(50.,a[a.size()/2]));}}}previousMs=now;word=false;}draft=stitch.draft;lastSignalMs239=stitch.lastSignalMs239;maxRows=std::max(maxRows,stitch.rows());if(lane.text.empty())return "";auto text=(lane.prepend&&have?" ":"")+lane.text;have=true;return text;}
 std::string push(const float*x,int n){audio.insert(audio.end(),x,x+n);total+=n;std::string out;while(total>=next){out+=window(stitch.window(next),next,false);next+=3200;int retain=std::min(stitch.context()*96,std::max(0,next-38400));int drop=retain-base;if(drop>0){audio.erase(audio.begin(),audio.begin()+drop);base+=drop;}}maxAudio=std::max(maxAudio,int(audio.size()));return out;}
 std::string finalize(){std::string out;for(;;){int start=stitch.context();int end=std::min(total,start*96+38400);bool final=end>=total;out+=window(start,end,final);if(final)return out;}}
};
}
