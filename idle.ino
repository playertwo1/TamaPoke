// Lutas idle em rotas (Fase 5, docs/battle/IDLE.md; 10.C, docs/battle/fase10/F10-C-ENERGIA.md):
// estado no NVS "tpidle", reservas de energia em "tpidle"/"en", uma luta a cada 2 h com a placa
// ligada (sem lutas offline no boot) e o aviso do relatorio ao acordar.
// (pestaña de TamaPoke.ino: Arduino la une al final del principal; gyms.ino va antes)
#include "idle_battle.h"

IdleState gIdle;
TeamState gTeam;               // trio y reclutas (team.ino; aqui porque las pestañas van por orden)
bool idleShowReport = false;   // pinta el panel del relatorio en la pantalla principal
bool idleReportFake = false;   // IDLEREPORT: el panel con numeros de prueba (no se graba)
static bool idleDirty = false;
static bool energyDirty = false;
static uint32_t energyMonoLastMs = 0;
static uint32_t energyMonoRoutes = 0;  // segundos monotonicos acumulados sem RTC validado
static uint32_t energyMonoLazer = 0;

// 10.C: persiste gEnergy em NVS "tpidle"/"en" (devolve false se falhar)
bool energySave() {
  Preferences p;
  if (!p.begin(ENERGY_NVS_NS, false)) return false;
  uint8_t buf[sizeof(EnergyState)];
  const size_t n = energySaveBlob(gEnergy, buf, sizeof(buf));
  const bool ok = n == sizeof(EnergyState) && p.putBytes(ENERGY_NVS_KEY, buf, n) == n;
  p.end();
  if (ok) energyDirty = false;
  return ok;
}

// 10.C: carrega gEnergy de NVS "tpidle"/"en"; devolve true se houve migracao unica de save antigo
static bool energyLoad() {
  energyDefaults(gEnergy);
  Preferences p;
  if (!p.begin(ENERGY_NVS_NS, true)) return true;
  uint8_t buf[sizeof(EnergyState)];
  const size_t n = p.isKey(ENERGY_NVS_KEY) ? p.getBytesLength(ENERGY_NVS_KEY) : 0;
  bool migrated = true;
  if (n == sizeof(EnergyState) && p.getBytes(ENERGY_NVS_KEY, buf, n) == n) {
    energyLoadBlob(gEnergy, buf, n, &migrated);
  }
  p.end();
  return migrated;
}

// 10.C: relogio de parede ao segundo (rtcEpoch vivo, fallback para pet.lastSeenEpoch)
uint32_t energyClockNow() {
  const uint32_t e = rtcEpoch();
  return e ? e : pet.lastSeenEpoch;
}

// 10.C: atualiza a recarga de Rotas e Lazer (RTC validado ou tempo monotonico enquanto ligado)
void energySync() {
  const uint32_t nowMs = millis();
  if (!energyMonoLastMs) energyMonoLastMs = nowMs;
  const uint32_t dtS = (nowMs - energyMonoLastMs) / 1000u;
  if (dtS) energyMonoLastMs += dtS * 1000u;

  const EnergyState antes = gEnergy;
  const uint32_t now = energyClockNow();
  if (gEnergyClockOk && now) {
    energyTickAll(gEnergy, now);
  } else if (dtS) {
    energyTickMono(gEnergy.routes, dtS, energyMonoRoutes);
    energyTickMono(gEnergy.lazer, dtS, energyMonoLazer);
  }
  if (memcmp(&antes, &gEnergy, sizeof(gEnergy)) != 0) energyDirty = true;
}

// 10.C: zera o acumulador monotonico ao sair de cheia sem RTC validado (nova hora comeca ao gastar)
void energyNoteSpend(bool isLazer, bool wasFull) {
  if (!gEnergyClockOk && wasFull) {
    if (isLazer) { gEnergy.lazer.stamp = 0; energyMonoLazer = 0; }
    else { gEnergy.routes.stamp = 0; energyMonoRoutes = 0; }
  }
}

