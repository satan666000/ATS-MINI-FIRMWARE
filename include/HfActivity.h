// Read-only POTA reports. Network work stays off the receiver/UI loop.
struct HfSpot {
 char utc[20],call[17],mode[5],reference[16],name[65];
 float khz;
};
struct HfReport {
 bool ok=false;
 int httpCode=0;
 uint8_t count=0;
 HfSpot rows[12]={};
};
static HfReport hfData;
static QueueHandle_t hfQueue=nullptr;
static int hfHttpCode=0;
static bool hfFailed=false,hfConnected=false,hfOld=false;
static uint32_t hfNext=0,hfReceived=0;
static int hfOffset=0;

static void hfWorker(void*){
 HfReport report;
 {
 WiFiClientSecure tls; HTTPClient http;
 configurePublicHttps(http,tls);
 if(http.begin(tls,"https://api.pota.app/spot/activator"))report.httpCode=http.GET();
 if(report.httpCode==200 && http.getSize()<=131072){
  JsonDocument filter;
  filter["activator"]=true;filter["frequency"]=true;filter["mode"]=true;filter["spotTime"]=true;filter["reference"]=true;filter["name"]=true;
  InfoStream stream(http,131072);
  unsigned objects=0, valid=0;
  report.ok=readJsonRows(stream,filter,[&](JsonObjectConst row){
    ++objects;
    const char* mode=row["mode"]|"";
    if(!*mode)mode="--";
    const char* freq=row["frequency"].as<const char*>();
    char* end=nullptr;
    float khz=freq?strtof(freq,&end):row["frequency"].as<float>();
    if((freq&&(end==freq||*end))||(!freq&&!row["frequency"].is<float>())||!isfinite(khz)||khz<=0)return;
    const char* utc=row["spotTime"]|"";const char* call=row["activator"]|"";
    if(strlen(utc)<19||strlen(call)==0||strspn(call,"ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789/")!=strlen(call))return;
    if(strspn(utc,"0123456789")!=4||utc[4]!='-'||utc[7]!='-'||(utc[10]!='T'&&utc[10]!=' ')||utc[13]!=':'||utc[16]!=':')return;
    ++valid;
    if(khz<1800||khz>=30000)return;
    char stamp[20];strlcpy(stamp,utc,sizeof(stamp));if(stamp[10]==' ')stamp[10]='T';
    unsigned pos=0;
    while(pos<report.count && strcmp(report.rows[pos].utc,stamp)>=0)++pos;
    if(pos>=12)return;
    if(report.count<12)++report.count;
    for(unsigned i=report.count-1;i>pos;--i)report.rows[i]=report.rows[i-1];
    auto& spot=report.rows[pos];
    strlcpy(spot.utc,stamp,sizeof(spot.utc));strlcpy(spot.call,call,sizeof(spot.call));
    strlcpy(spot.mode,mode,sizeof(spot.mode));spot.khz=khz;
    strlcpy(spot.reference,row["reference"]|"",sizeof(spot.reference));
    strlcpy(spot.name,row["name"]|"",sizeof(spot.name));
  });
  if(objects&&!valid)report.ok=false;
 }
 http.end();
 }
 xQueueOverwrite(hfQueue,&report);vTaskDelete(nullptr);
}
static void hfTick(){
 static bool wasVisible=false;
 const bool visible=internetInfoMenu&&infoTab==4&&!screenAsleep;
 // Refresh on entry, but preserve the server rate-limit cooldown.
 if(visible&&!wasVisible&&!hfBusy&&hfHttpCode!=429)hfNext=0;
 wasVisible=visible;
 if(!visible&&!hfBusy)return;
 bool connected=WiFi.status()==WL_CONNECTED;
 bool old=hfData.ok && millis()-hfReceived>=600000;
 if(connected&&!hfConnected&&hfHttpCode!=429)hfNext=0;
 if(connected!=hfConnected||old!=hfOld){hfConnected=connected;hfOld=old;if(visible)dirty=true;}
 HfReport incoming;
 if(hfQueue&&xQueueReceive(hfQueue,&incoming,0)==pdTRUE){
  hfBusy=false;hfFailed=!incoming.ok;hfHttpCode=incoming.httpCode;
  if(incoming.ok){hfData=incoming;hfReceived=millis();hfOld=false;hfOffset=constrain(hfOffset,0,max(0,int(hfData.count)-5));}
  hfNext=millis()+(incoming.httpCode==429?60000UL:20000UL);
  if(visible)dirty=true;
 }
 if(!visible||!connected||hfBusy||infoRunning||timeQueryRunning||(hfNext&&int32_t(millis()-hfNext)<0))return;
 if(!hfQueue)hfQueue=xQueueCreate(1,sizeof(HfReport));
 hfBusy=hfQueue&&xTaskCreate(hfWorker,"hf-pota",10240,nullptr,1,nullptr)==pdPASS;
 hfFailed=!hfBusy;hfNext=millis()+20000UL;dirty=true;
}
static void drawHfActivity(uint16_t bg,uint16_t accent,uint16_t white,uint16_t dim){
 ConsoleUI::header(bg,accent);
 const uint16_t card=visualBlend(bg,accent,5);
 label(10,5,"ACTIVIDAD HF",accent,2);
 label(231,9,"POTA / WEB",dim);
 const char* status=!hfConnected?"Sin Internet":hfBusy?"Consultando":hfFailed?"Error de consulta":hfOld?"Lista antigua":"Actualiza cada 20 s";
 label(10,27,status,dim);
 if(hfConnected&&!hfBusy&&hfFailed)label(115,27,hfHttpCode==200?String("Formato/limite"):String("HTTP/red ")+hfHttpCode,dim);
 if(hfData.count)label(239,27,String(hfOffset+1)+"-"+String(min(hfOffset+5,int(hfData.count)))+" / "+String(hfData.count),dim);
 label(14,44,"FECHA UTC",dim);label(90,44,"INDICATIVO",dim);label(203,44,"kHz",dim);label(275,44,"MODO",dim);
 if(!hfData.count)label(14,69,hfData.ok?"Sin reportes HF":"Todavia no hay datos",white);
 for(int i=0;i<5&&hfOffset+i<hfData.count;++i){
  const auto& spot=hfData.rows[hfOffset+i];int y=55+17*i;
  if(i%2==0)ui.fillRoundRect(8,y,304,16,3,card);
  label(14,y+4,String(spot.utc+5).substring(0,5)+" "+String(spot.utc+11).substring(0,5),dim);
  textCell(90,y+4,108,spot.call,white,1,false);
  label(203,y+4,String(spot.khz,2),accent);label(275,y+4,spot.mode,white);
 }
 label(10,142,"Global / Web, no recepcion del ATS",dim);
 drawClipTip(186,155,!hfConnected?"HF web sin conexión":hfBusy?"Buscando reportes":hfFailed?"Consulta fallida":hfOld?"Reportes antiguos":hfData.count?"Son reportes web":"Sin reportes",accent,!hfConnected||hfFailed);
 label(10,156,"Girar: lista  /  Pulsar: volver",dim);
 ui.pushSprite(0,0);
}
