// Las piezas de la placa que el simulador deja siempre apagadas: audio, Wi-Fi, correo,
// "见面" (ESP-NOW), pasos del movil, copia de seguridad y bateria. Cada funcion cumple el
// contrato de su cabecera (audio.h, wifisync.h, link.h, mailbox.h, phonesteps.h, backup.h,
// rtcbat.h) con "no hay": las pantallas ven una placa sin radio, sin bateria y sin sonido.
// El RTC (rtcEpoch) no es un stub: sigue el reloj del PC y se puede adelantar (simClockSkip).
#include <Arduino.h>
#include <time.h>
#include "audio.h"
#include "backup.h"
#include "link.h"
#include "mailbox.h"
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
bool voicePlay(int16_t *, uint32_t) { return false; }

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
bool chessSync(Pet &, ChessReport &) { return false; }
uint32_t chessSyncDay() { return 0; }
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

// ---- "见面" (ESP-NOW): ninguna otra placa cerca ----
static LinkPeer sNoPeer = {};
static LinkFriend sNoFriend = {};
static LinkPair sNoPair;
bool linkStart(uint32_t) { return false; }
void linkStop() {}
bool linkActive() { return false; }
void linkLoop(uint32_t) {}
void linkSetSelf(int16_t, bool, uint16_t) {}
void linkTouch() {}
uint64_t linkSelfId() { return 1; }
uint8_t linkNearbyCount() { return 0; }
const LinkPeer &linkNearby(uint8_t) { return sNoPeer; }
bool linkPeerSameMajor(const LinkPeer &) { return false; }
uint8_t linkFriendCount() { return 0; }
void linkFriendsLoad() {}
const LinkFriend &linkFriendAt(uint8_t) { return sNoFriend; }
bool linkFriendRam(uint8_t) { return false; }
bool linkForget(uint8_t) { return false; }
uint8_t linkPairAsk(uint64_t) { return LINK_ASK_GONE; }
void linkPairAnswer(bool) {}
const LinkPair &linkPairing() { return sNoPair; }
int linkPairNearby() { return -1; }
const char *linkPairName() { return ""; }
void linkPairClear() {}
void linkSetGameHandler(LinkGameFn) {}
bool linkSendGame(uint8_t, uint8_t, const uint8_t *, uint16_t, bool) { return false; }
int linkFriendNearby(uint8_t) { return -1; }
bool linkFriendTakeDay(uint8_t, uint8_t) { return false; }
void linkInfo() { Serial.println("sim: sin radio"); }
bool linkPairTest() { return false; }
bool linkPingTest(uint16_t, uint16_t) { return false; }
void linkSetVersion(uint8_t, uint8_t) {}

// ---- correo con amigos ----
void mailBegin() {}
void mailTick(uint32_t) {}
void mailRefreshFriends() {}
void mailMyBox(MailBox &b) { memset(&b, 0, sizeof b); }
bool mailBoxFromWire(const uint8_t *, size_t, MailBox &) { return false; }
size_t mailBoxToWire(const MailBox &, uint8_t *, size_t) { return 0; }
void mailSetFriendBox(uint64_t, const MailBox &) {}
bool mailFriendReady(uint64_t) { return false; }
bool mailSend(uint64_t, MailMsg) { return false; }
uint8_t mailOutCount(uint64_t) { return 0; }
bool mailPeekArrival(MailMsg &) { return false; }
void mailPopArrival() {}
bool mailFakeArrival(const MailMsg &) { return false; }
bool mailTakeRefund(uint8_t &) { return false; }
void mailSyncSoon() {}
void mailSyncCancel() {}
bool mailSyncDue(bool) { return false; }
bool mailSyncWanted() { return false; }
void mailNetSync() {}
uint64_t mailSelf() { return 1; }
void mailInfo() { Serial.println("sim: sin red"); }
void mailLock() {}
void mailUnlock() {}
