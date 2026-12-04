#pragma once
void changed(){dirty=true;saveAt=millis()+750;if(!saveAt)saveAt=1;}
static const char* clipReceptionTip();
void message(const char* text){notice=text;noticeUntil=millis()+2200;dirty=true;}
void rememberBandTuning(){bandTuning[band]={bfo,mode,stepIndex};}
static int clipBandMode(){
 const char* name=bands[band].name;
 if(!band||band==CB_BAND||strstr(name," AM"))return 0;
 if(strstr(name," USB"))return 2;
 if(strstr(name," LSB"))return 1;
 if(!strncmp(name,"Afic. ",6)||(name[0]>='0'&&name[0]<='9'&&strstr(name,"m "))){
  const uint16_t khz=bands[band].initial;
  return khz>=10000||(khz>=5250&&khz<=5450)?2:1;
 }
 return 0;
}
// Receive tuning increments, not channel allocations. FM uses 10 kHz
// units in fmSteps; AM/SSB uses kHz in amSteps. CB uses its channel table.
static uint8_t clipBandStep(uint8_t id){
 if(id==0)return 2; // 100 kHz: also reaches both FM channel grids when aligned.
 if(id==CB_BAND)return 0; // step() and the dial advance by channel number.
 if(id==1)return 2; // LW: 9 kHz.
 if(id==2)return region==2?3:2; // MW: 10 kHz in R2, 9 kHz otherwise.
 if(id==3||(id>=4&&id<=17)||id==30||id==37||(id>=38&&id<=50))return 1; // 5 kHz.
 return 0; // Amateur bands, 11 m wide and time references: 1 kHz.
}
void changeBandMemory(uint8_t target){
 if(target==band)return;
 rememberBandTuning();
 band=target;
 const auto &saved=bandTuning[band];
 mode=clipBandMode();
 bfo=saved.modeId==mode?saved.fine:0;
 stepIndex=clipBandStep(band);
}
void captureVfo(){vfo[activeVfo]={frequencies[band],bfo,band,mode,stepIndex};}
void waitTuneComplete(){
 uint32_t start=millis();
 do {radio.getStatus(0,0);if(radio.getTuneCompleteTriggered()){radio.getStatus(1,0);return;}delay(2);} while(millis()-start<250);
 Serial.println("SI4732: timeout de confirmacion de sintonia");
}
void tuneConfirmed(uint16_t f){
 digitalWrite(MUTE,HIGH);
 dialOffsetHz=0;
 radio.setFrequency(f);
 waitTuneComplete();
 if(band!=0&&mode!=0)applyDialBfo();
 digitalWrite(MUTE,(muted||squelchClosed)?HIGH:LOW);
}
void switchVfo(){
 rememberBandTuning();captureVfo();activeVfo^=1;
 const VfoState &v=vfo[activeVfo];
 band=v.bandId;mode=band==CB_BAND?0:v.modeId;stepIndex=v.stepId;bfo=v.fine;
 frequencies[band]=constrain(v.frequency,bands[band].lo,bands[band].hi);selectBand(false);changed();
 message(activeVfo?"VFO B activo":"VFO A activo");
}
void save(){
 if(!settingsAvailable){saveAt=0;return;}
 rememberBandTuning();captureVfo();
 bool ok=(prefs.putBytes("bandTune1",bandTuning,sizeof(bandTuning))==sizeof(bandTuning));
 ok=(prefs.putBytes("vfoAB",vfo,sizeof(vfo))==sizeof(vfo))&&ok;ok=(prefs.putUChar("vfoSel",activeVfo)==1)&&ok;
 ok=(prefs.putBool("rdsOn",rdsEnabled)==1)&&ok;ok=(prefs.putUChar("lcdSleep",screenSleep)==1)&&ok;
 ok=(prefs.putBool("clock12",clock12h)==1)&&ok;
 ok=(prefs.putBool("autoclock",autoClock)==1)&&ok;
 ok=(prefs.putBool("fmmono",fmForceMono)==1)&&ok;ok=(prefs.putUChar("lang",language)==1)&&ok;ok=(prefs.putUChar("band",band)==1)&&ok;ok=(prefs.putUChar("mode",mode)==1)&&ok;ok=(prefs.putUChar("vol",volume)==1)&&ok;
 ok=(prefs.putBool("afa",amFilterAuto)==1)&&ok;ok=(prefs.putBool("sfa",ssbFilterAuto)==1)&&ok;ok=(prefs.putUChar("step",stepIndex)==1)&&ok;ok=(prefs.putUChar("af",amFilter)==1)&&ok;ok=(prefs.putUChar("sf",ssbFilter)==1)&&ok;
 ok=(prefs.putUChar("fmdeemp",fmDeemphasis)==1)&&ok;
 ok=(prefs.putUChar("softmute",softMuteDb)==1)&&ok;ok=(prefs.putUChar("seekrssi",searchRssi)==1)&&ok;ok=(prefs.putUChar("seeksnr",searchSnr)==1)&&ok;
 ok=(prefs.putUChar("att",attenuation)==1)&&ok;ok=(prefs.putBool("agc",agc)==1)&&ok;ok=(prefs.putUChar("hud",hud)==1)&&ok;
 ok=(prefs.putUChar("sqlmode",squelchMode)==1)&&ok;ok=(prefs.putUChar("sql",squelch)==1)&&ok;ok=(prefs.putBool("afc",afcEnabled)==1)&&ok;ok=(prefs.putBool("amp",ampEnabled)==1)&&ok;ok=(prefs.putUChar("theme",theme)==1)&&ok;ok=(prefs.putUChar("region",region)==1)&&ok;ok=(prefs.putShort("bfo",bfo)==2)&&ok;ok=(prefs.putBytes("freq",frequencies,sizeof(frequencies))==sizeof(frequencies))&&ok;
 saveAt=0;
 if(!ok){
  Serial.println("NVS: error al guardar ajustes o frecuencias");
  message("Error al guardar memoria");
  saveAt=millis()+5000;
  if(!saveAt)saveAt=1;
 }
}
void updateSquelch(uint32_t now){
 // Only use settled, normal reception samples.
 bool supported=band==0||mode==0;
 bool settled=now-squelchTuneAt>=500;
 if(squelchMode==2&&supported&&settled&&now-squelchSampleAt>=100){
  squelchSampleAt=now;
  // A strong station must not train the noise floor upward.
  if(snr<=3){
   int sample=int(rssi)*256;
   if(!noiseFloorValid){noiseFloorQ8=sample;noiseFloorValid=true;}
   else noiseFloorQ8+=(sample-noiseFloorQ8)/(sample<noiseFloorQ8?4:128);
   autoSquelchThreshold=constrain((noiseFloorQ8+128)/256+6,6,80);
  }
 }
 uint8_t threshold=squelchMode==2?autoSquelchThreshold:squelch;
 bool close=squelchClosed;
 if(!squelchMode||!supported||!settled||!threshold)close=false;
 else if(rssi>=int(threshold)+3){
  close=false;squelchOpenedAt=now;
 }else if(rssi<threshold&&now-squelchOpenedAt>=350)close=true;
 if(close!=squelchClosed){squelchClosed=close;digitalWrite(MUTE,(muted||close)?HIGH:LOW);dirty=true;}
}

