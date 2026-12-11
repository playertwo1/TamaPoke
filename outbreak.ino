// Fase 11-C (F11-C-SURTO-HORARIOS.md): surto raro regional, faixa do dia e clima regional.
// Persiste gOb em NVS "tpidle"/"ob" e integra loop, toast unico por fase e console.
// (pestana de TamaPoke.ino: concatenada em ordem alfabetica apos idle.ino e antes de routes.ino)

// Persiste gOb em NVS "tpidle"/"ob"; devolve false se falhar.
bool obSave() {
  Preferences p;
  if (!p.begin("tpidle", false)) return false;
  uint8_t buf[sizeof(ObState)];
  const size_t n = obSaveBlob(gOb, buf, sizeof(buf));
  const bool ok = n == sizeof(ObState) && p.putBytes("ob", buf, n) == n;
  p.end();
  return ok;
}

// Carrega gOb de NVS "tpidle"/"ob"; ausente ou invalido -> padroes e salva.
void obBoot() {
  obDefaults(gOb, (uint32_t)esp_random() | 1u);
  Preferences p;
  if (!p.begin("tpidle", true)) {
    obSave();
    return;
  }
  uint8_t buf[sizeof(ObState)];
  const size_t n = p.isKey("ob") ? p.getBytesLength("ob") : 0;
  bool migrated = true;
  if (n == sizeof(ObState) && p.getBytes("ob", buf, n) == n) {
    if (!obLoadBlob(gOb, buf, n, &migrated)) {
      obDefaults(gOb, (uint32_t)esp_random() | 1u);
      migrated = true;
    }
  }
  p.end();
  if (migrated) obSave();
}

uint32_t obNow() { return gEnergyClockOk ? energyClockNow() : 0; }

uint8_t obDaypart() {
  return gDpForce >= 0 && gDpForce < DP_COUNT ? (uint8_t)gDpForce : dpOf(obNow());
}

// Roda no bloco de 60 s de idleLoop(), depois de teamLoop(): sorteia o surto do bloco se mudou.
void obLoop() {
  const uint32_t now = obNow();
  if (!now || pet.isEgg() || pet.vacant) return;
  if (obRoll(gOb, now, pet.unlockedRegions(), farmLoadOk() ? pet.farmReg : nullptr, pet.speciesId)) {
    obSave();
  }
}

// Preenche faixa do dia, dia do clima regional e surto ativo no IdlePet.
void obFillPet(IdlePet &p) {
  const uint32_t now = obNow();
  p.daypart = obDaypart();
  p.wxDay = now / 86400u;
  if (obPhase(gOb, now) == OB_ACTIVE) {
    p.obRegion = gOb.region;
    p.obDex = gOb.dex;
    p.obBonus = obBonusFree(gOb, now) && !farmFull();
  }
}

void obBonusTaken() {
  obMarkBonus(gOb);
  obSave();
}

// Formata o texto do surto para UI/toast; devolve false se nao houver aviso nem surto ativo.
bool obBanner(char *buf, size_t cap) {
  if (!buf || cap == 0) return false;
  const uint32_t now = obNow();
  const uint8_t ph = obPhase(gOb, now);
  if (ph == OB_NONE || gOb.region >= REGION_COUNT || gOb.dex < 1) return false;
  const char *sp = dexName(gOb.dex);
  const char *rg = T((StrId)(S_REGION_1 + gOb.region));
  if (ph == OB_WARN) {
    snprintf(buf, cap, T(S_OB_WARN_FMT), sp, rg, (unsigned)obDays(gOb, now));
    return true;
  }
  if (ph == OB_ACTIVE) {
    snprintf(buf, cap, T(S_OB_ACTIVE_FMT), sp, rg);
    return true;
  }
  return false;
}

// Toast unico por fase (bit0=WARN, bit1=ACTIVE) quando a tela principal esta livre e desperta.
void obNotice() {
  if (screenOff || dimStage != 0 || !mainScreenFree()) return;
  const uint32_t now = obNow();
  const uint8_t ph = obPhase(gOb, now);
  const uint8_t bit = ph == OB_WARN ? 1u : ph == OB_ACTIVE ? 2u : 0u;
  if (!bit || (gOb.seen & bit)) return;
  static char msg[64];
  if (!obBanner(msg, sizeof(msg))) return;
  toast(msg);
  gOb.seen |= bit;
  obSave();
}

// Consola serial: OB, OB WARN, OB NOW, OB RESET, DP -1..3
void obConsole(const String &line) {
  const uint32_t now = obNow();
  if (line == "OB") {
    const uint8_t ph = obPhase(gOb, now);
    Serial.printf("ob: ph=%u reg=%u dex=%d(%s) start=%u len=%u warn=%u seen=0x%X blk=%lu bonus=%lu dp=%u(%d)\n",
                  (unsigned)ph, (unsigned)gOb.region, (int)gOb.dex,
                  gOb.dex > 0 ? dexName(gOb.dex) : "-",
                  (unsigned)gOb.start, (unsigned)gOb.len, (unsigned)gOb.warn,
                  (unsigned)gOb.seen, (unsigned long)gOb.block, (unsigned long)gOb.bonusBlock,
                  (unsigned)obDaypart(), (int)gDpForce);
  } else if (line == "OB WARN" || line == "OB NOW") {
    if (!now) {
      Serial.println("ob: sem relogio");
    } else {
      const uint32_t day = now / 86400u;
      const uint32_t blk = day / OB_BLOCK_DAYS;
      const uint8_t d = (uint8_t)(day % OB_BLOCK_DAYS);
      if (gOb.block != blk || gOb.region >= REGION_COUNT || gOb.dex < 1) {
        gOb.block = blk ^ 1u;  // garante sorteio para o bloco atual
        obRoll(gOb, now, max<uint8_t>(1, pet.unlockedRegions()),
               farmLoadOk() ? pet.farmReg : nullptr, pet.speciesId);
      }
      if (line == "OB WARN") {
        if (d + 1 >= OB_BLOCK_DAYS) {
          Serial.println("ob: ultimo dia do bloco nao permite aviso");
        } else {
          gOb.start = (uint8_t)(d + 1);
          gOb.warn = 1;
          gOb.len = 1;
          gOb.seen &= ~1u;
          obSave();
          Serial.printf("ob: warn reg=%u dex=%d\n", (unsigned)gOb.region, (int)gOb.dex);
        }
      } else {
        gOb.start = d;
        gOb.len = 2;
        gOb.warn = 1;
        gOb.seen &= ~2u;
        gOb.bonusBlock = gOb.block ^ 1u;
        obSave();
        Serial.printf("ob: now reg=%u dex=%d\n", (unsigned)gOb.region, (int)gOb.dex);
      }
    }
  } else if (line == "OB RESET") {
    obDefaults(gOb, (uint32_t)esp_random() | 1u);
    obSave();
    Serial.println("ob: reset");
  } else if (line.startsWith("DP ")) {
    const int v = line.substring(3).toInt();
    if (v >= -1 && v < DP_COUNT) gDpForce = (int8_t)v;
    Serial.printf("dp: force=%d atual=%u\n", (int)gDpForce, (unsigned)obDaypart());
  }
  Serial.println("DONE");
}
