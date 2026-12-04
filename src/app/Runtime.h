#pragma once
bool amFilterAuto=false,ssbFilterAuto=false;
uint8_t autoAmFilter=0,autoSsbFilter=2,filterCandidate=255;
uint32_t filterCandidateAt=0,lastFilterChange=0;
uint8_t activeFilter(){return mode?min(int(ssbFilterAuto?autoSsbFilter:ssbFilter),SSB_FILTER_COUNT-1):min(int(amFilterAuto?autoAmFilter:amFilter),AM_FILTER_COUNT-1);}
int16_t bfo=0;
uint8_t squelch=0;
// 0: off, 1: manual, 2: adaptive RSSI noise estimate (not audio DSP).
uint8_t squelchMode=0,autoSquelchThreshold=6;
int noiseFloorQ8=0;
bool noiseFloorValid=false;
uint32_t squelchTuneAt=0,squelchSampleAt=0;
bool squelchClosed=false;
uint32_t squelchOpenedAt=0;
bool ready=false,dirty=true,menu=false,editing=false,volumeMode=false,agc=true,muted=false,patchLoaded=false;
#include "Sync.h"
bool ampEnabled=true,ampMenu=false,ampEditing=false;
int ampItem=0;
bool infoMenu=false;
bool signalSearch=false;
uint16_t searchRemaining=0,searchOriginal=0;
uint32_t searchAt=0,audioTimerAt=0;
uint8_t audioTimerMinutes=0;
// Defaults preserve the receiver soft-mute default and existing search limits.
uint8_t softMuteDb=8,searchRssi=20,searchSnr=6;
// Zero preserves the chip setting captured after band initialization.
uint8_t fmDeemphasis=0;
int32_t originalFmDeemphasis=-1;
void cancelSearch();
void startSearch();
void pollSearch(uint32_t now);
void setAudioTimer(int minutes);
bool turnFine(int d);
int infoPage=0;
uint16_t step();
bool settingsAvailable=false;
constexpr size_t ECG_SAMPLES=96;
uint8_t ecgSamples[ECG_SAMPLES]={};
size_t ecgWrite=0,ecgCount=0;
int hudVisual[2]={0,0}; // fixed-point percentages (x256)
bool hudVisualInitialized=false;
void resetHud(){ecgWrite=0;ecgCount=0;hudVisual[0]=hudVisual[1]=0;hudVisualInitialized=false;dirty=true;}
uint8_t ecgSnrSamples[ECG_SAMPLES]={};
void recordEcg(uint8_t sample,uint8_t snrSample){
 if(hud!=29)return;
 bool traceChanged=ecgCount<ECG_SAMPLES;
 for(size_t i=0;i<ecgCount;i++)if(ecgSamples[i]!=sample||ecgSnrSamples[i]!=snrSample){traceChanged=true;break;}
 ecgSamples[ecgWrite]=sample;
 ecgSnrSamples[ecgWrite]=snrSample;
 ecgWrite=(ecgWrite+1)%ECG_SAMPLES;
 if(ecgCount<ECG_SAMPLES)ecgCount++;
 if(traceChanged&&!menu)dirty=true;
}
int item=0;
static volatile int encoderState=0, quarters=0, encoderPending=0;
static portMUX_TYPE encoderMux=portMUX_INITIALIZER_UNLOCKED;
static DRAM_ATTR const int8_t encoderTransitions[]={0,-1,1,0,1,0,0,-1,-1,0,0,1,0,1,-1,0};
static void IRAM_ATTR encoderEdge(){
 portENTER_CRITICAL_ISR(&encoderMux);
 const int state=(digitalRead(ENC_A)<<1)|digitalRead(ENC_B);
 if((state^encoderState)==3)quarters=0;
 else quarters+=encoderTransitions[(encoderState<<2)|state];
 encoderState=state;
 if(quarters>=4||quarters<=-4){
  const int next=encoderPending+(quarters>0?1:-1);
  if(next>=-32&&next<=32)encoderPending=next;
  quarters=0;
 }
 portEXIT_CRITICAL_ISR(&encoderMux);
}
bool buttonRaw=true,buttonStable=true,buttonArmed=true;
uint32_t buttonChange=0,pressedAt=0,lastSignal=0,saveAt=0;
uint8_t rssi=0,snr=0;
// Live receiver measurements, not microphone levels. Actual cadence also
// depends on I2C transactions and screen drawing; unchanged values stay steady.
constexpr uint32_t SIGNAL_POLL_MS=100; // 10 real samples/s; avoid redundant I2C traffic.
uint32_t lastBattery=0,lastDraw=0;
int batteryMillivolts=0,batteryLevel=-1;
bool externalPower=false;
// ATS Mini reference Battery.cpp: GPIO4, raw ADC correction 1.702.
// The monitor reads the shared supply: USB voltage is NOT battery charge.
void pollBattery(){
 uint32_t sum=0;
 for(int i=0;i<10;i++)sum+=analogRead(BATTERY_PIN);
 int measured=int(sum*1.702f/10.0f);
 batteryMillivolts=batteryMillivolts?(batteryMillivolts*3+measured)/4:measured;
 bool usb=externalPower?batteryMillivolts>4250:batteryMillivolts>4350;
 const int thresholds[]={3680,3780,3880};
 int level=batteryLevel;
 if(level<0){level=0;while(level<3&&batteryMillivolts>=thresholds[level])level++;}
 else {while(level<3&&batteryMillivolts>thresholds[level]+20)level++;
       while(level>0&&batteryMillivolts<thresholds[level-1]-20)level--;}
 static int shownVoltage=-1;
 int rounded=(batteryMillivolts+25)/50*50;
 if(level!=batteryLevel||usb!=externalPower||rounded!=shownVoltage)dirty=true;
 batteryLevel=level;externalPower=usb;shownVoltage=rounded;
}
String rdsName, rdsText;
String rdsScrollSource;
uint16_t rdsScrollOffset=0;
uint32_t rdsScrollAt=0;
constexpr uint16_t RDS_TEXT_WIDTH=276;
uint16_t rdsScrollWidth=0;
uint8_t rdsNameSegments=0; // Next expected PS segment (0 through 3).
char psBuffer[9]={},rtBuffer[65]={};
uint16_t rtSegments=0;
int8_t rtFlag=-1,rtVersion=-1;
uint32_t lastRdsSyncAt=0;
bool rdsSync=false,stereo=false;
bool fmForceMono=false;
int32_t fmDefaultStereo=-1,fmDefaultMono=-1;
uint32_t lastRds=0;
void resetRds(bool holdAudio=false){
 resetSyncSignal();
 // A new frequency must not inherit a closed squelch from the old station.
 squelchClosed=false;autoSquelchThreshold=6;filterCandidate=255;lastFilterChange=millis();
 digitalWrite(MUTE,(holdAudio||muted)?HIGH:LOW);
 noiseFloorValid=false;squelchTuneAt=millis();squelchOpenedAt=squelchTuneAt;resetHud();rssi=0;snr=0;stereo=false;rdsName="";rdsText="";rdsScrollSource="";rdsScrollOffset=0;rdsScrollWidth=0;rdsScrollAt=millis()+400;rdsNameSegments=0;memset(psBuffer,0,sizeof(psBuffer));memset(rtBuffer,0,sizeof(rtBuffer));rtSegments=0;rtFlag=-1;rtVersion=-1;lastRdsSyncAt=0;rdsSync=false;if(band==0&&ready){radio.getRdsStatus(0,1,0);radio.RdsInit();}dirty=true;}