// 10.C: espera (s) ate caber `cost` na reserva (Rotas ou Lazer), considerando RTC ou monotonico
uint32_t energyPoolWaitSecs(bool isLazer, uint8_t cost) {
  const EnergyPool &pool = isLazer ? gEnergy.lazer : gEnergy.routes;
  const uint32_t now = energyClockNow();
  if (gEnergyClockOk && now) return energyWaitSecs(pool, cost, now);
  return energyWaitSecsMono(pool, cost, isLazer ? energyMonoLazer : energyMonoRoutes);
}

// 10.C: segundos ate a proxima recarga (+2) na reserva (Rotas ou Lazer)
uint32_t energyPoolNextSecs(bool isLazer) {
  const EnergyPool &pool = isLazer ? gEnergy.lazer : gEnergy.routes;
  const uint32_t now = energyClockNow();
  if (gEnergyClockOk && now) return energyNextTickSecs(pool, now);
  return energyNextTickSecsMono(pool, isLazer ? energyMonoLazer : energyMonoRoutes);
}

// 10.C: formata tempo ate a proxima recarga em mm:ss (< 1h) ou XhYYm (>= 1h)
void energyFormatNext(char *buf, size_t cap, uint32_t secs) {
  if (secs >= 3600u) {
    snprintf(buf, cap, "%uh%02um", (unsigned)(secs / 3600u), (unsigned)((secs % 3600u) / 60u));
  } else {
    snprintf(buf, cap, "%02u:%02u", (unsigned)(secs / 60u), (unsigned)(secs % 60u));
  }
}

// 10.C: toast padronizado de falta de energia (quanto falta e quando volta a caber)
void energyToastLack(bool isLazer, uint8_t cost) {
  static char msg[48];
  const EnergyPool &pool = isLazer ? gEnergy.lazer : gEnergy.routes;
  const uint8_t miss = energyMissing(pool, cost);
  const uint32_t wait = energyPoolWaitSecs(isLazer, cost);
  uint32_t mins = (wait + 59u) / 60u;
  if (mins == 0 && wait > 0) mins = 1;
  if (mins >= 60u) {
    snprintf(msg, sizeof(msg), T(S_EN_LACK_HM_FMT), (unsigned)miss, (unsigned)(mins / 60u), (unsigned)(mins % 60u));
  } else {
    snprintf(msg, sizeof(msg), T(S_EN_LACK_M_FMT), (unsigned)miss, (unsigned)mins);
  }
  toast(msg);
}

// 10.C: icone pequeno de raio (10x14) para badges de energia em Rotas e Lazer
void drawEnergyBolt(int x, int y, uint16_t col) {
  gfx->fillTriangle(x + 6, y, x, y + 8, x + 5, y + 8, col);
  gfx->fillTriangle(x + 4, y + 6, x + 10, y + 6, x + 3, y + 14, col);
}

// 10.C: mudanca de fuso/NTP ou primeira validacao do relogio apos boot sem RTC
void energyOnClockChange(uint32_t oldEpoch, uint32_t newEpoch, bool validated) {
  if (!newEpoch) return;
  energySync();
  if (gEnergyClockOk) {
    energyRebaseAll(gEnergy, oldEpoch, newEpoch);
  } else if (validated) {
    energyRevalidateAll(gEnergy, newEpoch, energyMonoRoutes, energyMonoLazer);
    energyMonoRoutes = energyMonoLazer = 0;
    gEnergyClockOk = true;
  }
  energySave();
}

