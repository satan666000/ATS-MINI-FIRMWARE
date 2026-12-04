#pragma once
static bool cwPage=false;
static esp_timer_handle_t cwTimer=nullptr;
static TaskHandle_t cwWorker=nullptr;
static SemaphoreHandle_t cwAdcMutex=nullptr;
static uint32_t cwSession=0;
static CwDecoder cwDecoder;
static uint8_t cwMeter=0;
static char cwText[CwDecoder::TEXT_MAX+1]={};
static portMUX_TYPE cwLock=portMUX_INITIALIZER_UNLOCKED;
static int16_t cwSamples[24];
static int cwCount=0;
static int64_t cwLast=0;
static bool cwActive=false, waterfallActive=false;
static AudioWaterfall waterfallFFT;
static int waterfallLatestPeakHz=0, waterfallShownPeakHz=0;
static constexpr int waterfallRows=29;
static uint8_t waterfallLatest[AudioWaterfall::bins], waterfallHistory[waterfallRows][AudioWaterfall::bins];
static uint32_t waterfallSequence=0, waterfallFrameAt=0, waterfallStartedAt=0;
static bool waterfallFlat=true;
static int waterfallHead=0, waterfallCount=0;
static const char* waterfallStatus="Esperando audio";
// Keep ADC reads and decoding out of the shared ESP timer service.
static void cwWake(void*){xTaskNotifyGive(cwWorker);}
static void cwReadTask(void*){
 uint32_t session=0;
 for(;;){
  ulTaskNotifyTake(pdTRUE,portMAX_DELAY); // Coalesce missed samples, never replay them.
  portENTER_CRITICAL(&cwLock);
  bool waterfall=waterfallActive;
  bool active=cwActive||waterfall;
  uint32_t current=cwSession;
  portEXIT_CRITICAL(&cwLock);
  if(!active)continue;
  int64_t now=esp_timer_get_time();
  if(session!=current||!cwLast){
   session=current;cwCount=0;cwLast=0;if(waterfall)waterfallFFT.begin();else cwDecoder.begin(4000,1000);
  }
  int64_t gap=now-cwLast;
  if(gap<180)continue;
  if(gap>(waterfall?2000:420))cwCount=0;
  cwLast=now;
  xSemaphoreTake(cwAdcMutex,portMAX_DELAY);
  portENTER_CRITICAL(&cwLock);
  const bool sampleAllowed=(cwActive||waterfallActive)&&session==cwSession;
  portEXIT_CRITICAL(&cwLock);
  const int sample=sampleAllowed?analogRead(11):0;
  xSemaphoreGive(cwAdcMutex);
  if(!sampleAllowed)continue;
  if(waterfall){
   waterfallFFT.samples[cwCount++]=sample;
   if(cwCount==AudioWaterfall::size){
    cwCount=0;
    int lo=4095, hi=0;
    for(int sample:waterfallFFT.samples){lo=min(lo,sample);hi=max(hi,sample);}
    uint8_t row[AudioWaterfall::bins];waterfallFFT.analyze(row);
    const int peakHz=int(waterfallFFT.getPeakHz()+0.5f);
    const uint32_t frameAt=millis();
    portENTER_CRITICAL(&cwLock);
    if(waterfallActive&&session==cwSession){memcpy(waterfallLatest,row,sizeof(row));waterfallLatestPeakHz=peakHz;++waterfallSequence;waterfallFrameAt=frameAt;waterfallFlat=hi-lo<8;}
    portEXIT_CRITICAL(&cwLock);
   }
   continue;
  }
  cwSamples[cwCount++]=sample;
  if(cwCount==24){
   cwCount=0;cwDecoder.push(cwSamples,24);
   portENTER_CRITICAL(&cwLock);
   if(cwActive&&session==cwSession){
    cwMeter=cwDecoder.getLevel()/10;
    memcpy(cwText,cwDecoder.getText(),strlen(cwDecoder.getText())+1);
   }
   portEXIT_CRITICAL(&cwLock);
  }
 }
}
static bool startCw(bool waterfall=false){
 if(WiFi.getMode()!=WIFI_OFF||cwActive||waterfallActive)return false;
 if(!cwAdcMutex)cwAdcMutex=xSemaphoreCreateMutex();
 if(!cwAdcMutex)return false;
 if(!cwWorker){
  (void)analogRead(11);
  analogSetPinAttenuation(11,ADC_11db);
  if(xTaskCreate(cwReadTask,"CW audio",4096,nullptr,1,&cwWorker)!=pdPASS)return false;
 }
 if(!cwTimer){
  esp_timer_create_args_t args={};args.callback=cwWake;args.name="cw";
  if(esp_timer_create(&args,&cwTimer)!=ESP_OK)return false;
 }
 portENTER_CRITICAL(&cwLock);++cwSession;cwActive=!waterfall;waterfallActive=waterfall;cwText[0]=0;cwMeter=0;portEXIT_CRITICAL(&cwLock);
 if(esp_timer_start_periodic(cwTimer,250)==ESP_OK)return true;
 portENTER_CRITICAL(&cwLock);cwActive=false;waterfallActive=false;portEXIT_CRITICAL(&cwLock);
 return false;
}
static void stopCw(){
 portENTER_CRITICAL(&cwLock);cwActive=false;waterfallActive=false;portEXIT_CRITICAL(&cwLock);
 if(cwTimer)esp_timer_stop(cwTimer);
 if(cwAdcMutex){
  xSemaphoreTake(cwAdcMutex,portMAX_DELAY);
  xSemaphoreGive(cwAdcMutex);
 }
 cwPage=false;
}
static String cwDisplayText(uint8_t &meter){
 char copy[sizeof(cwText)];
 portENTER_CRITICAL(&cwLock);memcpy(copy,cwText,sizeof(copy));meter=cwMeter;portEXIT_CRITICAL(&cwLock);
 return String(copy);
}

