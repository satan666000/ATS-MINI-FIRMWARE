#pragma once
struct Band {const char* name; uint16_t lo,hi,initial;};
Band bands[]={
 {"FM completa",6400,10800,9950},{"Onda larga",150,519,198},
 {"Onda media",520,1710,1000},{"OC completa",1711,30000,7100},
 {"OC 120m",2300,2495,2400},{"OC 90m",3200,3400,3300},
 {"OC 75m",3900,4000,3950},{"OC 60m",4750,5060,5000},
 {"OC 49m",5900,6200,6000},{"OC 41m",7200,7450,7300},
 {"OC 31m",9400,9900,9600},{"OC 25m",11600,12100,11800},
 {"OC 22m",13570,13870,13600},{"OC 19m",15100,15830,15300},
 {"OC 16m",17480,17900,17600},{"OC 15m",18900,19020,18950},
 {"OC 13m",21450,21850,21600},{"Radio OC 11m",25670,26100,25800},
 {"Afic. 160m",1800,2000,1900},{"Afic. 80m",3500,4000,3700},
 {"Afic. 60m",5250,5450,5357},{"Afic. 40m",7000,7300,7100},
 {"Afic. 30m",10100,10150,10120},{"Afic. 20m",14000,14350,14200},
 {"Afic. 17m",18068,18168,18100},{"Afic. 15m",21000,21450,21200},
 {"Afic. 12m",24890,24990,24920},{"CB USA",26965,27405,27205},
 {"Afic. 10m",28000,29700,28500},{"11m amplia",25000,30000,27000},{"AM total",150,30000,1000},
 {"Hora 2.5 MHz",2495,2505,2500},{"Hora 5 MHz",4995,5005,5000},
 {"Hora 10 MHz",9995,10005,10000},{"Hora 15 MHz",14995,15005,15000},
 {"Hora 20 MHz",19995,20005,20000},{"Hora 25 MHz",24995,25005,25000},
 // Append only: existing saved band IDs must never change.
 {"HF completa",3000,30000,7100},
 {"HF 3-5 MHz",3000,5000,3500},{"HF 5-7 MHz",5000,7000,5500},
 {"HF 7-9 MHz",7000,9000,7500},{"HF 9-11 MHz",9000,11000,10000},
 {"HF 11-13 MHz",11000,13000,12000},{"HF 13-15 MHz",13000,15000,14000},
 {"HF 15-17 MHz",15000,17000,16000},{"HF 17-19 MHz",17000,19000,18000},
 {"HF 19-21 MHz",19000,21000,20000},{"HF 21-23 MHz",21000,23000,22000},
 {"HF 23-25 MHz",23000,25000,24000},{"HF 25-27 MHz",25000,27000,26000},
 {"HF 27-30 MHz",27000,30000,28000},
 {"Afic. 75m / amplio",3800,4000,3900},
 {"160m CW",1800,2000,1810},{"160m Digital",1800,1810,1805},
 {"160m LSB / SSTV",1843,2000,1910},{"160m QRP CW",1810,1810,1810},
 {"160m QRP LSB",1910,1910,1910},{"160m Balizas",1995,2000,1998},
 {"80m RTTY / Datos",3570,3600,3580},{"80m DX LSB",3790,3800,3795},
 {"80m SSTV LSB",3845,3845,3845},{"80m Llamada AM",3885,3885,3885},
 {"60m USB / continuo",5250,5450,5357},
 {"40m RTTY / Datos",7080,7125,7100},{"40m SSTV LSB",7171,7171,7171},
 {"40m Llamada AM",7290,7290,7290},
 {"30m RTTY",10130,10140,10135},{"30m Packet",10140,10150,10145},
 {"20m RTTY",14070,14095,14080},{"20m Packet",14095,14112,14105},
 {"20m Balizas",14100,14100,14100},{"20m SSTV USB",14230,14230,14230},
 {"20m Llamada AM",14286,14286,14286},
 {"17m RTTY",18100,18105,18102},{"17m Packet",18105,18110,18108},
 {"15m RTTY / Datos",21070,21110,21080},{"15m SSTV USB",21340,21340,21340},
 {"12m RTTY",24920,24925,24922},{"12m Packet",24925,24930,24928},
 {"10m CW",28000,28070,28030},{"10m RTTY",28070,28150,28100},
 {"10m Balizas",28200,28300,28250},{"10m Voz USB",28300,29300,28500},
 {"10m AM",29000,29200,29100}
};
constexpr int BAND_COUNT=sizeof(bands)/sizeof(bands[0]);
constexpr uint8_t CB_BAND=27;
// FCC 47 CFR 95.963: channel order is not strictly frequency order.
const uint16_t cbFrequencies[]={
 26965,26975,26985,27005,27015,27025,27035,27055,27065,27075,
 27085,27105,27115,27125,27135,27155,27165,27175,27185,27205,
 27215,27225,27255,27235,27245,27265,27275,27285,27295,27305,
 27315,27325,27335,27345,27355,27365,27375,27385,27395,27405
};
int cbChannel(uint16_t frequency){
 int best=0;
 for(int i=1;i<40;i++)
  if(abs(int(frequency)-int(cbFrequencies[i]))<abs(int(frequency)-int(cbFrequencies[best])))best=i;
 return best;
}