static void idleLoad() {
  idleDefaults(gIdle);
  Preferences p;
  if (!p.begin("tpidle", true)) return;  // aun no existe: rota desligada
  IdleState s = {};
  const size_t n = p.isKey("st") ? p.getBytesLength("st") : 0;
  if (n == sizeof(s)) {
    if (p.getBytes("st", &s, sizeof(s)) == sizeof(s) && idleValid(s)) gIdle = s;
  } else if (n == IDLE_V1_SIZE) {  // formato v1 (antes da trilha): todas las regiones empiezan en el nodo 1
    uint8_t b[IDLE_V1_SIZE];
    if (p.getBytes("st", b, sizeof(b)) == sizeof(b) && idleMigrateV1(s, b) && idleValid(s)) gIdle = s;
  }
  const size_t routeBytes = p.isKey("rp") ? p.getBytesLength("rp") : 0;
  if (routeBytes == sizeof(gRouteProg)) {
    RouteProg rp = {};
    if (p.getBytes("rp", &rp, sizeof(rp)) == sizeof(rp) && routeProgValid(rp, TRAIL_LEN)) gRouteProg = rp;
  } else if (routeBytes == 9) {  // Piloto Kanto: 8 bytes de trilha e 1 byte de itens.
    uint8_t old[9];
    if (p.getBytes("rp", old, sizeof(old)) == sizeof(old)) {
      RouteProg rp = {};
      // O piloto usava apenas os cinco primeiros slots (IDs 16 a 20).
      memcpy(rp.trail, old, 5);
      rp.itemDone[0] = old[8] & 0x1f;
      if (routeProgValid(rp, TRAIL_LEN)) gRouteProg = rp;
    }
  }
  if (p.isKey("rt") && p.getBytesLength("rt") == sizeof(routeTeamDex)) p.getBytes("rt", routeTeamDex, sizeof(routeTeamDex));  // 10.A
  if (p.isKey("wx")) battleWxLoaded(p.getULong64("wx", 0));  // ultimo clima conocido (FASE6-EFEITOS.md 2.5)
  p.end();
}

void idleSave() {
  Preferences p;
  if (!p.begin("tpidle", false)) return;
  p.putBytes("st", &gIdle, sizeof(gIdle));
  p.putBytes("rp", &gRouteProg, sizeof(gRouteProg));  // 10.B
  if (gWxLastDirty && gIdle.region != IDLE_OFF) {  // solo con la ruta encendida
    p.putULong64("wx", battleWxToSave());
    battleWxSaved();
  }
  p.end();
  idleDirty = false;
}

// 10.A: guarda el equipo elegido de las Rotas (0,0 = automatico)
void routeTeamSave() {
  Preferences p;
  if (!p.begin("tpidle", false)) return;
  p.putBytes("rt", routeTeamDex, sizeof(routeTeamDex));
  p.end();
}

static bool idleEligible() {
  return !pet.isEgg() && !pet.vacant && pet.ceremony == CER_NONE && !pet.questAway() &&
         !pet.sick && gIdle.region < pet.unlockedRegions();
}

// el equipo (I4): el pet + 2 favoritos de la granja; sin bastantes, los de mas nivel
static void idleBuildPet(IdlePet &p) {
  p = {};
  p.eligible = idleEligible();
  p.energy = pet.energy;
  p.team[0] = petAthlete();
  p.levels[0] = pet.level();
  p.xp[0] = pet.xp;
  p.curve[0] = xpCurveOfDex(pet.speciesId);
  p.bonds[0] = pet.bond;
  p.petDex = pet.speciesId;
  p.wx = battleWxForIdle();
  p.farmOk = farmLoadOk();  // con la granja mal leida, ni trio ni reclutas (podrian pisar a alguien)
  if (p.farmOk) {
    p.tstate = &gTeam;
    memcpy(p.farmReg, pet.farmReg, sizeof(p.farmReg));
  }
  obFillPet(p);
  if (!farmReady()) return;
  RtCand cand[FARM_MAX + 8];
  int nc = farmCount() < FARM_MAX + 8 ? farmCount() : FARM_MAX + 8;
  for (int i = 0; i < nc; i++) cand[i] = { farmAt(i).speciesId, farmLevel(farmAt(i), pet.lastSeenEpoch), pet.isFav(farmAt(i).speciesId) };
  int pick[2];
  const int n = rtResolve(routeTeamDex, cand, nc, pet.speciesId, pick, &p.teamMissing);  // 10.A: el elegido o el automatico de siempre
  for (int k = 0; k < n; k++) {
    p.team[k + 1] = farmAthlete(pick[k], &p.bonds[k + 1]);
    p.levels[k + 1] = farmLevel(farmAt(pick[k]), pet.lastSeenEpoch);
    p.xp[k + 1] = farmAt(pick[k]).xp;
    p.curve[k + 1] = xpCurveOfDex(farmAt(pick[k]).speciesId);
  }
}

