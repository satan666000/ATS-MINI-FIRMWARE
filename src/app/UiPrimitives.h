#pragma once
String value(int n){
 if(n==49)return "Borrar ajustes y WiFi";
 if(n==50)return "Decodificador CW";
 switch(n){
 case 34:{int hour=localClockSeconds()/3600;return String(clock12h?(hour%12?hour%12:12):hour)+(clock12h?(hour<12?" AM":" PM"):" h")+(clockSet?"":" / ajustar");}
 case 35:{char text[8];snprintf(text,sizeof(text),"%02u",unsigned(localClockSeconds()/60%60));return String(text);}
 case 36:return !clock12h?"Solo formato 12 h":localClockSeconds()/3600<12?"AM / madrugada-manana":"PM / tarde-noche";
 case 37:return clock12h?"12 horas / AM-PM":"24 horas";
 case 38:return internetClock&&!zoneName.length()?"Hora UTC / zona pendiente":zoneName.length()?zoneName+(zoneDst?" / verano ON":" / verano OFF")+(internetClock?" / NTP":" / pendiente"):netClockStatus;
 case 39:return timeQueryRunning?"Consultando Internet...":"Pulsar: sincronizar por WiFi";
 case 40:return autoClock?"Activado / hora por WiFi":"Desactivado / ajuste manual";
 case 32:return fmDeemphasis==0?"Original / sin cambio":fmDeemphasis==1?"50 us / Europa-Japon-Australia":"75 us / Estados Unidos";
 case 44:return activeVfo?"B / pulsar para A":"A / pulsar para B";
 case 45:return directEntry?String(directHz)+" Hz / digito "+String(directDigit+1):"Pulsar: editar 8 digitos Hz";
 case 46:return rdsEnabled?"Activado":"Desactivado";
 case 47:return screenSleep?String(screenSleep*30)+" segundos":"Siempre encendida";
 case 33:return band==0||mode!=0?"Solo AM":"Automatica";
 case 29:return band==0?"Solo AM/SSB":softMuteDb?String(softMuteDb)+" dB / atenuacion suave":"Desactivado / senal debil";
 case 30:return String(searchRssi)+" dBuV / minimo";
 case 31:return String(searchSnr)+" dB / minimo";
 case 25:return signalSearch?"Buscando / pulsar cancela":"Pulsar: buscar AM / FM";
 case 28:return fmForceMono?"Mono / menos siseo":"Automatico / estereo";
 case 26:{
  if(!audioTimerAt)return "Desactivado";
  int32_t remaining=int32_t(audioTimerAt-millis());
  return String(remaining>0?(uint32_t(remaining)+59999)/60000:0)+" min / silenciar";
 }
 case 52:return !band?"Solo AM/SSB":(mode?ssbFilterAuto:amFilterAuto)?"Activo / pulsar: desactivar":"Manual / pulsar: activar";
 case 54:return clipReceptionTip();
 case 53:{int target=clipModeSuggestion();return target<0?"Sin sugerencia en esta frecuencia":target==mode?String(modes[target])+" / ya activo":String(modes[target])+" para voz / pulsar: aplicar";}
 case 24:return languageNames[language];
 case 23:return "Radio / Firmware / Version";
 case 21:return squelchMode==0?"Desactivado":squelchMode==1?"Manual / AM-FM":"Automatico / AM-FM";
 case 22:return squelchMode==2?String(autoSquelchThreshold)+" dBuV / auto":String(squelch)+" dBuV / manual";
 case 0:return bands[band].name;
 case 1:return band==CB_BAND?"AM / fijo":band==0?"FM":String("Manual / ")+modes[mode];
 case 2:if(band==CB_BAND)return "1 canal (1-40)";if(fineTuning())return String(fineStepHz())+" Hz";return String(band==0?step()*10:step())+" kHz";
 case 3:return String(volume)+"/63";
 case 4:return band==0?"Solo AM/SSB":String(((mode)?ssbFilterAuto:amFilterAuto)?"Auto / ":"Manual / ")+String((mode)?ssbFilters[activeFilter()]:amFilters[activeFilter()])+" kHz";
 case 5:return agc?"SI":"NO";
 case 6:return agc?"Auto":String(attenuation);
 case 7:return band&&mode?(autoVfoActive()?"SYNC / girar: BFO manual":String(bfo)+" Hz"):"Solo SSB";
 case 8:return hudNames[hud];
 case 14:return themeNames[theme];
 case 15:return regionNames[region];
 case 16:return ampEnabled?"Encendido / abrir audio":"Apagado / abrir audio";
 case 17:if(band==0||band==CB_BAND||mode==0)return afcEnabled?"Guardado / solo LSB-USB":"Solo LSB-USB";return !afcEnabled?"NO / BFO manual":autoVfoActive()?"SYNC / AFC habilitado":"Guardado / no activo aqui";
 case 9:return muted?"SI":"NO";
 default:return "Pulsar";
 }
}
String frequencyText(uint16_t f){
 char text[20];
 if(band==0)snprintf(text,sizeof(text),"%u.%02u",f/100,f%100);
 else snprintf(text,sizeof(text),"%u.%03u",f/1000,f%1000);
 return String(text);
}
// Small vector symbols: no font glyph dependency or image buffers.
enum MenuIcon { ANTENNA, AUDIO, MEMORY, SCREEN, GEAR, BACK, FILTER,
                STEP, ICON_MUTE, SAVE, LOAD, INFO, CLOCK, LANGUAGE, SEARCH, THEME,
                WIFI_ICON, WEATHER_ICON, SOLAR_ICON, REGION_ICON, VFO_ICON, RDS_ICON, TUNE_ICON, HF_ICON, MORSE_ICON, FOLDER_ICON };
