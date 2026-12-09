// Fase 11-B (F11-B-REVANCHE-PASSOS.md): persistencia NVS ("tpidle"/"vs"),
// acumulacao de passos (IMU e sync do iPhone), desbloqueio regional e console do Buscador.
// (pestana de TamaPoke.ino: concatenada em ordem alfabetica apos idle.ino e routes.ino)

static bool vsDirty = false;

// Persiste gVs em NVS "tpidle"/"vs"; devolve false se falhar.
bool vsSave() {
  Preferences p;
  if (!p.begin(VS_NVS_NS, false)) return false;
  uint8_t buf[sizeof(VsState)];
  const size_t n = vsSaveBlob(gVs, buf, sizeof(buf));
  const bool ok = n == sizeof(VsState) && p.putBytes(VS_NVS_KEY, buf, n) == n;
  p.end();
  if (ok) vsDirty = false;
  return ok;
}

// Carrega gVs de NVS "tpidle"/"vs"; se ausente ou invalido, migra uma unica vez para os padroes.
void vsBoot() {
  vsDefaults(gVs);
  vsDirty = false;
  Preferences p;
  if (!p.begin(VS_NVS_NS, true)) {
    vsSave();
    return;
  }
  uint8_t buf[sizeof(VsState)];
  const size_t n = p.isKey(VS_NVS_KEY) ? p.getBytesLength(VS_NVS_KEY) : 0;
  bool migrated = true;
  if (n == sizeof(VsState) && p.getBytes(VS_NVS_KEY, buf, n) == n) {
    vsLoadBlob(gVs, buf, n, &migrated);
  }
  p.end();
  if (migrated) vsSave();
}

// Registra passos novos (acelerometro ou sync do iPhone).
// Salva imediatamente ao completar 500 passos ou quando saveNow=true (sync do iPhone).
void vsOnSteps(uint32_t delta, bool saveNow) {
  const VsState antes = gVs;
  const uint32_t now = energyClockNow();
  if (gEnergyClockOk && now) vsRollDay(gVs, now);
  const bool becameReady = vsAddSteps(gVs, delta);
  if (memcmp(&antes, &gVs, sizeof(gVs)) != 0) vsDirty = true;
  if (becameReady || (saveNow && vsDirty)) vsSave();
}

// Escrita preguicosa em NVS chamada por idleLoop() quando a tela esta atenuada/apagada ou dormindo.
void vsLoopFlush() {
  if (vsDirty) vsSave();
}

// Retorna true se a regiao ja teve alguma vitoria em rota, trilha ou ginasio.
bool vsRegionUnlocked(uint8_t region) {
  if (region >= REGION_COUNT) return false;
  bool extraBeat = false;
  for (uint8_t b = 0; b < ROUTE_BANDS && !extraBeat; ++b) {
    for (int k = 0; k < ROUTE_PER_BAND; ++k) {
      const RouteDef *d = routeAt(region, b, k);
      if (!d) break;
      if (!routeIsLegacy(d->id) && d->id >= ROUTE_ID_EXTRA) {
        const uint8_t slot = (uint8_t)(d->id - ROUTE_ID_EXTRA);
        if (slot < ROUTE_EXTRA_N && gRouteProg.trail[slot] != 0) {
          extraBeat = true;
          break;
        }
      }
    }
  }
  const bool hasProgress = trailNode(gIdle, region) > 0 ||
                           trailLap(gIdle, region) > 0 ||
                           pet.badgeCount(region) > 0 ||
                           extraBeat;
  return vsRouteUnlocked(gVs, region, hasProgress);
}

// Consola serial: VS, VS STEPS n, VS RESET
void vsConsole(const String &line) {
  if (line == "VS") {
    Serial.printf("vs: %u/%u (pronta=%u) pts=%u/%u xp=%u/%u dia=%lu mask=0x%03X\n",
                  (unsigned)gVs.steps, (unsigned)VS_STEPS_NEEDED, (unsigned)gVs.charge,
                  (unsigned)gVs.ptsToday, (unsigned)VS_DAILY_PTS_CAP,
                  (unsigned)gVs.xpFightsToday, (unsigned)VS_DAILY_XP_CAP,
                  (unsigned long)gVs.day, (unsigned)gVs.routeBeatMask);
  } else if (line.startsWith("VS STEPS ")) {
    const long n = line.substring(9).toInt();
    if (n > 0) vsOnSteps((uint32_t)n, true);
    Serial.printf("vs steps +%ld -> %u/%u (pronta=%u)\n",
                  n > 0 ? n : 0L, (unsigned)gVs.steps, (unsigned)VS_STEPS_NEEDED,
                  (unsigned)gVs.charge);
  } else if (line == "VS RESET") {
    vsDefaults(gVs);
    vsSave();
    Serial.println("vs: reset");
  }
  Serial.println("DONE");
}