void audioSettings(){
 if(!ready)return;
 digitalWrite(MUTE,HIGH);
 digitalWrite(AMP,ampEnabled?HIGH:LOW);
 // Lift nonzero listening levels slightly without changing saved settings.
 const uint8_t outputVolume = (muted || volume == 0) ? 0 : min(int(volume) + 2, 63);
 radio.setVolume(outputVolume);
 // FM must not inherit manual AM/SSB attenuation from a saved setting.
 radio.setAutomaticGainControl(band==0?0:(agc?0:1),band==0?0:attenuation);
 if(band==0&&originalFmDeemphasis>=0)
  radio.setFMDeEmphasis(fmDeemphasis?fmDeemphasis:uint8_t(originalFmDeemphasis));
 if(band==0&&fmDefaultStereo>=0&&fmDefaultMono>=0){
  radio.setFmBlendStereoThreshold(fmForceMono?127:uint8_t(fmDefaultStereo));
  radio.setFmBlendMonoThreshold(fmForceMono?127:uint8_t(fmDefaultMono));
 }
 if(band!=0){
  if(mode==0){radio.setBandwidth(activeFilter(),1);radio.setAmSoftMuteMaxAttenuation(softMuteDb);
   // Native AM AVC adjusts volume gain continuously inside the receiver.
   // 48 dB is its documented default ceiling, not a forced instantaneous gain.
   radio.setAvcAmMaxGain(48);
  }
  else {
   // SYNC tracks an AM carrier; suppressed-carrier SSB needs manual BFO.
   const bool sync=autoVfoActive();
   radio.configureSSBAudio(activeFilter(),sync);
   applyDialBfo();
   radio.setSsbSoftMuteMaxAttenuation(softMuteDb);
  }
 }
 digitalWrite(MUTE,(muted||squelchClosed)?HIGH:LOW);
}
void updateAutoFilter(uint32_t now,bool showClip){
 if(band==0||!((mode)?ssbFilterAuto:amFilterAuto))return;
 if(now-squelchTuneAt<1200)return;
 // Conservative SNR heuristic, not an adjacent-channel or audio analyser.
 uint8_t current=activeFilter(),target=current;
 if(mode){
  if(snr<=5)target=0; else if(snr<=10)target=1;
  else if(snr>=15)target=2;
 }else{
  if(snr<=5)target=3; else if(snr<=10)target=2;
  else if(snr>=15)target=0;
 }
 if(target==current){filterCandidate=255;return;}
 if(filterCandidate!=target){filterCandidate=target;filterCandidateAt=now;return;}
 // Require stable conditions and at least eight seconds between changes.
 if(now-filterCandidateAt<3000||now-lastFilterChange<8000)return;
 if(mode)autoSsbFilter=target;else autoAmFilter=target;
 filterCandidate=255;lastFilterChange=now;audioSettings();dirty=true;
 if(showClip)
  message(target<current?(mode?"Clip: filtro mas estrecho":"Clip: filtro mas ancho"):(mode?"Clip: filtro mas ancho":"Clip: filtro mas estrecho"));
}
void selectBand(bool showLoading=true){
 dialOffsetHz=0;
 cancelSearch();
 // Keep the user's AFC preference across band/mode changes.
 resetSyncSignal();
 if(band==0||band==CB_BAND){mode=0;bfo=0;}
 if(band==CB_BAND)frequencies[band]=cbFrequencies[cbChannel(frequencies[band])];
 if(!ready)return;
 if((band==0||mode==0)&&stepIndex>5)stepIndex=2;
 
 const bool wasSquelchClosed=squelchClosed;
 digitalWrite(MUTE,HIGH);digitalWrite(AMP,LOW);
 const Band &b=bands[band];
 if(band==0){radio.setFM(b.lo,b.hi,frequencies[band],step());patchLoaded=false;
  // Capture chip defaults after FM power-up; never guess restoration values.
  originalFmDeemphasis=radio.getProperty(FM_DEEMPHASIS);
  fmDefaultStereo=radio.getProperty(FM_BLEND_STEREO_THRESHOLD);
  fmDefaultMono=radio.getProperty(FM_BLEND_MONO_THRESHOLD);
  radio.setRdsConfig(1,2,2,2,2);radio.setFifoCount(1);}
 else if(mode==0){radio.setAM(b.lo,b.hi,frequencies[band],step());patchLoaded=false;
  // audioSettings restores the automatic AVC default after every AM tune.
 }
 else{
  if(!patchLoaded){
   if(showLoading){
    screen.fillScreen(0);screen.setTextColor(0xFFFF,0);screen.setTextSize(2);screen.setCursor(12,65);screen.print("Cargando SSB...");
   }
   radio.loadPatch(ssbPatch,sizeof(ssbPatch),ssbFilter);patchLoaded=true;
   radio.invalidateSSBConfig();
   radio.configureSSBAudio(activeFilter(),autoVfoActive());
   radio.startPatchedSSB(b.lo,b.hi,frequencies[band],step(),mode);
  }else radio.retuneSSB(b.lo,b.hi,frequencies[band],step(),mode);
 }
 waitTuneComplete();resetRds(true);squelchClosed=wasSquelchClosed;
 // Hold the hardware clamp through chip audio restoration.
 radio.setVolume(0);delay(50);audioSettings();changed();
}
// Cooperative search: one settled RSSI/SNR measurement per tuning step.
// This is a signal detector, not a station identification or voice detector.
void cancelSearch(){
 if(signalSearch)changed(); // Preserve the current tuning when a search is cancelled.
 signalSearch=false;
}
void startSearch(){
 if(!ready)return;
 if(band&&mode){message("Busqueda solo AM / FM");return;}
 
 // Search must not inherit an old station's closed squelch.
 squelchClosed=false;digitalWrite(MUTE,muted?HIGH:LOW);
 searchOriginal=frequencies[band];
 searchRemaining=band==CB_BAND?40:(bands[band].hi-bands[band].lo)/step()+1;
 signalSearch=true;searchAt=millis();message("Buscando / pulsar cancela");
}
void pollSearch(uint32_t now){
 if(!signalSearch||int32_t(now-searchAt)<0)return;
 // First call tunes; subsequent calls evaluate after 150 ms settling.
 if(searchRemaining!=(band==CB_BAND?40:(bands[band].hi-bands[band].lo)/step()+1)){
  radio.getCurrentReceivedSignalQuality(0);
  if(radio.getCurrentRSSI()>=max(int(searchRssi),squelchMode==1?int(squelch):0)&&radio.getCurrentSNR()>=searchSnr){
   cancelSearch();resetRds();changed();message("Senal encontrada");return;
  }
 }
 if(searchRemaining==0){
  cancelSearch();frequencies[band]=searchOriginal;tuneConfirmed(searchOriginal);
  resetRds();message("Sin senal / frecuencia restaurada");return;
 }
 int f=band==CB_BAND?cbFrequencies[(cbChannel(frequencies[band])+1)%40]:frequencies[band]+step();
 if(f>bands[band].hi)f=bands[band].lo;
 frequencies[band]=f;tuneConfirmed(f);searchRemaining--;searchAt=millis()+150;dirty=true;
}
void setAudioTimer(int minutes){
 audioTimerMinutes=constrain(minutes,0,120);
 audioTimerAt=audioTimerMinutes?millis()+uint32_t(audioTimerMinutes)*60000UL:0;
 dirty=true;
}