// el XP ganado por uno de la granja: a su ficha de la SD (leer, sumar, volver a escribir). Sin SD o con la ficha
// ilegible no se puede: ese XP se pierde (el pet y el estado idle no dependen de ello)
static void idleFarmXp(int16_t dex, uint32_t gain) {
  PetRec r;
  if (!gain || dex < 1 || !farmPeek(dex, r)) return;
  r.xp = xpAdd(xpCurveOfDex(dex), r.xp, gain);
  if (!farmPut(pet, r)) Serial.println("idle: no se pudo grabar el XP de uno de la granja");
}

// (8.21: la evolucion de los de la granja ya no es automatica: evo_scene.ino)

// lo ganado vuelve al pet (energia, entrenamiento, puntos, XP) y a los dos de la granja (XP, en la SD)
static void idleApply(IdlePet &p, uint32_t points) {
  for (int k = 1; k < 3; ++k) {  // la SD antes que la NVS (orden de grabacion I8)
    if (p.team[k].dex < 1) continue;
    idleFarmXp(p.team[k].dex, p.xpGain[k]);
    p.xpGain[k] = 0;
    // 8.21: ya no evolucionan solos: el icono de la granja deja al dueño elegir el momento (evo_scene.ino)
  }
  if (p.xpGain[0]) pet.addXp(p.xpGain[0]);
  p.xpGain[0] = 0;
  // 10.C: lutas de rota debitam da reserva gEnergy.routes, nunca de pet.energy
  for (int k = 0; k < IDLE_ITEM_KINDS; k++) {  // los objetos de los nodos de item y del lider (FASE6-MAPA.md)
    const uint8_t it = IDLE_ITEM_ID[k];
    if (p.itemGain[k]) pet.bag[it] = (uint16_t)min<int>(999, pet.bag[it] + p.itemGain[k]);
    p.itemGain[k] = 0;
  }
  if (p.eggGain) pet.bag[ITEM_EGG_COMMON] = (uint16_t)min<int>(999, pet.bag[ITEM_EGG_COMMON] + p.eggGain);
  p.eggGain = 0;
  pet.trAtk = p.team[0].trAtk;
  pet.trDef = p.team[0].trDef;
  pet.trSpe = p.team[0].trSpe;
  if (points) pet.earn((int32_t)points, PT_REWARD);
  pet.markDirty();
}

// setup: tras pet.syncClock(e). rtcValid = rtcEpoch() era valido antes de sembrar
void idleBoot(uint32_t e, bool rtcValid) {
  idleLoad();
  const bool enMigrated = energyLoad();
  vsBoot();
  teamLoad();  // migracion de routeLv incluida: antes de cualquier lucha (team.ino)
  obBoot();
  gEnergyClockOk = rtcValid && e != 0;
  energyMonoLastMs = millis();
  energyMonoRoutes = energyMonoLazer = 0;

  const EnergyState enAntes = gEnergy;
  if (gEnergyClockOk) {
    energyBoot(gEnergy.routes, e);  // >30 dias desligada: enche ate o teto; relogio que voltou: reancora
    energyBoot(gEnergy.lazer, e);
    energyTickAll(gEnergy, e);  // recarga offline da reserva ate o teto (sem lutas offline)
  }
  if (enMigrated || memcmp(&enAntes, &gEnergy, sizeof(gEnergy)) != 0) energySave();

  if (!e) return;
  teamStarterTick(e);  // el trio llega no boot se pendente
  // 10.C (D3): SEM lutas offline. Descarta todos os horarios vencidos e agenda so o proximo futuro.
  if (idleDiscardOverdue(gIdle, e)) idleSave();
  teamSave();
  pet.flushSave();
  if (idleReportPending(gIdle)) idleShowReport = true;
  Serial.printf("idle: rota=%u nv=%u proxima=%lu energia=%u/%u lazer=%u/%u rtc=%d\n", gIdle.region,
                gIdle.routeLv, (unsigned long)gIdle.nextAt, (unsigned)gEnergy.routes.cur,
                (unsigned)gEnergy.routes.cap, (unsigned)gEnergy.lazer.cur,
                (unsigned)gEnergy.lazer.cap, (int)gEnergyClockOk);
}

