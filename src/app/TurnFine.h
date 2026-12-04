#pragma once
bool turnFine(int d){
 if(!fineTuning())return false;
 const int32_t lo=int32_t(bands[band].lo)*1000, hi=int32_t(bands[band].hi)*1000;
 int32_t hz=int32_t(dialFrequencyHz())+d*fineStepHz();
 if(hz>hi)hz=lo;
 if(hz<lo)hz=hi;
 const uint16_t anchor=(hz+500)/1000;
 if(anchor!=frequencies[band]){
  frequencies[band]=anchor;
  tuneConfirmed(anchor);
 }
 dialOffsetHz=hz-int32_t(anchor)*1000;
 applyDialBfo();
 resetRds();changed();return true;
}
// USB control protocol: bounded lines, no blocking reads, main-loop radio access.
