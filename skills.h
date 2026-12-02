#pragma once
// Habilidades elegibles (STATUS.md): que apoyo y que pasiva puede usar cada Pokemon y como se
// guarda la eleccion. Logica pura, sin pantalla ni NVS: se prueba en el PC (test_skills.cpp).
//
// Codificacion (C1): sel 0 = la de la especie; sel n >= 1 = efecto de id n - 1.
// Apoyo: efectos 0..9 (el 9, Intimidar, vale como apoyo activo, como en el apoyo por tipo).
// Pasiva: efectos 9..11. Con el disco de habilidad (disc) vale cualquiera de los de cada hueco.
#include "battle.h"

enum : uint8_t { SKILL_SUPPORT_N = 10, SKILL_PASSIVE_N = 3 };

static inline uint8_t skillSelOf(uint8_t effect) { return (uint8_t)(effect + 1); }

// apoyo y pasiva por defecto de la especie (EFF_NONE si dex no vale / sin pasiva)
static inline uint8_t skillSupportDefault(uint16_t dex) { return battleSupportOf(dex); }
static inline uint8_t skillPassiveDefault(uint16_t dex) {
  return dex >= 1 && dex <= BATTLE_COUNT ? battlePassive(dex) : (uint8_t)EFF_NONE;
}

// mascara de apoyos (bit = id 0..9) y de pasivas (bit k = id 9 + k)
static inline uint16_t skillSupportMask(uint16_t dex, bool disc) {
  if (dex < 1 || dex > BATTLE_COUNT) return 0;
  return disc ? (uint16_t)((1u << SKILL_SUPPORT_N) - 1) : battleSupportMask(dex);
}
static inline uint8_t skillPassiveMask(uint16_t dex, bool disc) {
  if (dex < 1 || dex > BATTLE_COUNT) return 0;
  return disc ? (uint8_t)((1u << SKILL_PASSIVE_N) - 1) : battlePassiveMask(dex);
}

// Opciones en orden de la rueda: primero la de por defecto (sel 0; en la pasiva, EFF_NONE si la
// especie no tiene), luego el resto por id creciente. Devuelve cuantas hay.
static inline uint8_t skillSupportOptions(uint16_t dex, bool disc, uint8_t out[SKILL_SUPPORT_N]) {
  const uint16_t mask = skillSupportMask(dex, disc);
  const uint8_t def = skillSupportDefault(dex);
  uint8_t n = 0;
  if (!mask) return 0;
  if (def != EFF_NONE) out[n++] = def;
  for (uint8_t id = 0; id < SKILL_SUPPORT_N; ++id)
    if ((mask >> id & 1) && id != def) out[n++] = id;
  return n;
}
static inline uint8_t skillPassiveOptions(uint16_t dex, bool disc, uint8_t out[SKILL_PASSIVE_N + 1]) {
  if (dex < 1 || dex > BATTLE_COUNT) return 0;
  const uint8_t mask = skillPassiveMask(dex, disc);
  const uint8_t def = skillPassiveDefault(dex);
  uint8_t n = 0;
  out[n++] = def;  // la primera (sel 0): la de la especie o "ninguna"
  for (uint8_t k = 0; k < SKILL_PASSIVE_N; ++k)
    if ((mask >> k & 1) && EFF_INTIMIDATE + k != def) out[n++] = (uint8_t)(EFF_INTIMIDATE + k);
  return n;
}

// efecto en uso: la eleccion si vale (esta en las opciones), si no la de por defecto
static inline uint8_t skillResolveSupport(uint16_t dex, uint8_t sel, bool disc) {
  const uint8_t def = skillSupportDefault(dex);
  if (sel < 1 || sel > SKILL_SUPPORT_N) return def;
  return (skillSupportMask(dex, disc) >> (sel - 1) & 1) ? (uint8_t)(sel - 1) : def;
}
static inline uint8_t skillResolvePassive(uint16_t dex, uint8_t sel, bool disc) {
  const uint8_t def = skillPassiveDefault(dex);
  if (sel < EFF_INTIMIDATE + 1 || sel > EFF_MOXIE + 1) return def;
  return (skillPassiveMask(dex, disc) >> (sel - 1 - EFF_INTIMIDATE) & 1) ? (uint8_t)(sel - 1) : def;
}

// sel listo para el Athlete: el de la eleccion si vale y no es la de por defecto; si no, 0
static inline uint8_t skillAthleteSel(uint16_t dex, uint8_t sel, bool disc, bool passive) {
  const uint8_t eff = passive ? skillResolvePassive(dex, sel, disc) : skillResolveSupport(dex, sel, disc);
  const uint8_t def = passive ? skillPassiveDefault(dex) : skillSupportDefault(dex);
  return eff == EFF_NONE || eff == def ? 0 : skillSelOf(eff);
}

// la siguiente de la rueda tras la que esta en uso (sel actual, valido o no), como sel (0 = la de
// por defecto). Con una sola opcion se queda donde esta.
static inline uint8_t skillNextSel(uint16_t dex, uint8_t sel, bool disc, bool passive) {
  uint8_t opt[SKILL_SUPPORT_N];
  const uint8_t n = passive ? skillPassiveOptions(dex, disc, opt) : skillSupportOptions(dex, disc, opt);
  if (n < 2) return 0;
  const uint8_t cur = passive ? skillResolvePassive(dex, sel, disc) : skillResolveSupport(dex, sel, disc);
  uint8_t i = 0;
  while (i < n && opt[i] != cur) ++i;
  const uint8_t next = opt[(i + 1) % n];
  return i == n || (i + 1) % n == 0 ? 0 : skillSelOf(next);
}

// atributos de lucha que muestra la pantalla de estado: la MISMA cuenta que battleInit
struct SkillStats { uint16_t hp, atk, def, spa, spd, spe; };
static inline SkillStats skillStats(const Athlete& a, uint16_t level) {
  SkillStats s = {};
  if (a.dex < 1 || a.dex > BATTLE_COUNT) return s;
  uint16_t st[5];
  s.hp = battleStatsOf(a, level, st);
  s.atk = st[0]; s.def = st[1]; s.spa = st[2]; s.spd = st[3]; s.spe = st[4];
  return s;
}

// nombre del efecto: S_REPLAY_HELPING_HAND + id (i18n.h); su linea de efecto: S_SK_FX0 + id

// lo que dibuja la pantalla de estado, del compañero o de uno de la granja (status_ui.ino)
struct StatusView {
  Athlete a;               // especie, genes, entrenamiento, mega (y la eleccion ya validada, sin uso aqui)
  uint16_t level;
  uint8_t bond, supportSel, passiveSel;
  bool disc, shiny, editable;
  const char *name;        // apodo o especie
};
