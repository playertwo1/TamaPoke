// Clima de las luchas (Fase 6, docs/battle/FASE6-EFEITOS.md): el tiempo real que ven ginasios, Copa y
// "Luchar ya" (en vivo, sin datos de hace 4 h = sin clima) y el ultimo clima conocido que usa la ruta
// automatica (NVS "tpidle"/"wx", vale 24 h). La logica pura esta en battle_wx.h.
// (pestaña de TamaPoke.ino: va antes de gyms_battle, idle y routes, que la usan)

WxSnap gWxLast;               // ultimo clima conocido (lo guarda idle.ino en tpidle/"wx")
bool gWxLastDirty = false;    // cambio y falta grabarlo
static uint64_t gWxSaved = 0; // lo ultimo grabado (para no regrabar igual)

// el tiempo en vivo como WxSnap (WXSET de la consola vale); valid = false si no hay o es viejo
static WxSnap battleWxLiveSnap() {
  WxSnap s;
  Weather w = weatherNow();
  if (gWxForce >= 0) {
    w.valid = true;
    w.kind = (uint8_t)gWxForce;
  }
  if (!w.valid) return s;
  s.valid = true;
  s.kind = w.kind;
  s.sunriseMin = w.sunriseMin;
  s.sunsetMin = w.sunsetMin;
  return s;
}

// clima de una lucha de ahora, con el tiempo en vivo (PHASE de la consola vale); sin datos: sin clima
uint8_t battleWxLive() {
  const WxSnap s = battleWxLiveSnap();
  if (gPhaseForce >= 0) {
    const int rise = s.sunriseMin >= 0 ? s.sunriseMin : 6 * 60 + 30;
    return battleWxOf(s, gPhaseForce == PH_DAY ? 12 * 60 : gPhaseForce == PH_TWILIGHT ? rise : 0);
  }
  return battleWxAt(s, pet.lastSeenEpoch);
}

// lo que sabe la ruta automatica: el tiempo en vivo si lo hay; si no, el ultimo conocido (con su stamp)
WxSnap battleWxForIdle() {
  const WxSnap live = battleWxLiveSnap();
  return live.valid ? live : gWxLast;
}

// cada 60 s (idleLoop): si hay tiempo en vivo, recordarlo. Solo se marca para grabar si cambia el
// tiempo o el stamp guardado tiene mas de 6 h (un maximo de ~4 grabaciones al dia por el stamp)
void battleWxNote(uint32_t now) {
  if (!now || gWxForce >= 0) return;
  WxSnap s = battleWxLiveSnap();
  if (!s.valid) return;
  s.stamp = now;
  const uint64_t packed = wxPack(s);
  const bool changed = (uint32_t)packed != (uint32_t)gWxSaved || (now < (uint32_t)(gWxSaved >> 32) || now - (uint32_t)(gWxSaved >> 32) > 6UL * 3600);
  gWxLast = wxUnpack(packed);
  if (changed && packed != gWxSaved) gWxLastDirty = true;
}

void battleWxLoaded(uint64_t v) {  // idleLoad: lo que habia en la NVS
  gWxSaved = v;
  gWxLast = wxUnpack(v);
}

uint64_t battleWxToSave() { return wxPack(gWxLast); }
void battleWxSaved() { gWxSaved = wxPack(gWxLast); gWxLastDirty = false; }
