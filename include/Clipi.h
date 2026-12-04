#pragma once

// Firmware Clipi: include after receiver state and textCell are defined.
enum class ClipAdvice : uint8_t { Offline, Search, Mute, Amp, Volume, Squelch, Settling, Weak, Noise, FM, SSB, AM, Count };
static ClipAdvice clipAdvice(){
 if(!ready)return ClipAdvice::Offline;
 if(signalSearch)return ClipAdvice::Search;
 if(muted)return ClipAdvice::Mute;
 if(!ampEnabled)return ClipAdvice::Amp;
 if(!volume)return ClipAdvice::Volume;
 constexpr uint32_t kSettleMs = 500;
 if(static_cast<uint32_t>(millis() - squelchTuneAt) < kSettleMs)return ClipAdvice::Settling;
 if(squelchClosed)return ClipAdvice::Squelch;
 constexpr int kLowSnr = 5, kWeakRssi = 10, kNoiseRssi = 25;
 if(snr < kLowSnr && rssi < kWeakRssi)return ClipAdvice::Weak;
 if(snr < kLowSnr && rssi >= kNoiseRssi)return ClipAdvice::Noise;
 return !band?ClipAdvice::FM:mode?ClipAdvice::SSB:ClipAdvice::AM;
}
static const char* clipReceptionTip(ClipAdvice advice){
 static constexpr const char* tips[]={"Receptor no disponible","Buscando senal","Audio silenciado","Amplificador apagado","Sube el volumen","Squelch cerrado","Midiendo tras sintonizar","Senal debil: revisa antena","Hay nivel, pero poca calidad", "FM: afina la sintonia","SSB: prueba un paso fino","AM: revisa filtro y sintonia"};
 constexpr size_t count = sizeof(tips) / sizeof(tips[0]);
 static_assert(count == static_cast<size_t>(ClipAdvice::Count), "Clipi advice table mismatch");
 const size_t index = static_cast<size_t>(advice);
 return tips[index < count ? index : 0];
}
static const char* clipReceptionTip() { return clipReceptionTip(clipAdvice()); }
static const char* clipDetail(){
 static constexpr const char* details[]={"No hay medicion del receptor","Pulsa para cancelar la busqueda","Revisa Silencio en el menu","Revisa AMP en el menu","Pulsa y gira para ajustar volumen","Prueba un umbral mas bajo","Espera una lectura estable","Compara la antena sin mover el dial","Compara la calidad al mover la antena","Ajusta el dial hasta oir con claridad","El BFO fino se ajusta por separado","Prueba otro filtro y compara el audio"};
 constexpr size_t count = sizeof(details) / sizeof(details[0]);
 static_assert(count == static_cast<size_t>(ClipAdvice::Count), "Clipi advice table mismatch");
 const size_t index = static_cast<size_t>(clipAdvice());
 return details[index < count ? index : 0];
}
// Read-only HUD: one visual state per reception condition.
enum class ClipMood : uint8_t { Offline, Search, Quiet, Weak, Listen, Happy };
static ClipMood clipMood(){
 if(!ready)return ClipMood::Offline;
 if(signalSearch)return ClipMood::Search;
 if(muted||!ampEnabled||squelchClosed||volume==0)return ClipMood::Quiet;
 if(snr<5)return ClipMood::Weak;
 return snr>=15?ClipMood::Happy:ClipMood::Listen;
}
static uint8_t clipDrawnPose=255;
static ClipAdvice clipDrawnAdvice=ClipAdvice::Offline;
static uint8_t clipPose(ClipMood mood,uint32_t now){
 if(mood==ClipMood::Search)return (now/350)%3;
 if(mood==ClipMood::Offline||mood==ClipMood::Quiet)return 0;
 if(mood==ClipMood::Happy&&now%17000>=16800)return 4;
 return now%6100>=5960?3:0;
}
static void drawClipMeter(int x,const char* name,int value,int scale,const char* units,uint16_t color, uint16_t frame, uint16_t dim){
  textCell(x,107,116,localize(name)+" "+(ready?String(value)+units:"--"),color,1,false,false);
  constexpr int width=116;
  const int pixels=ready && scale > 0 ? static_cast<int32_t>(constrain(value,0,scale)) * width / scale : 0;
  ui.fillRect(x,120,width,4,frame);
  if(pixels)ui.fillRect(x,120,pixels,4,color);
  ui.drawPixel(x+width/2,125,dim);
}