// loop: cada 60 s, recarrega reservas e roda no maximo 1 luta na cadencia de 2 h; aviso ao acordar
void idleLoop(uint32_t nowMs) {
  const bool asleep = screenOff || dimStage > 0;
  static bool wasAsleep = false;
  if (wasAsleep && !asleep) {
    if (idleReportPending(gIdle)) idleShowReport = true;
    obNotice();
  }
  wasAsleep = asleep;

  static uint32_t last = 0;
  if (nowMs - last >= 60000) {
    last = nowMs;
    energySync();
    const uint32_t now = pet.lastSeenEpoch;
    teamLoop(now);  // el trio de un save nuevo (team.ino)
    obLoop();
    obNotice();
    battleWxNote(now);  // recordar el tiempo en vivo para la ruta sin red
    if (gWxLastDirty && gIdle.region != IDLE_OFF) idleDirty = true;
    if (idleSkipJump(gIdle, now)) {
      Serial.println("idle: el reloj salto, horarios descartados");
      idleDirty = true;
    } else if (gIdle.region < REGION_COUNT && gIdle.nextAt && now >= gIdle.nextAt &&
               mainScreenFree()) {  // con la granja o una lista abierta, el recluta esperaria
      IdlePet p;
      idleBuildPet(p);
      uint32_t points = 0;
      IdleState antes = gIdle;
      const EnergyPool enAntes = gEnergy.routes;
      const bool wasFull = gEnergy.routes.cur >= gEnergy.routes.cap;
      if (idleAdvance(gIdle, p, gEnergy.routes, now, &points, gEnergyClockOk)) {
        energyNoteSpend(false, wasFull);
        idleApply(p, points);  // el pet se graba con su autoguardado (pendingSave)
        Serial.printf("idle: lucha nv=%u pts=%lu energia=%u/%u\n", gIdle.routeLv,
                      (unsigned long)points, (unsigned)gEnergy.routes.cur, (unsigned)gEnergy.routes.cap);
      }
      if (memcmp(&enAntes, &gEnergy.routes, sizeof(enAntes)) != 0) energyDirty = true;
      if (memcmp(&antes, &gIdle, sizeof(gIdle)) != 0) idleDirty = true;
      if (p.nRec) {  // un recluta: a la granja y todo a la NVS ya (idle antes que team, que el pet)
        teamCommitRecruits(p, now);
        energySave();
        idleSave();
        teamSave();
        pet.flushSave();
      }
    }
  }
  // como el autoguardado del pet: solo con la pantalla atenuada/apagada o durmiendo (la
  // escritura congela ~1 s); el estado idle antes que el pet (I8)
  if (screenOff || dimStage >= 1 || pet.sleeping) {
    if (idleDirty) idleSave();
    if (energyDirty) energySave();
    vsLoopFlush();
  }
}

// ---------- para la UI (ginasios y panel del relatorio) ----------

uint8_t idleRouteRegion() { return gIdle.region; }  // IDLE_OFF = apagada
uint8_t idleRouteLevel() { return gIdle.routeLv; }

// enciende la ruta de esa region, o la apaga si ya era esa; false si no hay hora en el RTC
bool idleToggleRoute(uint8_t region) {
  if (gIdle.region == region) {
    idleDisable(gIdle);
  } else {
    if (!pet.lastSeenEpoch) return false;
    idleEnable(gIdle, region, pet.lastSeenEpoch);
  }
  idleSave();
  return true;
}

// lo que ensena el panel (IDLEREPORT: numeros de prueba)
const IdleState &idleReportState() {
  static IdleState fake;
  if (!idleReportFake) return gIdle;
  fake = gIdle;
  if (fake.region == IDLE_OFF) fake.region = 0;
  fake.repFights = 12;
  fake.repWins = 9;
  fake.repPoints = 31;
  fake.repTrain[0] = fake.repTrain[1] = 2;
  fake.repTrain[2] = 2;
  fake.repItems = 2;
  fake.repLeaders = 1;
  return fake;
}

void idleCloseReport() {
  idleShowReport = false;
  if (idleReportFake) {
    idleReportFake = false;
    return;
  }
  idleReportClear(gIdle);
  idleSave();
}

