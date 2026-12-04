// Las piezas de la placa que el simulador deja siempre apagadas: audio, Wi-Fi, correo,
// "Meet" (ESP-NOW), pasos del movil, copia de seguridad y bateria. Cada funcion cumple el
// contrato de su cabecera (audio.h, wifisync.h, link.h, mailbox.h, phonesteps.h, backup.h,
// rtcbat.h) con "no hay": las pantallas ven una placa sin radio, sin bateria y sin sonido.
// El RTC (rtcEpoch) no es un stub: sigue el reloj del PC y se puede adelantar (simClockSkip).
#include <Arduino.h>
#include <time.h>
#include "audio.h"
#include "backup.h"
#include "phonesteps.h"
#include "rtcbat.h"
#include "wifisync.h"
#include "sim.h"

// ---- audio ----
static bool sAudioOn = true;
static uint8_t sVol = 0;
void audioBegin() {}
void sfxPlay(uint8_t) {}
void audioSetEnabled(bool on) { sAudioOn = on; }
bool audioEnabled() { return sAudioOn; }
void audioSetVolume(uint8_t level) { sVol = level; }
uint8_t audioVolume() { return sVol; }
void audioSetSleeping(bool) {}
bool audioBusy() { return false; }
void audioSetIdle(bool) {}

// ---- reloj (RTC): epoch "de pared" = hora local del PC como si fuera UTC, mas lo adelantado ----
static int64_t sSkipSecs = 0;
void simClockSkip(int64_t secs) { sSkipSecs += secs; }
static uint32_t pcWall() {
  time_t t = time(nullptr);
  struct tm lt;
#ifdef _WIN32
  localtime_s(&lt, &t);
#else
  localtime_r(&t, &lt);
#endif
  struct tm gm = lt;
  gm.tm_isdst = 0;
#ifdef _WIN32
  return (uint32_t)(_mkgmtime(&gm) + sSkipSecs);
#else
  return (uint32_t)(timegm(&gm) + sSkipSecs);
#endif
}
static int64_t sSetOffset = 0;  // lo que movio rtcSetEpoch (consola TIME / RTCSET)
bool rtcBegin() { return true; }
uint32_t rtcEpoch() { return (uint32_t)((int64_t)pcWall() + sSetOffset); }
void rtcSetEpoch(uint32_t e) { sSetOffset += (int64_t)e - (int64_t)rtcEpoch(); }
void simClockSkipTo(int secOfDay) {  // siempre hacia delante: si ya es esa hora (o pasada), la de manana
  int64_t d = (int64_t)secOfDay - (int64_t)(rtcEpoch() % 86400);
  if (d <= 0) d += 86400;
  sSkipSecs += d;
}

// ---- bateria / PMU: sin bateria, con USB ----
bool batBegin() { return false; }
void pmuEnablePanel() {}
void batSetPollMs(uint32_t) {}
int batPercent() { return -1; }
bool batCharging() { return false; }
int batMillivolts() { return 0; }
bool batShouldShutdown() { return false; }
void batPowerOff() { exit(0); }
bool usbPresent() { return true; }
bool usbPresentNow() { return true; }
void pwrSetup() {}
bool pwrShortPressed() { return simTakePwrPress(); }
void powerBootLog(uint32_t) {}
void powerReport() { Serial.println("sim: sin PMU"); }

// ---- Wi-Fi / red ----
bool wifiHasCreds() { return false; }
void wifiPortalStart(bool) {}
bool wifiPortalActive() { return false; }
bool wifiPortalLoop() { return false; }
bool wifiPortalEasy() { return false; }
void wifiPortalStop() {}
void netBegin() {}
void netRadioTake() {}
void netRadioGive() {}
void netSetUsb(bool) {}
void netSetAwake(bool) {}
bool netRadioOn() { return false; }
bool netSleepTake() { return true; }
void netSleepGive() {}
Weather weatherNow() { return Weather(); }
void weatherRefresh() {}
bool netTimeTake(uint32_t &) { return false; }
uint8_t netPlaceNews() { return 0; }
bool mcpConfigured() { return false; }
bool mcpOnline() { return false; }
uint32_t netStackFree() { return 0; }
bool netTakeCommand(NetCmd &) { return false; }
void netGiveResult(uint32_t, const char *) {}

// ---- pasos del movil ----
void phoneStepsLoop() {}
void phoneStepsStop() {}
bool phoneStepsOn() { return false; }
bool phoneStepsTake(uint32_t &) { return false; }
bool phoneHockeyTake(uint16_t &) { return false; }
bool phoneRewardTake(uint8_t &) { return false; }
uint16_t phoneStepsCode() { return 0; }

// ---- copia de seguridad ----
bool backupSave(uint32_t) { return false; }
bool backupInfo(uint32_t &) { return false; }
bool backupRestore() { return false; }
bool backupPetRec(PetRec &, uint32_t) { return false; }
