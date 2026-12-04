#pragma once
void draw(){
 themedText=true;
 const Palette &colors=palettes[theme];
 uint16_t bg=colors.background,panel=colors.panel,accent=colors.accent;
 uint16_t white=menuColor(1,colors.text),dim=menuColor(5,colors.dim);
 // Theme roles apply to every HUD, not just header icons.
 accent=menuColor(4,accent);
 if(cwHome&&!cwPage){
  ui.fillScreen(bg);
  ui.fillRect(0,0,320,22,panel);
  ui.drawFastHLine(8,22,304,dim);
  menuIcon(10,3,AUDIO,accent);
  textCell(32,7,200,"CW / DECODIFICADOR MORSE",accent,1,false);
  textCell(244,7,68,"1000 Hz",white,1,true);
  ui.fillRoundRect(8,29,304,104,6,panel);
  reliefFrame(8,29,304,104,panel);
  centered(40,"Sintoniza USB o LSB antes de entrar",white);
  centered(61,"Usa el audio del receptor",dim);
  ui.drawFastHLine(24,78,272,visualBlend(panel,dim,8));
  centered(88,"Pulsar: iniciar decodificador",accent);
  centered(109,"Mantener pulsado: volver al menu",dim);
  ConsoleUI::footer(panel,accent);
  if(resetMenu || menu){
  // One contextual guide, in its own strip below the menu rows.
  const char* guide=resetMenu?"Girar: elegir / Pulsar: aceptar":
   infoMenu?"Girar: pagina / Pulsar: volver":
   ampMenu?(ampEditing?"Girar: volumen / Pulsar: listo":"Girar: elegir / Pulsar: seleccionar"):
   editing&&item!=0?"Girar: cambiar / Pulsar: aceptar":
   editing?"Girar: elegir / Pulsar: seleccionar":"Girar: elegir / Pulsar: abrir";
  ui.drawFastHLine(8,157,304,visualBlend(panel,dim,8));
  centered(160,guide,dim);
 }else{
  centered(160,satOverhead?"SAT: PASE ACTIVO (PREDICCION)":notice.length()?notice:volumeMode?"RUEDA: volumen / Mantener: menu":"RUEDA: sintonia / Mantener: menu",dim);
 }
  ui.pushSprite(0,0);
  return;
 }
 if(cwPage){
  uint8_t meter;
  String decoded=cwDisplayText(meter);
  ui.fillScreen(bg);
  ui.fillRect(0,0,320,22,panel);
  ui.drawFastHLine(8,22,304,dim);
  menuIcon(10,3,AUDIO,accent);
  textCell(32,7,185,"CW / DECODIFICADOR",accent,1,false);
  textCell(225,7,87,"1000 Hz",white,1,true);
  ui.fillRoundRect(8,27,304,22,5,panel);
  reliefFrame(8,27,304,22,panel,true);
  textCell(15,34,78,"NIVEL TONO",dim,1,false);
  for(int i=0;i<10;i++){
   int bx=98+i*20;
   reliefFill(bx,32,16,12,i<meter?accent:visualBlend(panel,dim,6));
  }
  ui.fillRoundRect(8,54,304,97,6,panel);
  reliefFrame(8,54,304,97,panel);
  textCell(15,60,160,"TEXTO DECODIFICADO",accent,1,false);
  textCell(200,60,104,"ADC2 / SIN WIFI",dim,1,true);
  ui.drawFastHLine(14,72,292,visualBlend(panel,dim,8));
  if(!decoded.length())centered(104,"Esperando tono Morse...",dim);
  for(int n=0,first=0;first<int(decoded.length())&&n<4;n++,first+=34)
   textCell(15,79+n*17,290,decoded.substring(first,first+34),white,1,false);
  ConsoleUI::footer(panel,accent);
  centered(160,"Wi-Fi apagado  |  Pulsar para volver",dim);
  ui.pushSprite(0,0);
  return;
 }
 if(internetInfoMenu&&infoTab==5){drawSatFinder(bg,accent,white,dim);return;}
 if(internetInfoMenu&&infoTab==4){drawHfActivity(bg,accent,white,dim);return;}
 if(internetInfoMenu){drawInternetInfo(bg,accent,white,dim);return;}
 if(wifiMenu){drawWifi(bg,panel,accent,white,dim);return;}
 ConsoleUI::header(bg,accent);
 // Fixed header cells: clock 8..62, band 64..158, signal 164..202,
 // mode 206..236, weather 240..255 and power 258..318. All share vertical centre y=10.
 if(menu){
  textCell(8,6,150,"KALIMAN / MENU",accent,1,false);
 }else{
  textCell(8,6,54,clockSet?localClockText():String("--:--"),accent,1,false);
  textCell(64,6,94,String(bands[band].name),white,1,true);
 }
 // WiFi antenna: illuminated only while associated with a network.
 // Radio reception strength remains on the separate RSSI bars.
 const int antennaX=169;
 const bool wifiConnected=WiFi.status()==WL_CONNECTED;
 const uint16_t antennaColor=wifiConnected?accent:dim;
 ui.drawLine(antennaX,4,antennaX,16,antennaColor);
 ui.drawLine(antennaX-5,4,antennaX,9,antennaColor);ui.drawLine(antennaX+5,4,antennaX,9,antennaColor);
 ui.drawFastHLine(antennaX-3,16,7,antennaColor);
 if(wifiConnected){
  for(int wave=0;wave<2;wave++){
   uint16_t waveColor=(animationFrame/4)%3==wave?accent:dim;
   int offset=7+wave*3;
   ui.drawLine(antennaX-offset,4,antennaX-offset-1,7,waveColor);
   ui.drawLine(antennaX+offset,4,antennaX+offset+1,7,waveColor);
  }
 }
 int signalBars=ready?constrain(int(rssi)/20,0,4):0;
 // Recessed signal capsules: four calibrated RSSI steps, one accent.
 for(int k=0;k<4;k++){
  int h=4+k*3,bx=181+k*6;
  ui.fillRoundRect(bx,17-h,4,h,1,visualBlend(panel,dim,8));
  if(k<signalBars){
   ui.fillRoundRect(bx,17-h,4,h,1,accent);
   ui.drawFastHLine(bx+1,18-h,2,visualBlend(accent,white,12));
  }
 }
 textCell(206,6,30,band==0?(stereo?"ST":"MONO"):modes[mode],white);
 uint16_t batteryColor=!externalPower&&batteryLevel==0?iconPulse(0xF800):menuColor(2,accent);
 char volts[10];snprintf(volts,sizeof(volts),"%.2fV",((batteryMillivolts+25)/50*50)/1000.0f);
 String powerText=externalPower?String("USB"):String(volts);
 ui.setTextSize(1);
 // Reserve a separate cell for weather, without covering battery or voltage.
 drawHeaderWeather(240,2,panel,accent,white,dim);
 const int batteryX=258;
 ui.drawRoundRect(batteryX,5,18,10,2,batteryColor);
 ui.fillRoundRect(batteryX+18,8,2,4,1,batteryColor);
 ui.fillRoundRect(batteryX+2,7,14,6,1,bg);
 if(externalPower){
  // USB power is not a battery-charge estimate.
  uint16_t c=iconPulse(accent);
  ui.fillTriangle(batteryX+10,6,batteryX+6,10,batteryX+10,10,c);
  ui.fillTriangle(batteryX+9,9,batteryX+13,9,batteryX+8,14,c);
 }else if(batteryLevel>=0){
  int w=constrain((batteryLevel+1)*3,0,12);
  ui.fillRoundRect(batteryX+3,7,w,6,1,batteryColor);
  if(w>3)ui.drawFastHLine(batteryX+4,8,w-3,visualBlend(batteryColor,white,10));
 }
 textCell(batteryX+24,6,ui.textWidth(powerText),powerText,white);
 if(!ready){label(12,60,"Radio no detectada",white);ui.pushSprite(0,0);return;}
 if(resetMenu){
  ui.fillRoundRect(8,26,304,124,6,panel);
  reliefFrame(8,26,304,124,panel);
  centered(34,"RESTABLECER DE FABRICA",accent);
  ui.drawFastHLine(24,47,272,visualBlend(panel,dim,8));
  centered(55,"Se borraran ajustes, VFO y WiFi.",white);
  centered(70,"El firmware KALIMAN se conserva.",dim);
  ui.fillRoundRect(20,87,280,32,5,resetConfirmed?visualBlend(panel,0xF800,6):visualBlend(panel,accent,4));
  reliefFrame(20,87,280,32,panel,true);
  centered(96,resetConfirmed?"Borrar y reiniciar":"Cancelar",resetConfirmed?0xFAAA:accent,2);
 }else if(menu){
  if(infoMenu){
   label(12,27,infoPage==0?"INFORMACION / RADIO":"INFORMACION / FIRMWARE",accent);
   label(280,27,String(infoPage+1)+"/2",dim);
   ui.fillRoundRect(8,43,304,106,6,panel);
   reliefFrame(8,43,304,106,panel);
   if(infoPage==0){
    label(18,51,"Modelo: ATS Mini",white);
    label(18,68,"Receptor: SI4732",white);
    label(18,85,"Procesador: ESP32-S3",white);
    label(18,102,"Pantalla: 320 x 170",white);
    label(18,119,"Recepcion: FM / AM / HF / SSB",dim);
   }else{
    label(18,51,FIRMWARE_NAME,white);
    label(18,68,String("Version: ")+FIRMWARE_VERSION,accent);
    label(18,85,String("Creador: ")+FIRMWARE_CREATOR,white);
    label(18,102,String("Compilado: ")+__DATE__,white);
    label(18,119,"Interfaz: espanol / Solo recepcion",dim);
   }
  }else if(ampMenu){
   label(12,27,"AMP / SALIDA DE AUDIO",accent);
   const char* names[]={"Amplificador","Volumen","Volver"};
   for(int n=0;n<3;n++){
    int y=43+n*35;
    bool selected=n==ampItem;
    uint16_t entryColor=selected?accent:white;
    menuRow(y,selected,panel,bg,accent);
    menuIcon(19,y+8,n==2?BACK:AUDIO,selected?accent:dim);
    label(42,y+5,String(ampEditing&&selected?"> ":"")+names[n],entryColor);
    if(n==0)drawToggle(257,y+9,ampEnabled,accent,dim);
    textCell(42,y+19,n==0?208:246,n==0?(ampEnabled?"Encendido - pulsar para apagar":"Apagado - pulsar para encender"):n==1?String(volume)+" / 63":"Pulsar para regresar",dim,1,false);
   }
  }else if(editing&&item!=0){
   menuIcon(18,27,itemIcon(item),accent);
   centered(29,"EDITAR AJUSTE",dim);
   centered(52,items[item],white,2);
   ui.fillRoundRect(10,80,300,48,8,panel);
   ui.fillRoundRect(10,89,3,30,1,accent);
   int state=menuToggleState(item);
   textCell(20,95,state<0?280:240,value(item),accent,2,true,item!=24);
   if(state>=0)drawToggle(268,97,state,accent,dim);
  }else{
   bool list=editing&&item==0;
   int pos=list?(bandLevel==2?folderPosition:bandLevel==1?bandFolderRow:bandGroup):menuRoot?menuGroup:menuPosition;
   int count=list?(bandLevel==2?folderSize(folder)+1:bandLevel==1?bandGroups[bandGroup].count+1:BAND_GROUP_COUNT+1):menuRoot?MENU_GROUP_COUNT+1:menuGroups[menuGroup].count;
   ui.fillRoundRect(8,22,300,18,5,panel);
   ui.fillRoundRect(250,23,57,16,5,visualBlend(panel,accent,7));
   textCell(15,27,230,list?(bandLevel==2?folders[folder].name:bandLevel==1?bandGroups[bandGroup].name:"BANDAS > GRUPO"):menuRoot?"MENU PRINCIPAL":menuGroups[menuGroup].name,white,1,false);
   textCell(250,27,57,String(pos+1)+" / "+String(count),accent);
   int start=constrain(pos-1,0,max(0,count-3));
   for(int row=0;row<min(3,count);row++){
    int n=start+row,y=43+row*35;
    bool selected=n==pos;
    uint16_t entryColor=selected?accent:white;
    menuRow(y,selected,panel,bg,accent);
    if(list){
     bool back=n==count-1;
     if(bandLevel!=2 || back){
      int f=bandLevel==1&&!back?bandGroups[bandGroup].ids[n]:0;
      menuIcon(19,y+8,back?BACK:FOLDER_ICON,selected?accent:dim);
      textCell(42,y+5,246,back?"< Volver":bandLevel==0?bandGroups[n].name:folders[f].name,entryColor,1,false);
      textCell(42,y+19,246,back?"Pulsar para regresar":bandLevel==0?String(bandGroups[n].hint):String(folderSize(f))+" bandas / segmentos",dim,1,false);
      continue;
     }
     int idx=folderBand(folder,n);if(idx<0||idx>=BAND_COUNT)continue;
     menuIcon(19,y+8,ANTENNA,idx==band?accent:dim);
     textCell(42,y+5,246,String(bands[idx].name)+(idx==band?" [ACTIVA]":""),entryColor,1,false);
     char range[40];if(idx==0)snprintf(range,sizeof(range),"%.2f - %.2f MHz",bands[idx].lo/100.0,bands[idx].hi/100.0);
     else snprintf(range,sizeof(range),"%.3f - %.3f MHz",bands[idx].lo/1000.0,bands[idx].hi/1000.0);
     label(42,y+19,range,dim);
    }else if(menuRoot){
     const MenuIcon groupIcons[]={TUNE_ICON,AUDIO,SCREEN,WEATHER_ICON,SOLAR_ICON,GEAR,HF_ICON,MORSE_ICON};
     static_assert(sizeof(groupIcons)/sizeof(groupIcons[0])==MENU_GROUP_COUNT,"Un icono por grupo");
     menuIcon(19,y+8,n==MENU_GROUP_COUNT?BACK:groupIcons[n],selected?accent:dim);
     label(42,y+5,n==MENU_GROUP_COUNT?"< Volver":menuGroups[n].name,entryColor);
     label(42,y+19,n==MENU_GROUP_COUNT?"Pulsar para regresar":menuGroups[n].hint,dim);
    }else{
     int id=menuGroups[menuGroup].ids[n];
     menuIcon(19,y+8,itemIcon(id),selected?accent:dim);
     textCell(42,y+5,246,id==13?"< Volver":items[id],entryColor,1,false);
     int state=menuToggleState(id);
     textCell(42,y+19,state<0?246:208,id==13?"Pulsar para regresar":id==41?(state?"Encendido":"Apagado"):value(id),dim,1,false);
     if(state>=0)drawToggle(257,y+9,state,accent,dim);
    }
   }
   const int thumb=max(8,102*min(3,count)/max(1,count));
   ui.fillRoundRect(313,43,3,102,1,panel);
   ui.fillRoundRect(313,43+start*(102-thumb)/max(1,count-3),3,thumb,1,accent);
  }
 }else{
  String freq=frequencyText(frequencies[band]);
  if(dialOffsetHz){char text[20];const auto hz=dialFrequencyHz();snprintf(text,sizeof(text),"%lu.%05lu",(unsigned long)(hz/1000000),(unsigned long)((hz%1000000)/10));freq=text;}
  String head=band==CB_BAND?"CANAL "+String(cbChannel(frequencies[band])+1)+" / 40":band==0?(rdsName.length()?rdsName:"FM / RDS"):String("RECEPCION ")+modes[mode];
  if(const char* use=tunedBandUse(band,frequencies[band])){
   // Separate the receiver mode from the informational band-plan label.
   ui.setTextSize(1);
   const int headWidth=ui.textWidth(head);
   const int badgeWidth=ui.textWidth(use)+16;
   const int x=(320-headWidth-10-badgeWidth)/2;
   const int badgeX=x+headWidth+10;
   textCell(x,25,headWidth,head,white,1,false);
   ui.fillRoundRect(badgeX,22,badgeWidth,15,5,panel);
   ui.drawRoundRect(badgeX,22,badgeWidth,15,5,visualBlend(panel,accent,8));
   textCell(badgeX+8,25,badgeWidth-16,use,accent);
  }else{
   centered(25,head,menuColor(2,white));
  }
  // Distinct layouts; only real receiver measurements.
  int font=3;
  if(hud!=5){
   ui.fillRect(0,38,320,36,visualBlend(panel,accent,5));
   // The frequency is the dominant element across all skins.
   ui.drawFastHLine(18,71,284,visualBlend(panel,accent,10));
   ui.fillRect(8,44,3,24,accent);
  }
  ui.setTextSize(font);
  int fw=ui.textWidth(freq),fx=(320-fw-26)/2;
  textCell(fx,40,fw,freq,white,font);
  textCell(fx+fw+6,58,20,"MHz",accent);
  // NOAA global indices are independent of the receiver's RSSI/SNR.
  textCell(14,44,52,String("Kp ")+(infoData.kpOk?String(infoData.kp,1):String("--")),
           infoData.kpOk?accent:dim,1,false);
  textCell(14,57,52,String("SFI ")+(infoData.fluxOk?String(infoData.flux,0):String("--")),
           infoData.fluxOk?accent:dim,1,false);
  const int group=forecastGroup();
  // Reclassify the tuned frequency on every redraw, without a network request.
  const bool hasForecast=group>=0&&(infoData.hfForecast[group][0]||infoData.hfForecast[group][1]);
  const bool ageUnknown=!infoData.forecastTime[0]||time(nullptr)<1700000000;
  const char* hfLabel=group<0?"HF N/A":!hasForecast?"HF S/D":ageUnknown?"D/N ?":infoOld(infoData.forecastTime,24)?"D/N ANT":"HF D/N";
  textCell(260,44,48,hfLabel,dim,1,true);
  const uint16_t lights[]={dim,ui.color565(255,92,92),ui.color565(255,195,64),ui.color565(77,225,136)};
  for(int period=0;period<2;++period){
   const uint8_t rating=hasForecast?infoData.hfForecast[group][period]:0;
   const int x=270+period*20;
   if(rating)ui.fillCircle(x,61,3,lights[rating]);
   else ui.drawCircle(x,61,3,dim);
   textCell(x+5,57,8,forecastShort[rating],lights[rating],1,false);
  }

  if(hud==CLIPI_HUD){
   drawClipHud();
  }else if(hud==DEFAULT_HUD){
   const int left=18,right=302,y=108;
   const Band& b=bands[band];
   const int span=int(b.hi)-b.lo;
   const int offset=constrain(int(frequencies[band])-b.lo,0,max(0,span));
   const int marker=span>0?left+offset*(right-left)/span:left;
   ConsoleUI::meter(8,localize("Senal"),String(rssi)+" dBuV",constrain(int(rssi)*100/80,0,100),panel,accent,white,dim);
   ConsoleUI::meter(164,localize("Calidad"),String(snr)+" dB",constrain(int(snr)*100/50,0,100),panel,menuColor(6,accent),white,dim);
   ui.fillRect(8,103,304,25,panel);
   ui.drawFastHLine(left,y,right-left+1,visualBlend(panel,dim,10));
   ui.drawFastHLine(left,y,marker-left+1,visualBlend(panel,accent,18));
   for(int i=0;i<=20;i++){
    int tickH=i%10==0?8:i%5==0?6:3;
    ui.drawFastVLine(left+i*(right-left)/20,y-tickH/2,tickH,i%5==0?dim:visualBlend(panel,dim,10));
   }
   ui.fillRoundRect(marker-3,y-6,7,13,2,accent);
   ui.drawFastVLine(marker,y-4,9,white);
   textCell(left,117,110,band==CB_BAND?String("CH 1"):frequencyText(b.lo),dim,1,false);
   textCell(125,117,70,"Banda",dim);
   textCell(right-97,117,97,band==CB_BAND?String("CH 40"):frequencyText(b.hi),dim,1,true);
  }else if(hud==29){
   // Two separate instruments: real histories, independent labelled scales.
   const size_t start=ecgCount==ECG_SAMPLES?ecgWrite:0;
   for(int n=0;n<2;n++){
    const int cardX=8+n*156;
    const int left=cardX+7,right=cardX+140,top=98,bottom=116;
    const uint16_t ink=n?menuColor(6,colors.accent):accent;
    ui.fillRoundRect(cardX,79,148,49,5,panel);
    reliefFrame(cardX,79,148,49,panel,true);
    textCell(cardX+7,82,134,(n?String("SNR ")+snr+" dB":String("RSSI ")+rssi+" dBuV"),ink,1,false);
    ui.drawFastHLine(left,94,right-left+1,visualBlend(panel,dim,8));
    int low=n?snr:rssi,high=low;
    for(size_t i=0;i<ecgCount;i++){
     const int sample=n?ecgSnrSamples[(start+i)%ECG_SAMPLES]:ecgSamples[(start+i)%ECG_SAMPLES];
     low=min(low,sample);high=max(high,sample);
    }
    const int span=max(10,high-low+4);
    const int scaleLow=max(0,(low+high-span)/2);
    const uint16_t grid=visualBlend(panel,dim,5);
    for(int x=left;x<=right;x+=19)ui.drawFastVLine(x,top,bottom-top+1,grid);
    for(int y=top;y<=bottom;y+=9)ui.drawFastHLine(left,y,right-left+1,grid);
    int previousX=0,previousY=0;
    for(size_t i=0;i<ecgCount;i++){
     const int x=left+int(ECG_SAMPLES-ecgCount+i)*(right-left)/int(ECG_SAMPLES-1);
     const int sample=n?ecgSnrSamples[(start+i)%ECG_SAMPLES]:ecgSamples[(start+i)%ECG_SAMPLES];
     const int y=bottom-constrain(sample-scaleLow,0,span)*(bottom-top)/span;
     if(i)ui.drawLine(previousX,previousY,x,y,ink);
     previousX=x;previousY=y;
    }
    if(ecgCount)ui.fillCircle(previousX,previousY,1,ink);
    // Scale labels below the trace, never covering measured data.
    textCell(left,119,134,String(scaleLow)+" - "+String(scaleLow+span)+(n?" dB":" dBuV"),dim,1,false);
   }
  }else for(int n=0;n<2;n++){
   int x=8+n*156,reading=n?snr:rssi,maximum=n?50:80;
   int level=hudVisualInitialized?(hudVisual[n]+128)/256:constrain(reading*100/maximum,0,100);
   uint16_t ink=menuColor(n?6:3,colors.accent);
   ui.fillRoundRect(x,79,148,49,5,panel);
   if(refinedHud(hud)){
    drawRefinedHud(hud,x,n,reading,level,bg,panel,ink,white,dim);
   }else if(hud>=30){
    textCell(x+6,82,86,n?"SNR / dB":"RSSI / dBuV",dim,1,false);
    textCell(x+96,82,46,String(reading),white,2);
    const int left=x+9,base=123;
    if(hud==35){
     // Calibrated orbital instrument: position follows measured RF only.
     // Left: scale and luminous marker. Right: normalized scale, not quality.
     const int cx=x+43,cy=111,rx=29,ry=10;
     const float rad=3.14159265f/180.0f;
     uint16_t track=visualBlend(panel,ink,7);
     ui.drawEllipse(cx,cy+1,rx+1,ry+1,visualBlend(panel,0,16));
  ui.drawEllipse(cx,cy-1,rx+1,ry+1,visualBlend(panel,0xFFFF,11));
  ui.drawEllipse(cx,cy,rx,ry,track);
     ui.drawEllipse(cx,cy,rx-5,ry-3,visualBlend(panel,ink,4));
     ui.drawFastHLine(cx-8,cy,17,track);
     ui.drawFastVLine(cx,cy-4,9,track);
     ui.fillCircle(cx,cy,2,ink);
     // Upper semicircle is the 0..100 scale, with quarter-scale ticks.
     for(int k=0;k<=4;k++){
      float a=(180+k*45)*rad;
      ui.drawLine(cx+int(cosf(a)*(rx+1)),cy+int(sinf(a)*(ry+1)),
                  cx+int(cosf(a)*(rx+4)),cy+int(sinf(a)*(ry+3)),dim);
     }
     // Illuminated scale segments end exactly at the current reading.
     for(int k=0;k<level;k+=3){
      float a=(180+k*1.8f)*rad;
      float b=(180+min(k+3,level)*1.8f)*rad;
      ui.drawLine(cx+int(cosf(a)*rx),cy+int(sinf(a)*ry),
                  cx+int(cosf(b)*rx),cy+int(sinf(b)*ry),ink);
     }
     float a=(180+level*1.8f)*rad;
     int px=cx+int(cosf(a)*rx),py=cy+int(sinf(a)*ry);
     ui.drawCircle(px,py,4,visualBlend(panel,ink,8));
     ui.fillCircle(px,py,2,ink);
     ui.fillCircle(px,py,1,white);
     textCell(x+82,100,60,String(level)+"%",ink,2);
     textCell(x+82,118,60,"ESCALA",dim,1);
    }else if(hud==30){
     int cx=x+35,cy=110;
     for(int k=0;k<24;k++){
      float a=(k*15-90)*3.14159265f/180;
      int radius=hud==35?12:10;
      int px=cx+int(cosf(a)*radius),py=cy+int(sinf(a)*radius);
      ui.fillCircle(px,py,1,k*100/24<level?ink:dim);
     }
     textCell(x+64,104,76,String(level)+"%",ink,2);
    }else if(hud==31){
     ui.drawRoundRect(left,102,126,10,4,dim);
     int w=level*120/100;
     if(w)ui.fillRect(left+3,105,w,4,ink);
     ui.fillCircle(left+3,108,5,ink);
     textCell(x+30,116,108,String(level)+"%",dim,1);
    }else if(hud==32){
     for(int k=0;k<30;k++)ui.fillRect(left+k*4,104,3,12,k*100/30<level?visualBlend(ink,white,k/2):bg);
     ui.drawFastVLine(left+level*119/100,101,18,white);
    }else if(hud==33){
     for(int k=0;k<12;k++){
      int cx=left+5+k*10;uint16_t c=k*100/12<level?ink:dim;
      ui.drawLine(cx-4,111,cx,105,c);ui.drawLine(cx,105,cx+4,111,c);
      ui.drawLine(cx+4,111,cx,117,c);ui.drawLine(cx,117,cx-4,111,c);
     }
    }else if(hud==34){
     // A single filled horizon, unlike the segmented RF bars.
     ui.drawRect(left,102,126,21,dim);
     int h=level*19/100;
     if(h)for(int row=0;row<h;row++)
      ui.drawFastHLine(left+1,121-row,124,visualBlend(ink,white,row*16/19));
     int y=121-h;
     ui.drawFastHLine(left+1,y,124,white);
    }else if(hud==36){
     ui.drawFastHLine(left,114,126,dim);
     for(int k=0;k<=20;k++)ui.drawFastVLine(left+k*6,110,k%5?5:9,dim);
     int px=left+level*120/100;
     ui.fillTriangle(px-3,103,px+3,103,px,109,ink);
    }else{
     // Symmetric balance wings: distance from centre follows RF level.
     int cx=x+73,w=level*59/100;
     ui.drawFastHLine(left,111,126,dim);
     for(int k=-4;k<=4;k++)ui.drawFastVLine(cx+k*15,108,7,dim);
     if(w){
      ui.fillTriangle(cx,111,cx-w,102,cx-w,120,ink);
      ui.fillTriangle(cx,111,cx+w,102,cx+w,120,ink);
     }
     ui.drawFastVLine(cx,100,23,white);
    }
   }else if(hud==26){
    // Compact dial with a real, bounded percentage arc and raw reading.
    int cx=x+35,cy=104;
    for(int k=0;k<30;k++){
     float angle=(135+k*270.0f/29)*3.14159265f/180;
     uint16_t c=k*100/30<level?ink:dim;
     ui.drawLine(cx+int(cosf(angle)*17),cy+int(sinf(angle)*17),cx+int(cosf(angle)*21),cy+int(sinf(angle)*21),c);
    }
    textCell(x+18,100,34,String(level),white);
    textCell(x+65,83,78,n?"SNR / dB":"RSSI / dBuV",dim);
    textCell(x+65,98,78,String(reading),white,3);
   }else if(hud==27){
    textCell(x+6,82,86,n?"SNR / dB":"RSSI / dBuV",dim,1,false);
    textCell(x+96,82,46,String(reading),white,2);
    // Nested chevrons form a prism instead of repeated vertical columns.
    for(int k=0;k<10;k++){
     int px=x+12+k*12;
     uint16_t c=k*100/10<level?visualBlend(ink,white,k):dim;
     ui.drawLine(px,103,px+7,112,c);
     ui.drawLine(px+7,112,px,121,c);
    }
   }else if(hud==28){
    // 40-cell matrix represents percentage of the instrument scale.
    textCell(x+6,82,82,n?"SNR / dB":"RSSI / dBuV",dim,1,false);
    textCell(x+94,82,48,String(reading),white,2);
    for(int k=0;k<40;k++){
     int col=k%20,row=k/20;
     ui.fillCircle(x+9+col*7,109+row*10,2,k*100/40<level?ink:bg);
    }
   }else if(hud==1){
    // Wide analog scale: labels and numbers sit outside the needle area.
    textCell(x+5,82,62,n?"SNR dB":"RSSI dBuV",dim,1,false);
    textCell(x+86,82,55,String(reading),white,2);
    int cx=x+74,cy=124;
    for(int k=0;k<=10;k++){
     float angle=(200+k*14)*3.14159265f/180;
     ui.drawLine(cx+int(cosf(angle)*49),cy+int(sinf(angle)*25),cx+int(cosf(angle)*54),cy+int(sinf(angle)*29),k%5?dim:ink);
    }
    float angle=(200+level*1.4f)*3.14159265f/180;
    ui.drawLine(cx,cy,cx+int(cosf(angle)*47),cy+int(sinf(angle)*24),ink);
    ui.fillCircle(cx,cy,2,white);
   }else if(hud==3){
    textCell(x+6,82,80,n?"CALIDAD / SNR":"SENAL / RSSI",dim,1,false);
    textCell(x+91,82,51,String(reading),white,2);
    for(int k=0;k<18;k++){
     int h=8+k*18/17;
     uint16_t c=theme==RAINBOW_THEME?rainbowColor(k*7/18+n*3):visualBlend(ink,white,k*10/17);
     ui.fillRoundRect(x+6+k*7,124-h,5,h,1,level>k*100/18?c:bg);
    }
   }else if(hud==2){
    ui.drawRoundRect(x,79,148,49,5,dim);
    textCell(x+7,84,40,n?"SNR":"RSSI",ink,1,false);
    textCell(x+48,82,65,String(reading),white,3);
    textCell(x+112,101,30,n?"dB":"dBuV",dim);
    for(int k=0;k<22;k++)ui.fillRect(x+8+k*6,119,4,4,level>k*100/22?ink:bg);
   }else if(hud==5){
    // Minimal: typography and endpoint only, no studio progress bars.
    textCell(x+6,84,136,n?"SNR / dB":"RSSI / dBuV",dim);
    textCell(x+6,99,136,String(reading),white,3);
    ui.drawFastHLine(x+20,125,108,dim);
    ui.fillCircle(x+20+level*108/100,125,2,ink);
   }else{
    textCell(x+6,82,84,n?"SNR / CALIDAD":"RSSI / SENAL",dim,1,false);
    textCell(x+87,82,54,String(reading),white,2);
    textCell(x+6,99,45,n?"dB":"dBuV",dim,1,false);
    ui.fillRoundRect(x+6,116,136,5,2,hud==5?panel:bg);
    int width=level*136/100;
    if(theme==RAINBOW_THEME){
     for(int k=0;k<7;k++){
      int left=k*136/7,right=min(width,(k+1)*136/7);
      if(right>left)ui.fillRect(x+6+left,116,right-left,5,rainbowColor(k+n*3));
     }
    }else if(width)ui.fillRoundRect(x+6,116,width,5,2,ink);
    if(hud==0)textCell(x+64,100,77,String(level)+"% escala",ink);
   }
  }
  if(band==0){
   if(rdsText.length()){
    label(10,131,"RDS",dim);
    ui.setTextSize(1);ui.setTextColor(readableText(dim));
    ui.setClipRect(34,131,RDS_TEXT_WIDTH,10);
    ui.setCursor(34-int(rdsScrollOffset),131);ui.print(rdsScrollSource);
    if(rdsScrollWidth){
     ui.setCursor(34+int(max(uint16_t(RDS_TEXT_WIDTH),rdsScrollWidth))+24-int(rdsScrollOffset),131);
     ui.print(rdsScrollSource);
    }
    ui.clearClipRect();
   }else label(10,131,rdsSync?"RDS: recibiendo texto...":rdsEnabled?"RDS: esperando datos de emisora":"RDS desactivado",dim);
  }else{
   label(10,132,band==CB_BAND?"CB USA / 40 canales":String("PASO ")+(fineTuning()?String(fineStepHz())+" Hz":String(band==0?step()*10:step())+" kHz")+" / "+(agc?"AGC":"MANUAL"),dim);
   textCell(10,144,230,mode?(String(ssbFilterAuto?"AUTO ":"MANUAL ")+ssbFilters[activeFilter()]+"k / "+(autoVfoActive()?String(getSyncStatusLabel()):"BFO "+String(bfo))):String(amFilterAuto?"AUTO ":"MANUAL ")+amFilters[activeFilter()]+" kHz",dim,1,false);
  }
  if(band==0){
   String reception=signalSearch?"BUSCANDO":squelchClosed?"SQL CERRADO":squelchMode==2?"SQL AUTO":squelchMode==1?"SQL MANUAL":"SQL OFF";
   textCell(10,144,230,reception,dim,1,false);
  }
  textCell(244,144,68,muted?"Silencio":!ampEnabled?"AMP apag.":squelchClosed?"SQL cerrado":"VOL "+String(volume),accent,1,true);

 }
 ConsoleUI::footer(panel,accent);
 if(satOverhead){
  centered(160,"SAT: PASE ACTIVO (PREDICCION)",accent);
 }else if(notice.length()){
  centered(160,notice,white);
 }else if(menu || resetMenu){
  const char* guide=resetMenu?"Gira: elige / Pulsa: confirma":
   infoMenu?"Gira: cambia pagina / Pulsa: vuelve":
   directEntry?"Gira: cambia digito / Pulsa: avanza":
   ampMenu?(ampEditing?"Gira: ajusta / Pulsa: confirma":"Gira: elige / Pulsa: selecciona"):
   editing&&item!=0?"Gira: ajusta / Pulsa: confirma":
   "Gira: elige / Pulsa: abre";
  centered(160,guide,white);
 }else{
  textCell(8,160,87,volumeMode?"Gira: volumen":"Gira: sintonia",accent,1,false);
  textCell(100,160,212,volumeMode?"Pulsa: sintonia / Manten: menu":"Pulsa: volumen / Manten: menu",white,1,true);
 }
 ui.pushSprite(0,0);
}