String notice;
uint32_t noticeUntil=0;
int16_t dialOffsetHz=0; // Separate from the user's manual BFO calibration.
uint32_t dialFrequencyHz(){return uint32_t(frequencies[band])*(band==0?10000UL:1000UL)+dialOffsetHz;}
void applyDialBfo(){radio.applySSBBfo(constrain((autoVfoActive()?0:int(bfo))-dialOffsetHz,-16383,16383));}
bool fineTuning(){return band!=0&&band!=CB_BAND&&mode!=0&&stepIndex>=6;}
uint16_t fineStepHz(){return stepIndex==7?100:10;}
uint16_t step(){return band==CB_BAND?1:band==0?fmSteps[min(int(stepIndex),5)]:amSteps[min(int(stepIndex),5)];}

// Local clock: Internet UTC plus automatically detected local offset.
// Without a backed RTC, elapsed time while powered off is unknown.
bool clockSet=false,clock12h=false;
uint32_t clockBaseSeconds=0;
int64_t clockBaseUs=0;
int clockLastMinute=-1;
int64_t clockSavedAtUs=0;
bool autoClock=true;
bool internetClock=false,zoneDst=false;
int32_t zoneOffset=0;
String zoneName,netClockStatus="Esperando Internet";
uint32_t nextTimeQuery=0;
struct TimeReply { bool ok; int32_t offset; bool dst; char zone[80]; };
QueueHandle_t timeReplies=nullptr;
bool timeQueryRunning=false,forceTimeQuery=false;
bool hfBusy=false;
bool infoRunning=false; // Shared scheduling guard; workers never access receiver/UI.
// One HTTPS policy for all public data endpoints. The peer is not authenticated.
static void configurePublicHttps(HTTPClient& http, WiFiClientSecure& tls){
 tls.setInsecure();
 tls.setHandshakeTimeout(8);
 http.setUserAgent("KALIMAN-ATS-Mini/1.0");
 http.setConnectTimeout(5000);
 http.setTimeout(5000);
 http.useHTTP10(true);
 http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
 http.setRedirectLimit(3);
}
// Limit bytes even without Content-Length and enforce a wall-clock body deadline.
class InfoStream : public Stream {
 HTTPClient& http;
 Stream& input;
 size_t left;
 unsigned bytesSincePause=0;
 int buffered=-1;
 const uint32_t started=millis();
public:
 InfoStream(HTTPClient& h,size_t limit):http(h),input(h.getStream()),left(limit){}
 int available() override {
  const int ready=millis()-started<12000UL?input.available():0;
  return (buffered>=0?1:0)+(ready>0?min(left,size_t(ready)):0);
 }
 int peek() override {
  if(buffered>=0)return buffered;
  while(left && millis()-started<12000UL){
   if(input.available()){
    const int c=input.read();
    if(c>=0){
     --left;
     if(++bytesSincePause==512){bytesSincePause=0;vTaskDelay(1);}
     return buffered=c;
    }
   }
   if(!http.connected())break;
   delay(1);
  }
  return -1;
 }
 int read() override {if(peek()<0)return -1;int c=buffered;buffered=-1;return c;}
 void flush() override {}
 size_t write(uint8_t) override {return 0;}
};
static int nextJsonToken(InfoStream& stream){
 int c;
 while((c=stream.peek())==' '||c=='\t'||c=='\r'||c=='\n')stream.read();
 return c;
}
// ArduinoJson stops at each closing brace. Reuse one filtered document per row.
template<typename Consumer>
static bool readJsonRows(InfoStream& stream, const JsonDocument& filter, Consumer consume){
 if(nextJsonToken(stream)!='[')return false;
 stream.read();
 if(nextJsonToken(stream)==']'){stream.read();return true;}
 JsonDocument row;
 for(;;){
  if(nextJsonToken(stream)!='{' || deserializeJson(row,stream,
     DeserializationOption::Filter(filter),DeserializationOption::NestingLimit(6)))return false;
  consume(row.as<JsonObjectConst>());
  const int separator=nextJsonToken(stream);
  if(separator<0)return false;
  stream.read();
  if(separator==']')return true;
  if(separator!=',')return false;
 }
}

