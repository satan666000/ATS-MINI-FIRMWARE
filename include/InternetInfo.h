// Only the main loop draws or changes receiver settings; worker passes plain data.
#include <WiFiClientSecure.h>
struct HamReport {
 bool valid=false;
 float k=0,sfi=0;
 char date[32]={};
 uint8_t bands[4][2]={};
};
static HamReport hamData;
static uint32_t hamNext=0;
static bool hamRunning=false,hamFailed=false;
struct InfoReply {
 bool hamAttempt=false;
 HamReport ham;
 bool complete=false;
 bool weather=false,kpOk=false,fluxOk=false,solarAttempt=false;
 bool scalesOk=false;
 uint8_t scales[3]={};
 char scalesTime[24]={};
 char solarError[48]={};
 uint8_t hfForecast[4][2]={};
 char forecastTime[24]={};
 float temp=0,wind=0,kp=0,flux=0;
 int humidity=0,code=0;
 bool dayKnown=false,isDay=true;
 char weatherError[80]={};
 char city[48]={},weatherTime[24]={},kpTime[24]={},fluxTime[24]={};
};
InfoReply infoData;
QueueHandle_t infoReplies=nullptr;
bool infoEnabled=true,internetInfoMenu=false;
bool infoWasConnected=false;
int infoTab=0;
uint8_t propagationPage=0;
uint8_t propagationGroup=0;
bool weatherImperial=false,weatherUnitsChoice=false;
uint32_t weatherFrame=0;
uint32_t infoNext=0,infoReceived=0;
String solarStatus="Pendiente de consulta";
String infoStatus="Pulsar para consultar";
bool infoFetch(const String& url,JsonDocument& doc,const JsonDocument& filter,String* error){
 WiFiClientSecure tls; HTTPClient http;
 configurePublicHttps(http,tls);
 if(!url.startsWith("https://")||!http.begin(tls,url)){
  if(error)*error="No se pudo iniciar consulta HTTPS";
  return false;
 }
 int code=http.GET();int size=http.getSize();bool ok=false;
 if(code==200 && (size<0 || size<=16384)){
  InfoStream stream(http,16384);
  auto e=deserializeJson(doc,stream,DeserializationOption::Filter(filter),DeserializationOption::NestingLimit(8));
  ok=!e;if(error&&!ok)*error=String("Respuesta: ")+e.c_str();
 }else if(error)*error=code==200?"Respuesta demasiado grande":code>0?"HTTP "+String(code):"Red/TLS "+String(code);
 http.end();return ok;
}
static constexpr const char* forecastGroups[]={"80m-40m","30m-20m","17m-15m","12m-10m"};
// Read only the small official XML report; never use it to replace NOAA values.
static bool hamTag(const String& xml,const char* name,String& value){
 const String open=String("<")+name+">", close=String("</")+name+">";
 const int start=xml.indexOf(open);
 if(start<0)return false;
 const int end=xml.indexOf(close,start+open.length());
 if(end<0)return false;
 value=xml.substring(start+open.length(),end);value.trim();
 return value.length()>0;
}
static bool hamNumber(const String& xml,const char* name,float lo,float hi,float& out){
 String value;if(!hamTag(xml,name,value))return false;
 const char* start=value.c_str();char* end;
 out=strtof(start,&end);
 return start!=end&&!*end&&isfinite(out)&&out>=lo&&out<=hi;
}
static void fetchHam(HamReport& r){
 constexpr int limit=8192;
 WiFiClientSecure tls;HTTPClient http;
 configurePublicHttps(http,tls);
 if(!http.begin(tls,"https://www.hamqsl.com/solarxml.php")||http.GET()!=200||http.getSize()>limit)return;
 String xml;if(!xml.reserve(limit))return;
 InfoStream stream(http,limit);
 const int size=http.getSize();
 for(int i=0;i<limit&&(size<0||i<size);++i){
  const int c=stream.read();if(c<0)break;
  if(!xml.concat(char(c)))return;
 }
 http.end();
 if((size>=0&&xml.length()!=unsigned(size))||xml.indexOf("</solar>")<0)return;
 String data,date,conditions;
 if(!hamTag(xml,"solardata",data)||!hamTag(data,"updated",date)||date.length()>=sizeof(r.date)||
    !hamNumber(data,"kindex",0,9,r.k)||!hamNumber(data,"solarflux",1,999,r.sfi)||
    !hamTag(data,"calculatedconditions",conditions))return;
 for(int pos=0;(pos=conditions.indexOf("<band ",pos))>=0;){
  const int end=conditions.indexOf('>',pos),close=end<0?-1:conditions.indexOf("</band>",end+1);
  if(close<0)return;
  String attrs=conditions.substring(pos,end),rating=conditions.substring(end+1,close);
  rating.trim();pos=close+7;
  const int period=attrs.indexOf("time=\"day\"")>=0?0:attrs.indexOf("time=\"night\"")>=0?1:-1;
  if(period<0)continue;
  for(int g=0;g<4;++g)if(attrs.indexOf(String("name=\"")+forecastGroups[g]+"\"")>=0)
   r.bands[g][period]=rating=="Poor"?1:rating=="Fair"?2:rating=="Good"?3:0;
 }
 for(const auto& band:r.bands)if(!band[0]||!band[1])return;
 strlcpy(r.date,date.c_str(),sizeof(r.date));r.valid=true;
}
static bool solarNumber(JsonVariantConst v,float& out){
 if(v.is<float>()){out=v.as<float>();return isfinite(out);}
 const char* str=v.as<const char*>();if(!str)return false;
 char* end;out=strtof(str,&end);return end!=str&&!*end&&isfinite(out);
}
static bool latestSolar(const char* url,const char* key,float lo,float hi,float& value,char (&stamp)[24],String& error){
 constexpr size_t limit=65536;
 WiFiClientSecure tls; HTTPClient http;
 configurePublicHttps(http,tls);
 if(!http.begin(tls,url)){error="Inicio HTTPS";return false;}
 const int code=http.GET();
 if(code!=200){error=code>0?"HTTP "+String(code):"Red/TLS "+String(code);return false;}
 if(http.getSize()>int(limit)){error="Respuesta demasiado grande";return false;}
 JsonDocument filter;
 filter["time_tag"]=true;filter[key]=true;
 InfoStream stream(http,limit);
 const bool valid=readJsonRows(stream,filter,[&](JsonObjectConst row){
  const char* t=row["time_tag"] | "";
  float v;
  if(strlen(t)!=19||strcmp(t,stamp)<=0||!solarNumber(row[key],v)||v<lo||v>hi)return;
  value=v;strlcpy(stamp,t,sizeof(stamp));
 });
 http.end();
 if(!valid){error="Respuesta incompleta o invalida";return false;}
 if(!stamp[0])error="Sin valores validos";
 return stamp[0]!=0;
}
static void fetchNoaa(InfoReply& r){
 r.solarAttempt=true;
 String error;
 r.fluxOk=latestSolar("https://services.swpc.noaa.gov/products/10cm-flux-30-day.json","flux",1,999,r.flux,r.fluxTime,error);
 if(!r.fluxOk)strlcpy(r.solarError,(String("SFI: ")+error).c_str(),sizeof(r.solarError));
 r.kpOk=latestSolar("https://services.swpc.noaa.gov/products/noaa-planetary-k-index.json","Kp",0,9,r.kp,r.kpTime,error);
 if(!r.kpOk&&!r.solarError[0])strlcpy(r.solarError,(String("Kp: ")+error).c_str(),sizeof(r.solarError));
 JsonDocument doc;
 JsonDocument filter;
 filter["0"]["DateStamp"]=true;filter["0"]["TimeStamp"]=true;
 for(const char* scale:{"R","S","G"})filter["0"][scale]["Scale"]=true;
 if(!infoFetch("https://services.swpc.noaa.gov/products/noaa-scales.json",doc,filter,&error)){
  if(!r.solarError[0])strlcpy(r.solarError,(String("R/S/G: ")+error).c_str(),sizeof(r.solarError));
  return;
 }
 JsonObjectConst current=doc["0"].as<JsonObjectConst>();
 const char* keys[]={"R","S","G"};
 for(int i=0;i<3;++i){
  float v;
  if(!solarNumber(current[keys[i]]["Scale"],v)||v<0||v>5||floorf(v)!=v)return;
  r.scales[i]=uint8_t(v);
 }
 const char* date=current["DateStamp"] | "", *utc=current["TimeStamp"] | "";
 if(strlen(date)!=10||strlen(utc)!=8)return;
 snprintf(r.scalesTime,sizeof(r.scalesTime),"%sT%s",date,utc);
 r.scalesOk=true;
}
// Local heuristic, not a NOAA or HamQSL band forecast. Higher bands
// require more solar flux; nighttime penalizes higher bands more strongly.
static void estimateHF(InfoReply& r){
 if(!r.kpOk||!r.fluxOk)return;
 const int goodFlux[4][2]={{85,75},{100,115},{120,145},{145,185}};
 for(int g=0;g<4;++g)for(int night=0;night<2;++night){
  const int target=goodFlux[g][night];
  r.hfForecast[g][night]=r.kp>=6||r.flux<target-30?1:r.kp>=4||r.flux<target?2:3;
 }
 strlcpy(r.forecastTime,strcmp(r.kpTime,r.fluxTime)<0?r.kpTime:r.fluxTime,sizeof(r.forecastTime));
}
uint32_t solarNext=0;
static bool weatherLocation(JsonDocument& doc,String& error){
 const char* urls[]={"https://ipwho.is/?fields=success,city,latitude,longitude","https://ipapi.co/json/"};
 JsonDocument filter;
 for(const char* key:{"success","error","message","reason","city","latitude","longitude"})filter[key]=true;
 for(int i=0;i<2;i++){
  doc.clear();
  if(!infoFetch(urls[i],doc,filter,&error))continue;
  if((i==0 && doc["success"]!=true)||(i==1 && doc["error"]==true)){
   const char* detail=i==0?(doc["message"]|""):(doc["reason"]|"");
   error=detail[0]?String(detail).substring(0,60):String("Servicio rechazo la consulta");
   continue;
  }
  if(doc["latitude"].is<double>() && doc["longitude"].is<double>()){
   double lat=doc["latitude"],lon=doc["longitude"];
   if(isfinite(lat)&&isfinite(lon)&&fabs(lat)<=90&&fabs(lon)<=180)return true;
  }
  error="Coordenadas no validas";
 }
 return false;
}
static InfoReply fetchInternetInfo(){
 InfoReply result; JsonDocument doc; String error;
 strlcpy(result.weatherError,"Ubicacion no disponible",sizeof(result.weatherError));
 if(weatherLocation(doc,error)){
  double lat=doc["latitude"],lon=doc["longitude"];
  strlcpy(result.city,doc["city"]|"Ubicacion por IP",sizeof(result.city));
  if(isfinite(lat)&&isfinite(lon)&&abs(lat)<=90&&abs(lon)<=180){
   String url="https://api.open-meteo.com/v1/forecast?latitude="+String(lat,4)+"&longitude="+String(lon,4)+"&current=temperature_2m,relative_humidity_2m,weather_code,wind_speed_10m,is_day&timezone=UTC";
   doc.clear();
   JsonDocument filter;
   for(const char* key:{"temperature_2m","relative_humidity_2m","weather_code","wind_speed_10m","is_day","time"})filter["current"][key]=true;
   if(infoFetch(url,doc,filter,&error)){
    strlcpy(result.weatherError,"Formato de clima inesperado",sizeof(result.weatherError));
    JsonObject c=doc["current"];
    if(c["temperature_2m"].is<float>() && c["relative_humidity_2m"].is<float>() && c["weather_code"].is<int>() && c["wind_speed_10m"].is<float>() && c["time"].is<const char*>()){
     result.dayKnown=c["is_day"].is<int>() && (c["is_day"].as<int>()==0 || c["is_day"].as<int>()==1);
     result.isDay=c["is_day"].as<int>()==1;
     result.temp=c["temperature_2m"];const float humidity=c["relative_humidity_2m"].as<float>();result.humidity=isfinite(humidity)&&humidity>=0&&humidity<=100?lroundf(humidity):-1;result.code=c["weather_code"];result.wind=c["wind_speed_10m"];
     strlcpy(result.weatherTime,c["time"],sizeof(result.weatherTime));
     result.weather=isfinite(result.temp)&&isfinite(result.wind)&&result.humidity>=0&&result.humidity<=100;
    }
   }else strlcpy(result.weatherError,("Clima: "+error).c_str(),sizeof(result.weatherError));
  }
 }else if(error.length())strlcpy(result.weatherError,("Ubicacion: "+error).c_str(),sizeof(result.weatherError));
 result.complete=true;
 return result;
}
static bool solarRunning=false;
void infoWorker(void* solar){
 InfoReply result;
 if(solar==&hamNext){result.hamAttempt=true;fetchHam(result.ham);}
 else if(solar){fetchNoaa(result);result.complete=true;}
 else result=fetchInternetInfo();
 xQueueOverwrite(infoReplies,&result);vTaskDelete(nullptr);
}
void infoTick(){
 const bool propagationVisible=internetInfoMenu&&infoTab==1&&!screenAsleep;
 const bool solarVisible=propagationVisible||(!menu&&!screenAsleep);
 static bool propagationWasVisible=false;
 if(propagationVisible&&!propagationWasVisible&&!solarRunning)solarNext=0;
 propagationWasVisible=propagationVisible;
 bool connected=WiFi.status()==WL_CONNECTED;
 if(connected&&!infoWasConnected){infoNext=0;solarNext=0;} // Every reconnection refreshes automatically.
 infoWasConnected=connected;
 if(!infoReplies)infoReplies=xQueueCreate(1,sizeof(InfoReply));
 InfoReply r;
 if(infoReplies&&xQueueReceive(infoReplies,&r,0)==pdTRUE){
  infoRunning=false;solarRunning=false;hamRunning=false;
  if(r.hamAttempt){
   if(r.ham.valid)hamData=r.ham;
   hamFailed=!r.ham.valid;
   hamNext=millis()+3600000UL; // Provider requests at most one poll per hour.
   dirty=true;return;
  }
  // A failed refresh must not erase the last successful observations.
  if(r.weather){
   infoData.weather=true;infoData.temp=r.temp;infoData.wind=r.wind;
   infoData.humidity=r.humidity;infoData.code=r.code;
   infoData.dayKnown=r.dayKnown;infoData.isDay=r.isDay;
   strlcpy(infoData.city,r.city,sizeof(infoData.city));
   strlcpy(infoData.weatherTime,r.weatherTime,sizeof(infoData.weatherTime));
   infoData.weatherError[0]=0;infoReceived=millis();
  }
  else if(!r.solarAttempt){strlcpy(infoData.weatherError,r.weatherError,sizeof(infoData.weatherError));}
  if(r.kpOk&&strcmp(r.kpTime,infoData.kpTime)>=0){infoData.kp=r.kp;infoData.kpOk=true;strlcpy(infoData.kpTime,r.kpTime,sizeof(infoData.kpTime));}
  if(r.fluxOk&&strcmp(r.fluxTime,infoData.fluxTime)>=0){infoData.flux=r.flux;infoData.fluxOk=true;strlcpy(infoData.fluxTime,r.fluxTime,sizeof(infoData.fluxTime));}
  if(r.scalesOk&&strcmp(r.scalesTime,infoData.scalesTime)>=0){
   infoData.scalesOk=true;
   memcpy(infoData.scales,r.scales,sizeof(r.scales));
   strlcpy(infoData.scalesTime,r.scalesTime,sizeof(infoData.scalesTime));
  }
  if(r.solarAttempt){
   estimateHF(infoData);
   const bool complete=r.kpOk&&r.fluxOk&&r.scalesOk;
   solarStatus=complete?String("NOAA: datos globales"):
    String("NOAA sin: ")+(r.kpOk?"":"Kp ")+(r.fluxOk?"":"SFI ")+(r.scalesOk?"":"R/S/G");
   if(r.solarError[0])solarStatus=r.solarError;
   solarNext=millis()+20000UL;
  }else{
   infoStatus=r.weather?"Clima actualizado":"Clima no disponible";
   infoNext=millis()+(r.weather?600000UL:300000UL);
  }
  dirty=true;
 }
 if((infoEnabled||solarVisible)&&!infoRunning&&infoReplies&&connected&&!timeQueryRunning&&!hfBusy&&!(internetInfoMenu&&infoTab==4&&!screenAsleep)){
  const uint32_t now=millis();
  const bool solarDue=solarVisible&&(!solarNext||int32_t(now-solarNext)>=0);
  const bool weather=infoEnabled&&(!infoNext||int32_t(now-infoNext)>=0);
  if(propagationVisible&&propagationPage==2&&(!hamNext||int32_t(now-hamNext)>=0)){
   hamRunning=infoRunning=xTaskCreate(infoWorker,"ham-http",12288,&hamNext,1,nullptr)==pdPASS;
   if(!hamRunning){hamFailed=true;hamNext=now+30000UL;}
   dirty=true;return;
  }
  if(!solarDue&&!weather)return;
  // When both are overdue, alternate instead of starving weather after slow NOAA requests.
  static bool lastWasSolar=false;
  const bool solar=solarDue&&(!weather||(!lastWasSolar&&!(internetInfoMenu&&infoTab==0)));
  lastWasSolar=solar;
  infoRunning=xTaskCreate(infoWorker,"info-http",12288,solar?static_cast<void*>(&solarNext):nullptr,1,nullptr)==pdPASS;
  solarRunning=solar&&infoRunning;
  if(!infoRunning){
   if(solar){solarStatus="Sin memoria / reintento";solarNext=now+30000UL;}
   else {infoStatus="Sin memoria / reintento";infoNext=now+300000UL;}
  }else if(!solar)infoStatus="Consultando en segundo plano";
  dirty=true;
 }
}
const char* weatherName(int c){
 if(c==0)return "Despejado";if(c<=3)return "Nubes";if(c==45||c==48)return "Niebla";
 if(c>=95)return "Tormenta";if((c>=71&&c<=77)||c==85||c==86)return "Nieve";
 if(c>=51&&c<=82)return "Lluvia / llovizna";return "Condicion no clasificada";
}
// Check the provider timestamp too: recent downloads can contain old observations.
bool infoOld(const char* stamp,int hours){
 if(!stamp[0])return true;
 time_t now=time(nullptr);if(now<1700000000)return true;
 int y,m,d,h,mi;
 if(sscanf(stamp,"%d-%d-%dT%d:%d",&y,&m,&d,&h,&mi)!=5 &&
    sscanf(stamp,"%d-%d-%d %d:%d",&y,&m,&d,&h,&mi)!=5)return true;
 if(y<2020||y>2100||m<1||m>12||d<1||d>31||h<0||h>23||mi<0||mi>59)return true;
 // Convert the Gregorian date directly to UTC; never let a local TZ offset
 // silently change the age of NOAA/Open-Meteo observations.
 bool leap=(y%4==0&&(y%100!=0||y%400==0));
 const int days[]={31,28,31,30,31,30,31,31,30,31,30,31};
 if(d>days[m-1]+(m==2&&leap))return true;
 int yy=y-(m<=2),era=yy/400;
 unsigned yoe=unsigned(yy-era*400),mp=unsigned(m+(m>2?-3:9));
 unsigned doy=(153*mp+2)/5+unsigned(d)-1;
 unsigned doe=yoe*365+yoe/4-yoe/100+doy;
 int64_t observation=(int64_t(era)*146097+doe-719468)*86400+h*3600+mi*60;
 return int64_t(now)-observation>int64_t(hours)*3600 || observation>int64_t(now)+3600;
}
static bool weatherOld(){
 if(!infoData.weather)return true;
 if(millis()-infoReceived>=7200000UL)return true;
 return time(nullptr)>1700000000 && infoOld(infoData.weatherTime,2);
}
// WMO condition codes supplied by Open-Meteo; animation is decorative.
void drawWeatherIcon(int x,int y,int code,uint16_t bg,uint16_t accent,uint16_t white,uint16_t dim){
 int phase=weatherFrame%4;
 bool snow=(code>=71&&code<=77)||code==85||code==86;
 bool storm=code>=95;
 bool rain=(code>=51&&code<=67)||(code>=80&&code<=82)||storm;
 // Do not guess daylight from the receiver clock or an outdated observation.
 if(infoData.dayKnown&&!weatherOld()){
  if(infoData.isDay){
   ui.fillCircle(x+14,y+13,7,accent);
   for(int i=0;i<8;i++){float a=(i*45+phase*5)*0.0174533f;
    ui.drawLine(x+14+int(cosf(a)*10),y+13+int(sinf(a)*10),x+14+int(cosf(a)*14),y+13+int(sinf(a)*14),accent);}
  }else{
   ui.fillCircle(x+14,y+13,9,white);ui.fillCircle(x+18,y+9,8,bg);
   ui.drawPixel(x+30,y+3,white);ui.drawPixel(x+39,y+9,white);
  }
 }else if(code==0){label(x+10,y+8,"?",dim);}
 if(code!=0){
  ui.fillCircle(x+19,y+18,7,white);ui.fillCircle(x+28,y+15,9,white);
  ui.fillCircle(x+37,y+20,6,white);ui.fillRoundRect(x+14,y+19,29,9,4,white);
 }
 if(code==45||code==48){for(int i=0;i<3;i++)ui.drawFastHLine(x+9+(phase+i)%3,y+31+i*4,34,dim);}
 if(rain||snow){for(int i=0;i<3;i++){int px=x+18+i*10,py=y+31+(phase+i)%4*2;
  if(snow){ui.drawFastHLine(px-2,py,5,white);ui.drawFastVLine(px,py-2,5,white);}
  else ui.drawLine(px,py,px-2,py+4,accent);
 }}
 if(storm){ui.fillTriangle(x+28,y+25,x+23,y+34,x+30,y+32,accent);ui.fillTriangle(x+27,y+31,x+32,y+30,x+25,y+40,accent);}
}
// Compact 16x16 header icon. Motion is decorative, not a live measurement.
void drawHeaderWeather(int x,int y,uint16_t bg,uint16_t accent,uint16_t white,uint16_t dim){
 if(weatherOld()){
  // A cloud with a dash means no current reading, not a forecast.
  ui.drawCircle(x+6,y+6,3,white);
  ui.drawCircle(x+10,y+8,3,white);
  ui.fillRoundRect(x+1,y+7,13,5,2,white);
  ui.drawFastHLine(x+4,y+9,7,bg);
  return;
 }
 int c=infoData.code,phase=weatherFrame%4;
 bool snow=(c>=71&&c<=77)||c==85||c==86;
 bool storm=c>=95;
 bool rain=(c>=51&&c<=67)||(c>=80&&c<=82)||storm;
 uint16_t ink=WiFi.status()==WL_CONNECTED?white:dim;
 if(c==0||c==1||c==2){
  if(infoData.dayKnown&&infoData.isDay){
   ui.fillCircle(x+6,y+6,3,accent);
   for(int i=0;i<4;i++){
    float a=(i*90+phase*12)*0.0174533f;
    ui.drawLine(x+6+int(cosf(a)*5),y+6+int(sinf(a)*5),x+6+int(cosf(a)*6),y+6+int(sinf(a)*6),accent);
   }
  }else if(infoData.dayKnown){
   ui.fillCircle(x+6,y+6,4,ink);ui.fillCircle(x+8,y+4,3,bg);
   ui.drawPixel(x+13,y+3+(phase%2),ink);
  }else ui.drawCircle(x+6,y+6,3,dim);
 }
 if(c!=0){
  ui.fillCircle(x+5,y+8,3,ink);ui.fillCircle(x+9,y+6,4,ink);
  ui.fillRoundRect(x+2,y+8,13,4,2,ink);
 }
 if(c==45||c==48){ui.drawFastHLine(x+2+phase%2,y+13,11,dim);ui.drawFastHLine(x+3,y+15,10,dim);}
 if(rain||snow)for(int i=0;i<2;i++){
  int px=x+5+i*6,py=y+12+(phase+i)%3;
  if(snow){ui.drawFastHLine(px-1,py,3,ink);ui.drawFastVLine(px,py-1,3,ink);}
  else ui.drawLine(px,py,px-1,py+1,accent);
 }
 if(storm)ui.fillTriangle(x+8,y+10,x+6,y+15,x+10,y+12,accent);
}
// Match the tuned frequency, not the menu band name (wide ranges and VFOs work too).
static int forecastGroup(){
 if(band==0||band==CB_BAND)return -1;
 const int f=frequencies[band];
 if((f>=3500&&f<=4000)||(f>=7000&&f<=7300))return 0;
 if((f>=10100&&f<=10150)||(f>=14000&&f<=14350))return 1;
 if((f>=18068&&f<=18168)||(f>=21000&&f<=21450))return 2;
 if((f>=24890&&f<=24990)||(f>=28000&&f<=29700))return 3;
 return -1;
}
static const char* const forecastNames[]={"Sin datos","Mala","Regular","Buena"};
static const char* const forecastShort[]={"-","M","R","B"};
void drawPropagation(uint16_t accent,uint16_t white,uint16_t dim){
 if(propagationPage==2){
  if(!hamData.valid){label(10,62,"Sin reporte de HamQSL",white);return;}
  const int g=propagationGroup;
  label(10,47,String("Indice K: ")+String(hamData.k,0)+"   Flujo solar: "+String(hamData.sfi,0),white);
  label(10,69,hamData.date,dim);
  label(10,101,String(forecastGroups[g])+"  Dia: "+forecastNames[hamData.bands[g][0]],accent);
  label(10,120,String("Noche: ")+forecastNames[hamData.bands[g][1]],accent);
  label(10,139,"Estimacion global / N0NBH",dim);
  return;
 }
 const uint16_t card=ui.color565(22,33,45), amber=ui.color565(245,184,80);
 const bool valid[]={infoData.kpOk,infoData.fluxOk};
 const char* stamps[]={infoData.kpTime,infoData.fluxTime};
 for(int i=0;i<2;++i){
  int x=8+i*154;
  ui.fillRoundRect(x,39,150,72,6,card);
  label(x+9,47,i?"FLUJO SOLAR / SFI":"INDICE PLANETARIO Kp",dim);
  label(x+9,61,valid[i]?(i?String(infoData.flux,0):String(infoData.kp,1)):String("--"),i==0&&valid[i]&&infoData.kp>=4?amber:accent,2);
  textCell(x+9,88,134,valid[i]&&stamps[i][0]?String(stamps[i]).substring(0,16)+"Z":"Sin fecha UTC",white,1,false);
  if(i==0&&valid[i]){int ticks=constrain(int(roundf(infoData.kp)),0,9);for(int j=0;j<9;++j)ui.fillRect(x+9+j*14,103,11,3,j<ticks?(j>=4?amber:accent):dim);}
 }
 if(propagationPage==0){
  const int g=propagationGroup;
  label(10,119,String(forecastGroups[g])+"  Dia: "+forecastNames[infoData.hfForecast[g][0]]+"  Noche: "+forecastNames[infoData.hfForecast[g][1]],accent);
  label(10,136,infoData.forecastTime[0]?String(infoData.forecastTime).substring(0,16)+"Z / Heuristica HF":"Heuristica HF / Sin datos UTC",dim);
 }else{
  label(10,119,infoData.scalesOk?String("NOAA: R")+infoData.scales[0]+"  S"+infoData.scales[1]+"  G"+infoData.scales[2]:String("NOAA: escalas R/S/G sin datos"),accent);
  label(10,136,infoData.scalesOk?String(infoData.scalesTime).substring(0,16)+"Z / Escalas globales":"R: apagon / S: radiacion / G: tormenta",dim);
 }
}
void drawInternetInfo(uint16_t bg,uint16_t accent,uint16_t white,uint16_t dim){
 ConsoleUI::header(bg,accent);
 label(10,5,infoTab==0?"CLIMA / OPEN-METEO":infoTab==1?(propagationPage==2?"PROPAGACION / HAMQSL":"PROPAGACION / NOAA SWPC"):"UNIDADES DEL CLIMA",accent);
 bool connected=WiFi.status()==WL_CONNECTED;
 label(10,23,!connected?"Sin Internet / conserva ultimos datos":infoTab==1&&propagationPage==2?(hamRunning?"Consultando HamQSL...":hamFailed?(hamData.valid?"HamQSL sin actualizar / ultimo reporte":"HamQSL no disponible / reintento en 1 h"):"Reporte HF de HamQSL"):infoTab==1?(solarRunning?String("Consultando NOAA..."):solarStatus):infoRunning&&!solarRunning?String("Consultando..."):infoStatus.substring(0,43),dim);
 if(infoTab==0){
  if(infoData.weather){
   label(10,42,String(infoData.city).substring(0,30)+" (IP)",white);
   drawWeatherIcon(263,39,infoData.code,bg,accent,white,dim);
   float displayedTemp=weatherImperial?infoData.temp*1.8f+32:infoData.temp;
   label(10,61,String(displayedTemp,1)+(weatherImperial?" F   ":" C   ")+weatherName(infoData.code),accent);
   label(10,81,"Humedad "+String(infoData.humidity)+"% / viento "+String(weatherImperial?infoData.wind/1.609344f:infoData.wind,1)+(weatherImperial?" mph":" km/h"),white);
   label(10,101,String(infoData.weatherTime)+" UTC",dim);
   label(10,119,infoOld(infoData.weatherTime,2)?"Datos antiguos / hora sin verificar":"Modelo meteorologico / no sensor local",dim);
  }else {label(10,62,"Sin datos de clima disponibles",white);
   label(10,82,String(infoData.weatherError).substring(0,47),dim);
   label(10,102,"Reintento automatico en 5 minutos",dim);}
  label(10,139,"Pulsar: elegir unidades",dim);
 }else if(infoTab==1){
  drawPropagation(accent,white,dim);
 }

 if(infoTab==3){
  label(10,49,"Sistema de medidas",white);
  label(10,73,weatherUnitsChoice?"  Métrico: °C / km/h":"> Métrico: °C / km/h",weatherUnitsChoice?dim:accent);
  label(10,96,weatherUnitsChoice?"> Estándar: °F / mph":"  Estándar: °F / mph",weatherUnitsChoice?accent:dim);
 }
 if(infoTab==1)drawClipTip(10,147,!connected?"Sin red: revisa la fecha del reporte":"Compara el pronóstico con tu recepción",accent,!connected);
 else drawClipTip(10,147,infoTab==3?"Elige cómo ver la temperatura":!connected?"Sin red: revisa la fecha del clima":"El clima es un pronóstico de modelo",accent,!connected);
 label(10,158,infoTab==1?(propagationPage==1?"Pulsar: HamQSL / largo: salir":propagationPage==2?"Girar: banda / pulsar: NOAA / largo: salir":"Girar: banda / pulsar: escalas / largo: salir"):infoTab==3?"Girar: elegir / pulsar: guardar":"Mantener pulsado: salir",dim);ui.pushSprite(0,0);
}
