#pragma once

// Shared 320x170 presentation. No receiver or storage state is modified here.
namespace ConsoleUI {
static void header(uint16_t bg,uint16_t accent){
 ui.fillScreen(bg);
 // Two-tone banner: a soft accent wash fading out to the right.
 for(int x=0;x<320;x+=8)
  ui.fillRect(x,0,8,20,visualBlend(bg,accent,max(2,10-x/36)));
 ui.fillRect(0,0,4,20,accent);
 ui.drawFastHLine(0,20,320,accent);
}
static void row(int y,bool focus,uint16_t panel,uint16_t bg,uint16_t accent){
 const uint16_t surface=focus?visualBlend(panel,accent,14):visualBlend(bg,panel,20);
 ui.fillRoundRect(8,y,300,30,6,surface);
 ui.fillRoundRect(13,y+3,25,24,5,visualBlend(surface,accent,focus?5:9));
 if(focus){
  ui.drawRoundRect(8,y,300,30,6,accent);
  ui.fillRoundRect(8,y+6,4,18,2,accent);
  ui.fillTriangle(296,y+11,296,y+19,301,y+15,accent);
 }
}
static void meter(int x,const String& title,const String& value,int percent,uint16_t panel,uint16_t ink,uint16_t text,uint16_t dim){
 ui.fillRect(x,79,148,21,panel);
 textCell(x+6,82,54,title,dim,1,false);
 textCell(x+61,82,81,value,text,1,true);
 for(int i=0;i<20;++i)
  ui.fillRect(x+5+i*7,93,6,4,i*5<percent?ink:visualBlend(panel,dim,7));
}
static void footer(uint16_t panel,uint16_t accent){
 ui.fillRect(0,157,320,13,panel);
 ui.drawFastHLine(0,157,320,visualBlend(panel,accent,14));
}
}