// consola: IDLE, IDLESIM h, IDLEREPORT
void idleConsole(const String &line) {
  if (line == "IDLE") {
    energySync();
    Serial.printf("idle: rota=%u nv=%u nodo=%u vuelta=%u racha=%d proxima=%lu ahora=%lu dia=%lu hoy=%u tr_hoy=%u "
                  "rep=%u/%u pts=%u tr=%u/%u/%u items=%u lideres=%u en=%u/%u lz=%u/%u\n",
                  gIdle.region, gIdle.routeLv, trailNode(gIdle, gIdle.region) + 1u, trailLap(gIdle, gIdle.region), gIdle.streak, (unsigned long)gIdle.nextAt,
                  (unsigned long)pet.lastSeenEpoch, (unsigned long)gIdle.day, gIdle.foughtToday,
                  gIdle.trainToday, gIdle.repWins, gIdle.repFights, gIdle.repPoints,
                  gIdle.repTrain[0], gIdle.repTrain[1], gIdle.repTrain[2], gIdle.repItems, gIdle.repLeaders,
                  (unsigned)gEnergy.routes.cur, (unsigned)gEnergy.routes.cap,
                  (unsigned)gEnergy.lazer.cur, (unsigned)gEnergy.lazer.cap);
  } else if (line.startsWith("IDLESIM ")) {  // h horas ligada (1 luta a cada 2h), sobre copias (no graba)
    const uint32_t h = (uint32_t)line.substring(8).toInt();
    IdleState s = gIdle;
    EnergyPool en = gEnergy.routes;
    const uint32_t now = pet.lastSeenEpoch;
    if (s.region == IDLE_OFF) idleEnable(s, 0, now);  // sin ruta: Kanto, para probar
    else s.nextAt = now + IDLE_INTERVAL_S;
    idleReportClear(s);
    IdlePet p;
    idleBuildPet(p);
    p.tstate = nullptr;  // la simulacion no recluta: gastaria el tope de verdad
    Serial.printf("idlesim: apto=%d huevo=%d vacio=%d ceremonia=%u expedicion=%d enfermo=%d "
                  "regiones=%u equipo=%d/%d/%d nv=%u/%u/%u en=%u/%u\n",
                  p.eligible, pet.isEgg(), pet.vacant, pet.ceremony, pet.questAway(), pet.sick,
                  pet.unlockedRegions(), p.team[0].dex, p.team[1].dex, p.team[2].dex, p.levels[0],
                  p.levels[1], p.levels[2], (unsigned)en.cur, (unsigned)en.cap);
    p.eligible = true;  // simulacion: como si estuviera apto (el estado real va en la linea de arriba)
    uint32_t points = 0;
    const uint32_t t0 = millis();
    uint16_t n = 0;
    const uint32_t fim = now + h * 3600u;
    for (uint32_t t = s.nextAt; t <= fim; t += IDLE_INTERVAL_S) {
      n += idleAdvance(s, p, en, t, &points);
    }
    Serial.printf("idlesim %luh: luchas=%u victorias=%u pts=%lu tr=+%u/+%u/+%u nv=%u en=%u/%u ms=%lu\n",
                  (unsigned long)h, n, s.repWins, (unsigned long)points, s.repTrain[0],
                  s.repTrain[1], s.repTrain[2], s.routeLv, (unsigned)en.cur, (unsigned)en.cap,
                  (unsigned long)(millis() - t0));
  } else if (line.startsWith("IDLETRAIL ")) {  // IDLETRAIL r n [volta]: pone la trilla de la region r en el nodo n (1..10), de prueba
    const int r = line.substring(10).toInt();
    const int sp = line.indexOf(' ', 10);
    const int n = sp > 0 ? line.substring(sp + 1).toInt() : 1;
    const int sp2 = sp > 0 ? line.indexOf(' ', sp + 1) : -1;
    const int lap = sp2 > 0 ? line.substring(sp2 + 1).toInt() : 0;
    if (r >= 0 && r < REGION_COUNT && n >= 1 && n <= TRAIL_LEN) trailSet(gIdle, r, n - 1, lap);
    Serial.printf("trilha region %d: nodo %u vuelta %u\n", r, trailNode(gIdle, r) + 1u, trailLap(gIdle, r));
  } else if (line == "IDLEREPORT") {
    idleReportFake = true;
    idleShowReport = true;
    wakeUI();
  }
  Serial.println("DONE");
}
