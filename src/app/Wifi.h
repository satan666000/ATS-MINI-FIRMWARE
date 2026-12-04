#pragma once
int wrap(int v,int count);
// Station-only WiFi; save credentials only after successful connection.
bool wifiMenu=false;
enum WifiPage { WIFI_HOME, WIFI_SCAN, WIFI_NETWORKS, WIFI_KEYBOARD, WIFI_CONNECTING };
WifiPage wifiPage=WIFI_HOME;
int wifiChoice=0,wifiCount=0,wifiKey=0,wifiKeyPage=0;
String wifiSsid,wifiPassword,wifiStatus="Apagado";
uint32_t wifiStarted=0,wifiRetryAt=0;
String wifiPendingSsid,wifiPendingKey;
bool wifiAutoEnabled=false;
static void stopCw();
static void enableWifiStation(){
 // Stop sampling and wait for any ADC2 conversion already in flight.
 stopCw();
 WiFi.persistent(false);
 WiFi.mode(WIFI_STA);
}
// Slot 0 keeps the legacy keys so upgrades retain the existing network.
constexpr int wifiSlots=5;
int wifiNextSlot=0;
static String wifiPrefKey(bool password,int slot){
 String key=password?"wifikey":"wifissid";
 if(slot)key+=String(slot);
 return key;
}
static String wifiRead(bool password,int slot){
 return prefs.getString(wifiPrefKey(password,slot).c_str(),"");
}
static bool wifiSaveNetwork(){
 if(!settingsAvailable)return false;
 int slot=-1,empty=-1;
 for(int i=0;i<wifiSlots;i++){
  String name=wifiRead(false,i);
  if(name==wifiPendingSsid){slot=i;break;}
  if(!name.length()&&empty<0)empty=i;
 }
 if(slot<0)slot=empty>=0?empty:(prefs.getUChar("wifiLast",0)+1)%wifiSlots;
 auto key=wifiPrefKey(true,slot),name=wifiPrefKey(false,slot);
 if(prefs.putString(key.c_str(),wifiPendingKey)!=wifiPendingKey.length() ||
    !prefs.isKey(key.c_str()) || wifiRead(true,slot)!=wifiPendingKey)return false;
 if(prefs.putString(name.c_str(),wifiPendingSsid)!=wifiPendingSsid.length())return false;
 prefs.putUChar("wifiLast",slot);
 wifiNextSlot=slot;
 return prefs.putBool("wifion",true)==1;
}
void wifiBeginSaved(){
 if(!settingsAvailable||!wifiAutoEnabled)return;
 wifiRetryAt=millis();
 for(int i=0;i<wifiSlots;i++){
  int slot=wifiNextSlot;
  wifiNextSlot=(slot+1)%wifiSlots;
  String ssid=wifiRead(false,slot);
  if(!ssid.length()||!prefs.isKey(wifiPrefKey(true,slot).c_str()))continue;
  String key=wifiRead(true,slot);
  enableWifiStation();WiFi.setAutoReconnect(false);
  WiFi.disconnect();
  WiFi.begin(ssid.c_str(),key.c_str());
  wifiStatus="Reconectando red guardada";dirty=true;
  Serial.println("WiFi: intento con red guardada (sin mostrar clave)");
  return;
 }
 wifiStatus="Selecciona y guarda una red";dirty=true;
}
#include "KeyEntry.h"
const char* wifiKeys[]={"abcdefghijklmnopqrstuvwxyz", "ABCDEFGHIJKLMNOPQRSTUVWXYZ", "0123456789 !@#$%^&*()-_=+", "[]{};:,.?/~\\|<>\"'`"};
const char* wifiKeyGroups[]={"minusculas", "MAYUSCULAS", "Numeros y signos", "Mas signos"};
void wifiScan(){
 enableWifiStation();WiFi.setAutoReconnect(false);
 WiFi.scanDelete();wifiCount=0;wifiChoice=0;
 int result=WiFi.scanNetworks(true);
 wifiPage=WIFI_SCAN;wifiStarted=millis();wifiStatus="Buscando redes...";
 if(result==WIFI_SCAN_FAILED){wifiPage=WIFI_HOME;wifiStatus="No se pudo buscar";}
 dirty=true;
}
void wifiTick(){
 if(wifiPage==WIFI_SCAN){
  int n=WiFi.scanComplete();
  if(n>=0){wifiCount=n;wifiChoice=0;wifiPage=WIFI_NETWORKS;wifiStatus=n?"Selecciona una red":"No hay redes visibles";dirty=true;}
  else if(n==WIFI_SCAN_FAILED||millis()-wifiStarted>20000){WiFi.scanDelete();wifiPage=WIFI_HOME;wifiStatus="Busqueda fallida";dirty=true;}
 }
 if(wifiPage==WIFI_CONNECTING){
  if(WiFi.status()==WL_CONNECTED && WiFi.SSID()==wifiPendingSsid){
   bool saved=wifiSaveNetwork();
   wifiAutoEnabled=wifiAutoEnabled||saved;wifiPendingKey="";wifiPassword="";
   wifiPage=WIFI_HOME;wifiChoice=0;
   wifiStatus=saved?"Conectado / red guardada":"Conectado / ERROR al guardar";
   Serial.println(saved?"WiFi: credenciales guardadas; autoconexion activa":"WiFi: ERROR al guardar credenciales");dirty=true;
  }
  else if(millis()-wifiStarted>20000){WiFi.disconnect();wifiPendingKey="";wifiPassword="";wifiRetryAt=millis();wifiPage=WIFI_HOME;wifiStatus="Fallo: clave o senal / reintenta";dirty=true;}
 }
 static int previous=-1;
 int status=WiFi.status();if(status!=previous){previous=status;Serial.printf("WiFi: estado %d\n",status);if(status==WL_CONNECTED){configTime(0,0,"pool.ntp.org","time.nist.gov");nextTimeQuery=0;wifiStatus="Conectado: "+WiFi.localIP().toString();}dirty=true;}
 if(status!=WL_CONNECTED && wifiPage==WIFI_HOME && wifiAutoEnabled && millis()-wifiRetryAt>30000){wifiBeginSaved();}
}
void wifiConnect(){
 enableWifiStation();WiFi.setAutoReconnect(false);
 wifiPendingSsid=wifiSsid;wifiPendingKey=wifiPassword;
 WiFi.disconnect();
 WiFi.begin(wifiPendingSsid.c_str(),wifiPendingKey.c_str());wifiPage=WIFI_CONNECTING;
 wifiStarted=millis();wifiStatus="Conectando...";dirty=true;
}
void wifiTurn(int d){
 int count=wifiPage==WIFI_HOME?3:wifiPage==WIFI_NETWORKS?wifiCount+1:wifiPage==WIFI_KEYBOARD?strlen(wifiKeys[wifiKeyPage])+4:1;
 if(wifiPage==WIFI_KEYBOARD)wifiKey=wrap(wifiKey+d,count);else wifiChoice=wrap(wifiChoice+d,count);
 dirty=true;
}
bool wifiIsOn(){return wifiAutoEnabled||WiFi.getMode()!=WIFI_OFF;}
// -1 marks a row with no on/off setting. Report settings, not signal lock.
int menuToggleState(int id){
 switch(id){
 case 5:return agc;
 case 9:return muted;
 case 16:return ampEnabled;
 case 17:return afcEnabled;
 case 21:return squelchMode!=0;
 case 26:return audioTimerAt!=0;
 case 29:return band==0?-1:int(softMuteDb!=0);
 case 40:return autoClock;
 case 41:return wifiIsOn();
 case 46:return rdsEnabled;
 case 47:return screenSleep!=0;
 default:return -1;
 }
}
void wifiToggle(){
 // Keep the saved network and password when switching off.
 wifiAutoEnabled=!wifiIsOn();
 if(settingsAvailable)prefs.putBool("wifion",wifiAutoEnabled);
 if(wifiAutoEnabled){
  enableWifiStation();
  wifiStatus="Busca una red para conectar";
  wifiBeginSaved();
 }else{
  WiFi.scanDelete();WiFi.setAutoReconnect(false);
  WiFi.disconnect(true,false);WiFi.mode(WIFI_OFF);
  wifiPassword="";wifiPendingKey="";wifiStatus="Apagado";
 }
}
void wifiClick(){
 if(wifiPage==WIFI_HOME){
  if(wifiChoice==0)wifiToggle();
  else if(wifiChoice==1)wifiScan();
  else wifiMenu=false;
 }else if(wifiPage==WIFI_NETWORKS){
  if(wifiChoice==wifiCount){wifiPage=WIFI_HOME;wifiChoice=0;}
  else{
   wifiSsid=WiFi.SSID(wifiChoice);
   if(!wifiSsid.length()){wifiStatus="Red oculta no compatible";wifiPage=WIFI_HOME;wifiChoice=0;}
   else if(WiFi.encryptionType(wifiChoice)==WIFI_AUTH_OPEN){wifiPassword="";wifiConnect();}
   else{wifiPassword="";wifiKey=keyActionCount;wifiKeyPage=0;wifiPage=WIFI_KEYBOARD;}
  }
 }else if(wifiPage==WIFI_KEYBOARD){
  if(wifiKey>=keyActionCount){if(wifiPassword.length()<63)wifiPassword+=wifiKeys[wifiKeyPage][wifiKey-keyActionCount];}
  else if(wifiKey==0)wifiKeyPage=(wifiKeyPage+1)%4;
  else if(wifiKey==1){if(wifiPassword.length())wifiPassword.remove(wifiPassword.length()-1);}
  else if(wifiKey==2){wifiPassword="";wifiPage=WIFI_NETWORKS;}
  else wifiConnect();
 }else if(wifiPage==WIFI_CONNECTING){WiFi.disconnect();wifiPendingKey="";wifiPassword="";wifiRetryAt=millis();wifiPage=WIFI_HOME;wifiChoice=0;wifiStatus="Cancelado";}
 // A running asynchronous scan is not cancelled by a short click.
 dirty=true;
}
void drawWifi(uint16_t bg,uint16_t panel,uint16_t accent,uint16_t white,uint16_t dim){
 ui.fillScreen(bg);
 ui.fillRect(0,0,320,21,panel);
 ui.drawFastHLine(8,21,304,dim);
 menuIcon(10,2,WIFI_ICON,accent);
 textCell(32,6,180,"WIFI / RED INALAMBRICA",accent,1,false);
 textCell(220,6,92,WiFi.status()==WL_CONNECTED?"CONECTADO":"SIN RED",WiFi.status()==WL_CONNECTED?accent:dim,1,true);
 if(wifiPage==WIFI_KEYBOARD){
  drawKeyEntry(wifiKeys[wifiKeyPage],wifiKeyGroups[wifiKeyPage],wifiKey,
               wifiPassword.length(),"Conectar","",bg,accent,white,dim);
 }else if(wifiPage==WIFI_NETWORKS){
  int total=wifiCount+1;
  int top=wifiChoice/4*4;
  for(int i=top;i<min(top+4,total);i++){
   int y=26+(i-top)*31;
   bool sel=i==wifiChoice;
   ui.fillRoundRect(8,y,300,28,5,sel?visualBlend(panel,accent,4):panel);
   reliefFrame(8,y,300,28,panel);
   if(sel){
    ui.drawRoundRect(8,y,300,28,5,accent);
    ui.fillRoundRect(8,y,4,28,2,accent);
   }
   if(i==wifiCount){
    menuIcon(18,y+6,BACK,sel?accent:dim);
    textCell(40,y+10,250,"< Volver",sel?accent:white,1,false);
   }else{
    menuIcon(18,y+6,WIFI_ICON,sel?accent:dim);
    textCell(40,y+4,195,WiFi.SSID(i),sel?accent:white,1,false);
    textCell(240,y+4,60,String(WiFi.RSSI(i))+" dBm",accent,1,true);
    textCell(40,y+16,250,WiFi.encryptionType(i)==WIFI_AUTH_OPEN?"Red abierta":"Protegida con clave",dim,1,false);
   }
  }
  const int thumb=max(8,120*min(4,total)/max(1,total));
  ui.fillRoundRect(313,26,3,120,1,panel);
  ui.fillRoundRect(313,26+(top/4)*(120-thumb)/max(1,(total-1)/4),3,thumb,1,accent);
 }else if(wifiPage==WIFI_HOME){
  const bool wifiOn=wifiIsOn();
  const char* rows[]={wifiOn?"Apagar WiFi":"Encender WiFi","Buscar redes","Volver"};
  for(int i=0;i<3;i++){
   int y=26+i*28;
   bool sel=i==wifiChoice;
   ui.fillRoundRect(8,y,304,25,5,sel?visualBlend(panel,accent,4):panel);
   reliefFrame(8,y,304,25,panel);
   if(sel){
    ui.drawRoundRect(8,y,304,25,5,accent);
    ui.fillRoundRect(8,y,4,25,2,accent);
   }
   menuIcon(18,y+5,i==2?BACK:i==1?SEARCH:WIFI_ICON,sel?accent:dim);
   textCell(40,y+8,160,rows[i],sel?accent:white,1,false);
  }
  textCell(200,34,66,wifiOn?"Activo":"Apagado",wifiOn?accent:dim,1,true);
  drawToggle(272,31,wifiOn,accent,dim);
  ui.fillRoundRect(8,113,304,38,5,panel);
  reliefFrame(8,113,304,38,panel,true);
  textCell(16,119,288,WiFi.status()==WL_CONNECTED?"Red: "+WiFi.SSID():"Red: sin conexion activa",white,1,false);
  textCell(16,133,288,wifiStatus,dim,1,false);
 }else{
  ui.fillRoundRect(14,44,292,76,6,panel);
  reliefFrame(14,44,292,76,panel);
  centered(64,wifiStatus,white,1);
  centered(88,wifiPage==WIFI_CONNECTING?"Pulsar: cancelar":"Espera unos segundos...",dim,1);
 }
 ConsoleUI::footer(panel,accent);
 centered(160,"Girar: elegir / Pulsar: aceptar",dim);
 ui.pushSprite(0,0);
}
#include "InternetInfo.h"
#include "SatFinder.h"
#include "HfActivity.h"
// All HUDs share bounded header, tuning, instruments and status areas.
// GPIO11 is ADC2 on ESP32-S3. Never sample while Wi-Fi owns ADC2.