static void drawClipFace(ClipMood mood, uint8_t pose, int y, uint16_t accent,
                         uint16_t frame, uint16_t dim, uint16_t white) {
 ui.fillRoundRect(13,83,38,41,5,ui.color565(20,41,62));
 ui.fillRoundRect(16,y,32,32,9,ui.color565(25,51,76));
 ui.drawRoundRect(16,y,32,32,9,accent);
 ui.fillCircle(32,y-3,2,accent);
 ui.drawFastVLine(54,85,37,frame);
 for(int x:{25,39}){
  if(pose==3||mood==ClipMood::Offline)ui.drawFastHLine(x-2,y+11,5,dim);
  else if(mood==ClipMood::Search)ui.fillCircle(x+int(pose)-1,y+11,2,white);
  else if(mood==ClipMood::Quiet)ui.drawFastHLine(x-2,y+12,5,white);
  else ui.fillCircle(x,y+11,2,white);
 }
 switch(mood){
  case ClipMood::Search: ui.drawCircle(32,y+22,3,accent);break;
  case ClipMood::Happy:
   ui.drawFastHLine(28,y+24,9,accent);
   ui.drawLine(26,y+21,28,y+24,accent);ui.drawLine(36,y+24,38,y+21,accent);break;
  case ClipMood::Weak:
   ui.drawLine(28,y+23,32,y+20,accent);ui.drawLine(32,y+20,36,y+23,accent);break;
  case ClipMood::Listen: ui.drawFastHLine(29,y+22,7,accent);ui.drawPixel(36,y+21,accent);break;
  default: ui.drawFastHLine(29,y+22,7,dim);break;
 }
}

static void drawClipHud(){
 const auto mood=clipMood();
 const uint8_t pose=clipDrawnPose=clipPose(mood,millis());
 const int y=88-(pose==4?3:0);
 const uint16_t panel=ui.color565(12,26,43);
 const uint16_t frame=ui.color565(49,81,110);
 const uint16_t cyan=ui.color565(95,230,245);
 const uint16_t violet=ui.color565(200,171,255);
 const uint16_t white=ui.color565(232,242,255);
 const uint16_t dim=ui.color565(156,181,205);
 const uint16_t tones[]={dim,cyan,violet,ui.color565(255,192,108),cyan,ui.color565(118,245,184)};
 const uint16_t accent=tones[static_cast<uint8_t>(mood)];
 ui.fillRoundRect(8,79,304,49,6,panel);
 ui.drawRoundRect(8,79,304,49,6,frame);
 drawClipFace(mood, pose, y, accent, frame, dim, white);
 const char* states[]={"Sin receptor","En busqueda","Sin audio","Recepcion dificil","Escuchando","Buena calidad"};
 ui.drawFastHLine(61,93,242,frame);
 textCell(60,83,100,"CLIPI  /  RF",cyan,1,false);
 ui.fillRoundRect(168,81,138,12,4,ui.color565(26,49,71));
 ui.fillCircle(175,87,2,accent);
 textCell(181,83,121,states[static_cast<uint8_t>(mood)],accent,1,false);
 clipDrawnAdvice=clipAdvice();
 const char* tip=clipReceptionTip(clipDrawnAdvice);
 textCell(60,95,244,tip,white,1,false);
 drawClipMeter(60,"Senal",rssi,80," dBuV",cyan,frame,dim);
 drawClipMeter(186,"Calidad",snr,40," dB",violet,frame,dim);
}
// Clip uses the existing sprite and redraw cadence. No network or audio calls.
static void drawClipTip(int x,int y,const char* tip,uint16_t color,bool concerned=false){
 ui.drawRoundRect(x,y,8,10,3,color);
 ui.drawFastVLine(x+2,y+3,4,color);
 ui.drawPixel(x+5,y+3,color);
 if(concerned)ui.drawPixel(x+5,y+6,color);
 else ui.drawFastHLine(x+4,y+7,2,color);
 textCell(x+12,y+1,316-x-12,tip,color,1,false);
}
