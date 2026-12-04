#pragma once
int wrap(int v,int count){return (v%count+count)%count;}
void adjust(int d){
 switch(item){
 case 45:{int64_t n=int64_t(directHz)+int64_t(d)*digitPowers[directDigit];directHz=uint32_t(constrain(n,int64_t(0),int64_t(99999990)));dirty=true;return;}
 case 46:rdsEnabled=!rdsEnabled;resetRds();break;
 case 47:screenSleep=wrap(screenSleep+d,11);break;
 case 38:case 39:return;
 case 40:autoClock=!autoClock;internetClock=false;nextTimeQuery=0;if(settingsAvailable)prefs.putBool("autoclock",autoClock);break;
 case 34:{uint32_t t=localClockSeconds();setLocalClock(wrap(int(t/3600)+d,24),t/60%60);break;}
 case 35:{uint32_t t=localClockSeconds();setLocalClock(t/3600,wrap(int(t/60%60)+d,60));break;}
 case 36:{if(!clock12h){message("Elige primero formato 12 h");return;}uint32_t t=localClockSeconds();setLocalClock((t/3600+12)%24,t/60%60);break;}
 case 37:clock12h=!clock12h;if(settingsAvailable)prefs.putBool("clock12",clock12h);break;
 case 32:fmDeemphasis=wrap(int(fmDeemphasis)+d,3);audioSettings();break;
 case 33:break; // Native AM AVC is always automatic; no manual ceiling selector.
 case 29:softMuteDb=constrain(int(softMuteDb)+d,0,8);audioSettings();break;
 case 30:searchRssi=constrain(int(searchRssi)+d,0,80);break;
 case 31:searchSnr=constrain(int(searchSnr)+d,0,50);break;
 case 26:setAudioTimer(wrap(audioTimerMinutes/5+d,25)*5);return;
 case 28:fmForceMono=!fmForceMono;audioSettings();stereo=false;break;
 case 24:language=wrap(language+d,LANGUAGE_COUNT);break;
 case 0:
 if(bandLevel==2)folderPosition=wrap(folderPosition+d,folderSize(folder)+1);
 else if(bandLevel==1)bandFolderRow=wrap(bandFolderRow+d,bandGroups[bandGroup].count+1);
 else{bandGroup=wrap(bandGroup+d,BAND_GROUP_COUNT+1);bandFolderRow=0;}
 dirty=true;return;
 case 1:if(band==CB_BAND){message("CB: AM fijo en 40 canales");break;}if(band){mode=wrap(mode+d,MODE_COUNT);selectBand();}else message("FM: modo fijo");break;
 case 2:if(band==CB_BAND)message("CB: paso fijo por canal");else {stepIndex=wrap(stepIndex+d,(band&&mode)?8:6);radio.setFrequencyStep(step());}break;
 case 3:volume=constrain(int(volume)+d,0,63);audioSettings();break;
 case 4:if(band){
  // First selection is Auto; remaining selections are explicit manual widths.
  bool ssbAudio=mode;
  int count=ssbAudio?SSB_FILTER_COUNT:AM_FILTER_COUNT;
  bool automatic=ssbAudio?ssbFilterAuto:amFilterAuto;
  int selection=wrap((automatic?0:1+(ssbAudio?ssbFilter:amFilter))+d,count+1);
  if(ssbAudio){ssbFilterAuto=selection==0;if(selection)ssbFilter=selection-1;}
  else{amFilterAuto=selection==0;if(selection)amFilter=selection-1;}
  filterCandidate=255;lastFilterChange=millis();audioSettings();
 }break;
 case 5:agc=!agc;audioSettings();break;
 case 6:attenuation=constrain(int(attenuation)+d,0,26);audioSettings();break;
 case 7:if(band&&mode){
  const bool wasSync=autoVfoActive();
  bfo=constrain(int(bfo)+d*10,-16000,16000);
  if(wasSync){setSyncPreference(false);audioSettings();message("SYNC apagado: BFO manual");}
  else applyDialBfo();
 }break;
 case 21:squelchMode=wrap(squelchMode+d,3);noiseFloorValid=false;autoSquelchThreshold=6;updateSquelch(millis());break;
 case 22:if(squelchMode==2){message("Nivel automatico");return;}squelch=constrain(int(squelch)+d,0,80);updateSquelch(millis());break;
 case 17:if(band==0||band==CB_BAND||mode==0){message("SYNC solo en LSB/USB; AM no usa AFC");break;}if(afcEnabled==(d>0))return;setSyncPreference(d>0);audioSettings();message(!afcEnabled?"BFO manual restaurado":autoVfoActive()?"SYNC: requiere portadora":"Guardado / no activo aqui");break;
 case 8:hud=nextHud(hud,d);resetHud();break;
 case 14:theme=wrap(theme+d,THEME_COUNT);break;
 case 15:region=wrap(region+d,7);applyRegion();if(band==0||band==2)stepIndex=clipBandStep(band);selectBand();break;
 case 9:muted=!muted;audioSettings();break;
 }
 changed();
}
void click(){
 if(cwPage){stopCw();dirty=true;return;}
 if(cwHome){
  if(!band||!mode||band==CB_BAND){message("Selecciona USB o LSB primero");return;}
  if(WiFi.getMode()!=WIFI_OFF){message("Apaga WiFi en Sistema primero");return;}
  if(!startCw()){message("No se pudo iniciar CW");return;}
  cwPage=true;dirty=true;return;
 }
 if(menu&&!menuRoot&&item==50){cwHome=true;dirty=true;return;}
 if(resetMenu){
  resetMenu=false;dirty=true;
  if(!resetConfirmed)return;
  if(!settingsAvailable||!prefs.clear()){
   message("No se pudieron borrar los ajustes");return;
  }
  prefs.end();
  ESP.restart();
  return;
 }
 if(menu&&!menuRoot&&item==49){resetMenu=true;resetConfirmed=false;dirty=true;return;}

 if(menu&&!menuRoot&&item==44){switchVfo();return;}
 if(menu&&!menuRoot&&item==45){
  if(!directEntry){directHz=uint32_t(frequencies[band])*(band==0?10000UL:1000UL);directDigit=0;directEntry=true;editing=true;}
  else if(directDigit<7)directDigit++;
  else {
   uint32_t unit=band==0?10000UL:1000UL;
   if(directHz%unit||directHz/unit<bands[band].lo||directHz/unit>bands[band].hi){message("Fuera de banda o resolucion invalida");return;}
   uint16_t f=directHz/unit;
   if(band==CB_BAND&&cbFrequencies[cbChannel(f)]!=f){message("CB: usa frecuencia de canal 1-40");return;}
   frequencies[band]=f;tuneConfirmed(f);resetRds();changed();directEntry=false;editing=false;menu=false;
  }
  dirty=true;return;
 }

 if(internetInfoMenu){
  if(infoTab==0){weatherUnitsChoice=weatherImperial;infoTab=3;}
  else if(infoTab==3){
   weatherImperial=weatherUnitsChoice;
   if(settingsAvailable)prefs.putBool("wxUS",weatherImperial);
   infoTab=0;
  }
  else if(infoTab==5)satClick();
  else if(infoTab==1){propagationPage=(propagationPage+1)%3;}
  else internetInfoMenu=false;
  dirty=true;return;
 }
 if(menu&&!menuRoot&&item==51){internetInfoMenu=true;infoTab=5;satChoice=0;satPending=false;editing=false;dirty=true;return;}
 if(menu&&!menuRoot&&item==48){internetInfoMenu=true;infoTab=4;editing=false;dirty=true;return;}
 if(menu&&!menuRoot&&(item==42||item==43)){internetInfoMenu=true;infoTab=item-42;propagationPage=0;if(infoTab==1)propagationGroup=max(0,forecastGroup());infoEnabled=true;if(infoTab==0&&!infoRunning)infoNext=0;editing=false;dirty=true;return;}
 if(wifiMenu){wifiClick();return;}
 if(menu&&!menuRoot&&item==41){wifiMenu=true;wifiPage=WIFI_HOME;wifiChoice=0;editing=false;dirty=true;return;}
 if(signalSearch){cancelSearch();resetRds();changed();message("Busqueda cancelada");return;}
 if(menu&&!menuRoot&&!ampMenu&&!infoMenu&&item==25){startSearch();editing=false;menu=false;return;}
 if(!menu){volumeMode=!volumeMode;dirty=true;return;}
 if(infoMenu){infoMenu=false;dirty=true;return;}
 if(menuRoot){
  if(menuGroup==MENU_GROUP_COUNT)menu=false;
  else{menuRoot=false;menuPosition=0;item=menuGroups[menuGroup].ids[0];}
  dirty=true;return;
 }
 if(item==54){message(clipDetail());return;}
 if(item==52){
  if(!band){message("Clip: filtro solo en AM/SSB");return;}
  bool &automatic=mode?ssbFilterAuto:amFilterAuto;
  automatic=!automatic;filterCandidate=255;lastFilterChange=millis();
  audioSettings();changed();return;
 }
 if(item==53){
  const int target=clipModeSuggestion();
  if(target<0){message("Clip: sin sugerencia aqui");return;}
  if(target!=mode){mode=target;selectBand();changed();}
  return;
 }
 if(item==38){message(netClockStatus.c_str());return;}
 if(item==39){
  if(WiFi.status()!=WL_CONNECTED){message("Conecta WiFi primero");return;}
  autoClock=true;if(settingsAvailable)prefs.putBool("autoclock",true);
  nextTimeQuery=0;forceTimeQuery=true;configTime(0,0,"pool.ntp.org","time.nist.gov");
  message("Sincronizando hora y zona por WiFi");return;
 }
 if(item==23){infoMenu=true;infoPage=0;editing=false;dirty=true;return;}
 if(ampMenu){
  if(ampItem==2){ampMenu=false;ampEditing=false;}
  else if(ampItem==0){ampEnabled=!ampEnabled;audioSettings();changed();}
  else ampEditing=!ampEditing;
  dirty=true;return;
 }
 if(item==16){ampMenu=true;ampItem=1;ampEditing=false;dirty=true;return;}
 if(editing&&item==0){
  if(bandLevel==0){
   if(bandGroup==BAND_GROUP_COUNT){editing=false;locateBandFolder(band);}
   else if(bandGroups[bandGroup].count==1){
    folder=bandGroups[bandGroup].ids[0];folderPosition=0;bandLevel=2;
   }else bandLevel=1;
  }else if(bandLevel==1){
   if(bandFolderRow==bandGroups[bandGroup].count)bandLevel=0;
   else{
    folder=bandGroups[bandGroup].ids[bandFolderRow];folderPosition=0;
    for(int i=0;i<folderSize(folder);i++)if(folderBand(folder,i)==band)folderPosition=i;
    bandLevel=2;
   }
  }else if(folderPosition==folderSize(folder)){bandLevel=bandGroups[bandGroup].count==1?0:1;}
  else{
   const int target=folderBand(folder,folderPosition);
   if(target<0||target>=BAND_COUNT){message("Banda no valida");return;}
   changeBandMemory(target);
   selectBand();save();editing=false;menu=false;
  }
  dirty=true;return;
 }
 if(editing){editing=false;dirty=true;return;}
 if(item==13){menuRoot=true;dirty=true;return;}
 editing=true;if(item==0){locateBandFolder(band);bandLevel=0;}
 dirty=true;
}