// Menu folders use original IDs so saved frequencies and memories stay valid.
struct BandFolder {const char* name; const char* ids;};
const BandFolder folders[]={
 {"FM", "0"}, {"Onda larga", "1"}, {"Onda media", "2"},
 {"OC 120 a 49 m", "4,5,6,7,8"},
 {"CB / 11 metros", "27,29"},
 {"Aficionados / 160m", "18,52,53,54,55,56,57"},
 {"Aficionados / 80-75m", "19,51,58,59,60,61"},
 {"Aficionados / 60m", "20,62"},
 {"Aficionados / 40m", "21,63,64,65"},
 {"Aficionados / 30m", "22,66,67"},
 {"Aficionados / 20m", "23,68,69,70,71,72"},
 {"Aficionados / 17m", "24,73,74"},
 {"Aficionados / 15m", "25,75,76"},
 {"Aficionados / 12m", "26,77,78"},
 {"Aficionados / 10m", "28,79,80,81,82,83"},
 {"Senales horarias", "31,32,33,34,35,36"},
 {"HF 3 a 13 MHz", "38,39,40,41,42"},
 {"Cobertura completa", "3,30,37"},
 {"OC 41 a 19 m", "9,10,11,12,13"}, {"OC 16 a 11 m", "14,15,16,17"},
 {"HF 13 a 21 MHz", "43,44,45,46"}, {"HF 21 a 30 MHz", "47,48,49,50"}
};
constexpr int FOLDER_COUNT=sizeof(folders)/sizeof(folders[0]);
int folder=0,folderPosition=0;
struct BandGroup {const char* name; const char* hint; int count; int ids[5];};
const BandGroup bandGroups[]={
 {"Radio FM y AM","FM, onda larga y onda media",3,{0,1,2}},
 {"Onda corta internacional","Emisoras de 120 a 11 m",3,{3,18,19}},
 {"Radioaficion: 160 a 30 m","Bandas bajas y sus segmentos",5,{5,6,7,8,9}},
 {"Radioaficion: 20 a 10 m","Bandas altas y sus segmentos",5,{10,11,12,13,14}},
 {"Banda ciudadana (CB)","40 canales y 11 m amplia",1,{4}},
 {"Explorar AM y HF","Cobertura completa y tramos",4,{17,16,20,21}},
 {"Senales horarias","Referencias de 2.5 a 25 MHz",1,{15}}
};
constexpr int BAND_GROUP_COUNT=sizeof(bandGroups)/sizeof(bandGroups[0]);
int bandGroup=0, bandFolderRow=0, bandLevel=0;

int folderBand(int f,int position){
 if(f<0||f>=FOLDER_COUNT||position<0)return -1;
 const char* p=folders[f].ids;
 for(int i=0;i<position;i++){p=strchr(p,',');if(!p)return -1;p++;}
 return atoi(p);
}
int folderSize(int f){if(f<0||f>=FOLDER_COUNT)return 0;int n=1;for(const char* p=folders[f].ids;*p;p++)if(*p==',')n++;return n;}
void locateBandFolder(int id){
 for(int f=0;f<FOLDER_COUNT;f++)for(int i=0;i<folderSize(f);i++)
 if(folderBand(f,i)==id){folder=f;folderPosition=i;
  for(int g=0;g<BAND_GROUP_COUNT;g++)for(int r=0;r<bandGroups[g].count;r++)
   if(bandGroups[g].ids[r]==f){bandGroup=g;bandFolderRow=r;return;}
  return;}
}
// Keep legacy numeric IDs valid for saved preferences.
const char* hudNames[]={"Estudio","Instrumental","Digital","Barras RF","Instrumental","Minimal","Estudio","Barras RF","Estudio","Barras RF","Instrumental","Digital","Estudio","Estudio","Instrumental","Barras RF","Digital","Digital","Instrumental","Digital","Barras RF","Barras RF","Barras RF","Instrumental","Instrumental","Digital","Diales","Prisma RF","Matriz RF","Electro RF","Anillos","Termometros","Cinta RF","Diamantes","Horizonte","Orbita RF","Regla RF","Balance RF","Sintonia simple","","Clipi Prisma RF"};
constexpr uint8_t DEFAULT_HUD=38;
constexpr uint8_t CLIPI_HUD=40; // Leave legacy HUD IDs untouched.
constexpr int HUD_COUNT=sizeof(hudNames)/sizeof(hudNames[0]);
constexpr uint8_t selectableHuds[]={0,1,2,5,3,26,27,28,29,30,31,32,33,34,35,36,37,DEFAULT_HUD,CLIPI_HUD};
constexpr int SELECTABLE_HUD_COUNT=sizeof(selectableHuds)/sizeof(selectableHuds[0]);
uint8_t canonicalHud(uint8_t id){
 switch(id){
 case 0:case 1:case 2:case 3:case 5:case 26:case 27:case 28:case 29:case 30:case 31:case 32:case 33:case 34:case 35:case 36:case 37:case DEFAULT_HUD:case CLIPI_HUD:return id;
 case 4:case 10:case 14:case 18:case 23:case 24:return 1;
 case 11:case 16:case 17:case 19:case 25:return 2;
 case 7:case 9:case 15:case 20:case 21:case 22:return 3;
 default:return 0;
 }
}
uint8_t nextHud(uint8_t id,int direction){
 id=canonicalHud(id);
 for(int i=0;i<SELECTABLE_HUD_COUNT;i++)if(selectableHuds[i]==id)
  return selectableHuds[(i+direction%SELECTABLE_HUD_COUNT+SELECTABLE_HUD_COUNT)%SELECTABLE_HUD_COUNT];
 return 0;
}
