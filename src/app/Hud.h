#pragma once
void drawStartup(uint32_t elapsed){
 themedText=false;
 const uint16_t bg=0x0843,dim=0x2949,cyan=0x07FF,violet=0xB81F,white=0xFFFF;
 const uint32_t frame=elapsed/33;
 const float phase=elapsed*0.0035f;
 ui.fillScreen(bg);
 // Deterministic star field: no images, random allocations or extra buffers.
 for(int i=0;i<28;i++){
  int x=10+(i*73+int(frame)*(1+i%3))%300,y=9+(i*47)%148;
  uint16_t color=((frame/5+i)%7==0)?white:dim;
  ui.drawPixel(x,y,color);
 }
 // Moving perspective grid in the margins, clear of all title cells.
 for(int k=0;k<7;k++){
  int y=132+(k*5+int(frame)%5)%30;
  ui.drawFastHLine(10,y,24,visualBlend(bg,cyan,8));
  ui.drawFastHLine(286,y,24,visualBlend(bg,violet,8));
 }
 for(int k=0;k<4;k++){
  int r=8+(int(frame)+k*12)%48;
  uint16_t c=visualBlend(bg,cyan,(48-r)/3);
  ui.drawEllipse(160,38,r,max(3,r/2),c);
 }
 // Twin particle streams stay outside the text area.
 for(int k=0;k<12;k++){
  float a=phase*0.7f+k*0.5235988f;
  int px=160+int(cosf(a)*145),py=36+int(sinf(a)*22);
  ui.fillCircle(px,py,k%4==0?2:1,visualBlend(dim,k%2?cyan:violet,18));
 }
 ui.drawRoundRect(5,5,310,160,9,dim);
 ui.drawFastHLine(22,7,58,cyan);ui.drawFastHLine(240,162,58,violet);
 // Antenna with radiating waves and a softly pulsing halo.
 ui.drawCircle(160,38,26,dim);
 ui.drawCircle(160,38,28,visualBlend(dim,violet,int(15+15*sinf(phase))));
 ui.drawLine(160,23,160,53,cyan);
 ui.drawLine(150,24,160,34,cyan);ui.drawLine(170,24,160,34,cyan);
 ui.drawFastHLine(151,54,19,cyan);
 ui.fillCircle(160,22,2,white);
 for(int wave=0;wave<3;wave++){
  int r=12+wave*6;
  uint16_t color=(frame/4%3==uint32_t(wave))?cyan:dim;
  ui.drawLine(160-r,23,157-r,30,color);
  ui.drawLine(157-r,30,157-r,39,color);
  ui.drawLine(160+r,23,163+r,30,color);
  ui.drawLine(163+r,30,163+r,39,color);
 }
 // Persistent three-boot cycle: first welcome abducts, then two fly-bys.
 // Everything stays in the free space beside the antenna, with no extra delay.
 if(elapsed>=700UL && elapsed<=5200UL){
  int x=-18+int((elapsed-700UL)*356UL/4500UL);
  int y=15+int(2.0f*sinf((elapsed-700UL)*0.004f));
  if(startupAbductCow){
   if(elapsed<2100UL)x=-18+int((elapsed-700UL)*130UL/1400UL);
   else if(elapsed<3900UL)x=112;
   else x=112+int((elapsed-3900UL)*226UL/1300UL);
   y=15;
   // Narrow tractor beam: never covers titles or the central antenna.
   if(elapsed>=2100UL && elapsed<3750UL){
    uint16_t beam=visualBlend(bg,cyan,25+int(8*sinf(phase)));
    ui.fillTriangle(112,22,101,49,123,49,beam);
    ui.drawLine(112,22,101,49,cyan);
    ui.drawLine(112,22,123,49,cyan);
   }
   if(elapsed<3600UL){
    int lift=elapsed>2400UL?int((elapsed-2400UL)*27UL/1200UL):0;
    int cy=42-lift;
    // Small white cow: dark patches, muzzle, horns, legs and tail.
    ui.fillRoundRect(105,cy,13,7,2,white);
    ui.fillRect(108,cy+1,3,3,dim);
    ui.fillRect(114,cy+3,3,3,dim);
    ui.fillRect(107,cy+7,2,3,white);
    ui.fillRect(115,cy+7,2,3,white);
    ui.fillRect(117,cy-2,5,6,white);
    ui.fillRect(119,cy+2,4,2,0xFBB7);
    ui.drawPixel(120,cy-1,dim);
    ui.drawPixel(117,cy-3,white);ui.drawPixel(121,cy-3,white);
    ui.drawLine(104,cy+2,102,cy-1,white);
   }
  }
  ui.drawFastHLine(x-22,y,7,dim);
  ui.drawFastHLine(x-18,y+2,5,violet);
  ui.fillCircle(x,y-4,5,cyan);
  ui.fillCircle(x-1,y-5,2,white);
  ui.fillRoundRect(x-12,y-2,25,6,3,0xBDF7);
  ui.drawFastHLine(x-9,y-2,19,white);
  ui.drawFastHLine(x-7,y+4,15,violet);
  for(int lamp=0;lamp<3;lamp++)
   ui.fillCircle(x-7+lamp*7,y+1,1,((frame/3+lamp)%3==0)?cyan:violet);
 }
 // Symmetrical animated mini equalizers, explicitly decorative.
 for(int i=0;i<7;i++){
  int h=5+int(10.0f*(1.0f+sinf(phase+i*0.65f)));
  ui.fillRect(46+i*7,54-h,4,h,i%2?cyan:violet);
  ui.fillRect(228+i*7,54-h,4,h,i%2?violet:cyan);
 }
 // Slide-in title with a restrained neon shadow, settled after 900 ms.
 int titleY=63+int((900-min(elapsed,900UL))*12/900);
 centered(titleY+1,"ATS MINI",visualBlend(bg,violet,16),4);
 centered(titleY,"ATS MINI",white,4);
 // Symmetric reveal brackets never cross the title.
 int reveal=int(min(elapsed,1200UL)*22/1200UL);
 ui.drawFastVLine(12,69,reveal,cyan);
 ui.drawFastVLine(307,69,reveal,violet);
 centered(99,"KALIMAN  /  KO6EAI",cyan);
 centered(114,"FM / AM / HF / SSB",white);
 centered(129,"Iniciando radio...",0xBDF7);
 // Presentation timeline, not a claimed hardware initialization percentage.
 ui.drawRoundRect(40,144,240,7,3,dim);
 int fill=int(min(elapsed,6000UL)*234UL/6000UL);
 if(fill>0)ui.fillRect(43,146,fill,3,cyan);
 // Orbiting light along the bottom border.
 int comet=22+int(min(elapsed,6000UL)*275UL/6000UL);
 ui.drawFastHLine(max(22,comet-12),157,min(13,comet-21),violet);
 ui.fillCircle(comet,157,1,white);
 ui.pushSprite(0,0);
}
// Lightweight simulated depth: no buffers, animation or receiver changes.
// Light comes from above-left; inset screens reverse the bevel.
void reliefFrame(int x,int y,int w,int h,uint16_t surface,bool inset=false){
 const uint16_t edge=visualBlend(surface,inset?0x0000:0xFFFF,8);
 ui.drawRoundRect(x,y,w,h,5,edge);
 ui.drawFastHLine(x+8,y,w-16,visualBlend(edge,0xFFFF,5));
}
void reliefFill(int x,int y,int w,int h,uint16_t color){
 if(w<1||h<1)return;
 ui.fillRect(x,y,w,h,color);
 ui.drawFastHLine(x,y,w,visualBlend(color,0xFFFF,10));
 if(h>2)ui.drawFastHLine(x,y+h-1,w,visualBlend(color,0x0000,12));
}
// Precision RF instruments: all geometry stays inside each 148 x 49 card.
// The thermometer is an RF scale, never a temperature measurement.
bool refinedHud(int id){
 return id!=29; // All selectable instruments share a consistent card layout.
}
void drawRefinedHud(int id,int x,int n,int reading,int level,uint16_t bg,uint16_t panel,uint16_t ink,uint16_t white,uint16_t dim){
 uint16_t track=visualBlend(panel,dim,8),soft=visualBlend(panel,ink,5);
 reliefFrame(x,79,148,49,panel);
 if(id!=5){
  ui.drawFastHLine(x+10,98,128,track);
  ui.drawFastVLine(x+4,85,8,ink);
 }
 textCell(x+9,84,76,n?"SNR / dB":"RSSI / dBuV",dim,1,false);
 textCell(x+91,82,47,String(reading),white,2,true);
 int l=x+10,r=x+137,y=113;
 if(id==1){
  // Linear analog instrument, with calibrated absolute endpoints.
  ui.drawFastHLine(l,112,128,track);
  for(int k=0;k<=16;k++)ui.drawFastVLine(l+k*7,103,k%4?4:7,k%4?track:dim);
  int px=l+level*127/100;
  ui.drawFastVLine(px,102,15,ink);
  ui.fillTriangle(px-3,118,px+3,118,px,113,white);
  textCell(l,120,28,"0",dim,1,false);
  textCell(r-28,120,28,n?"50":"80",dim,1,true);
 }else if(id==28){
  // Ordered matrix: forty cells, each representing 2.5% of scale.
  for(int k=0;k<40;k++){
   int px=l+(k%20)*6,py=104+(k/20)*10;
   bool active=level>k*100/40;
   reliefFill(px,py,4,7,active?ink:track);
   if(active)ui.drawPixel(px,py,white);
  }
 }else if(id==30||id==35){
  const int cx=x+40,cy=113;
  const float rad=3.14159265f/180;
  int rx=id==35?27:23,ry=id==35?9:10;
  ui.drawEllipse(cx,cy+1,rx+1,ry+1,visualBlend(panel,0,16));
  ui.drawEllipse(cx,cy-1,rx+1,ry+1,visualBlend(panel,0xFFFF,11));
  ui.drawEllipse(cx,cy,rx,ry,track);
  if(id==35)ui.drawEllipse(cx,cy,rx-5,ry-3,soft);
  for(int k=0;k<=20;k++){
   float a=(180+k*9)*rad;
   uint16_t c=k*5<level?ink:track;
   ui.drawLine(cx+int(cosf(a)*rx),cy+int(sinf(a)*ry),
               cx+int(cosf(a)*(rx+2)),cy+int(sinf(a)*(ry+2)),c);
  }
  float a=(180+level*1.8f)*rad;
  int px=cx+int(cosf(a)*rx),py=cy+int(sinf(a)*ry);
  ui.fillCircle(px,py,2,white);
  ui.drawFastHLine(cx-4,cy,9,dim);
  textCell(x+78,102,60,String(level)+"%",ink,2);
  textCell(x+78,119,60,"ESCALA",dim,1);
 }else if(id==32){
  // Continuous ribbon with fine, quiet scale marks.
  ui.fillRoundRect(l,104,128,10,3,bg);
  int w=level*126/100;
  reliefFrame(l,103,128,12,panel,true);
  if(w)reliefFill(l+1,106,w,6,ink);
  for(int k=0;k<=8;k++)ui.drawFastVLine(l+k*15,118,k%2?3:5,dim);
  int px=l+level*126/100;
  ui.drawFastVLine(px,103,12,white);
 }else if(id==36){
  ui.drawFastHLine(l,115,128,track);
  for(int k=0;k<=20;k++)ui.drawFastVLine(l+k*6,106,k%5?5:9,k%5?track:dim);
  int px=l+level*120/100;
  ui.fillTriangle(px-3,101,px+3,101,px,106,ink);
  textCell(l,120,28,"0",dim,1,false);
  textCell(r-28,120,28,n?"50":"80",dim,1,true);
 }else if(id==31){
  // Glass tube and reservoir, with an absolute RF level scale.
  ui.drawRoundRect(l+9,101,118,12,5,dim);
  ui.fillRoundRect(l+12,104,112,6,3,bg);
  int w=level*110/100;
  if(w)ui.fillRoundRect(l+13,105,w,4,2,ink);
  ui.fillCircle(l+7,107,7,track);ui.fillCircle(l+7,107,5,ink);
  ui.fillCircle(l+6,105,1,white);
  for(int k=0;k<=4;k++)ui.drawFastVLine(l+16+k*26,117,k%2?3:5,dim);
 }else if(id==33){
  // Eight cut gemstones, with facets rather than wire-only diamonds.
  for(int k=0;k<8;k++){
   int cx=l+7+k*16;uint16_t c=level>k*100/8?ink:track;
   ui.fillTriangle(cx-6,111,cx,103,cx+6,111,c);
   ui.fillTriangle(cx-6,111,cx,120,cx+6,111,visualBlend(panel,c,23));
   ui.drawLine(cx-4,110,cx,105,level>k*100/8?white:dim);
   ui.drawLine(cx-6,111,cx+6,111,panel);
  }
 }else if(id==34){
  // RF horizon: fixed grid, filled elevation, no artificial attitude.
  for(int k=0;k<3;k++)ui.drawFastHLine(l,103+k*9,128,track);
  for(int k=0;k<9;k++)ui.drawFastVLine(l+k*16,102,21,track);
  int h=level*19/100,hy=122-h;
  for(int row=hy+1;row<=122;row++)ui.drawFastHLine(l+1,row,126,soft);
  ui.drawFastHLine(l,hy,128,ink);
  ui.fillTriangle(x+70,hy-2,x+78,hy-2,x+74,hy+2,white);
 }else if(id==37){
  // Mirrored level meter, not a claim of measured RF balance.
  int cx=x+74;
  for(int k=0;k<9;k++){
   uint16_t c=level>k*100/9?ink:track;
   reliefFill(cx-8-k*7,105,5,13,c);
   reliefFill(cx+4+k*7,105,5,13,c);
  }
  ui.drawFastVLine(cx,101,21,white);
  ui.drawFastHLine(l,123,128,track);
 }else if(id==26){
  // Two shallow precision dials with ticks and a real level needle.
  int cx=x+74,cy=125;
  for(int k=0;k<=24;k++){
   float a=(205+k*130.0f/24)*3.14159265f/180;
   int rr=k%4?55:59;
   ui.drawLine(cx+int(cosf(a)*rr),cy+int(sinf(a)*rr*.40f),cx+int(cosf(a)*63),cy+int(sinf(a)*25),k*100/24<=level?ink:track);
  }
  float a=(205+level*1.3f)*3.14159265f/180;
  ui.drawFastHLine(x+24,126,100,visualBlend(panel,0xFFFF,8));
  ui.drawLine(cx+1,cy-1,cx+1+int(cosf(a)*54),cy+1+int(sinf(a)*21),visualBlend(panel,0,18));
  ui.drawLine(cx,cy-2,cx+int(cosf(a)*54),cy+int(sinf(a)*21),white);
  ui.fillCircle(cx,cy-2,2,ink);
 }else if(id==27){
  // Faceted prism ribbon, brightness follows the measured level.
  for(int k=0;k<10;k++){
   int px=l+k*13;uint16_t c=level>k*10?ink:track;
   ui.fillTriangle(px,120,px+6,102,px+12,120,c);
   ui.fillTriangle(px+6,102,px+6,120,px+12,120,visualBlend(panel,c,20));
   ui.drawLine(px+2,117,px+6,106,level>k*10?white:dim);
  }
 }else if(id==3){
  // Uniform broadcast-console segments, no misleading spectrum bars.
  for(int k=0;k<24;k++){
   uint16_t c=level>k*100/24?visualBlend(ink,white,k/3):track;
   reliefFill(l+k*5,103,3,14,c);
  }
  for(int k=0;k<=4;k++)ui.drawFastVLine(l+k*30,120,3,dim);
 }else if(id==2){
  // Digital meter: precise reading above a fine graduated rail.
  for(int k=0;k<32;k++)reliefFill(l+k*4,107,2,7,level>k*100/32?ink:track);
  ui.drawFastHLine(l,119,128,dim);
  int px=l+level*127/100;
  ui.fillTriangle(px-2,122,px+2,122,px,118,white);
 }else if(id==5){
  ui.drawFastHLine(l,115,128,track);
  int w=level*127/100;
  if(w)ui.drawFastHLine(l,115,w,ink);
  ui.fillCircle(l+w,115,2,white);
  textCell(l,120,20,"0",dim,1,false);
  textCell(r-22,120,22,n?"50":"80",dim,1,true);
 }else{
  // Studio: recessed rail, major divisions and crisp live cursor.
  ui.fillRoundRect(l,104,128,10,4,bg);
  int w=level*124/100;
  if(w)ui.fillRoundRect(l+2,106,w,6,2,ink);
  for(int k=1;k<8;k++)ui.drawFastVLine(l+k*16,105,8,panel);
  for(int k=0;k<=8;k++)ui.drawFastVLine(l+k*16,118,k%2?3:5,dim);
  ui.drawFastVLine(l+2+level*123/100,103,12,white);
 }
}
