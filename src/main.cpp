#include "app/Core.h"
#include "app/BandData.h"
#include "app/AppState.h"
#include "app/Theme.h"
#include "app/Runtime.h"
#include "app/Tuning.h"
#include "app/UiPrimitives.h"
#include "app/Hud.h"
#include "app/Wifi.h"
#include "app/CwWaterfall.h"
#include "app/Screens.h"
#include "app/Rds.h"
#include "app/Input.h"
#include "app/TurnFine.h"
#include "app/UsbControl.h"

void usbControlTick();
void setup(){
 controlUsb.begin(115200);
 analogReadResolution(12);
 // The ESP32 Arduino ADC channel must exist before its attenuation is set.
 (void)analogRead(BATTERY_PIN);
 analogSetPinAttenuation(BATTERY_PIN,ADC_11db);
 pollBattery();
 pinMode(AMP,OUTPUT);digitalWrite(AMP,LOW);
 pinMode(MUTE,OUTPUT);digitalWrite(MUTE,LOW);
 pinMode(POWER,OUTPUT);digitalWrite(POWER,HIGH);delay(100);
 Wire.begin(SDA_PIN,SCL_PIN);
 pinMode(BL,OUTPUT);digitalWrite(BL,LOW);
 screen.init();screen.setRotation(3);screen.fillScreen(0);digitalWrite(BL,HIGH);
 // RGB332 halves the sprite allocation, leaving ~53 KiB more for Wi-Fi/TLS.
 // Keep the same drawing surface, layout and refresh behavior.
 ui.setColorDepth(8);
 if(!ui.createSprite(320,170)){
  screen.setTextColor(0xFFFF,0);screen.setCursor(8,50);screen.print("Error: memoria de pantalla");
  Serial.println("No se pudo reservar el buffer de pantalla; radio desactivada.");
  while(true){usbControlTick();delay(10);}
 }
 ui.setTextWrap(false);
 rdsName.reserve(8);rdsText.reserve(64);rdsScrollSource.reserve(64);notice.reserve(64);
 pinMode(ENC_A,INPUT_PULLUP);pinMode(ENC_B,INPUT_PULLUP);pinMode(BUTTON,INPUT_PULLUP);
 encoderState=(digitalRead(ENC_A)<<1)|digitalRead(ENC_B);
 settingsAvailable=prefs.begin("ats-custom",false);
 loadSatConfig();
 if(settingsAvailable){
  const uint8_t cycle=prefs.getUChar("cowcycle",0)%3;
  startupAbductCow=(cycle==0);
  if(prefs.putUChar("cowcycle",(cycle+1)%3)!=1)startupAbductCow=true;
 }
 weatherImperial=prefs.getBool("wxUS",prefs.getBool("wxF",false));
 clock12h=prefs.getBool("clock12",false);
 autoClock=prefs.getBool("autoclock",true);
 zoneName=prefs.isKey("tzname") ? prefs.getString("tzname", "") : "";zoneOffset=constrain(prefs.getInt("tzoffset",0),-50400,50400);zoneDst=prefs.getBool("tzdst",false);
 wifiAutoEnabled=settingsAvailable&&prefs.getBool("wifion",false);
 if(settingsAvailable)wifiNextSlot=prefs.getUChar("wifiLast",0)%wifiSlots;
 if(wifiAutoEnabled)wifiBeginSaved();
 else Serial.println("WiFi: autoconexion desactivada; conecta una red desde el menu");
 if(settingsAvailable&&prefs.getBool("clockset",false)){
  clockBaseSeconds=prefs.getUInt("clocksec",0)%86400UL;
  clockBaseUs=esp_timer_get_time();clockSavedAtUs=clockBaseUs;clockSet=prefs.getBool("clockset",false);
 }
 fmForceMono=prefs.getBool("fmmono",false);
 if(settingsAvailable&&prefs.isKey("automode"))prefs.remove("automode");
 language=constrain(prefs.getUChar("lang",0),0,LANGUAGE_COUNT-1);
 if(!settingsAvailable)Serial.println("Ajustes no disponibles: se usaran valores iniciales.");
 ampEnabled=prefs.getBool("amp",true);
 afcEnabled=prefs.getBool("afc",true); // Restore preference; activation remains SSB-only.
 rdsEnabled=prefs.getBool("rdsOn",true);screenSleep=constrain(prefs.getUChar("lcdSleep",0),0,10);
 activeVfo=constrain(prefs.getUChar("vfoSel",0),0,1);
 if(prefs.isKey("vfoAB") && prefs.getBytesLength("vfoAB")==sizeof(vfo)){
  VfoState loaded[2]={};
  if(prefs.getBytes("vfoAB",loaded,sizeof(loaded))==sizeof(loaded)){
   // Region bounds are applied later; reject corrupt data, not valid presets.
   for(int i=0;i<2;i++){auto &v=loaded[i];if(v.modeId==MODE_COUNT)v.modeId=0;if(v.bandId<BAND_COUNT&&v.modeId<MODE_COUNT&&v.stepId<8&&v.fine>=-16000&&v.fine<=16000&&v.frequency>0&&v.frequency<= (v.bandId==0?10800:30000))vfo[i]=v;}
  }
 }
 squelch=constrain(prefs.getUChar("sql",0),0,80);
 squelchMode=constrain(prefs.getUChar("sqlmode",squelch?1:0),0,2);
 for(int i=0;i<BAND_COUNT;i++)frequencies[i]=bands[i].initial;
 size_t savedFreqBytes=prefs.isKey("freq") ? prefs.getBytesLength("freq") : 0;
 if(savedFreqBytes && savedFreqBytes<=sizeof(frequencies) && savedFreqBytes%sizeof(uint16_t)==0){
  // Preserve defaults on failed reads; older, shorter band tables remain valid.
  uint16_t pending[BAND_COUNT];memcpy(pending,frequencies,sizeof(pending));
  if(prefs.getBytes("freq",pending,savedFreqBytes)==savedFreqBytes)
   memcpy(frequencies,pending,sizeof(frequencies));
 }
 for(int i=0;i<BAND_COUNT;i++)frequencies[i]=constrain(frequencies[i],bands[i].lo,bands[i].hi);
 band=constrain(prefs.getUChar("band",0),0,BAND_COUNT-1);mode=prefs.getUChar("mode",0);if(mode>=MODE_COUNT)mode=0;
 volume=constrain(prefs.getUChar("vol",12),0,63);stepIndex=constrain(prefs.getUChar("step",2),0,7);
 amFilterAuto=prefs.getBool("afa",false);ssbFilterAuto=prefs.getBool("sfa",false);
 amFilter=constrain(prefs.getUChar("af",3),0,AM_FILTER_COUNT-1);ssbFilter=constrain(prefs.getUChar("sf",1),0,SSB_FILTER_COUNT-1);
 fmDeemphasis=constrain(prefs.getUChar("fmdeemp",0),0,2);
 // Legacy manual amavc preference is intentionally ignored.
 softMuteDb=constrain(prefs.getUChar("softmute",8),0,8);
 searchRssi=constrain(prefs.getUChar("seekrssi",20),0,80);searchSnr=constrain(prefs.getUChar("seeksnr",6),0,50);
 attenuation=constrain(prefs.getUChar("att",0),0,26);agc=prefs.getBool("agc",true);hud=canonicalHud(prefs.getUChar("hud",DEFAULT_HUD));
 theme=constrain(prefs.getUChar("theme",0),0,THEME_COUNT-1);region=constrain(prefs.getUChar("region",0),0,6);applyRegion();
 bfo=constrain(prefs.getShort("bfo",0),-16000,16000);
 for(auto &entry:bandTuning)entry={0,255,0};
 if(prefs.isKey("bandTune1") && prefs.getBytesLength("bandTune1")==sizeof(bandTuning)){
  BandTuning loaded[BAND_COUNT];
  if(prefs.getBytes("bandTune1",loaded,sizeof(loaded))==sizeof(loaded)){
   for(int i=0;i<BAND_COUNT;i++){
    auto &entry=loaded[i];
    if(entry.modeId==MODE_COUNT)entry.modeId=0;
    if(entry.modeId<MODE_COUNT&&entry.stepId<8&&entry.fine>=-16000&&entry.fine<=16000)
     bandTuning[i]=entry;
   }
  }
 }
 // Existing active-band settings remain authoritative on upgrade.
 rememberBandTuning();
 const uint32_t startupAt=millis();
 uint32_t startupFrameAt=startupAt;
 drawStartup(0);
 while(uint32_t(millis()-startupAt)<6000UL){
  usbControlTick();
  const uint32_t now=millis();
  if(uint32_t(now-startupFrameAt)>=33UL){
   startupFrameAt=now;drawStartup(now-startupAt);
  }
  delay(1); // Yield to the ESP32 tasks throughout the presentation.
 }
 drawStartup(6000);
 resetHud();
 ready=radio.getDeviceI2CAddress(RESET)!=0;
 // Welcome finishes before a separate SSB loading screen is shown.
 if(ready){radio.setup(RESET,0);selectBand(true);}else Serial.println("No se detecta SI4732; amplificador desactivado.");
 // Synchronize the button after startup to avoid a phantom click.
 buttonRaw=buttonStable=digitalRead(BUTTON);
 buttonArmed=buttonStable; // Ignore the release of a button held during boot.
 buttonChange=millis();
 // Discard encoder transitions made during the blocking startup sequence.
 encoderState=(digitalRead(ENC_A)<<1)|digitalRead(ENC_B);quarters=0;
 attachInterrupt(digitalPinToInterrupt(ENC_A),encoderEdge,CHANGE);
 attachInterrupt(digitalPinToInterrupt(ENC_B),encoderEdge,CHANGE);
 draw();dirty=false;
}
void loop(){
 if(!lastInteraction)lastInteraction=millis();
 portENTER_CRITICAL(&encoderMux);
 const int pending=encoderPending;
 const int d=pending>0?1:pending<0?-1:0;
 encoderPending=pending-d;
 portEXIT_CRITICAL(&encoderMux);
 bool inputWake=!digitalRead(BUTTON)||d!=0;
 if(inputWake){lastInteraction=millis();if(screenAsleep){digitalWrite(BL,HIGH);screenAsleep=false;dirty=true;}}
 if(screenSleep&&!screenAsleep&&millis()-lastInteraction>=uint32_t(screenSleep)*30000){digitalWrite(BL,LOW);screenAsleep=true;}
 if(!screenSleep&&screenAsleep){digitalWrite(BL,HIGH);screenAsleep=false;dirty=true;}

 bool menuTurn=false;
 if(d){
  if(ready){
   menuTurn=menu||resetMenu||wifiMenu||internetInfoMenu;
   if(signalSearch){cancelSearch();resetRds();}
   if(cwPage||cwHome){}
   else if(internetInfoMenu){if(infoTab==5)satRotate(d);else if(infoTab==1&&propagationPage!=1)propagationGroup=wrap(propagationGroup+d,sizeof(forecastGroups)/sizeof(forecastGroups[0]));else if(infoTab==4)hfOffset=constrain(hfOffset+d,0,max(0,int(hfData.count)-5));else if(infoTab==3)weatherUnitsChoice=!weatherUnitsChoice;dirty=true;}
   else if(wifiMenu){wifiTurn(d);}
   else if(resetMenu){resetConfirmed=!resetConfirmed;dirty=true;}
   else if(menu){if(infoMenu){infoPage=wrap(infoPage+d,2);dirty=true;}else if(ampMenu){
    if(ampEditing){volume=constrain(int(volume)+d,0,63);audioSettings();changed();}
    else{ampItem=wrap(ampItem+d,3);dirty=true;}
   }else if(editing)adjust(d);else{
    if(menuRoot)menuGroup=wrap(menuGroup+d,MENU_GROUP_COUNT+1);
    else{menuPosition=wrap(menuPosition+d,menuGroups[menuGroup].count);item=menuGroups[menuGroup].ids[menuPosition];}
    dirty=true;
   }}
   else if(volumeMode){volume=constrain(int(volume)+d,0,63);audioSettings();changed();}
   else if(turnFine(d)){}
   else{int next;
    if(band==CB_BAND)next=cbFrequencies[wrap(cbChannel(frequencies[band])+d,40)];
    else{next=int(frequencies[band])+d*step();if(next>bands[band].hi)next=bands[band].lo;if(next<bands[band].lo)next=bands[band].hi;}frequencies[band]=next;tuneConfirmed(next);resetRds();changed();}
  }
 }
 uint32_t now=millis();bool raw=digitalRead(BUTTON);
 if(raw!=buttonRaw){buttonRaw=raw;buttonChange=now;}
 if(now-buttonChange>=30&&raw!=buttonStable){
  buttonStable=raw;if(!raw){pressedAt=now;buttonArmed=true;}
  else if(!buttonArmed){buttonArmed=true;}
  else if(ready){if(now-pressedAt>=700&&(satCatalogOpen)){satCatalogOpen=false;dirty=true;}else if(now-pressedAt>=700&&wifiMenu&&wifiPage==WIFI_KEYBOARD){wifiPassword="";wifiPage=WIFI_NETWORKS;dirty=true;}else if(now-pressedAt>=700){if(cwPage)stopCw();bool childView=internetInfoMenu||wifiMenu||cwHome;cwHome=false;resetMenu=false;internetInfoMenu=false;wifiMenu=false;wifiPassword="";cancelSearch();menu=childView?true:!menu;menuRoot=true;menuGroup=0;menuPosition=0;item=0;infoMenu=false;ampMenu=false;ampEditing=false;editing=false;directEntry=false;volumeMode=false;dirty=true;}else click();}
 }
 // Give menu turns immediate feedback before periodic radio and display work.
 if(menuTurn&&dirty&&!screenAsleep){
  draw();dirty=false;lastDraw=millis();now=lastDraw;
 }
 usbControlTick();
 if(cwPage){
  static String lastCw;
  static uint32_t cwPoll=0;
  if(WiFi.getMode()!=WIFI_OFF){stopCw();dirty=true;}
  else if(millis()-cwPoll>=120){cwPoll=millis();static uint8_t lastMeter=255;uint8_t meter;String text=cwDisplayText(meter);if(text!=lastCw||meter!=lastMeter){lastCw=text;lastMeter=meter;dirty=true;}}
 }
 wifiTick();
 // Five-minute checkpoints limit flash wear; manual edits save immediately.
 internetClockTick();
 satTick();hfTick();infoTick();
 if(clockSet&&esp_timer_get_time()-clockSavedAtUs>=300000000LL)persistClock();
 int currentClockMinute=clockSet?int(localClockSeconds()/60):-1;
 if(currentClockMinute!=clockLastMinute){clockLastMinute=currentClockMinute;dirty=true;}
 now=millis();
 pollSearch(now);
 now=millis(); // Never compare fresh tuning timestamps with an older clock.
 if(audioTimerAt&&int32_t(now-audioTimerAt)>=0){
  audioTimerAt=0;audioTimerMinutes=0;cancelSearch();
  muted=true;audioSettings();message("Temporizador: audio silenciado");changed();
 }
 if(ready&&!signalSearch&&now-lastSignal>=SIGNAL_POLL_MS){
  radio.getCurrentReceivedSignalQuality(0);
  lastSignal=millis(); // Timestamp the completed sample, without catch-up bursts.
  const uint8_t r=radio.getCurrentRSSI(),s=radio.getCurrentSNR();
  if(updateAutoSync(r,s,lastSignal) && !menu)dirty=true;
  recordEcg(r,s); // One historical point per completed real measurement.
  const bool st=band==0&&!fmForceMono&&radio.getCurrentStereoBlend()>0;
  if(r!=rssi||s!=snr||st!=stereo){
   rssi=r;snr=s;stereo=st;
   if(!menu)dirty=true; // Redraw only when measured values change.
  }
 }
 now=millis(); // Signal-quality reads also consume time.
 if(ready&&!signalSearch){updateSquelch(now);updateAutoFilter(now,!menu&&!wifiMenu&&!internetInfoMenu&&!cwPage&&!cwHome&&!screenAsleep);}
 if(ready&&rdsEnabled&&!signalSearch&&band==0&&now-lastRds>=20){lastRds=now;pollRds();}
 // Advance once per displayed frame, never catch up with a multi-pixel jump.
 // Keep both copies moving through the wrap without a pause at every lap.
 bool scrollFrame=false;
 now=millis(); // Radio calls above can consume time.
 if(band==0&&!menu&&!screenAsleep&&!cwHome&&!cwPage&&!wifiMenu&&!internetInfoMenu){
  if(rdsScrollSource!=rdsText){
   // Preserve motion while the receiver appends segments of this message.
   bool continuation=rdsScrollSource.length()&&rdsText.startsWith(rdsScrollSource);
   rdsScrollSource=rdsText;
   if(!continuation){rdsScrollOffset=0;rdsScrollAt=now+700;}
   ui.setTextSize(1);rdsScrollWidth=ui.textWidth(rdsScrollSource);
   dirty=true;
  }
  if(rdsScrollWidth>RDS_TEXT_WIDTH&&int32_t(now-rdsScrollAt)>=0&&now-lastDraw>=30){
   rdsScrollOffset=(rdsScrollOffset+1)%(max(uint16_t(RDS_TEXT_WIDTH),rdsScrollWidth)+24);
   scrollFrame=true;
  }
 }else rdsScrollAt=now+400;
 // A scan frequency is provisional; persist only after stop or restoration.
 if(saveAt&&!signalSearch&&int32_t(now-saveAt)>=0)save();
 if(notice.length()&&int32_t(now-noticeUntil)>=0){notice="";dirty=true;}
 if(now-lastBattery>=2000){lastBattery=now;pollBattery();}
 // Smooth measured instruments without synthesizing RF or microphone activity.
 if(ready&&!menu&&now-lastAnimation>=66){
  for(int n=0;n<2;n++){
   int target=constrain(int(n?snr:rssi)*100/(n?50:80),0,100)*256;
   int before=(hudVisual[n]+128)/256;
   if(!hudVisualInitialized)hudVisual[n]=target;
   else{int delta=target-hudVisual[n];hudVisual[n]+=abs(delta)<32?delta:delta/4;}
   if(before!=(hudVisual[n]+128)/256)dirty=true;
  }
  hudVisualInitialized=true;
 }
 // No delays, new buffers or radio calls for animation. Never catch up
 // missed frames after a slow operation; preserve the RDS frame cadence.
 if(ready&&now-lastAnimation>=66){
  lastAnimation=now;
  uint8_t nextFrame=uint8_t((now/33UL)%32);
  // Repaint only when the breathing brightness or antenna wave changes.
  int oldBrightness=pulseLevels[animationFrame];
  int newBrightness=pulseLevels[nextFrame];
  const bool headerVisible=!wifiMenu&&!internetInfoMenu&&!cwHome;
  const bool pulseVisible=headerVisible&&(!externalPower&&batteryLevel==0||externalPower);
  const bool wifiWaves=headerVisible&&WiFi.status()==WL_CONNECTED;
  if((pulseVisible&&oldBrightness!=newBrightness)||
     (wifiWaves&&(animationFrame/4)%3!=(nextFrame/4)%3))dirty=true;
  animationFrame=nextFrame;
 }
 if(!screenAsleep&&infoData.weather&&((internetInfoMenu&&infoTab==0)||(!internetInfoMenu&&!wifiMenu&&!menu))){
  uint32_t frame=now/180;
  if(frame!=weatherFrame){weatherFrame=frame;dirty=true;}
 }
 waterfallTick();
 if(!screenAsleep&&internetInfoMenu&&infoTab==5&&!satCatalogOpen&&
    satClipPose(now)!=satClipDrawnPose)dirty=true;
 if(!screenAsleep&&hud==CLIPI_HUD&&!menu&&!cwHome&&!cwPage&&!wifiMenu&&!internetInfoMenu&&
    (clipPose(clipMood(),now)!=clipDrawnPose||clipAdvice()!=clipDrawnAdvice))dirty=true;
 if(!screenAsleep&&(scrollFrame||(dirty&&now-lastDraw>=33))){
  draw();dirty=false;lastDraw=millis();
  if(scrollFrame)rdsScrollAt=lastDraw+30;
 }
 delay(1);
}