// Frequency guide only: never infer modulation from signal strength.
static int clipModeSuggestion(){
 if(!band||band==CB_BAND)return -1;
 const uint16_t khz=frequencies[band];
 const uint8_t area=region==4?BP_AREA_R3:region==5?BP_AREA_R2:region<=3?region:BP_AREA_ALL;
 if(bandPlanResolveUse(uint32_t(khz)*1000,area)!=BP_ALL)return -1;
 // Conventional voice sideband; 60 m uses USB.
 return khz>=10000||(khz>=5351&&khz<=5367)?2:1;
}
static const char* tunedBandUse(uint8_t index,uint16_t khz){
 if(index==0) return nullptr;
 if(index==CB_BAND) return "VOZ AM";
 const uint8_t area=region==4?BP_AREA_R3:region==5?BP_AREA_R2:
                    region<=3?region:BP_AREA_ALL;
 switch(bandPlanResolveUse(uint32_t(khz)*1000,area)){
  case BP_MIXED: return "VARIA POR REGION";
  case BP_CW: return "CW";
  case BP_NARROW: return strstr(bands[index].name,"RTTY")?"RTTY / DATOS":"DATOS / CW";
  case BP_ALL: return "VOZ / MIXTO";
  case BP_BEACON: return "BALIZAS";
  case BP_FM: return "VOZ FM";
  case BP_SAT: return "SAT";
  default: return nullptr;
 }
}

bool cwHome=false;
static uint32_t usbWaterfallAt=0;
static bool usbWaterfallRequested=false;
static void waterfallTick(){
 static uint32_t seen=0, lastRow=0, retryAt=0, tuning=0;
 static bool audioStartFailed=false;
 const bool visible=false; // Spectrum capture is USB-only.
 const bool wifiOff=WiFi.getMode()==WIFI_OFF;
 const uint32_t key=(uint32_t(band)<<24)|(uint32_t(mode)<<16)|frequencies[band];
 const uint32_t now=millis();
 const bool capture=visible||(ready&&!cwPage&&usbWaterfallRequested&&now-usbWaterfallAt<1200);
 if(waterfallActive&&(!capture||!wifiOff||signalSearch||key!=tuning)){
  stopCw();waterfallCount=waterfallHead=0;dirty=true;
 }
 if(!capture)return;
 const char* status=!wifiOff?"Audio ADC2: requiere Wi-Fi apagado":signalSearch?"Pausa durante la busqueda":"Esperando audio";
 if(wifiOff&&!signalSearch&&!waterfallActive&&int32_t(now-retryAt)>=0){
  portENTER_CRITICAL(&cwLock);seen=waterfallSequence;waterfallFrameAt=0;portEXIT_CRITICAL(&cwLock);
  waterfallStartedAt=now;
  tuning=key;retryAt=now+200;
  audioStartFailed=!startCw(true);
 }
 if(wifiOff&&!signalSearch&&!waterfallActive&&audioStartFailed)status="Entrada de audio no disponible";
 if(waterfallActive){
  portENTER_CRITICAL(&cwLock);
  const uint32_t frameAt=waterfallFrameAt;
  const bool flat=waterfallFlat;
  portEXIT_CRITICAL(&cwLock);
  if(frameAt && millis()-frameAt<600)
   status=flat?"Sin señal de audio en GPIO11":"active";
  else if(now-waterfallStartedAt>=1000)status="Sin muestras estables de audio";
 }
 if(status!=waterfallStatus){waterfallStatus=status;dirty=true;}
 if(strcmp(status,"active")){
  if(waterfallCount){waterfallCount=waterfallHead=0;dirty=true;}
  return;
 }
 if(!visible||now-lastRow<85)return;
 lastRow=now;
 portENTER_CRITICAL(&cwLock);
 bool fresh=seen!=waterfallSequence;
 if(fresh){seen=waterfallSequence;waterfallShownPeakHz=waterfallLatestPeakHz;memcpy(waterfallHistory[waterfallHead],waterfallLatest,AudioWaterfall::bins);}
 portEXIT_CRITICAL(&cwLock);
 if(fresh){waterfallHead=(waterfallHead+1)%waterfallRows;waterfallCount=min(waterfallCount+1,waterfallRows);dirty=true;}
}


