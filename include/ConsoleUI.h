#pragma once

// Shared 320x170 presentation. No receiver or storage state is modified here.
namespace ConsoleUI {
static void header(uint16_t bg,uint16_t accent){
 ui.fillScreen(bg);
 ui.fillRect(0,0,320,20,visualBlend(bg,accent,5));
 ui.fillRect(0,0,4,20,accent);
 ui.drawFastHLine(0,20,320,visualBlend(bg,accent,12));
}
static void row(int y,bool focus,uint16_t panel,uint16_t bg,uint16_t accent){
 const uint16_t surface=focus?visualBlend(panel,accent,14):visualBlend(bg,panel,20);
 ui.fillRect(8,y,300,32,surface);
 ui.fillRect(14,y+3,25,26,visualBlend(surface,accent,focus?5:9));
 ui.drawFastHLine(42,y+31,266,visualBlend(surface,accent,focus?24:7));
 if(focus){
  ui.fillRect(8,y,4,32,accent);
  ui.fillTriangle(296,y+12,296,y+20,301,y+16,accent);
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
