// Jogo novo (comando serie WIPE): guarda o jogo atual numa pasta da SD e zera o progresso.
// Sem isto a fazenda, as memorias, o time e a rota do jogo anterior sobreviviam ao WIPE.
// Ficam: Wi-Fi, aniversario, rotacao da tela (NVS de outros espacos) e os ajustes de som, brilho e relogio.

// Devolve false, sem zerar nada na NVS, se a copia do jogo atual nao ficou inteira na SD.
bool newGameWipe() {
  if (!sdReady) {
    Serial.println("jogo novo: sem SD, nada foi apagado");
    return false;
  }
  pet.flushSave();
  if (!backupSave(pet.lastSeenEpoch)) {
    Serial.println("jogo novo: a copia falhou, nada foi apagado");
    return false;
  }
  char dir[24];
  int n = 1;
  do snprintf(dir, sizeof(dir), "/antigo%d", n++);
  while (SD_MMC.exists(dir));
  if (!SD_MMC.mkdir(dir)) return false;
  // a fazenda por ultimo: se algo falhar antes, o jogo atual continua inteiro
  static const char *const FILES[] = { "/backup.bin", "/memoir.bin", "/farm.tmp", "/farm" };
  for (const char *src : FILES) {
    if (!SD_MMC.exists(src)) continue;
    char dst[48];
    snprintf(dst, sizeof(dst), "%s%s", dir, src);
    if (!SD_MMC.rename(src, dst)) {
      Serial.printf("jogo novo: nao movi %s; NVS intacta\n", src);
      return false;
    }
  }
  Serial.printf("jogo novo: o anterior ficou em %s (%d na fazenda)\n", dir, farmCount());

  const bool snd = audioEnabled();
  const uint8_t vol = audioVolume();
  pet.factoryReset();
  static const char *const NS[] = { "chess", "tpidle", "tpteam" };
  for (const char *ns : NS) {
    Preferences p;
    if (p.begin(ns, false)) {
      p.clear();
      p.end();
    }
  }
  Preferences p;
  p.begin("tamapoke", false);
  p.putBool("snd", snd);
  p.putUChar("vol", vol);
  p.putUChar("bri", userDim);
  p.putUChar("rest", restOpt);
  p.putBool("tempf", tempF);
  p.putBool("h12", clock12);
  p.end();
  return true;
}
