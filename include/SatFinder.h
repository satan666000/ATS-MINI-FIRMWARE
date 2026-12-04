#pragma once
#include <esp_http_client.h>
#include <esp_crt_bundle.h>
#include <Sgp4.h>

struct SatRequest { double lat,lon,alt; unsigned id; bool automatic; };
struct SatPass { uint32_t start=0, peak=0, end=0; float a=0,b=0,c=0,e=0; };
struct SatResult { SatPass pass; int status=0, passStatus=0, httpsError=0; unsigned id=0; bool automatic=false, observer=false; double lat=0,lon=0; char name[48]={}; float az=0,el=0; };
static SatRequest satConfig{},satJob{};
static SatResult satResult;
static QueueHandle_t satQueue=nullptr;
static bool satAuto=true;
static bool satBusy=false,satPending=false,satQueried=false;
static uint32_t satLast=0;
static uint32_t satDisplaySecond=0;
static unsigned satTarget=0;
static bool satOverhead=false;
static bool satPassActive(time_t now){
 const auto& p=satResult.pass;
 return satResult.status==200 && now>=1700000000 && p.start && now>=p.start && now<p.end;
}
static String satDuration(uint32_t seconds){
 char text[24];
 snprintf(text,sizeof(text),"%02lu:%02lu:%02lu",(unsigned long)(seconds/3600),
          (unsigned long)(seconds/60%60),(unsigned long)(seconds%60));
 return String(text);
}
struct SatBody { char data[8192]; size_t used=0; bool overflow=false; };
static esp_err_t satHttpEvent(esp_http_client_event_t* event){
 if(event->event_id!=HTTP_EVENT_ON_DATA||esp_http_client_get_status_code(event->client)!=200)return ESP_OK;
 auto& b=*static_cast<SatBody*>(event->user_data);
 if(event->data_len<0||size_t(event->data_len)>sizeof(b.data)-1-b.used){b.overflow=true;return ESP_FAIL;}
 memcpy(b.data+b.used,event->data,event->data_len);b.used+=event->data_len;b.data[b.used]=0;
 return ESP_OK;
}
static int satGet(const char* url, SatBody& body, int* httpsError=nullptr){
 body.used=0;body.data[0]=0;body.overflow=false;
 esp_http_client_config_t config={};
 config.url=url;config.timeout_ms=6000;config.max_redirection_count=3;
 config.crt_bundle_attach=esp_crt_bundle_attach;config.event_handler=satHttpEvent;config.user_data=&body;
 auto client=esp_http_client_init(&config);
 if(!client){if(httpsError)*httpsError=ESP_ERR_NO_MEM;return -1;} 
 const esp_err_t err=esp_http_client_perform(client);
 if(httpsError)*httpsError=err;
 const int status=esp_http_client_get_status_code(client);
 const int code=body.overflow?-5:err==ESP_OK?status:-1;
 if(code!=200)Serial.printf("SatFinder HTTPS: %s, HTTP %d, bytes %u%s\n",
  esp_err_to_name(err),status,unsigned(body.used),body.overflow?", limite excedido":"");
 esp_http_client_cleanup(client);
 return code;
}
// Cache the last orbital record for six hours to avoid repeated downloads.
static struct { unsigned id; uint32_t at; char name[48],l1[130],l2[130]; } satOrbit;
static uint32_t satUnix(double jd){return lround((jd-2440587.5)*86400.0);}
static void satWorker(void*){
 SatResult result;
 result.automatic=satJob.automatic;
 auto body=new(std::nothrow) SatBody;
 do{
  if(!body){result.status=-3;break;}
  const time_t now=time(nullptr);
  if(now<1700000000){result.status=-10;break;}
  if(satJob.automatic){
   result.status=-4;
   if(satGet("https://ipapi.co/json/",*body)!=200)break;
   JsonDocument doc;
   if(deserializeJson(doc,body->data,body->used)||!doc["latitude"].is<double>()||!doc["longitude"].is<double>())break;
   satJob.lat=doc["latitude"];satJob.lon=doc["longitude"];satJob.alt=0;
   if(!(fabs(satJob.lat)<=90&&fabs(satJob.lon)<=180))break;
  }
  result.observer=true;result.lat=satJob.lat;result.lon=satJob.lon;
  result.id=satJob.id;
  if(satOrbit.id!=result.id||millis()-satOrbit.at>=21600000u){
   char url[128];
   snprintf(url,sizeof(url),"https://celestrak.org/NORAD/elements/gp.php?CATNR=%u&FORMAT=TLE",result.id);
   result.status=satGet(url,*body,&result.httpsError);
   if(result.status!=200)break;
   result.status=-2;
   char* save=nullptr;
   const char* name=strtok_r(body->data,"\r\n",&save);
   const char* l1=strtok_r(nullptr,"\r\n",&save);
   const char* l2=strtok_r(nullptr,"\r\n",&save);
   auto valid=[](const char* line,char number){
    if(!line||strlen(line)<69||line[0]!=number||line[1]!=' ')return false;
    int sum=0;
    for(int i=0;i<68;i++)sum+=line[i]=='-'?1:isdigit((unsigned char)line[i])?line[i]-'0':0;
    return line[68]=='0'+sum%10;
   };
   if(!name||!valid(l1,'1')||!valid(l2,'2')||strncmp(l1+2,l2+2,5))break;
   snprintf(satOrbit.name,sizeof(satOrbit.name),"%s",name);
   snprintf(satOrbit.l1,sizeof(satOrbit.l1),"%.69s",l1);
   snprintf(satOrbit.l2,sizeof(satOrbit.l2),"%.69s",l2);
   satOrbit.id=result.id;satOrbit.at=millis();
  }
  Sgp4 orbit{};
  orbit.line1[0]=0;
  char l1[130],l2[130];strcpy(l1,satOrbit.l1);strcpy(l2,satOrbit.l2);
  result.status=-2;
  if(!orbit.init(satOrbit.name,l1,l2))break;
  orbit.site(satJob.lat,satJob.lon,satJob.alt);
  orbit.findsat((unsigned long)now);
  if(orbit.satrec.error||!isfinite(orbit.satAz)||!isfinite(orbit.satEl))break;
  result.az=orbit.satAz;result.el=orbit.satEl;
  snprintf(result.name,sizeof(result.name),"%s",satOrbit.name);
  result.status=result.passStatus=200;
  // Start before now so a pass already underway can still be shown.
  orbit.initpredpoint((unsigned long)(now-3600),0.0);
  for(int i=0;i<8;i++){
   passinfo p{};
   if(!orbit.nextpass(&p,32,false))break;
   if(!isfinite(p.jdstart)||!isfinite(p.jdmax)||!isfinite(p.jdstop)||p.jdstop<=p.jdmax||p.jdmax<=p.jdstart)break;
   if(satUnix(p.jdstop)<=now)continue;
   if(satUnix(p.jdstart)>now+172800)break;
   SatPass pass{satUnix(p.jdstart),satUnix(p.jdmax),satUnix(p.jdstop),float(p.azstart),float(p.azmax),float(p.azstop),float(p.maxelevation)};
   if(pass.start<pass.peak&&pass.peak<pass.end&&pass.e>0&&pass.e<=90)result.pass=pass;
   break;
  }
 }while(false);
 delete body;
 xQueueOverwrite(satQueue,&result);vTaskDelete(nullptr);
}
// Same amateur group as the web panel. Parse one record at a time to bound RAM.
struct SatCatalogEntry {unsigned id; char name[48];};
struct SatCatalog {
 bool local=false;
 SatCatalogEntry rows[256];
 size_t count=0, used=0;
 bool quoted=false, escaped=false, ended=false, started=false;
 char record[1024];
};
static constexpr SatCatalogEntry backup[]={{25544,"ISS"},{44909,"RS-44"},{7530,"AO-7"},{27607,"SO-50"},{22825,"AO-27"},{39444,"AO-73"},{50466,"XW-3"},{59112,"SONATE-2"},{60209,"MESAT1"},{61781,"AO-123"}};
static SatCatalog* satCatalog=nullptr;
static QueueHandle_t satCatalogQueue=nullptr;
static bool satCatalogBusy=false,satCatalogOpen=false,satCatalogFailed=false;
static int satCatalogIndex=0;
static esp_err_t satCatalogEvent(esp_http_client_event_t* event){
 if(event->event_id!=HTTP_EVENT_ON_DATA||esp_http_client_get_status_code(event->client)!=200)return ESP_OK;
 auto& c=*static_cast<SatCatalog*>(event->user_data);
 for(int i=0;i<event->data_len;i++){
  char ch=static_cast<const char*>(event->data)[i];
  if(!c.used){
   if(isspace(static_cast<unsigned char>(ch)))continue;
   if(!c.started){if(ch!='[')return ESP_FAIL;c.started=true;continue;}
   if(c.ended)return ESP_FAIL;
   if(ch==']'){c.ended=true;continue;}
   if(ch==',')continue;
   if(ch!='{')return ESP_FAIL;
  }
  if(c.used>=sizeof(c.record)-1)return ESP_FAIL;
  c.record[c.used++]=ch;
  if(c.escaped){c.escaped=false;continue;}
  if(c.quoted&&ch=='\\'){c.escaped=true;continue;}
  if(ch=='"'){c.quoted=!c.quoted;continue;}
  if(ch!='}'||c.quoted)continue;
  JsonDocument doc;
  if(deserializeJson(doc,c.record,c.used,DeserializationOption::NestingLimit(2)))return ESP_FAIL;
  c.used=0;
  const unsigned id=doc["NORAD_CAT_ID"]|0u;
  const char* name=doc["OBJECT_NAME"]|"";
  if(!id||!*name||c.count>=256)continue;
  bool duplicate=false;
  for(size_t j=0;j<c.count;j++)if(c.rows[j].id==id){duplicate=true;break;}
  if(!duplicate){auto& row=c.rows[c.count++];row.id=id;snprintf(row.name,sizeof(row.name),"%s",name);}
 }
 return ESP_OK;
}
static void satCatalogWorker(void*){
 auto* c=new(std::nothrow) SatCatalog;
 if(c){
  esp_http_client_config_t cfg={};
  cfg.url="https://celestrak.org/NORAD/elements/gp.php?GROUP=amateur&FORMAT=JSON";
  cfg.timeout_ms=12000;cfg.max_redirection_count=3;cfg.crt_bundle_attach=esp_crt_bundle_attach;
  cfg.event_handler=satCatalogEvent;cfg.user_data=c;
  auto client=esp_http_client_init(&cfg);
  bool ok=false;
  if(client){ok=esp_http_client_perform(client)==ESP_OK&&esp_http_client_get_status_code(client)==200&&c->ended&&c->count;esp_http_client_cleanup(client);}
  if(!ok){
   delete c;c=nullptr;
  }
 }
 xQueueOverwrite(satCatalogQueue,&c);vTaskDelete(nullptr);
}
static void satLoadCatalog(){
 if(satCatalogBusy||infoRunning||hfBusy||timeQueryRunning||WiFi.status()!=WL_CONNECTED)return;
 if(!satCatalogQueue)satCatalogQueue=xQueueCreate(1,sizeof(SatCatalog*));
 satCatalogBusy=satCatalogQueue&&xTaskCreate(satCatalogWorker,"satcatalog",8192,nullptr,1,nullptr)==pdPASS;
 satCatalogFailed=!satCatalogBusy;
 if(satCatalogBusy)infoRunning=true;
}
static void satTick(){
 SatCatalog* loaded=nullptr;
 if(satCatalogBusy&&xQueueReceive(satCatalogQueue,&loaded,0)==pdTRUE){
  satCatalogBusy=false;infoRunning=false;satCatalogFailed=!loaded;
  if(loaded){delete satCatalog;satCatalog=loaded;satCatalogIndex=0;}
  dirty=true;
 }
 if(!internetInfoMenu||infoTab!=5)satCatalogOpen=false;
 if(satBusy&&xQueueReceive(satQueue,&satResult,0)==pdTRUE){satBusy=false;infoRunning=false;dirty=true;}
 const time_t now=time(nullptr);
 const bool active=satPassActive(now);
 if(active!=satOverhead){satOverhead=active;dirty=true;}
 if(!internetInfoMenu||infoTab!=5){satPending=false;return;}
 uint32_t second=now;
 if(satResult.pass.start && second!=satDisplaySecond && second<=satResult.pass.end+1){satDisplaySecond=second;dirty=true;}
 if(!satPending||satBusy||infoRunning||hfBusy||timeQueryRunning)return;
 if(satQueried&&millis()-satLast<5000)return;
 satPending=false;
 if((!satAuto&&!satConfig.id&&!satTarget)||WiFi.status()!=WL_CONNECTED)return;
 if(!satQueue)satQueue=xQueueCreate(1,sizeof(SatResult));
 satJob=satConfig;satJob.automatic=satAuto;
 
 satJob.id=satTarget?satTarget:satConfig.id?satConfig.id:25544;
 satBusy=satQueue&&xTaskCreate(satWorker,"satOrbit",14336,nullptr,1,nullptr)==pdPASS;
 if(satBusy){infoRunning=true;satQueried=true;satLast=millis();}
 else satResult.status=-3;
 dirty=true;
}
enum SatChoice { SAT_ISS, SAT_RS44, SAT_CATALOG, SAT_MANUAL, SAT_ISS_IP };
static int satChoice=SAT_ISS;
static int satChoiceCount(){return satConfig.id?5:3;}
static void satRotate(int d){
 if(satCatalogOpen)satCatalogIndex=wrap(satCatalogIndex+d,satCatalog?int(satCatalog->count):int(sizeof(backup)/sizeof(*backup)));
 else satChoice=wrap(satChoice+d,satChoiceCount());
}
static void satClick(){
 if(satBusy||satPending)return;
 if(satChoice>=satChoiceCount())satChoice=SAT_ISS;
 unsigned target=0;
 bool automatic=!satConfig.id;
 if(satCatalogOpen){
  target=(satCatalog?satCatalog->rows:backup)[satCatalogIndex].id;
  satCatalogOpen=false;
 }else if(satChoice==SAT_CATALOG){satCatalogOpen=true;if(!satCatalog)satLoadCatalog();return;}
 else if(satChoice==SAT_ISS_IP){target=25544;automatic=true;}
 else if(satChoice==SAT_RS44)target=44909;
 else if(satChoice==SAT_ISS)target=25544;
 if(target!=satTarget||automatic!=satAuto){satResult={};satOverhead=false;}
 satTarget=target;satAuto=automatic;satPending=true;
}
struct SatChannels {const char *up,*down,*extra;};
static const SatChannels& satChannels(unsigned id){
 static const SatChannels iss={"TX 145.990 FM / PL 67 Hz","RX 437.800 FM","Voz RX 145.800 FM"};
 static const SatChannels rs44={"TX 145.935-145.995 LSB","RX 435.610-435.670 USB","Baliza 435.605 CW"};
 static const SatChannels unknown{};
 return id==25544?iss:id==44909?rs44:unknown;
}
static uint8_t satClipPose(uint32_t now){
 if(satBusy||satPending)return 3+(now/360)%3; // Follow the progress dots.
 const uint32_t phase=now%4600;
 if(phase>=4450)return 2;
 if(satOverhead&&phase<600)return 1;
 if(phase>=1600&&phase<2000)return 6; // Curious tilt.
 return 0;
}
static const char* satClipTip(time_t now){
 if(WiFi.status()!=WL_CONNECTED)return "Abre el menu WiFi y conecta una red";
 if(satBusy||satPending)return "No hace falta pulsar otra vez";
 switch(satResult.status){
  case -10:return "Con WiFi, espera la hora de Internet";
  case 429:return "Deja descansar al servicio y vuelve luego";
  case -4:return "Prueba con coordenadas manuales";
  case -1:return "Comprueba la red y la hora del ATS";
  case -2:return "Prueba otro NORAD en el catalogo";
  case -3:return "Cierra otras vistas y vuelve a intentar";
  case 0:return "Gira para elegir; pulsa para calcular";
  case 200:break;
  default:return "Reintenta mas tarde o elige otro satelite";
 }
 const auto& p=satResult.pass;
 if(now<1700000000)return "Espera a que se ajuste el reloj";
 if(!p.start)return "Prueba otro satelite del catalogo";
 if(now>=p.end)return "Pulsa para buscar el siguiente pase";
 if(satPassActive(now)){
  if(now>=p.peak)return "El satelite baja hacia el horizonte";
  return "Sube hacia el punto mas alto del radar";
 }
 if(p.start-now<=300)return "Quedan menos de 5 min: prepara la antena";
 if(p.e<15)return "Pase bajo: busca un horizonte despejado";
 if(satResult.automatic)return "Por IP: el horario puede variar";
 return "El centro del radar representa el cenit";
}

