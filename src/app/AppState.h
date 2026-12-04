#pragma once
static int clipModeSuggestion();
constexpr uint8_t MODE_COUNT=3;
const char* modes[]={"AM","LSB","USB"};
const uint16_t amSteps[]={1,5,9,10,50,100};
const uint16_t fmSteps[]={1,5,10,20,50,100};
const char* amFilters[]={"6","4","3","2","1","1.8","2.5"};
const char* ssbFilters[]={"1.2","2.2","3","4","0.5","1"};
constexpr int AM_FILTER_COUNT=sizeof(amFilters)/sizeof(amFilters[0]);
constexpr int SSB_FILTER_COUNT=sizeof(ssbFilters)/sizeof(ssbFilters[0]);
const char* items[]={"Banda","Modo","Paso","Volumen","Filtro AM/SSB","AGC automatico","Atenuacion","BFO fino","HUD","Silencio","","","","Volver","Tema","Region","AMP","SYNC portadora (SSB)","","","","Squelch modo","Squelch nivel","Informacion","Idioma","Buscar senal","Temporizador audio","","FM estereo","Soft mute AM/SSB","Busqueda RSSI","Busqueda SNR","Audio FM 50/75 us","Ganancia AVC AM","Reloj: hora","Reloj: minutos","Reloj: AM / PM","Reloj: formato","WiFi TIME","TIME SYNC","AUTO CLOCK","WiFi","Clima","Propagacion","VFO A/B","Frecuencia directa","RDS FM","Reposo pantalla","Actividad HF","Restablecer de fabrica","Pantalla CW","Sat Finder","Clip: filtro auto","Clip: modo sugerido","Clipi: diagnostico"};
constexpr int ITEM_COUNT=sizeof(items)/sizeof(items[0]);
// Stable setting IDs: grouping changes navigation, not stored settings.
struct MenuGroup {const char* name; const char* hint; uint8_t ids[15]; uint8_t count;};
const MenuGroup menuGroups[]={
 {"Sintonia","Elige que frecuencia escuchar",{0,1,2,7,17,25,30,31,15,44,45,53,13},13},
 {"Audio y recepcion","Volumen, silencio y filtros",{3,4,5,6,21,22,9,16,28,29,32,33,52,54,13},15},
 {"Pantalla","Vista de escucha, colores e idioma",{8,14,24,46,47,13},6},
 {"Clima","Tiempo y unidades",{42,13},2},
 {"Propagacion","Indices solares y bandas HF/CB",{43,13},2},
 {"Sistema","WiFi, reloj e informacion",{34,35,36,37,38,39,40,26,23,41,49,13},12},
 {"Actividad HF","Reportes recientes de POTA",{48,51,13},3},
 {"CW","Pantalla Morse / entrada de audio",{50,13},2},
};
constexpr int MENU_GROUP_COUNT=sizeof(menuGroups)/sizeof(menuGroups[0]);
bool menuRoot=true;
bool resetMenu=false, resetConfirmed=false;
int menuGroup=0,menuPosition=0;

uint16_t frequencies[BAND_COUNT];
struct BandTuning { int16_t fine; uint8_t modeId,stepId; };
static_assert(sizeof(BandTuning)==4,"NVS band memory layout");
BandTuning bandTuning[BAND_COUNT]; // modeId 255 means not visited.

uint8_t band=0, mode=0, volume=12, stepIndex=2, amFilter=3, ssbFilter=1, attenuation=0, hud=DEFAULT_HUD;

bool rdsEnabled=true;
uint8_t screenSleep=0, activeVfo=0;
uint32_t lastInteraction=0;
bool screenAsleep=false, directEntry=false;
uint32_t directHz=0;
uint8_t directDigit=0;
const uint32_t digitPowers[]={10000000,1000000,100000,10000,1000,100,10,1};
struct VfoState {uint16_t frequency; int16_t fine; uint8_t bandId, modeId, stepId;};
VfoState vfo[2]={{9950,0,0,0,2},{7100,0,37,1,2}};
void selectBand(bool showLoading);

const char* regionNames[]={"Global / libre","R1 Europa / Africa","R2 Americas","R3 Asia / Oceania","Japon","Brasil","OIRT historica"};
const char* themeNames[]={"Oceano","Ambar","Bosque","Claro","Violeta","Rojo nocturno","Grafito","Retro verde","Atardecer","Hielo","Rosa","Arena","Space","Neon","Lava","Selva","Dorado","Coral","Cobre","Caramelo","Aurora","Rainbow oscuro","Monitor ECG","Medianoche","Zafiro","Esmeralda","Rubi","Plasma","Nordico","Marfil","Sepia","Petroleo","Ultravioleta","Terminal ambar","Cian nocturno","Kaliman","Carbon","Alba"};
constexpr int THEME_COUNT=sizeof(themeNames)/sizeof(themeNames[0]);
