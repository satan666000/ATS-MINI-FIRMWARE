#pragma once
#include <Arduino.h>
#include <math.h>

// 256-point Hann-windowed FFT, 4 kHz nominal, 15.625 Hz per bin.
class AudioWaterfall {
 public:
  static constexpr int bins=128, size=256;
  void begin(){
   smoothFloor=38.0f; peakHz=0.0f;
   if(tablesReady)return;
   for(int i=0;i<size;i++)win[i]=0.5f-0.5f*cosf(6.2831853f*i/(size-1));
   for(int i=0;i<bins;i++){
    cosine[i]=cosf(6.2831853f*i/size);sine[i]=-sinf(6.2831853f*i/size);
   }
   tablesReady=true;
  }
  void analyze(uint8_t* out){
   if(!tablesReady)begin();
   float mean=0;
   for(auto sample:samples)mean+=sample;
   mean/=size;
   for(int i=0,j=0;i<size;i++){
    re[j]=(samples[i]-mean)*win[i];im[j]=0;
    int bit=size>>1;while(bit&&(j&bit)){j^=bit;bit>>=1;}j^=bit;
   }
   for(int span=2;span<=size;span*=2){
    for(int i=0;i<size;i+=span)for(int j=0;j<span/2;j++){
     int a=i+j,b=a+span/2,k=j*size/span;
     float r=re[b]*cosine[k]-im[b]*sine[k];
     float q=re[b]*sine[k]+im[b]*cosine[k];
     re[b]=re[a]-r;im[b]=im[a]-q;re[a]+=r;im[a]+=q;
    }
   }
   // Estimate the broadband floor per frame, without letting a few tones set it.
   uint8_t histogram[32]={};
   float db[bins];
   float maxDb=0;
   int maxBin=0;
   for(int i=1;i<bins;i++){
    float power=re[i]*re[i]+im[i]*im[i];
    db[i]=10*log10f(1+power);
    if(i==1)db[i]*=0.65f;
    else if(i==2)db[i]*=0.85f;
    if(i>=4 && db[i]>maxDb){maxDb=db[i];maxBin=i;}
    ++histogram[constrain(int(db[i]/4),0,31)];
   }
   int median=0, count=0;
   while(median<31 && (count+=histogram[median])<(bins/2))++median;
   const float floorDb=fmaxf(34.0f,median*4.0f+7.0f);
   smoothFloor+=(floorDb-smoothFloor)*0.25f;
   peakHz=maxDb>smoothFloor+10.0f ? maxBin*(4000.0f/size) : 0.0f;
   out[0]=0;
   for(int i=1;i<bins;i++){
    float excess=fmaxf(0.0f,db[i]-smoothFloor);
    // Soft knee: loud peaks brighten gradually instead of painting solid gold.
    out[i]=uint8_t(constrain(int(19.0f*excess/(excess+13.0f)),0,15));
   }
  }
  float getPeakHz() const {return peakHz;}
  int16_t samples[size];
 private:
  float re[size],im[size];
  float smoothFloor=38.0f,peakHz=0.0f;
  static inline bool tablesReady=false;
  static inline float win[size]={},cosine[bins]={},sine[bins]={};
};
