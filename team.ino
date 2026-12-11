// Time inicial de 3 y reclutas de la ruta (docs/battle/TEAM.md): estado en la NVS "tpteam", el trio
// al arrancar, los reclutas a la granja y la cola de celebraciones. gTeam vive en idle.ino (las
// pestañas se unen en orden alfabetico: idle.ino va antes y lo necesita).
// (pestaña de TamaPoke.ino: Arduino la une al final del principal)

static TeamState teamOnDisk;  // lo ultimo grabado: solo se graba si cambio

void teamSave() {
  if (!memcmp(&teamOnDisk, &gTeam, sizeof(gTeam))) return;
  Preferences p;
  if (!p.begin("tpteam", false)) return;
  const size_t n = p.putBytes("st", &gTeam, sizeof(gTeam));
  p.end();
  if (n == sizeof(gTeam)) teamOnDisk = gTeam;  // si fallo (NVS llena), se reintenta
}

// Lee tpteam. Sin blob valido (save de antes de esta etapa o copia vieja) es una migracion:
// routeLv de la ruta pasa a ser al menos IDLE_ROUTE_START y se graba tpidle ANTES que tpteam;
// asi, si la placa cae entre los dos, la migracion se repite sin dañar nada (idempotente).
// Llamar tras idleLoad y antes de cualquier lucha.
void teamLoad() {
  TeamState s = {};
  bool ok = false;
  Preferences p;
  if (p.begin("tpteam", true)) {
    ok = p.isKey("st") && p.getBytesLength("st") == sizeof(s) &&
         p.getBytes("st", &s, sizeof(s)) == sizeof(s) && teamValid(s);
    p.end();
  }
  if (ok) {
    gTeam = s;
    teamOnDisk = s;
    return;
  }
  teamDefaults(gTeam);
  memset(&teamOnDisk, 0xFF, sizeof(teamOnDisk));  // fuerza la primera grabacion
  if (gIdle.routeLv < IDLE_ROUTE_START) {
    gIdle.routeLv = IDLE_ROUTE_START;
    gIdle.streak = 0;
  }
  idleSave();
  teamSave();
  Serial.println("team: migrado (routeLv >= 3)");
}

// el Pokemon entra en la granja con la ficha de teamMakeRec; false si no se pudo guardar
static bool teamAdmit(int16_t dex, uint8_t level, uint8_t kind, uint32_t now, uint8_t special) {
  if (pet.inFarm(dex)) return false;  // farmPut pisaria al que ya esta
  if (farmFull()) return false;       // 9.A: sin sitio, no entran reclutas (el dueño no pierde a nadie)
  PetRec r;
  const uint32_t seed = idleHash(now ^ ((uint32_t)dex << 12));
  teamMakeRec(r, dex, level, seed, now);
  if (special & TEAM_SP_OUTBREAK) teamMakeSpecial(r, seed ^ 0x9E3779B9u);
  if (!farmPut(pet, r)) {
    Serial.printf("team: no se pudo guardar %d en la granja\n", dex);
    return false;
  }
  pet.registerSpecies(dex, r.shiny);  // lo mismo que haria farmLoaded en el proximo arranque
  pet.markDirty();
  teamPush(gTeam, dex, level, kind);
  Serial.printf("team: %s %d nv=%u entra en la granja\n", kind == TEAM_KIND_STARTER ? "trio" : "recluta",
                dex, level);
  return true;
}

// Zona Safari (docs/battle/LAZER.md): como un recluta, pero sin tocar el tope de la semana de la ruta (recAt)
// y con su propio tope en el pet. La ficha a la SD y la celebracion en tpteam; el pet lo graba quien llama.
bool teamSafariAdmit(int16_t dex, uint8_t level, uint32_t now) {
  if (!farmLoadOk() || !teamAdmit(dex, level, TEAM_KIND_RECRUIT, now, 0)) return false;
  teamSave();
  return true;
}