bool infoFetch(const String& url,JsonDocument& doc,const JsonDocument& filter,String* error=nullptr);
static TimeReply fetchTimeZone(){
 TimeReply reply={};
 JsonDocument doc;
 JsonDocument filter;
 filter["success"]=true;filter["timezone"]["offset"]=true;
 filter["timezone"]["id"]=true;filter["timezone"]["is_dst"]=true;
 if(infoFetch("https://ipwho.is/?fields=success,timezone",doc,filter) && doc["success"]==true){
  JsonObject zone=doc["timezone"];
  if(zone["offset"].is<int>() && zone["id"].is<const char*>()){
   reply.offset=zone["offset"].as<int>();
   reply.dst=zone["is_dst"]|false;
   strlcpy(reply.zone,zone["id"].as<const char*>(),sizeof(reply.zone));
   reply.ok=reply.offset>=-50400 && reply.offset<=50400 && reply.zone[0];
  }
 }
 filter.clear();filter["error"]=true;filter["utc_offset"]=true;filter["timezone"]=true;
 if(!reply.ok && infoFetch("https://ipapi.co/json/",doc,filter) && doc["error"]!=true){
  const char* offset=doc["utc_offset"]|"";
  const char* zone=doc["timezone"]|"";
  if(strlen(offset)==5 && (offset[0]=='+'||offset[0]=='-') &&
     strspn(offset+1,"0123456789")==4 && zone[0]){
   int hours=(offset[1]-'0')*10+offset[2]-'0';
   int minutes=(offset[3]-'0')*10+offset[4]-'0';
   if(minutes<60 && hours*60+minutes<=840){
    reply.offset=(offset[0]=='-'?-1:1)*(hours*3600+minutes*60);
    strlcpy(reply.zone,zone,sizeof(reply.zone));reply.ok=true;
   }
  }
 }
 return reply;
}
void timeWorker(void*){
 const TimeReply reply=fetchTimeZone();
 xQueueOverwrite(timeReplies,&reply);vTaskDelete(nullptr);
}
void internetClockTick(){
 if(!timeReplies)timeReplies=xQueueCreate(1,sizeof(TimeReply));
 TimeReply reply;
 if(timeReplies && xQueueReceive(timeReplies,&reply,0)==pdTRUE){
  timeQueryRunning=false;
  if(reply.ok){
   bool zoneChanged=zoneOffset!=reply.offset || zoneDst!=reply.dst || zoneName!=reply.zone;
   zoneOffset=reply.offset;zoneDst=reply.dst;zoneName=reply.zone;
   if(settingsAvailable && zoneChanged){prefs.putInt("tzoffset",zoneOffset);prefs.putBool("tzdst",zoneDst);prefs.putString("tzname",zoneName);}
   netClockStatus="Zona automatica / esperando NTP";nextTimeQuery=millis()+900000UL;
  }else{netClockStatus="Sin zona / reintento en 1 min";nextTimeQuery=millis()+60000UL;}
  dirty=true;
 }
 const bool connected=WiFi.status()==WL_CONNECTED;
 if(connected&&(autoClock||forceTimeQuery)&&!timeQueryRunning&&!infoRunning&&!hfBusy&&timeReplies&&(!nextTimeQuery||int32_t(millis()-nextTimeQuery)>=0)){
  timeQueryRunning=true;forceTimeQuery=false;netClockStatus="Consultando zona por Internet";
  if(xTaskCreate(timeWorker,"clock-http",12288,nullptr,1,nullptr)!=pdPASS){timeQueryRunning=false;nextTimeQuery=millis()+60000UL;}
  dirty=true;
 }
 time_t utc=time(nullptr);
 if(autoClock && utc>=1700000000){
  static time_t lastUtc=0;
  static int32_t lastOffset=0;
  if(internetClock && utc==lastUtc && zoneOffset==lastOffset)return;
  lastUtc=utc;lastOffset=zoneOffset;
  uint32_t seconds=(int64_t(utc)+zoneOffset)%86400;
  clockBaseSeconds=seconds;clockBaseUs=esp_timer_get_time();clockSet=true;
  if(!internetClock){internetClock=true;dirty=true;}
 }
}
uint32_t localClockSeconds(){
 return (clockBaseSeconds+uint64_t((esp_timer_get_time()-clockBaseUs)/1000000LL))%86400UL;
}
void persistClock(){
 if(!settingsAvailable||!clockSet)return;
 prefs.putUInt("clocksec",localClockSeconds());
 prefs.putBool("clockset",true);
 clockSavedAtUs=esp_timer_get_time();
}
void setLocalClock(int hour,int minute){
 // Manual edits must not be overwritten by NTP on the next loop.
 autoClock=false;internetClock=false;forceTimeQuery=false;
 if(settingsAvailable)prefs.putBool("autoclock",false);
 clockBaseSeconds=hour*3600+minute*60;
 clockBaseUs=esp_timer_get_time();clockSet=true;
 persistClock();
}
String localClockText(){
 if(!clockSet)return "Reloj sin ajustar";
 uint32_t seconds=localClockSeconds();int hour=seconds/3600,minute=seconds/60%60;
 char text[20];
 if(clock12h)snprintf(text,sizeof(text),"%02d:%02d %s",hour%12?hour%12:12,minute,hour<12?"AM":"PM");
 else snprintf(text,sizeof(text),"%02d:%02d",hour,minute);
 return String(text);
}
