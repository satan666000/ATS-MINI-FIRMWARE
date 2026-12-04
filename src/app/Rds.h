#pragma once
String cleanRds(const char* text,size_t maxLen){
 String out;if(!text)return out;out.reserve(maxLen);
 for(size_t i=0;i<maxLen&&text[i]&&text[i]!='\r';i++){unsigned char c=text[i];out+=(c>=32&&c<127)?char(c):' ';}
 out.trim();return out;
}
void pollRds(){
 // Read one queued group, acknowledge its interrupt, never discard the FIFO.
 radio.getRdsStatus(1,0,0);
 const uint32_t now=millis();
 bool sync=radio.getRdsSync();
 if(sync)lastRdsSyncAt=now;
 bool visibleSync=sync||(rdsSync&&now-lastRdsSyncAt<3000);
 if(visibleSync!=rdsSync){rdsSync=visibleSync;if(!menu)dirty=true;}
 if(!radio.getRdsReceived())return;
 uint8_t group=radio.getRdsGroupType();
 uint8_t address=radio.getRdsTextSegmentAddress();
 if(group==0){
  uint8_t segment=address&3;
  // A PS name is a complete ordered cycle, not a bag of segments.
  // Start again at segment zero; never mix two changing station names.
  // Keep the last complete name visible while a new cycle is collected.
  if(segment==0){rdsNameSegments=0;memset(psBuffer,0,sizeof(psBuffer));}
  if(segment!=rdsNameSegments){rdsNameSegments=0;return;}
  // Group 0 bit 4 is NOT the RadioText A/B flag.
  radio.getNext2Block(psBuffer+segment*2);
  psBuffer[8]=0;rdsNameSegments++;
  if(rdsNameSegments==4){
   String complete=cleanRds(psBuffer,8);
   if(complete.length()&&complete!=rdsName){rdsName=complete;if(!menu)dirty=true;}
   rdsNameSegments=0;
  }
 }else if(group==2){
  uint8_t version=radio.getRdsVersionCode(),flag=radio.getRdsFlagAB();
  if(flag!=rtFlag||version!=rtVersion){
   memset(rtBuffer,0,sizeof(rtBuffer));rtSegments=0;
   rtFlag=flag;rtVersion=version;
   rdsText="";rdsScrollSource="";rdsScrollWidth=0;rdsScrollOffset=0;
   if(!menu)dirty=true;
  }
  uint8_t segment=address&15,chars=version?2:4;
  if(version)radio.getNext2Block(rtBuffer+segment*chars);
  else radio.getNext4Block(rtBuffer+segment*chars);
  rtSegments|=uint16_t(1U<<segment);
  // Publish only the contiguous received prefix, never unreceived holes.
  size_t length=0;
  for(uint8_t i=0;i<16&&(rtSegments&(1U<<i));i++)length+=chars;
  String complete=cleanRds(rtBuffer,length);
  if(complete.length()&&complete!=rdsText){rdsText=complete;if(!menu)dirty=true;}
 }
}

