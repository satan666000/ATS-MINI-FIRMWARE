#pragma once

// Actions precede the character grid so they are one turn away
// from either end of the character list.
static constexpr int keyActionCount=4;
static void drawKeyEntry(const char* keys,const char* group,int selected,
                         unsigned length,const char* confirm,const char* status,
                         uint16_t bg,uint16_t accent,uint16_t white,uint16_t dim){
 const uint16_t tile=visualBlend(bg,white,2);
 const uint16_t focus=visualBlend(bg,accent,5);
 textCell(8,27,304,String(length)+" caracteres  |  "+group,white);
 auto cell=[&](int x,int y,int w,int h,int index,const String& caption,int size){
  const bool active=index==selected;
  ui.fillRoundRect(x,y,w,h,4,active?focus:tile);
  if(active)ui.drawRoundRect(x,y,w,h,4,accent);
  textCell(x+2,y+(h-8*size)/2,w-4,caption,active?accent:white,size);
 };
 for(int i=0;keys[i];++i)
  cell(8+(i%10)*30,44+(i/10)*22,28,20,i+keyActionCount,
       keys[i]==' '?String("ESP"):String(keys[i]),keys[i]==' '?1:2);
 const char* actions[]={"Cambiar", "Borrar", "Cancelar", confirm};
 for(int i=0;i<keyActionCount;++i)cell(8+i*77,113,74,21,i,actions[i],1);
 textCell(8,143,304,*status?status:"Gira: elegir / Pulsa: aceptar",*status?accent:dim);
}