static uint8_t satClipDrawnPose=0;

static void drawSatFinder(uint16_t bg,uint16_t accent,uint16_t white,uint16_t dim){
 ConsoleUI::header(bg,accent);
 textCell(8,3,170,"SAT FINDER",accent,2,false,false);
 textCell(180,8,132,satCatalogOpen?"CATALOGO":"CELESTRAK / SIN CLAVE",dim,1,true,false);
 if(satCatalogOpen){
  centered(28,!satCatalog?"Lista local de respaldo":"Satelites de radioaficion",accent);
  {
   const auto* rows=satCatalog?satCatalog->rows:backup;
   const int count=satCatalog?int(satCatalog->count):int(sizeof(backup)/sizeof(*backup));
   int first=max(0,min(satCatalogIndex-2,count-5));
   for(int i=first;i<min(first+5,count);i++){
    const auto& row=rows[i];
    const int y=44+(i-first)*17;
    if(i==satCatalogIndex)ui.drawRoundRect(7,y-2,306,16,4,accent);
    textCell(14,y,224,row.name,i==satCatalogIndex?accent:white,1,false,false);
    textCell(245,y,61,String(row.id),dim,1,true,false);
   }
   centered(137,satCatalogBusy?"Descargando catalogo...":String(satCatalogIndex+1)+"/"+String(count)+"  Pulsar: elegir / Mantener: volver",dim);
   if(satCatalogFailed)centered(153,"Sin catalogo nuevo; usando lista disponible",accent);
  }
  ui.pushSprite(0,0);return;
 }
 if(WiFi.status()!=WL_CONNECTED)centered(51,"Conecta WiFi primero",white);
 else if(satBusy||satPending)centered(51,"Consultando Internet...",white);
 else if(satResult.status==200){
  const auto& p=satResult.pass;
  const auto now=time(nullptr);
  const bool clockOk=now>=1700000000;
  const bool active=satPassActive(now);
  const int x=66,y=77,r=38;
  ui.fillCircle(x,y,r,visualBlend(bg,accent,4));
  for(int i=1;i<=3;i++)ui.drawCircle(x,y,r*i/3,i==3?accent:dim);
  ui.drawLine(x-r,y,x+r,y,dim);ui.drawLine(x,y-r,x,y+r,dim);
  textCell(x-4,27,12,"N",white,1,true);
  textCell(x+r+3,y-4,12,"E",white,1,true);
  textCell(x-4,117,12,"S",white,1,true);
  textCell(x-r-12,y-4,12,(language==0||language==2||language==3||language==5)?"O":language==9?"B":"W",white,1,true);
  auto plot=[&](float az,float el,int& px,int& py){
   float rad=az*0.01745329252f, d=r*(90-el)/90;
   px=x+lroundf(d*sinf(rad));py=y-lroundf(d*cosf(rad));
  };
  if(p.start){
   int ax,ay,cx,cy;
   plot(p.a,0,ax,ay);plot(p.c,0,cx,cy);
   // Two estimated arcs through the predicted rise, peak and set points.
   auto point=[&](float t,int& px,int& py){
    bool rising=t<=1.f;
    float f=rising?t:t-1.f;
    float from=rising?p.a:p.b, to=rising?p.b:p.c;
    float delta=fmodf(to-from+540.f,360.f)-180.f;
    float el=p.e*(sinf(t*1.570796327f));
    plot(from+f*delta,el,px,py);
   };
   int lx=ax,ly=ay;
   for(int i=1;i<=32;i++){
    int px,py;point(i/16.f,px,py);
    ui.drawLine(lx,ly,px,py,accent);lx=px;ly=py;
   }
   ui.fillCircle(ax,ay,2,accent);ui.fillCircle(cx,cy,2,accent);
   if(active){
    float t=now<p.peak ? float(now-p.start)/(p.peak-p.start)
                       : 1.f+float(now-p.peak)/(p.end-p.peak);
    int px,py;point(t,px,py);ui.drawLine(x,y,px,py,white);ui.fillCircle(px,py,3,white);
   }
  }else if(satResult.el>=0 && millis()-satLast<60000){
   int px,py;plot(satResult.az,satResult.el,px,py);ui.fillCircle(px,py,3,white);
  }
  textCell(123,25,195,satResult.name,white,1,true,false);
  const String passMessage="Sin pase calculado en 2 dias";
  String state=!clockOk?"Reloj sin sincronizar":!p.start?passMessage:
    active?"Visible (prev.) / "+satDuration(p.end-now):now>=p.end?"Pase terminado / actualizar":
    "Pase en "+satDuration(p.start-now);
  textCell(123,40,195,state,active?white:accent,1,true);
  textCell(123,55,195,p.start?"Pico "+String(p.e,0)+" deg / "+satDuration(p.end-p.start):"NORAD "+String(satResult.id),dim,1,true);
  textCell(123,69,195,satResult.automatic?"Radar estimado / IP":"Radar estimado / manual",dim,1,true);
  const auto& channels=satChannels(satResult.id);
  if(channels.up){
   textCell(123,84,195,channels.up,white,1,true);
   textCell(123,97,195,channels.down,white,1,true);
   textCell(123,110,195,channels.extra,dim,1,true);
  }else textCell(123,91,195,"Frecuencias no disponibles",dim,1,true);

 }else if(satResult.status==429)centered(51,"CelesTrak: espera para reintentar",white);
 else if(satResult.status>0)centered(51,"CelesTrak HTTP "+String(satResult.status),white);
 else if(satResult.status==-10)centered(51,"Reloj sin sincronizar",white);
 else if(satResult.status==-1){
  centered(51,"Fallo HTTPS de CelesTrak",white);
  centered(66,esp_err_to_name(satResult.httpsError),white);
 }
 else if(satResult.status==-5)centered(51,"Respuesta orbital demasiado grande",white);
 else if(satResult.status==-2)centered(51,"Sin datos orbitales validos",white);
 else if(satResult.status==-3)centered(51,"Sin memoria",white);
 else if(satResult.status==-4)centered(51,"No se pudo obtener la ubicacion IP",white);
 else centered(51,"Elige un satelite y pulsa la rueda",white);
 const char* choices[]={"ISS","RS-44","Catalogo","Manual","ISS / IP"};
 const int count=satChoiceCount(), width=316/count;
 for(int i=0;i<count;i++){
  const int x=2+i*width;
  if(i==satChoice)ui.drawRoundRect(x,126,width-3,15,4,accent);
  textCell(x,129,width-3,choices[i],i==satChoice?accent:white,1,true);
 }
 ui.drawRoundRect(4,151,312,17,5,dim);
 satClipDrawnPose=satClipPose(millis());
 const auto pose=satClipDrawnPose;
 const bool busy=pose>=3&&pose<=5;
 const int y=pose==1?153:155;
 const int x=pose==6?11:10;
 ui.drawRoundRect(x,y,8,10,3,accent);
 ui.drawFastVLine(x+2,y+3,4,accent);
 if(pose==2)ui.drawFastHLine(x+4,y+4,2,accent);
 else ui.drawPixel(x+(pose==6?6:5),y+3,accent);
 if(busy){
  for(int i=0;i<3;++i)ui.drawPixel(19+i*2,y+4+(i==pose-3?0:2),accent);
 }else if(satOverhead){
  ui.drawFastHLine(x+4,y+7,3,accent);
  ui.drawPixel(x+6,y+6,accent);
 }else if(WiFi.status()!=WL_CONNECTED||(satResult.status!=0&&satResult.status!=200))ui.drawPixel(x+5,y+6,accent);
 else ui.drawFastHLine(x+4,y+7,2,accent);
 textCell(29,155,283,satClipTip(time(nullptr)),accent,1,false);
 centered(142,satResult.status==200?"Prediccion orbital, no recepcion":"Mantener: salir",dim);
 ui.pushSprite(0,0);
}
static bool parseSatConfig(const char* arg, SatRequest& next, bool legacy=false){
 int end=0;
 if(sscanf(arg,"%u %lf %lf %lf %n",&next.id,&next.lat,&next.lon,&next.alt,&end)!=4||!end||
    (!legacy&&arg[end])||!next.id||next.id>99999||!(fabs(next.lat)<=90&&fabs(next.lon)<=180)||
    !(next.alt>=-500&&next.alt<=10000))return false;
 return true;
}
static void loadSatConfig(){
 if(!settingsAvailable)return;
 if(prefs.isKey("satKey"))prefs.remove("satKey");
 if(!prefs.isKey("satCfg"))return;
 char stored[192]{};
 SatRequest next{};
 if(prefs.getString("satCfg",stored,sizeof(stored))&&parseSatConfig(stored,next,true)){
  satConfig=next;
  SatRequest clean{};
  if(!parseSatConfig(stored,clean)){
   char coords[96];
   snprintf(coords,sizeof(coords),"%u %.8f %.8f %.3f",next.id,next.lat,next.lon,next.alt);
   prefs.putString("satCfg",coords);
  }
 }
 memset(stored,0,sizeof(stored));
}
