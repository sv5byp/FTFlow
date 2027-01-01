// Native streaming inference for VE3NEA/DeepCW (MIT, Alex Shovkoplyas).
// Architecture and tensor order follow the author's model_builder.py.
#ifndef FTFLOW_DEEPCW167_H
#define FTFLOW_DEEPCW167_H
#include <vector>
#include <array>
#include <cmath>
#include <algorithm>
#include <string>
#include <cstring>
#if defined(__i386__) || defined(__x86_64__)
#include <xmmintrin.h>
#endif
#include "cw_beam173.h"
#include "cw165.h"
namespace DeepCw167 {
class Network {
 std::vector<float> weights;std::array<float,256> h{},cell{};
#if defined(__i386__) || defined(__x86_64__)
 static void madd(float *y,const float *w,float x,int n){__m128 a=_mm_set1_ps(x);int j=0;for(;j+4<=n;j+=4)_mm_storeu_ps(y+j,_mm_add_ps(_mm_loadu_ps(y+j),_mm_mul_ps(a,_mm_loadu_ps(w+j))));for(;j<n;++j)y[j]+=x*w[j];}
#else
 static void madd(float*y,const float*w,float x,int n){for(int j=0;j<n;++j)y[j]+=x*w[j];}
#endif

 static float sigmoid(float x){return 1.f/(1.f+std::exp(-x));}
public:
 enum {Count=375019};
 bool load(const void *data,std::size_t size){weights.clear();reset();if(size!=16+Count*4||std::memcmp(data,"FTDCW167",8))return false;const unsigned char *p=static_cast<const unsigned char*>(data);if(p[8]!=1||p[9]||p[10]||p[11]||p[12]!=43||p[13]||p[14]||p[15])return false;weights.resize(Count);std::memcpy(weights.data(),p+16,Count*4);for(float x:weights)if(!std::isfinite(x)){weights.clear();return false;}return true;}
 bool ready()const{return weights.size()==Count;}void reset(){h.fill(0);cell.fill(0);}
 std::array<float,43> infer(const float *input){
  std::array<float,43> result{};if(!ready())return result;
  const float *w=weights.data();const float *k1=w;w+=288;const float *b1=w;w+=32;const float *k2=w;w+=18432;const float *b2=w;w+=64;const float *kd=w;w+=16384;const float *bd=w;w+=64;const float *kl=w;w+=65536;const float *kr=w;w+=262144;const float *bl=w;w+=1024;const float *ko=w;w+=11008;const float *bo=w;
  float c1[8*20*32],p1[4*10*32],c2[2*8*64],p2[256],dense[64],gate[1024];
  for(int t=0;t<8;++t)for(int f=0;f<20;++f){float *y=c1+(t*20+f)*32;std::copy(b1,b1+32,y);for(int a=0;a<3;++a)for(int b=0;b<3;++b)madd(y,k1+(a*3+b)*32,input[(t+a)*22+f+b],32);for(int j=0;j<32;++j)y[j]=std::max(0.f,y[j]);}
  for(int t=0;t<4;++t)for(int f=0;f<10;++f)for(int j=0;j<32;++j){float v=0;for(int a=0;a<2;++a)for(int b=0;b<2;++b)v=std::max(v,c1[((2*t+a)*20+2*f+b)*32+j]);p1[(t*10+f)*32+j]=v;}
  for(int t=0;t<2;++t)for(int f=0;f<8;++f){float *y=c2+(t*8+f)*64;std::copy(b2,b2+64,y);for(int a=0;a<3;++a)for(int b=0;b<3;++b)for(int j=0;j<32;++j)madd(y,k2+((a*3+b)*32+j)*64,p1[((t+a)*10+f+b)*32+j],64);for(int j=0;j<64;++j)y[j]=std::max(0.f,y[j]);}
  for(int f=0;f<4;++f)for(int j=0;j<64;++j){float v=0;for(int a=0;a<2;++a)for(int b=0;b<2;++b)v=std::max(v,c2[(a*8+2*f+b)*64+j]);p2[f*64+j]=v;}
  std::copy(bd,bd+64,dense);for(int i=0;i<256;++i)madd(dense,kd+i*64,p2[i],64);for(float &v:dense)v=std::max(0.f,v);
  std::copy(bl,bl+1024,gate);for(int i=0;i<64;++i)madd(gate,kl+i*1024,dense[i],1024);for(int i=0;i<256;++i)madd(gate,kr+i*1024,h[i],1024);
  for(int i=0;i<256;++i){cell[i]=sigmoid(gate[256+i])*cell[i]+sigmoid(gate[i])*std::tanh(gate[512+i]);h[i]=sigmoid(gate[768+i])*std::tanh(cell[i]);}
  std::copy(bo,bo+43,result.begin());for(int i=0;i<256;++i)madd(result.data(),ko+i*43,h[i],43);float peak=*std::max_element(result.begin(),result.end()),sum=0;for(float &v:result){v=std::exp(v-peak);sum+=v;}for(float &v:result)v/=sum;return result;
 }
};
class Receiver {
 std::vector<double> speedSamples192;double lastSymbol192=-1,measuredSpeed192=0;bool wordGap192=false;
 void speedSymbol192(char c,double ms,double confidence){if(c==' '){wordGap192=true;return;}if(confidence<.65){lastSymbol192=-1;wordGap192=false;return;}auto code=Cw165::code(c);double units=wordGap192?7:3;for(std::size_t i=0;i<code.size();++i){if(i)units+=1;units+=code[i]=='-'?3:1;}if(lastSymbol192>=0&&!code.empty()){double dt=ms-lastSymbol192,wpm=1200*units/std::max(1.,dt);if(wpm>=8&&wpm<=60){speedSamples192.push_back(wpm);if(speedSamples192.size()>16)speedSamples192.erase(speedSamples192.begin());if(speedSamples192.size()>=6){auto values=speedSamples192;std::sort(values.begin(),values.end());measuredSpeed192=std::max(5.,std::min(50.,values[values.size()/2]));}}}lastSymbol192=ms;wordGap192=false;}