// El trio (D12): una vez, con pet vivo y la granja leida bien; completa la granja hasta 2.
void teamStarterTick(uint32_t now) {
  static uint32_t failedAt = 0;  // tras un fallo de la SD no se insiste cada minuto
  if (!now || (failedAt && now < failedAt + 1800) || !mainScreenFree() || pet.ceremony ||
      !teamStarterDue(gTeam, !pet.isEgg() && !pet.vacant && pet.speciesId >= 1, farmLoadOk()))
    return;  // con la granja o una lista abierta no entra nadie: se moverian sus indices
  const int need = 2 - farmCount();
  if (need > 0) {
    // semilla fija por save (del individuo, no de la tirada): reiniciar no cambia el trio
    const uint32_t seed = idleHash(pet.bornEpoch ^ ((uint32_t)pet.speciesId * 2654435761u)) | 1u;
    int16_t pick[2];
    const int n = teamStarters(seed, pet.speciesId, pet.farmReg, pick);
    const uint8_t lv = (uint8_t)pet.level();
    bool failed = false;
    for (int i = 0; i < n && i < need; ++i)
      if (!teamAdmit(pick[i], lv, TEAM_KIND_STARTER, now, 0)) failed = true;
    if (failed) {
      failedAt = now;
      teamSave();  // lo que si entro (y su celebracion); el trio sigue pendiente
      return;
    }
    gTeam.seed = seed;
  }
  gTeam.starterDone = 1;
  teamSave();
}

// Tras idleAdvance: los reclutas de p.rec[] entran en la granja (SD primero). El que llame graba
// despues idleSave, teamSave y el pet, en ese orden (docs/battle/TEAM.md, "Gravacion y orden").
void teamCommitRecruits(IdlePet &p, uint32_t now) {
  for (int i = 0; i < p.nRec; ++i) {
    if (teamAdmit(p.rec[i].dex, p.rec[i].level, p.rec[i].kind, now, p.rec[i].special) &&
        (p.rec[i].special & TEAM_SP_BONUS)) {
      obBonusTaken();
    }
  }
  p.nRec = 0;
}

// loop (cada 60 s desde idleLoop): el trio de un save nuevo, en cuanto sale el primer pet
void teamLoop(uint32_t now) { teamStarterTick(now); }

// ---------- consola: TEAM, TEAM RESET ----------
void teamConsole(const String &line) {
  if (line.startsWith("TEAM CELEB")) {  // TEAM CELEB [dex [0 trio | 1 recluta]]: la animacion de prueba
    int dex = 25, kind = 1;
    sscanf(line.c_str(), "TEAM CELEB %d %d", &dex, &kind);
    teamCelebFake((int16_t)dex, (uint8_t)kind);
  } else if (line == "TEAM RESET") {  // solo para pruebas: el trio vuelve a ser posible
    gTeam.starterDone = 0;
    teamSave();
  }
  Serial.printf("team: trio=%u pend=%u recientes=%u granja=%d ok=%d recAt=%lu/%lu/%lu\n",
                gTeam.starterDone, gTeam.pendN, teamRecentCount(gTeam, pet.lastSeenEpoch),
                farmCount(), farmLoadOk(), (unsigned long)gTeam.recAt[0],
                (unsigned long)gTeam.recAt[1], (unsigned long)gTeam.recAt[2]);
  Serial.printf("  visible=%d pantalla=%d dim=%u libre=%d ceremonia=%u evol=%d\n", teamCelebVisible(), !screenOff,
                dimStage, mainScreenFree(), pet.ceremony, pet.evolving());
  for (int i = 0; i < gTeam.pendN; ++i)
    Serial.printf("  pend %d: dex=%d nv=%u tipo=%u\n", i, gTeam.pend[i].dex, gTeam.pend[i].level,
                  gTeam.pend[i].kind);
  Serial.println("DONE");
}
