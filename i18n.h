#pragma once
#include <Arduino.h>

// Idioma unico: portugues do Brasil. Usa a fonte 5x7 de Arduino_GFX, uma tabela
// CP437 completa (256 glifos), assim os acentos vao como byte solto em octal
// (\240 para a com agudo, etc.), nunca em UTF-8, porque a UI centraliza com
// strlen(t)*6 e um caractere de dois bytes desalinharia.
// Nao estao no CP437: maiusculas acentuadas salvo E, nem a~/o~ do portugues.
// (Os outros idiomas foram removidos na F10-J: estao no historico do git.)

// datas curtas: o portugues poe o dia na frente (3/12 = 3 de dezembro)
static inline bool langDayFirst() { return true; }

// IDs de cadena. El orden debe coincidir con la tabla STRINGS de i18n.cpp.
enum StrId : uint16_t {  // mas de 256 textos
  // estado del bicho (statusMsg)
  S_EVOLVING, S_EATING, S_LIKES, S_HUNGRY, S_NEEDS_BATH,
  S_EXHAUSTED, S_SAD, S_CHUBBY, S_IS_SHINY, S_HAPPY,
  // ceremonias de despedida
  S_FAREWELL, S_RUNAWAY, S_GOODBYE,
  // huevo
  S_EGG_HDR, S_EGG_LEGEND, S_EGG_RARE, S_EGG_TOUCH, S_EGG_MOVES, S_EGG_ALMOST,
  // formatos compartidos
  S_POKEDEX_FMT,   // "POKEDEX %u/1025"
  S_NAME_FMT,      // "%s%s Nv.%u"
  // dialogo soltar
  S_RELEASE_FMT, S_YES, S_NO,
  // reloj / ajustes
  S_SET_TIME, S_CLOCK_CANCEL,  // el primero es el titulo de los ajustes
  // celebracion
  S_MEDAL_BANNER, S_GREAT, S_STREAK_DAYS_FMT,
  // ficha: perfil
  S_STREAK_FMT, S_VIN,
  S_INFO_FMT, S_RENAME_HINT,  // info: edad en dias
  // ficha: combate
  S_BATTLE, S_STAT_ATK, S_STAT_DEF, S_STAT_SPE, S_STAT_WGT,
  // ficha: medallas
  S_MEDALS_FMT, S_BACK,
  // teclado y galeria
  S_NAME, S_DETAIL_BACK,
  // barras
  S_BAR_FOOD, S_BAR_JOY, S_BAR_ENE, S_BAR_HYG,
  // ficha: pagina de progreso
  S_PROGRESS, S_LVL_FMT, S_NEXT_LVL_FMT, S_EVO_LABEL, S_FINAL_FORM,
  S_EVO_READY, S_EVO_BLOCKED, S_EVO_IN_FMT, S_MISTAKES_FMT,
  // interruptor de sonido (ajustes)
  S_SND_ON, S_SND_OFF,
  S_EVO_TAP,        // texto del boton de evolucion
  S_FAREWELL_BTN,   // texto del boton de despedida (lleva el nombre: "%s ...")
  S_RUNAWAY_BTN,    // texto del boton de escapada por abandono (final triste)
  // dialogos de decision (evolucionar/mantener, despedirse/quedaros)
  S_EVO_Q, S_EVO_KEEP, S_FAR_Q, S_FAR_GO, S_FAR_STAY,
  S_CHOOSE_STARTER,  // titulo de la eleccion del inicial (primera vez)
  S_NO_SPRITES, S_LOAD_SPRITES,  // aviso cuando falta el sprite en la SD
  S_SICK,          // enfermo (barra de estado)
  // granja
  S_COLLECT, S_RELEASE, S_FARM_FMT, S_FARM_EMPTY, S_SWAP, S_HATCH_FIRST, S_TO_FARM,
  S_NEED_SD,
  // regiones de la pokedex (gen 1-9, en el orden de REGIONS de regions.h)
  S_REGION_1, S_REGION_2, S_REGION_3, S_REGION_4, S_REGION_5, S_REGION_6, S_REGION_7,
  S_REGION_8, S_REGION_9,
  // tienda y mochila (orden de ITEM_* en pet.h para los nombres)
  S_SHOP_FMT, S_BAG,
  S_ITEM_CANDY, S_ITEM_MEDICINE, S_ITEM_POTION_STR, S_ITEM_POTION_SPD, S_ITEM_SHINY_CHARM,
  S_ITEM_EGG_COMMON, S_ITEM_EGG_RARE, S_ITEM_EGG_LEGEND,
  S_BOUGHT, S_NO_POINTS, S_NONE_LEFT, S_USED, S_MAXED, S_NOT_SICK, S_CHARM_AUTO,
  S_EGG_NEED_EMPTY, S_NO_PARTNER, S_PICK_EGG, S_GO_SHOP,
  // wi-fi y sincronizacion
  S_WIFI_SETUP, S_WIFI_HINT1, S_WIFI_HINT2, S_WIFI_SAVED,
  // fiestas: saludo en la cabecera (orden de HOL_* en holiday.h, desde HOL_NEWYEAR)
  S_HOL_NEWYEAR, S_HOL_CNY, S_HOL_LANTERN, S_HOL_VALENTINE, S_HOL_EASTER, S_HOL_MOTHER,
  S_HOL_DRAGONBOAT, S_HOL_FATHER, S_HOL_CANADA, S_HOL_MIDAUTUMN, S_HOL_THANKSGIVING,
  S_HOL_HALLOWEEN, S_HOL_CHRISTMAS, S_HOL_BIRTHDAY,
  // pokedex de una region completa
  S_REGION_DONE_FMT, S_REGION_REWARD_FMT, S_ITEM_EGG_REGION,
  // el tiempo de fuera (cabecera)
  S_WX_LIKE_RAIN, S_WX_HATE_RAIN, S_WX_LIKE_SNOW, S_WX_COLD, S_WX_LIKE_SUN,
  // pasos de hoy (ficha)
  S_STEPS_FMT,
  // album de recuerdos (en la granja) y como acabo cada uno (orden de CER_FAREWELL..CER_COLLECT)
  S_ALBUM, S_ALBUM_FMT, S_ALBUM_EMPTY,
  S_END_FAREWELL, S_END_RUNAWAY, S_END_RELEASE, S_END_FARM,
  // caracter (orden de NAT_* en pet.h)
  S_NAT_EASY, S_NAT_GLUTTON, S_NAT_PLAYFUL, S_NAT_TIDY, S_NAT_LAZY,
  // bocadillos: lo que dice el compañero de vez en cuando
  S_SAY_MORNING, S_SAY_NIGHT, S_SAY_HUNGRY, S_SAY_DIRTY, S_SAY_BORED, S_SAY_TIRED,
  S_SAY_LOVE, S_SAY_HI,
  S_SAY_GLUTTON, S_SAY_PLAYFUL, S_SAY_TIDY, S_SAY_LAZY, S_SAY_EASY,
  // complementos (orden de ACC_* en pet.h) y su pagina de la tienda
  S_ACC_BOW, S_ACC_FLOWER, S_ACC_CAP, S_ACC_WITCH, S_ACC_TOPHAT, S_ACC_CROWN,
  S_ACCESSORIES, S_OWNED, S_WEARING, S_PUT_ON, S_TAKE_OFF,
  // visita de la granja
  S_VISIT_FMT,
  // copia de seguridad (ajustes)
  S_NO_BACKUP, S_RESTORE_Q, S_RESTORING,
  // caricia, cosecha de la granja
  S_SAY_STROKE, S_HARVEST, S_HARVEST_PTS_FMT,
  // gestos: cabeza, barriga, cosquillas, harto, vuelta
  S_SAY_HEAD, S_SAY_BELLY, S_SAY_TICKLE, S_SAY_ANNOYED, S_SAY_SPIN,
  // vida propia: comer, jugar, desperezarse, medicina por su cuenta
  S_SAY_YUM, S_SAY_FUN, S_SAY_STRETCH, S_SAY_SELFMED,
  // pocion de evolucion (tienda y mochila)
  S_ITEM_POTION_EVO, S_CANT_USE,
  // regiones que se abren en orden (pokedex)
  S_REGION_LOCKED, S_UNLOCK_HINT, S_REGION_UNLOCK,
  // capacidades: lo que hace cada una (pagina de la ficha)
  S_FX_STA_FMT, S_FX_VIT_FMT, S_FX_RES_FMT,
  // reloj de espera: fecha y dia de la semana (0 = domingo)
  S_DATE_FMT, S_WD_0, S_WD_1, S_WD_2, S_WD_3, S_WD_4, S_WD_5, S_WD_6,
  // estadisticas (boton en los ajustes)
  S_STATS, S_ST_RAISED, S_ST_DEX, S_ST_SHINY, S_ST_UNLOCKED, S_ST_DONE, S_ST_STREAK, S_ST_MEDALS,
  S_ST_STEPS, S_ST_FARM,
  // portada de cada region en la pokedex
  S_TAP_OPEN,
  // diez mil pasos en el dia: premio
  S_SAY_STEP_BONUS,
  // pagina de actividades
  S_HUB_TITLE, S_ASLEEP, S_SWIPE_R_BACK,
  // megaevolucion: la piedra, el nombre, por que no se puede, y los avisos de empezar y acabar
  S_ITEM_MEGA_STONE, S_MEGA_NAME_FMT, S_MEGA_NO_FORM, S_MEGA_ALREADY, S_SAY_MEGA, S_SAY_MEGA_END,
  // sports day: nombres, que cuenta en cada prueba, rivales, marcas y resultado
  S_EV_SPRINT, S_EV_HURDLES, S_EV_SWIM, S_EV_LONGJUMP, S_EV_HIGHJUMP,
  S_HOW_SPRINT, S_HOW_HURDLES, S_HOW_SWIM, S_HOW_LONGJUMP, S_HOW_HIGHJUMP,
  S_TAP_START, S_GO, S_GOLD, S_SILVER, S_BRONZE,
  S_GOT_STONE, S_STONE_TODAY, S_SECS_FMT, S_METERS_FMT, S_VS_FMT, S_TOO_TIRED, S_YOU,
  // tipos con ventaja en cada prueba, y lo que le toca al compañero
  S_BONUS_SPRINT, S_BONUS_HURDLES, S_BONUS_SWIM, S_BONUS_LONGJUMP, S_BONUS_HIGHJUMP, S_BONUS_UP_FMT, S_BONUS_DOWN_FMT,
  // premio de la hierba: delante va lo que habia
  S_GRASS_FOUND,
  // estadisticas: codigo para el Atajo del movil que manda los pasos
  S_ST_PHONE,
  // pruebas nuevas (gimnasios y torneo) y gimnasios: lista, equipo, rondas, tipos
  S_EV_LIFT, S_EV_CLIMB, S_EV_DIVE, S_EV_SKATE, S_EV_TORCH, S_EV_TRAIL,
  S_HOW_LIFT, S_HOW_CLIMB, S_HOW_DIVE, S_HOW_SKATE, S_HOW_TORCH, S_HOW_TRAIL,
  S_BONUS_LIFT, S_BONUS_CLIMB, S_BONUS_DIVE, S_BONUS_SKATE, S_BONUS_TORCH, S_BONUS_TRAIL,
  S_KG_FMT, S_PTS_FMT, S_MINSEC_FMT, S_GYMS, S_GYMS_TITLE_FMT, S_BADGES_FMT,
  S_LEAGUE, S_CHAMPION, S_GYMS_HINT, S_LEAGUE_LOCKED, S_GYM_TRIED, S_GYM_NEED_BADGE,
  S_NEED_FARM2, S_ELITE, S_CHAMP_ROLE, S_CHALLENGE, S_REMATCH, S_PICK_TWO,
  S_NEXT, S_LINEUP, S_LINEUP_HINT, S_START, S_ROUND_FMT, S_ROUND_WON,
  S_ROUND_LOST, S_TAP_NEXT, S_GOT_BADGE_FMT, S_ALSO_GOT_FMT, S_GYM_LOST, S_LEAGUE_WON,
  S_LEAGUE_LOST, S_TY_NORMAL, S_TY_FIRE, S_TY_WATER, S_TY_GRASS, S_TY_ELECTRIC,
  S_TY_ICE, S_TY_FIGHTING, S_TY_POISON, S_TY_GROUND, S_TY_FLYING, S_TY_PSYCHIC,
  S_TY_BUG, S_TY_ROCK, S_TY_GHOST, S_TY_DRAGON, S_TY_DARK, S_TY_STEEL,
  S_TY_FAIRY,
  S_BADGES_TOTAL_FMT,
  // ocio (fun.ino): actividades, huerto, pesca, mina, expedicion, objetos y frutas
  S_HUB_FUN, S_HUB_FUN_HINT, S_FUN_TITLE_FMT, S_FUN_GARDEN, S_FUN_FISH,
  S_FUN_MINE, S_FUN_QUEST, S_NEED_GARDEN, S_NEED_FISH, S_NEED_MINE,
  S_NEED_QUEST, S_FUN_WHO_FMT, S_PTS_COST_FMT, S_LUCK_WON, S_LUCK_PLAYED,
  S_LUCK_NONE, S_WHO_GOES, S_AWAY, S_MIN_LEFT_FMT, S_HOURS_LEFT_FMT,
  S_RIPE_FMT, S_QUEST_BACK, S_PLANT, S_WATER, S_REAP,
  S_WATERED, S_RIPE, S_TIME_UNSET, S_CAST, S_WAIT_BITE,
  S_BITE, S_GREAT_CATCH, S_SMALL_CATCH, S_DIG, S_TAP_ROCK,
  S_GO_OUT, S_BACK_IN_HOUR, S_CLAIM, S_QUEST_BUSY, S_LOOT,
  S_ITEM_FRUIT_STA, S_ITEM_FRUIT_RES, S_ITEM_FRUIT_VIT, S_ITEM_FRUIT_GOLD, S_ITEM_FISH,
  S_ITEM_PEARL, S_ITEM_SHARD, S_ITEM_EGG_WATER, S_ITEM_EGG_FOSSIL, S_FRUIT_FULL,
  S_SHARD_AUTO, S_FRUIT_STA_UP, S_FRUIT_RES_UP, S_FRUIT_VIT_UP, S_FRUIT_GOLD_UP,
  S_PEARL_HAPPY, S_FISH_YUM,
  // revision de pantallas: activ., ajustes, tienda, pokedex, granja, gimnasio, estadisticas
  S_HUB_FARM, S_FARM_SUB_FMT, S_RESTORE, S_OWN_FMT, S_GOOD_AT_FMT,
  S_BASE_FMT, S_TRAIN_FMT, S_GYM_TIP1, S_GYM_TIP2, S_ST_BADGES,
  S_ST_CHAMP, S_ST_FUN,
  S_HOURS_FMT, S_MINS_FMT,  // huerto: lo que le falta a cada parcela (corto, para que quepa)
  S_BUY_FOR_FMT, S_SPEND_Q_FMT,  // confirmar antes de gastar puntos (tienda, ocio)
  // libro de puntos (ultima pagina de la tienda) y resumen de la semana
  S_BOOK_FMT, S_THIS_WEEK, S_BOOK_IN_FMT, S_BOOK_OUT_FMT,
  S_BOOK_LAST_FMT, S_WEEK_BANNER, S_WEEK_SUM_FMT,
  S_HOCKEY_BANNER, S_HOCKEY_FMT, S_HOCKEY_MAX_FMT,  // practica de hockey desde el movil
  S_BACKUP, S_BK_SAVE, S_BK_SAVE_Q, S_BK_SAVED, S_BK_FAIL,
  S_REWARD_BANNER, S_REWARD_FMT, S_BOOK_EXTRA_FMT,
  // ficha "Growth": por que el boton de evolucionar esta apagado
  S_EVO_ASLEEP, S_EVO_FARM,
  // la ciudad del portal Wi-Fi, al buscarla
  S_PLACE_OK, S_PLACE_BAD,
  S_ITEM_POTION_END,
  S_VOL_HIGH, S_VOL_MED, S_VOL_LOW,
  S_NEXT_LVL_H_FMT,
  S_UNLOCK_EASY_HINT,  // region cerrada con las regiones faciles del portal (issue #13)
  S_ITEM_MINT,  // la menta de la tienda (issue #19)
  S_FARM_HAS_ONE,  // la granja guarda uno por especie: otro igual no entra (issue #20)
  // caramelo shiny de la tienda (shop.ino)
  S_ITEM_SHINY_CANDY, S_SHINY_NOW_FMT, S_NO_SHINY_ART,
  S_GYM_EVENTS, S_GYM_BATTLE,
  S_BATTLE_WON_FMT, S_BATTLE_LOST_FMT, S_BATTLE_POINTS_FMT,
  S_REPLAY_ATTACK,
  S_REPLAY_KO,
  S_REPLAY_USE,
  S_REPLAY_EXPIRED,
  S_REPLAY_HP,
  S_REPLAY_STATS,
  S_REPLAY_START,
  S_REPLAY_SUPER,
  S_REPLAY_WEAK,
  S_REPLAY_IMMUNE,
  S_REPLAY_HINT,
  S_REPLAY_HELPING_HAND,
  S_REPLAY_COACHING,
  S_REPLAY_HEAL_PULSE,
  S_REPLAY_LIFE_DEW,
  S_REPLAY_REDIRECT,
  S_REPLAY_BARRIER,
  S_REPLAY_TAILWIND,
  S_REPLAY_TRICK_ROOM,
  S_REPLAY_FAKE_OUT,
  S_REPLAY_INTIMIDATE,
  S_REPLAY_STURDY,
  S_REPLAY_MOXIE,
  S_REPLAY_PROTECT,
  S_REPLAY_RAIN,
  S_REPLAY_SUN,
  S_REPLAY_SNOW,
  S_REPLAY_SHARPEN,
  S_REPLAY_RECOVER,
  S_REPLAY_TAUNT,
  S_REPLAY_CHARM,
  S_REPLAY_WEATHER_CALLER,
  S_REPLAY_POWER,
  S_REPLAY_REGEN,
  S_REPLAY_ARMOR,
  // Fase 6 paso 2 (FASE6-STATUS.md): nombres de los efectos 24..29, contiguos a los anteriores, solo EN y PT-BR
  S_REPLAY_POISON, S_REPLAY_BURN, S_REPLAY_PARALYZE, S_REPLAY_SLEEP, S_REPLAY_FREEZE, S_REPLAY_CONTACT,
  S_IDLE_TITLE,
  S_IDLE_FIGHTS_FMT,
  S_IDLE_POINTS_FMT,
  S_IDLE_TRAIN_FMT,
  S_IDLE_ROUTE_FMT,
  S_IDLE_ROUTE_ON_FMT,
  S_IDLE_ROUTE_OFF,
  S_IDLE_ROUTE_ELSE_FMT,
  S_IDLE_NONE,
  S_TEAM_NEW_FRIEND,  // celebracion de un recluta (team_ui.ino)
  S_TEAM_GIFT,        // celebracion del trio inicial
  S_TEAM_JOINED_FMT,  // "%s se une a la granja"
  S_HUB_ROUTES,
  S_HUB_ROUTES_HINT,
  S_HUB_CUP,
  S_HUB_CUP_HINT,
  S_ROUTES_TITLE,
  S_ROUTE_ROW_FMT,
  S_ROUTE_AUTO,
  S_ROUTES_HINT,
  S_CUP_TITLE_FMT,
  S_CUP_FIGHT_FMT,
  S_CUP_PRIZE,
  S_ITEM_ABILITY_DISC,
  S_ITEM_EGG_SHINY,
  S_DISC_SOON,
  S_SK_FX0,  S_SK_FX1,  S_SK_FX2,  S_SK_FX3,  S_SK_FX4,  S_SK_FX5,
  S_SK_FX6,  S_SK_FX7,  S_SK_FX8,  S_SK_FX9,  S_SK_FX10, S_SK_FX11,
  S_SK_FX12, S_SK_FX13, S_SK_FX14, S_SK_FX15, S_SK_FX16, S_SK_FX17,
  S_SK_FX18, S_SK_FX19, S_SK_FX20, S_SK_FX21, S_SK_FX22, S_SK_FX23,
  S_SK_FX24, S_SK_FX25, S_SK_FX26, S_SK_FX27, S_SK_FX28, S_SK_FX29,
  S_SK_HP,  S_SK_ATK,  S_SK_DEF,  S_SK_SPA,  S_SK_SPD,  S_SK_SPE,
  S_SK_GENES_FMT,  S_SK_SUPPORT,  S_SK_PASSIVE,  S_SK_NONE,
  S_SK_DISC_BTN,  S_SK_DISC_ON,  S_SK_CARE,  S_SK_TAP,  S_SK_DISC_USED,
  // Fase 6 (FASE6-EFEITOS.md): clima de la lucha y su replay, solo EN y PT-BR
  S_BW_RAIN, S_BW_SUN, S_BW_SNOW, S_BW_STORM, S_REPLAY_BLOCK, S_REPLAY_WEATHER,
  // status (FASE6-STATUS.md): marcadores, adjetivos y lineas del replay, solo EN y PT-BR
  S_BS_TAG_POISON, S_BS_TAG_BURN, S_BS_TAG_PARALYSIS, S_BS_TAG_SLEEP, S_BS_TAG_FREEZE,
  S_REPLAY_SKIP_PAR, S_REPLAY_SKIP_SLEEP, S_REPLAY_SKIP_FREEZE, S_REPLAY_END_SLEEP,
  S_REPLAY_END_FREEZE, S_REPLAY_DMG_POISON, S_REPLAY_DMG_BURN, S_REPLAY_RECOIL, S_REPLAY_HITS,
  // Lazer nuevo (etapa 3, LAZER.md): solo EN y PT-BR
  S_FUN_DOJO, S_FUN_QUIZ, S_FUN_COOK, S_FUN_SAFARI, S_LZ_DONE, S_LZ_NEED_SD, S_LZ_READY,
  S_DOJO_PICK, S_DOJO_STAT, S_DOJO_CAP, S_DOJO_MAXED, S_DOJO_UP_FMT, S_QUIZ_TITLE, S_QUIZ_Q_FMT,
  S_QUIZ_RIGHT, S_QUIZ_WAS_FMT, S_QUIZ_SCORE_FMT, S_QUIZ_GAIN_FMT, S_QUIZ_RULES, S_COOK_ACTIVE,
  S_COOK_LACKS, S_COOK_RULES, S_COOK_DONE_FMT, S_MEAL_ATK, S_MEAL_DEF, S_MEAL_SPE, S_MEAL_ALL,
  S_SAFARI_WILD, S_SAFARI_TRY, S_SAFARI_CHANCE_FMT, S_SAFARI_NONE, S_SAFARI_CAP, S_SAFARI_WON_FMT,
  S_SAFARI_LOST, S_SAFARI_ERR, S_ASK_DOJO, S_ASK_QUIZ, S_ASK_COOK, S_ASK_SAFARI,
  // Trilha de nos das Rotas (Fase 6 passo 3, FASE6-MAPA.md): solo EN y PT-BR
  S_TRAIL_NODE_TRAINER, S_TRAIL_NODE_ITEM, S_TRAIL_NODE_WILD, S_TRAIL_NODE_LEADER, S_IDLE_TRAIL_FMT, S_TRAIL_LEADER_WON, S_TRAIL_BACK, S_EVO_AT_LV_FMT, S_XP_EACH_FMT, S_LEVEL_UP_FMT, S_FARM_EVOLVED_FMT, S_REPLAY_CRIT, S_REPLAY_MISS, S_REPLAY_MOVE_MISS, S_MISS_TAG, S_ITEM_STONE_FIRE, S_ITEM_STONE_WATER, S_ITEM_STONE_THUNDER, S_ITEM_STONE_LEAF, S_ITEM_STONE_MOON, S_ITEM_VIT_HP, S_ITEM_VIT_SPA, S_ITEM_VIT_SPD, S_ITEM_BERRY_HEAL, S_ITEM_BERRY_CURE, S_ITEM_X_ATTACK, S_ITEM_HELD_POWER, S_EVO_STONE_ONLY, S_EVO_NEED_DAY, S_EVO_NEED_NIGHT, S_EVO_NEED_BOND, S_EVO_NEED_CLOCK, S_STONE_NOTHING, S_STONE_FARM, S_HELD_ON, S_HELD_OFF, S_KIT_ON, S_KIT_OFF, S_SHOP2_TITLE,
  S_TEAM_HINT,  // 7.6: leyenda de la dica de ventaja al elegir el equipo
  S_POS_BACK,   // 7.9: etiqueta del que va atras (recibe la mitad del dano fisico)
  // 7.10: objetos que se llevan (nombre de los 8 nuevos; el de la faja de poder ya existe) y su efecto en una linea.
  // Los S_HELD_FX_* van en el orden de HELD_* (1..9): S_HELD_FX_POWER + held - 1
  S_ITEM_HELD_SASH, S_ITEM_HELD_LEFTOVERS, S_ITEM_HELD_PLATE_FIRE, S_ITEM_HELD_PLATE_WATER, S_ITEM_HELD_PLATE_GRASS,
  S_ITEM_HELD_PLATE_ELECTRIC, S_ITEM_HELD_GUARD_PHYS, S_ITEM_HELD_GUARD_SPEC,
  S_HELD_FX_POWER, S_HELD_FX_SASH, S_HELD_FX_LEFTOVERS, S_HELD_FX_PLATE_FIRE, S_HELD_FX_PLATE_WATER, S_HELD_FX_PLATE_GRASS,
  S_HELD_FX_PLATE_ELECTRIC, S_HELD_FX_GUARD_PHYS, S_HELD_FX_GUARD_SPEC,
  S_HELD_FX_UMBRELLA, S_HELD_FX_CRYSTAL, S_HELD_FX_CAPE_RAIN, S_HELD_FX_CAPE_SUN, S_HELD_FX_CAPE_SNOW, S_HELD_FX_CAPE_STORM,  // 9.C (en el orden de HELD_*)
  S_HELD_LABEL,  // ficha: "Leva" / "Holds"
  S_ITEM_BERRY_RESIST_FIRE, S_ITEM_BERRY_RESIST_WATER, S_ITEM_BERRY_RESIST_GRASS,  // 7.11
  S_BERRY_RESIST_FX,  // texto de la baya de resistencia al comprarla
  S_LEADER_PRIZE_FMT, S_LEADER_PRIZE_GOT_FMT, S_LEADER_PRIZE_WON_FMT, S_LEADER_PRIZES_WON_FMT,  // 7.14: premio de lider (a ganar, ya entregado, aviso, varios)
  S_BREED_BTN, S_BREED_TITLE, S_BREED_PICK, S_BREED_PICKED_FMT, S_BREED_START, S_BREED_LEFT_FMT, S_BREED_STARTED, S_BREED_EGG_SAY, S_BREED_LIMIT, S_BREED_FULL, S_BREED_NO_CLOCK, S_BREED_NEED_TWO, S_BREED_HINT, S_ITEM_EGG_BRED, S_BREED_NEED_FARM, S_BREED_STOCK_FMT,  // 7.15: criacion en la granja
  S_MOVE_LEARNED_FMT,  // 8.8: "%s learned %s!" (nombre, golpes nuevos)
  S_MOVE_NEW_TAG,      // 8.8: marca de golpe nuevo en la ficha
  // 8.9: lineas del replay para BE_ITEM ({1} = el que lo lleva, {2} = nombre del objeto o baya)
  S_REPLAY_ITEM_SASH, S_REPLAY_ITEM_LEFTOVERS, S_REPLAY_ITEM_RESIST, S_REPLAY_ITEM_HEAL, S_REPLAY_ITEM_CURE,
  S_REPLAY_RECHARGE,  // 8.12: "{1} must recharge" / "{1} precisa recarregar"
  // 8.13: terrenos de campo. Nombres (marca junto al turno y nombre del efecto) en el orden de BT_ELECTRIC..BT_PSYCHIC, y la linea del replay
  S_BT_ELECTRIC, S_BT_GRASSY, S_BT_MISTY, S_BT_PSYCHIC,
  S_REPLAY_TERRAIN,  // "{1}!" / "{1} ativo!" ({1} = nombre del terreno)
  // 8.14: fase 2 de los campeones. El aviso ({1} = nombre del campeon) y la frase de cada uno, en el orden de las regiones (value de BE_PHASE)
  S_REPLAY_PHASE,    // "{1} enters phase 2!" / "{1} entrou na fase 2!"
  S_PHASE_KANTO, S_PHASE_JOHTO, S_PHASE_HOENN, S_PHASE_SINNOH, S_PHASE_UNOVA, S_PHASE_KALOS, S_PHASE_ALOLA, S_PHASE_GALAR, S_PHASE_PALDEA,
  // 8.15: herencia en la criacion: bonus de brillo de la pareja rara, golpe y pasiva que traera el huevo
  S_BREED_RARE_FMT, S_BREED_MOVE_FMT, S_BREED_PAS_FMT,
  // 8.17: la Bolsa (pestañas, elegir el blanco, abrir un huevo con compañero)
  S_BAGTAB_EVO, S_BAGTAB_TRAIN, S_BAGTAB_BERRY, S_BAGTAB_HELD, S_BAGTAB_EGG, S_BAGTAB_OTHER, S_BAG_EMPTY, S_BAG_PICK_TARGET, S_BAG_PARTNER_ONLY, S_BAG_PARTNER_TAG, S_BAG_FOR_FMT, S_BAG_ITEM_BTN, S_BAG_STORE_FMT, S_BAG_OPEN_EGG, S_BAG_STORED_FMT, S_FARM_FULL, S_BAG_NO_ONE,
  // 8.21: a cena de evolucao manual (o icone ao lado do bicho abre a cena)
  S_EVOS_WHAT, S_EVOS_IS_FMT, S_EVOS_DONE, S_EVOS_TAP_CANCEL, S_EVOS_TAP_OK, S_EVOS_NOT_NOW,
  // 9.A: la granja de 30 (soltar para dar sitio)
  S_FARM_REL_HEAD, S_FARM_OVER_FMT, S_FARM_REL_NOTE, S_RELEASED_FMT,
  // 9.B: bonus de coleccion por tipo
  S_COL_HEAD, S_COL_BTN, S_COL_TAG_FMT, S_COL_HINT, S_COL_LV_FMT,
  // 9.C: objetos de campo
  S_ITEM_HELD_UMBRELLA, S_ITEM_HELD_CRYSTAL, S_ITEM_HELD_CAPE_RAIN, S_ITEM_HELD_CAPE_SUN, S_ITEM_HELD_CAPE_SNOW, S_ITEM_HELD_CAPE_STORM,
  // 10.A: equipo de las Rotas
  S_RT_TEAM_AUTO, S_RT_TEAM_SET, S_RT_PICK_HINT, S_RT_SAVE, S_RT_MISSING,
  // 10.B: varias rotas por faixa
  S_RN_0, S_RN_1, S_RN_2, S_RN_3, S_RN_4, S_RN_5, S_RN_6, S_RN_7, S_RN_8, S_RN_9, S_RN_10, S_RN_11, S_RN_12, S_RN_13, S_RN_14, S_BIOME_0, S_BIOME_1, S_BIOME_2, S_BIOME_3, S_BIOME_4, S_BIOME_5, S_BIOME_ANY, S_RT_BAND_FMT, S_RT_LOCK_FMT, S_RT_NODE_FMT, S_RT_SUB_HINT,
  // 10.C: reservas de energia (Rotas e Lazer): falta, saldo, recarga, custo e confirmacao
  S_EN_LACK_M_FMT, S_EN_LACK_HM_FMT, S_EN_FULL, S_EN_NEXT_FMT, S_EN_BAL_FMT, S_EN_COST_FMT,
  S_EN_ROUTE_COST_FMT, S_SPEND_EN_PTS_FMT, S_SPEND_EN_COOK_FMT, S_EN_SAVE_ERR,
  // 10.D3: tela Escolher golpe
  S_MP_TITLE, S_MP_SUB_FMT, S_MP_IN_USE, S_MP_CAT_PHYS, S_MP_CAT_SPEC, S_MP_CAT_STAT,
  S_MP_PWR_FMT, S_MP_ACC_FMT, S_MP_ACC_ALWAYS, S_MP_PRIO_FMT, S_MP_LV_FMT, S_MP_LOCKED_FMT,
  S_MP_EMPTY, S_MP_FX_RECHARGE, S_MP_FX_T_ELEC, S_MP_FX_T_GRASS, S_MP_FX_T_MISTY, S_MP_FX_T_PSYCH,
  S_MP_FX_RECOIL_Q, S_MP_FX_RECOIL_T, S_MP_FX_RECOIL_H, S_MP_FX_HITS2, S_MP_FX_HITS25,
  S_MP_FX_SELF_ATK_UP, S_MP_FX_SELF_SPA_DOWN, S_MP_FX_SELF_SPE_DOWN, S_MP_FX_SELF_SPE_UP,
  S_MP_FX_DRAIN,
  // 10.F: repouso visual da tela + rotacao
  S_REST_BTN, S_REST_TITLE, S_REST_3S, S_REST_1M, S_REST_10M, S_REST_1H,
  S_ROT_TITLE, S_ROT_RIGHT, S_ROT_BOTTOM, S_ROT_LEFT, S_ROT_TOP,
  // 11.B: Buscador (Vs. Seeker)
  S_VS_READY_FMT, S_VS_CHARGE_FMT, S_VS_NEED_STEPS_FMT,
  S_VS_LIST_READY, S_VS_LIST_CHARGE_FMT, S_VS_RT_LIST_READY, S_VS_ROUTE_LOCKED,
  S_VS_GYM_BTN_FMT, S_VS_GYM_SUB_READY, S_VS_END_WON_FMT, S_VS_END_LOST_FMT,
  S_VS_DAILY_CAP, S_VS_SAVE_ERR, S_VS_TAG_FMT,
  // 11.C: faixa do dia, clima regional e surto raro
  S_DP_0, S_DP_1, S_DP_2, S_DP_3,
  S_RWX_SUN, S_RWX_RAIN, S_RWX_SNOW, S_RWX_STORM,
  S_OB_WARN_FMT, S_OB_ACTIVE_FMT, S_OB_JOINED_FMT,
  // lista da fazenda (S_FL_LEVEL.. na ordem de FL_*)
  S_FL_BTN, S_FL_HEAD_FMT, S_FL_LEVEL, S_FL_NAME, S_FL_TYPE, S_FL_FAV, S_FL_MINE, S_FL_BACK,
  STR_COUNT
};

const char *T(StrId id);       // texto em PT-BR
const char *medalName(int i);  // banner de medalla (MED_COUNT)
const char *medalLabel(int i); // etiqueta corta de medalla
const char *medalDesc(int i);  // descripcion larga de medalla