 struct Section{double b0=0,b1=0,b2=0,a1=0,a2=0,z1=0,z2=0;void setup(double cut,double q){double w=2*3.14159265358979323846*cut/12000,c=std::cos(w),a=std::sin(w)/(2*q),d=1+a;b0=(1-c)/(2*d);b1=2*b0;b2=b0;a1=-2*c/d;a2=(1-a)/d;z1=z2=0;}double push(double x){double y=b0*x+z1;z1=b1*x-a1*y+z2;z2=b2*x-a2*y;return y;}}r[3],j[3];
 double cr=1,ci=0,dr=1,di=0,cutoff=90;
 const float*reference173=nullptr;CwBeam173::Decoder preview173;double previewSamples173=0;bool warming173=false;
 bool temporal193=false;double confirmed193=-1;
 Network net;double frequency=700;bool filter=true,emitted=false,haveText=false,lastSpace=false;int at=0,hop=0,frames=0,previous=42,skip=0,signalFrames=0,signalHold=0;std::array<float,600> audio{},raw{};std::array<float,220> spectra{};std::array<double,512> sums{},squares{};int statsAt=0,statsCount=0;double sum=0,square=0;std::array<float,600> window{};std::vector<float> re,im;double lastSignal=0;
 static double bessel(double x){double s=1,v=1;for(int k=1;k<25;++k){v*=x*x/(4*k*k);s+=v;}return s;}
public:
 bool load(const void*p,std::size_t n){return net.load(p,n);}bool ready()const{return net.ready();}
 void setup(double f,bool dsp,double wpm=20){frequency=f;filter=dsp;cutoff=std::max(90.,wpm*3);re.resize(600*22);im.resize(600*22);for(int i=0;i<600;++i){double v=2.*i/599.-1;window[i]=float(bessel(6*std::sqrt(std::max(0.,1-v*v)))/bessel(6));for(int k=0;k<22;++k){double p=2*3.14159265358979323846*(frequency+(k-11)*6000./512)*i/12000;re[k*600+i]=float(std::cos(p)*window[i]);im[k*600+i]=float(std::sin(p)*window[i]);}}reset();}
 std::vector<CwBeam173::Glyph>previewGlyphs173()const{return preview173.glyphs();}
 std::string previewText173(double sinceMs)const{return preview173.since(sinceMs);}
 double previewTime173()const{return previewSamples173/12.;}
 void reset(){confirmed193=-1;speedSamples192.clear();lastSymbol192=-1;measuredSpeed192=0;wordGap192=false;preview173.reset();previewSamples173=0;net.reset();audio.fill(0);raw.fill(0);spectra.fill(0);sums.fill(0);squares.fill(0);at=hop=frames=statsAt=statsCount=signalFrames=signalHold=0;previous=42;emitted=haveText=lastSpace=false;skip=0;sum=square=lastSignal=0;cr=1;ci=0;dr=std::cos(2*3.14159265358979323846*frequency/12000);di=-std::sin(2*3.14159265358979323846*frequency/12000);const double q[]={.5176380902,.7071067812,1.9318516526};for(int i=0;i<3;++i){r[i].setup(cutoff,q[i]);j[i].setup(cutoff,q[i]);}if(ready()&&!re.empty()){warming173=true;float quiet[128]={};for(int i=0;i<96;++i)process(quiet,128,4);warming173=false;}preview173.reset();previewSamples173=0;}
 void gap173(std::size_t missing){double previous=previewSamples173;reset();previewSamples173=previous+missing;}
 void retune168(double f){if(std::abs(f-frequency)<.04)return;frequency=f;dr=std::cos(2*3.14159265358979323846*f/12000);di=-std::sin(2*3.14159265358979323846*f/12000);if(re.size()!=600*22||im.size()!=600*22)return;for(int i=0;i<600;++i)for(int k=0;k<22;++k){double p=2*3.14159265358979323846*(frequency+(k-11)*6000./512)*i/12000;re[k*600+i]=float(std::cos(p)*window[i]);im[k*600+i]=float(std::sin(p)*window[i]);}}
 void discard193(){preview173.finalize193(previewTime173());}
 void setTemporal193(bool on){temporal193=on;preview173.reset();confirmed193=-1;}
 std::string draft193()const{return preview173.pending193();}
 double speed192()const{return measuredSpeed192;}
 double signal()const{return lastSignal;}
 std::string process173(const float*x,const float*rawInput,std::size_t n,double squelch){reference173=rawInput;auto result=process(x,n,squelch);reference173=nullptr;return result;}
 std::string process(const float*x,std::size_t count,double squelch){std::string out;if(!ready()||re.empty()||!x)return out;static const char alphabet[]="1234567890ABCDEFGHIJKLMNOPQRSTUVWXYZ/.,?= ";
  for(std::size_t n=0;n<count;++n){if(!warming173)++previewSamples173;double v=std::isfinite(x[n])?x[n]:0;raw[at]=reference173?float(std::isfinite(reference173[n])?reference173[n]:0):float(v);if(filter){double a=v*cr,b=v*ci;for(int i=0;i<3;++i){a=r[i].push(a);b=j[i].push(b);}v=2*(a*cr+b*ci);}double nc=cr*dr-ci*di;ci=ci*dr+cr*di;cr=nc;audio[at]=float(v);at=(at+1)%600;if(++hop<128)continue;hop=0;double norm=std::hypot(cr,ci);cr/=norm;ci/=norm;std::move(spectra.begin()+22,spectra.end(),spectra.begin());double s=0,ss=0,peak=0,edge=0;std::array<double,7>edgePowers173{};int edgeCount173=0;
   for(int k=0;k<22;++k){double a=0,b=0,ra=0,rb=0;for(int i=0;i<600;++i){int pos=(at+i)%600;float v=audio[pos];a+=v*re[k*600+i];b+=v*im[k*600+i];ra+=raw[pos]*re[k*600+i];rb+=raw[pos]*im[k*600+i];}double v=std::hypot(a,b),power=ra*ra+rb*rb;spectra[198+k]=float(v);s+=v;ss+=v*v;if(k>=(reference173?10:8)&&k<=(reference173?12:14))peak=std::max(peak,power);if(k<4||k>18){edge+=power;edgePowers173[edgeCount173++]=power;}}
   if(reference173){std::nth_element(edgePowers173.begin(),edgePowers173.begin()+3,edgePowers173.end());edge=7*1.44*edgePowers173[3];}
   lastSignal=10*std::log10(std::max(1e-12,peak/std::max(1e-10,edge/7)));
   if(peak>.001&&lastSignal>=std::max(9.,squelch+5)){if(++signalFrames>=3)signalHold=150;}else signalFrames=0;if(signalHold)--signalHold;
   sum+=s-sums[statsAt];square+=ss-squares[statsAt];sums[statsAt]=s;squares[statsAt]=ss;statsAt=(statsAt+1)%512;statsCount=std::min(512,statsCount+1);if(++frames<10||(frames-10)%4)continue;
   double mean=sum/(statsCount*22),sd=std::sqrt(std::max(1e-12,square/(statsCount*22)-mean*mean));float input[220];for(int i=0;i<220;++i)input[i]=float(spectra[i]/(4*sd));auto p=net.infer(input);
   if(temporal193&&!warming173){
    double now=previewSamples173/12.;auto evidence=p;for(int k=0;k<42;++k)if(evidence[k]<(k==41?.20f:.35f)||(k==41&&!haveText))evidence[k]=0;preview173.push(evidence,now,signalHold>0);
    out+=preview173.finalize193(now-1500);
   }
   int best=int(std::max_element(p.begin(),p.end())-p.begin());if(skip){--skip;previous=best;continue;}if(best!=previous)emitted=false;if(!emitted&&best<42&&p[best]>=(best==41?.20f:.35f)&&signalHold){if(best!=41||(haveText&&!lastSpace)){if(!temporal193||warming173)out+=alphabet[best];if(!warming173)speedSymbol192(alphabet[best],previewSamples173/12.,p[best]);haveText=true;lastSpace=best==41;}emitted=true;}previous=best;
  }return out;
 }
};
}
#endif

