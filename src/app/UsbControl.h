#pragma once
void usbReply(const char* error=nullptr,bool spectrum=false){
 JsonDocument doc;doc["protocol"]="KALIMAN-USB-1";doc["ok"]=error==nullptr;
 if(error)doc["error"]=error;
 doc["language"]=language;
 if(!error&&!spectrum){
  auto sat=doc["sat"].to<JsonObject>();
  const unsigned id=satTarget?satTarget:satResult.id;
  const auto& channels=satChannels(id);
  sat["id"]=id;sat["busy"]=satBusy||satPending;
  sat["name"]=satResult.id==id&&satResult.name[0]?satResult.name:id==25544?"ISS":id==44909?"RS-44":"";
  sat["ip"]=satAuto;
  const bool matching=satResult.id==id;
  if(satResult.observer&&satResult.automatic==satAuto){sat["lat"]=satResult.lat;sat["lon"]=satResult.lon;}
  const auto& p=satResult.pass;
  if(matching&&!satBusy&&satResult.status==200&&p.start){
   sat["start"]=p.start;sat["peak"]=p.peak;sat["end"]=p.end;
   sat["a"]=p.a;sat["b"]=p.b;sat["c"]=p.c;sat["e"]=p.e;
  }
  if(channels.up){sat["up"]=channels.up;sat["down"]=channels.down;sat["extra"]=localize(channels.extra);}
 }

 doc["ready"]=ready;doc["band"]=band;doc["band_name"]=bands[band].name;
 doc["tune_step_hz"]=fineTuning()?fineStepHz():uint32_t(step())*(band==0?10000UL:1000UL);
 doc["cb_channel"]=band==CB_BAND?cbChannel(frequencies[band])+1:0;
 doc["frequency_hz"]=dialFrequencyHz();
 doc["mode"]=band==0?"FM":modes[mode];
 doc["automatic_mode"]=false;doc["sync_enabled"]=afcEnabled;doc["sync_active"]=autoVfoActive();doc["bfo_hz"]=bfo;
 doc["agc"]=band==0||agc;doc["attenuation"]=attenuation;
 if(band){doc["filter_auto"]=mode?ssbFilterAuto:amFilterAuto;doc["filter_index"]=activeFilter();}
 doc["clip_advice"]=static_cast<uint8_t>(clipAdvice());
 doc["volume"]=volume;doc["mute"]=muted;doc["squelch"]=squelch;
 doc["squelch_mode"]=squelchMode;doc["rssi"]=rssi;doc["snr"]=snr;
 if(spectrum){
  uint32_t seq;uint8_t bins[AudioWaterfall::bins];
  portENTER_CRITICAL(&cwLock);seq=waterfallSequence;memcpy(bins,waterfallLatest,sizeof(bins));portEXIT_CRITICAL(&cwLock);
  static uint32_t sent=0;
  if(waterfallActive&&!strcmp(waterfallStatus,"active")&&seq!=sent){
   char hex[AudioWaterfall::bins+1];
   for(size_t i=0;i<sizeof(bins);++i)hex[i]="0123456789abcdef"[bins[i]&15];
   hex[sizeof(bins)]=0;doc["spectrum"]=String(hex);sent=seq;
  }
  doc["spectrum_status"]=!waterfallActive&&!strcmp(waterfallStatus,"active")?"Esperando captura":waterfallStatus;
 }
 // Reuse the output buffer for frequent STATUS polls.
 static String response;
 response.remove(0);
 serializeJson(doc,response);response+='\n';controlUsb.print(response);
}
void usbCommand(char* line){
 char* arg=strchr(line,' ');if(arg){*arg++=0;while(*arg==' ')arg++;}
 if(!strcmp(line,"STATUS")){usbReply();return;}
 if(!strcmp(line,"BANDS")){
  JsonDocument doc;doc["protocol"]="KALIMAN-USB-1";doc["ok"]=true;
  JsonArray list=doc["bands"].to<JsonArray>();
  for(int i=0;i<BAND_COUNT;i++){JsonObject b=list.add<JsonObject>();b["id"]=i;b["name"]=bands[i].name;b["min_hz"]=uint32_t(bands[i].lo)*(i==0?10000UL:1000UL);b["max_hz"]=uint32_t(bands[i].hi)*(i==0?10000UL:1000UL);}
  String response;serializeJson(doc,response);response+='\n';controlUsb.print(response);return;
 }
 if(!ready){usbReply("RADIO_NOT_READY");return;}
 if(!strcmp(line,"SPECTRUM")){usbWaterfallRequested=true;usbWaterfallAt=millis();usbReply(nullptr,true);return;}
 if(!arg||!*arg){usbReply("MISSING_ARGUMENT");return;}
 if(!strcmp(line,"SATCFG")){
  SatRequest next{};
  const char* error=nullptr;
  if(satBusy)error="SAT_BUSY";
  else if(!parseSatConfig(arg,next))error="INVALID_SAT_CONFIG";
  else if(!settingsAvailable||prefs.putString("satCfg",arg)!=strlen(arg))error="SAT_SAVE_FAILED";
  else{
   satConfig=next;satResult={};dirty=true;
  }
  memset(arg,0,strlen(arg));
  usbReply(error);return;
 }
 if(!strcmp(line,"PROFILE")){
  const bool ft8=!strcmp(arg,"FT8")||!strncmp(arg,"FT8 ",4);
  if(!ft8&&strcmp(arg,"CW")){usbReply("INVALID_PROFILE");return;}
  if(!ft8&&(!band||band==CB_BAND)){usbReply("CW_REQUIRES_HF_BAND");return;}
  if(ft8){
   const char* preset=arg[3]?arg+4:"14074";
   static const struct {const char* key; uint16_t khz; uint16_t baseLo;} presets[]={
    {"1840",1840,1800},{"3573",3573,3500},{"7074",7074,7000},
    {"10136",10136,10100},{"14074",14074,14000},{"18100",18100,18068},
    {"21074",21074,21000},{"24915",24915,24890},{"28074",28074,28000}
   };
   int target=-1;
   // Match the amateur band by its bounds, not its saved array index.
   for(const auto& p:presets){
    if(strcmp(preset,p.key))continue;
    for(int i=1;i<BAND_COUNT;++i){
     if(i==CB_BAND||bands[i].lo>p.khz||bands[i].hi<p.khz)continue;
     if(bands[i].lo!=p.baseLo&&!(p.khz==1840&&bands[i].lo==1810))continue;
     target=i;frequencies[i]=p.khz;break;
    }
    break;
   }
   if(target<0){usbReply("INVALID_FT8_BAND");return;}
   changeBandMemory(target);
  }
  mode=2;bfo=ft8?0:700;afcEnabled=false;ssbFilterAuto=false;ssbFilter=ft8?2:4;
  selectBand(false);usbReply();return;
 }
 if(!strcmp(line,"MODE")){
  int m=!strcmp(arg,"AM")?0:!strcmp(arg,"LSB")?1:!strcmp(arg,"USB")?2:-1;
  if(band==0){if(strcmp(arg,"FM")){usbReply("FM_BAND_ONLY");return;}usbReply();return;}
  if(m<0||(band==CB_BAND&&m!=0)){usbReply("INVALID_MODE");return;}
  if(mode!=m){mode=m;bfo=0;selectBand(false);}usbReply();return;
 }
 errno=0;char* end=nullptr;long n=strtol(arg,&end,10);
 if(errno||end==arg||*end){usbReply("INVALID_NUMBER");return;}
 if(!strcmp(line,"LANG")){
  if(n<0||n>=LANGUAGE_COUNT){usbReply("INVALID_LANGUAGE");return;}
  if(language!=n){language=uint8_t(n);changed();}
 }else if(!strcmp(line,"BAND")){
  if(n<0||n>=BAND_COUNT){usbReply("INVALID_BAND");return;}
  if(n!=band){changeBandMemory(n);selectBand(false);}
 }else if(!strcmp(line,"TUNE")){
  if(n< -20||n>20||n==0){usbReply("INVALID_TUNE_STEPS");return;}
  const Band& b=bands[band];
  uint16_t f=band==CB_BAND?cbFrequencies[wrap(cbChannel(frequencies[band])+int(n),40)]:
   constrain(long(frequencies[band])+n*step(),long(b.lo),long(b.hi));
  cancelSearch();if(f!=frequencies[band]){frequencies[band]=f;tuneConfirmed(f);resetRds();changed();}
 }else if(!strcmp(line,"FREQ")){
  long unit=band==0?10000:1000;
  if(n< long(bands[band].lo)*unit||n>long(bands[band].hi)*unit||n%unit){usbReply("FREQUENCY_OUT_OF_RANGE_OR_RESOLUTION");return;}
  uint16_t f=n/unit;
  if(band==CB_BAND&&cbFrequencies[cbChannel(f)]!=f){usbReply("INVALID_CB_CHANNEL_FREQUENCY");return;}
  cancelSearch();frequencies[band]=f;tuneConfirmed(f);resetRds();changed();
 }else if(!strcmp(line,"AUTOMODE")){
  if(n<0||n>1){usbReply("RANGE_0_1");return;}
  usbReply("AUTOMODE_REMOVED_USE_MODE");return;
 }else if(!strcmp(line,"SYNC")){
  if(n<0||n>1){usbReply("RANGE_0_1");return;}
  
  if(!band||!mode||band==CB_BAND){usbReply("SYNC_REQUIRES_LSB_USB_AM_CARRIER");return;}
  if(afcEnabled!=bool(n)){setSyncPreference(bool(n));audioSettings();changed();}
 }else if(!strcmp(line,"AGC")||!strcmp(line,"ATT")||!strcmp(line,"FILTER")){
  if(!band){usbReply("AM_SSB_ONLY");return;}
  if(!strcmp(line,"AGC")){
   if(n<0||n>1){usbReply("RANGE_0_1");return;}agc=n;
  }else if(!strcmp(line,"ATT")){
   if(n<0||n>26){usbReply("RANGE_0_26");return;}agc=false;attenuation=n;
  }else{
   if(n< -1||n>=(mode?SSB_FILTER_COUNT:AM_FILTER_COUNT)){usbReply("INVALID_FILTER");return;}
   if(mode){ssbFilterAuto=n==-1;if(n>=0)ssbFilter=n;}
   else{amFilterAuto=n==-1;if(n>=0)amFilter=n;}
  }
  audioSettings();changed();
 }else if(!strcmp(line,"BFO")){
  if(!band||!mode||band==CB_BAND){usbReply("SSB_ONLY");return;}
  if(n< -16000||n>16000){usbReply("RANGE_MINUS16000_16000");return;}
  setSyncPreference(false);bfo=n;audioSettings();changed();
 }else if(!strcmp(line,"VOLUME")){
  if(n<0||n>63){usbReply("RANGE_0_63");return;}volume=n;audioSettings();changed();
 }else if(!strcmp(line,"MUTE")){
  if(n<0||n>1){usbReply("RANGE_0_1");return;}muted=n;audioSettings();changed();
 }else if(!strcmp(line,"SQL")){
  if(n<0||n>80){usbReply("RANGE_0_80");return;}squelch=n;updateSquelch(millis());changed();
 }else if(!strcmp(line,"SQLMODE")){
  if(n<0||n>2){usbReply("RANGE_0_2");return;}squelchMode=n;noiseFloorValid=false;autoSquelchThreshold=6;updateSquelch(millis());changed();
 }else{usbReply("UNKNOWN_COMMAND");return;}
 usbReply();
}
void usbControlTick(){
 static char line[192];static size_t used=0;static const char* lineError=nullptr;
 int budget=128;
 while(budget--&&controlUsb.available()){
  int c=controlUsb.read();if(c<0)break;
  if(c=='\r')continue;
  if(c=='\n'){
   line[used]=0;
   if(lineError)usbReply(lineError);
   else if(used)usbCommand(line);
   used=0;lineError=nullptr;break;
  }
  if(lineError)continue;
  if(c<32||c>126)lineError="INVALID_LINE_CHARACTER";
  else if(used>=sizeof(line)-1)lineError="LINE_TOO_LONG";
  else line[used++]=char(c);
 }
}
