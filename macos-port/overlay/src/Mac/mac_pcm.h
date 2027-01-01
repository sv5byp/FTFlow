// Bounded native macOS PCM conversion. GPL-3.0-or-later.
#pragma once
#include <portaudio.h>
#include <array>
#include <algorithm>
#include <functional>
#include <cstdint>
#include <cstring>
namespace MacPcm {
inline PaSampleFormat format(int bits){return bits==16?paInt16:bits==24?paFloat32:bits==32?paInt32:0;}
inline bool write(const void*data,int size,int bits,int sourceChannels,int outputChannels,const std::function<PaError(const void*,unsigned long)>&send){
 const int bytes=bits/8;if(!data||size<0||!format(bits)||(sourceChannels!=1&&sourceChannels!=2)||outputChannels<1||outputChannels>sourceChannels||size%(sourceChannels*bytes))return false;
 const auto src=static_cast<const unsigned char*>(data);const unsigned long frames=size/(sourceChannels*bytes);std::array<float,8192>floats{};std::array<unsigned char,32768>mono{};
 for(unsigned long at=0;at<frames;){const unsigned long n=std::min<unsigned long>(frames-at,4096);const void*out=src+at*sourceChannels*bytes;
  if(bits==24){for(unsigned long i=0;i<n;++i)for(int ch=0;ch<outputChannels;++ch){const auto p=src+((at+i)*sourceChannels+ch)*3;std::int32_t v=std::int32_t(std::uint32_t(p[0])|(std::uint32_t(p[1])<<8)|(std::uint32_t(p[2])<<16));if(v&0x800000)v-=0x1000000;floats[i*outputChannels+ch]=float(v)/8388608.f;}out=floats.data();}
  else if(sourceChannels!=outputChannels){for(unsigned long i=0;i<n;++i)std::memcpy(mono.data()+i*bytes,src+((at+i)*sourceChannels)*bytes,bytes);out=mono.data();}
  const PaError result=send(out,n);if(result!=paNoError&&result!=paOutputUnderflowed)return false;at+=n;
 }return true;
}
}
