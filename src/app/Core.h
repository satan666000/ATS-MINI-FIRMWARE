#pragma once
#include "BandPlan.h"
#include "CwDecoder.h"
#include <Arduino.h>
#include "AudioWaterfall.h"
#include <HWCDC.h>
// COM exposed by ESP32-S3 USB Serial/JTAG (303A:1001), not UART0.
#if ARDUINO_USB_MODE && ARDUINO_USB_CDC_ON_BOOT
static HWCDC& controlUsb = USBSerial;
#else
static HWCDC controlUsb;
#endif

#include <esp_heap_caps.h>
#include <esp_timer.h>
#include <freertos/semphr.h>
#include <WiFiClientSecure.h>
#include <math.h>
#include <errno.h>
#include <ctype.h>
#include <Wire.h>
#include <SI4735.h>
#include <Preferences.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <time.h>
#include "Display.h"
#include "SSBPatch.h"
#include "Languages.h"
LGFX screen;
LGFX_Sprite ui(&screen);
class AtsTuner : public SI4735 {
 int ssbConfigKey=-1;
 int appliedBfo=32767;
public:
 void invalidateSSBConfig(){ssbConfigKey=-1;appliedBfo=32767;}
 void applySSBBfo(int offset){
  if(appliedBfo==offset)return;
  setSSBBfo(offset);
  appliedBfo=offset;
 }
 void configureSSBAudio(uint8_t filter,bool sync){
  const int key=(int(filter)<<1)|int(sync);
  if(ssbConfigKey==key)return;
  // SBCUTFLT selects the cutoff filter; the last argument disables AFC in SSB.
  // Neither argument is an encoder smoothing control.
  setSSBConfig(filter,1,sync?3:0,1,0,sync?0:1);
  ssbConfigKey=key;
  appliedBfo=32767;
 }
 void startPatchedSSB(uint16_t lo,uint16_t hi,uint16_t f,uint16_t increment,uint8_t sideband){
  // patchPowerUp already started the chip in AM with the SSB patch enabled.
  currentTune=AM_TUNE_FREQ;lastMode=SSB_CURRENT_MODE;
  currentFrequencyParams.raw[0]=0;
  currentFrequencyParams.arg.ANTCAPH=0;currentFrequencyParams.arg.ANTCAPL=1;
  retuneSSB(lo,hi,f,increment,sideband);
 }
 void retuneSSB(uint16_t lo,uint16_t hi,uint16_t f,uint16_t increment,uint8_t sideband){
  // USBLSB is a tune-command field; no POWER_UP with an active patch.
  currentMinimumFrequency=lo;currentMaximumFrequency=hi;currentStep=increment;
  currentSsbStatus=sideband;setFrequency(constrain(f,lo,hi));
 }
};
AtsTuner radio;
Preferences prefs;
bool startupAbductCow=true;
constexpr const char* FIRMWARE_NAME="KALIMAN";
constexpr const char* FIRMWARE_VERSION="1.4";
constexpr const char* FIRMWARE_CREATOR="KO6EAI";
constexpr int POWER=15, AMP=10, MUTE=3, RESET=16, SDA_PIN=18, SCL_PIN=17;
constexpr int BL=38, ENC_A=2, ENC_B=1, BUTTON=21, BATTERY_PIN=4;