MenuIcon itemIcon(int id){
 // One entry per stable setting ID, including unused legacy slots.
 static const MenuIcon icons[]={
  ANTENNA, FILTER, STEP, AUDIO, FILTER, GEAR, FILTER, STEP,
  SCREEN, ICON_MUTE, MEMORY, SAVE, LOAD, BACK, THEME, REGION_ICON,
  AUDIO, VFO_ICON, GEAR, GEAR, GEAR, FILTER, FILTER, INFO,
  LANGUAGE, SEARCH, CLOCK, GEAR, AUDIO, ICON_MUTE, SEARCH, SEARCH,
  AUDIO, FILTER, CLOCK, CLOCK, CLOCK, CLOCK, WIFI_ICON, CLOCK,
  CLOCK, WIFI_ICON, WEATHER_ICON, SOLAR_ICON, VFO_ICON, STEP, RDS_ICON, SCREEN, ANTENNA
 ,GEAR,AUDIO,ANTENNA,FILTER,VFO_ICON,INFO};
 static_assert(sizeof(icons)/sizeof(icons[0])==ITEM_COUNT,"Un icono por ajuste");
 return id>=0&&id<ITEM_COUNT?icons[id]:GEAR;
}
// Time-based gentle breathing: no catch-up frames or extra buffers.
uint8_t animationFrame=0;
uint32_t lastAnimation=0;
// Interpolate only the graphics toward measured RF values. Raw labels remain exact.
uint16_t iconPulse(uint16_t color);
constexpr uint8_t pulseLevels[32]={7,6,6,6,5,5,4,4,3,2,2,1,1,0,0,0,0,0,0,0,1,1,2,2,3,4,4,5,5,6,6,6};
uint16_t visualBlend(uint16_t a,uint16_t b,int mix){
 mix=constrain(mix,0,31);int inv=31-mix;
 return (((((a>>11)&31)*inv+((b>>11)&31)*mix)/31)<<11)|
        (((((a>>5)&63)*inv+((b>>5)&63)*mix)/31)<<5)|
        (((a&31)*inv+(b&31)*mix)/31);
}
uint16_t iconPulse(uint16_t color){
 int scale=24+pulseLevels[animationFrame];
 return visualBlend(0,color,scale);
}
void menuIcon(int x,int y,MenuIcon kind,uint16_t c){
 // Static symbols stay inside their 16 px cell.
 const bool moving=false;
 const int phase=moving?animationFrame/4:0;
 const int swing=moving?(phase<4?phase:7-phase)-1:0;
 if(theme==RAINBOW_THEME)c=rainbowColor(int(kind));

 auto line=[&](int a,int b,int d,int e){ui.drawLine(x+a,y+b,x+d,y+e,c);};
 switch(kind){
 case ANTENNA:
  line(8,5,8,13);line(4,14,12,14);ui.fillCircle(x+8,y+4,2,c);
  line(3,1,2,4);line(2,4,3,7);line(13,1,14,4);line(14,4,13,7);break;
 case TUNE_ICON:
  ui.drawCircle(x+8,y+8,6,c);line(8,8,11,4);line(8,0,8,3);line(0,8,3,8);line(13,8,15,8);ui.fillCircle(x+8,y+8,1,c);break;
 case HF_ICON:
  line(1,12,15,12);line(2,10,5,4);line(5,4,10,8);line(10,8,14,2);
  ui.fillCircle(x+5,y+4,1,c);ui.fillCircle(x+14,y+2,1,c);break;
 case MORSE_ICON:
  ui.fillCircle(x+2,y+5,1,c);ui.fillRoundRect(x+5,y+4,6,3,1,c);
  ui.fillCircle(x+14,y+5,1,c);ui.fillRoundRect(x+1,y+10,6,3,1,c);
  ui.fillRoundRect(x+9,y+10,6,3,1,c);break;
 case FOLDER_ICON:
  ui.drawRoundRect(x+1,y+5,14,9,2,c);line(2,5,2,2);line(2,2,7,2);line(7,2,9,5);break;
 case WIFI_ICON:
  line(1,5,4,3);line(4,3,12,3);line(12,3,15,5);
  line(4,8,6,6);line(6,6,10,6);line(10,6,12,8);
  line(6,10,8,8);line(8,8,10,10);ui.fillCircle(x+8,y+13,1,c);break;
 case WEATHER_ICON:
  ui.drawCircle(x+5,y+5,3,c);line(5,0,5,1);line(0,5,1,5);line(1,1,2,2);
  ui.drawRoundRect(x+3,y+7,12,6,3,c);ui.drawCircle(x+9,y+7,3,c);
  line(5,14,4,15);line(10,14,9,15);break;
 case SOLAR_ICON:
  ui.drawCircle(x+8,y+8,3,c);
  for(int i=0;i<8;i++){float a=i*0.78539816f;
   line(8+int(roundf(cosf(a)*5)),8+int(roundf(sinf(a)*5)),
        8+int(roundf(cosf(a)*7)),8+int(roundf(sinf(a)*7)));}break;
 case REGION_ICON:
  ui.drawCircle(x+8,y+6,4,c);line(4,8,8,15);line(12,8,8,15);
  ui.fillCircle(x+8,y+6,1,c);break;
 case VFO_ICON:
  line(1,4,14,4);line(14,4,11,1);line(14,4,11,7);
  line(14,12,1,12);line(1,12,4,9);line(1,12,4,15);break;
 case RDS_ICON:
  ui.drawRoundRect(x+1,y+3,14,10,2,c);
  line(4,6,12,6);line(4,9,9,9);break;
 case AUDIO: case ICON_MUTE:
  ui.drawRect(x+1,y+6,4,5,c);line(5,6,9,3);line(9,3,9,13);line(9,13,5,10);
  if(kind==ICON_MUTE){line(11,6,15,10);line(15,6,11,10);}
  else{int r=moving?phase%3:1;line(11+r,5,13+r,7);line(13+r,7,13+r,9);line(13+r,9,11+r,11);}break;
 case MEMORY: case SAVE: case LOAD:
  ui.drawRoundRect(x+2,y+2,12,12,2,c);ui.drawRect(x+5,y+3,6,3,c);
  if(kind==MEMORY)ui.drawRect(x+5,y+9,6,4,c);
  else{int a=kind==SAVE?8:12,b=kind==SAVE?12:8;line(8,a,8,b);line(5,b+(kind==SAVE?-3:3),8,b);line(11,b+(kind==SAVE?-3:3),8,b);}break;
 case SCREEN:ui.drawRect(x+1,y+2,14,10,c);line(8,12,8,15);line(4,15,12,15);
  if(moving)line(3,4+phase%6,12,4+phase%6);break;
 case BACK:{int shift=moving?phase%3:0;line(2+shift,8,13+shift,8);line(2+shift,8,7+shift,3);line(2+shift,8,7+shift,13);break;}
 case FILTER:for(int i=0;i<3;i++){line(3+i*5,2,3+i*5,14);ui.drawRect(x+1+i*5,y+constrain(4+i*3+(i==1?-swing:swing),3,11),5,3,c);}break;
 case STEP:line(1,13,5,13);line(5,13,5,9);line(5,9,10,9);line(10,9,10,4);line(10,4,15,4);if(moving)ui.fillCircle(x+3+phase%3*5,y+11-phase%3*4,1,c);break;
 case INFO:ui.drawCircle(x+8,y+8,7,c);ui.fillCircle(x+8,y+4,1,c);line(8,7,8,12);break;
 case CLOCK:{ui.drawCircle(x+8,y+8,7,c);line(8,8,12,10);
  float a=moving?phase*0.78539816f-1.57079633f:-1.57079633f;
  line(8,8,8+int(roundf(cosf(a)*5)),8+int(roundf(sinf(a)*5)));break;}
 case LANGUAGE:ui.drawCircle(x+8,y+8,7,c);ui.drawEllipse(x+8,y+8,moving?2+phase%4:3,7,c);line(1,8,15,8);break;
 case SEARCH:ui.drawCircle(x+6,y+6,5,c);line(10,10,15,15);if(moving){float a=phase*0.78539816f;line(6,6,6+int(cosf(a)*4),6+int(sinf(a)*4));}break;
 case THEME:ui.drawCircle(x+8,y+8,7,c);ui.fillCircle(x+5,y+5,1,c);ui.fillCircle(x+11,y+5,1,c);ui.fillCircle(x+4,y+10,1,c);ui.fillCircle(x+10,y+11,moving?1+phase%2:2,c);break;
 default:ui.drawCircle(x+8,y+8,4,c);
  for(int i=0;i<8;i++){float a=i*0.78539816f+(moving?phase*0.09817477f:0);
   line(8+int(roundf(cosf(a)*5)),8+int(roundf(sinf(a)*5)),
        8+int(roundf(cosf(a)*7)),8+int(roundf(sinf(a)*7)));}break;
 }
}
// Text must remain readable on both the background and the instrument panels.
// Keep the requested hue where possible; only text is adjusted, never graphics.
bool themedText=false;
float textLuminance(uint16_t color){
 // RGB565 has only 32 red/blue and 64 green levels. Compute the exact
 // existing transfer function once, not three powf calls per candidate
 // during every text contrast search. Fixed storage: 384 bytes, no heap.
 struct LinearLevels {
  float rb[32],g[64];
  LinearLevels(){
   auto linear=[](float channel){return channel<=0.04045f?channel/12.92f:powf((channel+0.055f)/1.055f,2.4f);};
   for(int i=0;i<32;i++)rb[i]=linear(i/31.0f);
   for(int i=0;i<64;i++)g[i]=linear(i/63.0f);
  }
 };
 static const LinearLevels levels;
 return 0.2126f*levels.rb[(color>>11)&31]
       +0.7152f*levels.g[(color>>5)&63]
       +0.0722f*levels.rb[color&31];
}
uint16_t readableText(uint16_t color){
 if(!themedText)return color; // The welcome screen has its own fixed palette.
 const Palette &p=palettes[theme];
 float background=textLuminance(p.background),panel=textLuminance(p.panel);
 auto contrast=[&](uint16_t candidate){
  float light=textLuminance(candidate);
  float a=(max(light,background)+0.05f)/(min(light,background)+0.05f);
  float b=(max(light,panel)+0.05f)/(min(light,panel)+0.05f);
  return min(a,b);
 };
 if(contrast(color)>=4.5f)return color;
 uint16_t endpoint=contrast(0xFFFF)>contrast(0)?0xFFFF:0;
 // Find the smallest blend that reaches readable small-text contrast.
 int low=1,high=31;
 while(low<high){
  int middle=(low+high)/2;
  if(contrast(visualBlend(color,endpoint,middle))>=4.5f)high=middle;
  else low=middle+1;
 }
 return visualBlend(color,endpoint,low);
}
// Fit each text into its own cell, using actual font metrics.
void textCell(int x,int y,int width,const String &original,uint16_t color,uint8_t size=1,bool center=true,bool translate=true){
 if(width<=0)return;
 // Rendering is confined to the loop; reuse the fitting buffer.
 static String fitted;
 fitted=(!translate||original==rdsName||original==rdsText)?original:localize(original);
 ui.setTextSize(size);
 while(size>1&&ui.textWidth(fitted)>width)ui.setTextSize(--size);
 if(ui.textWidth(fitted)>width){
  const int suffixWidth=ui.textWidth("...");
  if(suffixWidth>width)return;
  while(fitted.length()&&ui.textWidth(fitted)+suffixWidth>width){
   // Remove a complete UTF-8 character, not a partial accented letter.
   unsigned end=fitted.length()-1;
   while(end&&(uint8_t(fitted[end])&0xC0)==0x80)--end;
   fitted.remove(end);
  }
  fitted+="...";
 }
 ui.setTextColor(readableText(color));
 ui.setCursor(x+(center?max(0,(width-int(ui.textWidth(fitted)))/2):0),y);
 ui.print(fitted);
}
#include "Clipi.h"
void label(int x,int y,const String &text,uint16_t color,uint8_t size=1){
 textCell(x,y,320-x-8,text,color,size,false);
}
#include "ConsoleUI.h"
void menuRow(int y,bool selected,uint16_t panel,uint16_t bg,uint16_t accent){
 ConsoleUI::row(y,selected,panel,bg,accent);
}
void drawToggle(int x,int y,bool on,uint16_t accent,uint16_t dim){
 ui.fillRoundRect(x,y,32,14,7,on?accent:dim);
 ui.fillCircle(x+(on?25:7),y+7,5,TFT_WHITE);
}
void centered(int y,const String &text,uint16_t color,uint8_t size=1){
 textCell(8,y,304,text,color,size);
}
// Six-second presentation, rendered in the existing sprite. All effects
// are decorative: neither the bars nor the timeline report RF or load progress.
