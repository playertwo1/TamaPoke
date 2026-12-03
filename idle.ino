// Lutas idle em rotas (Fase 5, docs/battle/IDLE.md): estado no NVS "tpidle", recuperacao pelo
// RTC no boot, uma luta a cada 2 h com a placa ligada e o aviso do relatorio ao acordar.
// (pestaña de TamaPoke.ino: Arduino la une al final del principal; gyms.ino va antes)
#include "idle_battle.h"

IdleState gIdle;
TeamState gTeam;               // trio y reclutas (team.ino; aqui porque las pestañas van por orden)
bool idleShowReport = false;   // pinta el panel del relatorio en la pantalla principal
bool idleReportFake = false;   // IDLEREPORT: el panel con numeros de prueba (no se graba)
static bool idleDirty = false;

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
  if (p.isKey("wx")) battleWxLoaded(p.getULong64("wx", 0));  // ultimo clima conocido (FASE6-EFEITOS.md 2.5)
  p.end();
}

void idleSave() {
  Preferences p;
  if (!p.begin("tpidle", false)) return;
  p.putBytes("st", &gIdle, sizeof(gIdle));
  if (gWxLastDirty && gIdle.region != IDLE_OFF) {  // solo con la ruta encendida
    p.putULong64("wx", battleWxToSave());
    battleWxSaved();
  }
  p.end();
  idleDirty = false;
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
  if (!farmReady()) return;
  int pick[2] = { -1, -1 }, n = 0;
  for (int i = 0; i < farmCount() && n < 2; i++)
    if (pet.isFav(farmAt(i).speciesId)) pick[n++] = i;
  while (n < 2) {
    int best = -1, bestLv = -1;
    for (int i = 0; i < farmCount(); i++) {
      if (i == pick[0] || i == pick[1]) continue;
      int lv = farmLevel(farmAt(i), pet.lastSeenEpoch);
      if (lv > bestLv) {
        best = i;
        bestLv = lv;
      }
    }
    if (best < 0) break;
    pick[n++] = best;
  }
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

// uno de la granja que llego a su nivel de evolucion evoluciona en su ficha (XP.md): cambia la especie, conserva
// todo lo demas (XP, genes, entrenamiento). Se llama al FINAL de las luchas, porque la granja va ordenada por
// especie y evolucionar mueve los indices. Deja el cambio para el aviso del resultado.
static bool idleFarmEvolve(int16_t dex) {
  PetRec r;
  if (dex < 1 || dex > DEX_COUNT || !DEX_TBL[dex].evolvesTo || !farmPeek(dex, r)) return false;
  if (xpLevelOf(xpCurveOfDex(dex), r.xp) < DEX_TBL[dex].evolveLevel) return false;
  const int16_t to = evoPickTarget(pet, dex, r.bond);
  if (!to || !farmTake(pet, dex, r)) return false;
  r.speciesId = to;
  if (r.evoCount < 255) ++r.evoCount;
  if (!farmPut(pet, r)) {  // no se pudo: que no se pierda el bicho, vuelve como estaba
    r.speciesId = dex;
    farmPut(pet, r);
    return false;
  }
  pet.registerSpecies(to, r.shiny);
  gyEvoFrom = dex;
  gyEvoTo = to;
  pet.markDirty();
  return true;
}

// lo ganado vuelve al pet (energia, entrenamiento, puntos, XP) y a los dos de la granja (XP, en la SD)
static void idleApply(IdlePet &p, uint32_t points) {
  for (int k = 1; k < 3; ++k) {  // la SD antes que la NVS (orden de grabacion I8)
    if (p.team[k].dex < 1) continue;
    idleFarmXp(p.team[k].dex, p.xpGain[k]);
    p.xpGain[k] = 0;
    idleFarmEvolve(p.team[k].dex);
  }
  if (p.xpGain[0]) pet.addXp(p.xpGain[0]);
  p.xpGain[0] = 0;
  pet.energy = p.energy;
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

// setup: tras pet.syncClock(e). seenBefore = pet.savedEpoch() leido ANTES de syncClock
void idleBoot(uint32_t e, uint32_t seenBefore) {
  idleLoad();
  teamLoad();  // migracion de routeLv incluida: antes de cualquier lucha (team.ino)
  if (!e) return;
  teamStarterTick(e);  // el trio llega antes de recuperar lo que paso apagada
  const bool offline = seenBefore && e >= seenBefore + IDLE_OFFLINE_MIN_S;
  IdlePet p;
  idleBuildPet(p);
  IdleState antes = gIdle;
  uint32_t points = 0;
  uint16_t n = idleAdvance(gIdle, p, e, offline, IDLE_CATCHUP_MAX, &points);
  teamCommitRecruits(p, e);  // los reclutas, a la granja (SD) antes de grabar nada
  if (memcmp(&antes, &gIdle, sizeof(gIdle))) idleSave();  // primero el estado idle (I8)...
  teamSave();  // ...luego el de los reclutas...
  if (n) idleApply(p, points);
  pet.flushSave();  // ...y despues el pet (idleApply, el trio y los reclutas lo marcaron)
  if (idleReportPending(gIdle)) idleShowReport = true;
  Serial.printf("idle: rota=%u nv=%u luchas=%u pts=%lu offline=%d proxima=%lu\n", gIdle.region,
                gIdle.routeLv, n, (unsigned long)points, offline, (unsigned long)gIdle.nextAt);
}

// loop: cada 60 s, una lucha como mucho; el aviso al despertar la pantalla
void idleLoop(uint32_t nowMs) {
  const bool asleep = screenOff || dimStage > 0;
  static bool wasAsleep = false;
  if (wasAsleep && !asleep && idleReportPending(gIdle)) idleShowReport = true;
  wasAsleep = asleep;

  static uint32_t last = 0;
  if (nowMs - last >= 60000) {
    last = nowMs;
    const uint32_t now = pet.lastSeenEpoch;
    teamLoop(now);  // el trio de un save nuevo (team.ino)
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
      if (idleAdvance(gIdle, p, now, false, 1, &points)) {
        idleApply(p, points);  // el pet se graba con su autoguardado (pendingSave)
        Serial.printf("idle: lucha nv=%u pts=%lu energia=%u\n", gIdle.routeLv,
                      (unsigned long)points, pet.energy);
      }
      if (memcmp(&antes, &gIdle, sizeof(gIdle))) idleDirty = true;
      if (p.nRec) {  // un recluta: a la granja y todo a la NVS ya (idle antes que team, que el pet)
        teamCommitRecruits(p, now);
        idleSave();
        teamSave();
        pet.flushSave();
      }
    }
  }
  // como el autoguardado del pet: solo con la pantalla atenuada/apagada o durmiendo (la
  // escritura congela ~1 s); el estado idle antes que el pet (I8)
  if (idleDirty && (screenOff || dimStage >= 1 || pet.sleeping)) idleSave();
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
    Serial.printf("idle: rota=%u nv=%u nodo=%u vuelta=%u racha=%d proxima=%lu ahora=%lu dia=%lu hoy=%u tr_hoy=%u "
                  "rep=%u/%u pts=%u tr=%u/%u/%u items=%u lideres=%u\n",
                  gIdle.region, gIdle.routeLv, trailNode(gIdle, gIdle.region) + 1u, trailLap(gIdle, gIdle.region), gIdle.streak, (unsigned long)gIdle.nextAt,
                  (unsigned long)pet.lastSeenEpoch, (unsigned long)gIdle.day, gIdle.foughtToday,
                  gIdle.trainToday, gIdle.repWins, gIdle.repFights, gIdle.repPoints,
                  gIdle.repTrain[0], gIdle.repTrain[1], gIdle.repTrain[2], gIdle.repItems, gIdle.repLeaders);
  } else if (line.startsWith("IDLESIM ")) {  // h horas apagada, sobre copias (no graba)
    const uint32_t h = (uint32_t)line.substring(8).toInt();
    IdleState s = gIdle;
    const uint32_t now = pet.lastSeenEpoch;
    if (s.region == IDLE_OFF) idleEnable(s, 0, now);  // sin ruta: Kanto, para probar
    else s.nextAt = now + IDLE_INTERVAL_S;
    idleReportClear(s);
    IdlePet p;
    idleBuildPet(p);
    p.tstate = nullptr;  // la simulacion no recluta: gastaria el tope de verdad
    Serial.printf("idlesim: apto=%d huevo=%d vacio=%d ceremonia=%u expedicion=%d enfermo=%d "
                  "regiones=%u equipo=%d/%d/%d nv=%u/%u/%u\n",
                  p.eligible, pet.isEgg(), pet.vacant, pet.ceremony, pet.questAway(), pet.sick,
                  pet.unlockedRegions(), p.team[0].dex, p.team[1].dex, p.team[2].dex, p.levels[0],
                  p.levels[1], p.levels[2]);
    p.eligible = true;  // simulacion: como si estuviera apto (el estado real va en la linea de arriba)
    uint32_t points = 0;
    const uint32_t t0 = millis();
    uint16_t n = idleAdvance(s, p, now + h * 3600, true, IDLE_CATCHUP_MAX, &points);
    Serial.printf("idlesim %luh: luchas=%u victorias=%u pts=%lu tr=+%u/+%u/+%u nv=%u ms=%lu\n",
                  (unsigned long)h, n, s.repWins, (unsigned long)points, s.repTrain[0],
                  s.repTrain[1], s.repTrain[2], s.routeLv, (unsigned long)(millis() - t0));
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
