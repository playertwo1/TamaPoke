#include "i18n.h"
#include "pet.h"        // MED_COUNT

// Tabela de cadeias em PT-BR. Os acentos latinos vao em octal CP437,
// um byte cada (ver i18n.h).
static const char *const STRINGS[STR_COUNT] = {
  "Evoluindo!",  // S_EVOLVING
  "Nham nham!",  // S_EATING
  "Ele gosta!",  // S_LIKES
  "Est\240 com fome!",  // S_HUNGRY
  "Precisa de banho!",  // S_NEEDS_BATH
  "Exausto...",  // S_EXHAUSTED
  "Triste...",  // S_SAD
  "Um pouco gordinho...",  // S_CHUBBY
  "\220 SHINY!!",  // S_IS_SHINY
  "Est\240 feliz",  // S_HAPPY
  "VALEU! At\202 mais na fazenda",  // S_FAREWELL
  "Fugiu...",  // S_RUNAWAY
  "Tchau! Acena",  // S_GOODBYE
  "OVO",  // S_EGG_HDR
  "Ovo lend\240rio!?",  // S_EGG_LEGEND
  "Ovo raro!",  // S_EGG_RARE
  "Toque no ovo...",  // S_EGG_TOUCH
  "Mexe-se!",  // S_EGG_MOVES
  "Quase l\240!",  // S_EGG_ALMOST
  "POK\220DEX %u/1025",  // S_POKEDEX_FMT
  "%s%s Niv.%u",  // S_NAME_FMT
  "Soltar %s?",  // S_RELEASE_FMT
  "SIM",  // S_YES
  "NAO",  // S_NO
  "AJUSTES",  // S_SET_TIME
  "p/ cima: voltar",  // S_CLOCK_CANCEL
  "MEDALHA!",  // S_MEDAL_BANNER
  "OTIMO!",  // S_GREAT
  "%u DIAS SEGUIDOS!",  // S_STREAK_DAYS_FMT
  "SEQ %u  rec %u",  // S_STREAK_FMT
  "LA\200O",  // S_VIN
  "IDADE %lu dias",  // S_INFO_FMT
  "toque no nome: renomear",  // S_RENAME_HINT
  "HABILIDADE",  // S_BATTLE
  "FOR",  // S_STAT_ATK
  "RES",  // S_STAT_DEF
  "VEL",  // S_STAT_SPE
  "PES",  // S_STAT_WGT
  "MEDALHAS %d/%d",  // S_MEDALS_FMT
  "toque: voltar",  // S_BACK
  "NOME:",  // S_NAME
  "toque: sair",  // S_DETAIL_BACK
  "COM",  // S_BAR_FOOD
  "ALE",  // S_BAR_JOY
  "ENE",  // S_BAR_ENE
  "HIG",  // S_BAR_HYG
  "PROGRESSO",  // S_PROGRESS
  "Niv.%u",  // S_LVL_FMT
  "%u min para Niv.%u",  // S_NEXT_LVL_FMT
  "EVOLUCAO",  // S_EVO_LABEL
  "Forma final",  // S_FINAL_FORM
  "Pronto a evoluir!",  // S_EVO_READY
  "Tudo a 40 para evoluir",  // S_EVO_BLOCKED
  "Evolui em %ud %uh",  // S_EVO_IN_FMT
  "Descuidos: %u",  // S_MISTAKES_FMT
  "SOM ON",  // S_SND_ON
  "SOM OFF",  // S_SND_OFF
  "EVOLUIR",  // S_EVO_TAP
  "%s quer ir \205 fazenda",  // S_FAREWELL_BTN
  "%s sente-se abandonado...",  // S_RUNAWAY_BTN
  "Evoluir?",  // S_EVO_Q
  "Manter forma",  // S_EVO_KEEP
  "Ir morar na fazenda?",  // S_FAR_Q
  "Ir \205 fazenda",  // S_FAR_GO
  "Ficar juntos",  // S_FAR_STAY
  "Escolhe o inicial",  // S_CHOOSE_STARTER
  "Sem sprites",  // S_NO_SPRITES
  "Carrega-os no SD",  // S_LOAD_SPRITES
  "Est\240 doente...",  // S_SICK
  "Guardar",  // S_COLLECT
  "Soltar",  // S_RELEASE
  "FAZENDA %u",  // S_FARM_FMT
  "Fazenda vazia",  // S_FARM_EMPTY
  "Trocar",  // S_SWAP
  "Choque o ovo primeiro",  // S_HATCH_FIRST
  "Para a fazenda!",  // S_TO_FARM
  "Precisa de cartao SD",  // S_NEED_SD
  "KANTO",  // S_REGION_1
  "JOHTO",  // S_REGION_2
  "HOENN",  // S_REGION_3
  "SINNOH",  // S_REGION_4
  "UNOVA",  // S_REGION_5
  "KALOS",  // S_REGION_6
  "ALOLA",  // S_REGION_7
  "GALAR",  // S_REGION_8
  "PALDEA",  // S_REGION_9
  "LOJA  %ld",  // S_SHOP_FMT
  "BOLSA",  // S_BAG
  "DOCE",  // S_ITEM_CANDY
  "REM\220DIO",  // S_ITEM_MEDICINE
  "PO\200AO FOR",  // S_ITEM_POTION_STR
  "PO\200AO VEL",  // S_ITEM_POTION_SPD
  "AMULETO",  // S_ITEM_SHINY_CHARM
  "OVO",  // S_ITEM_EGG_COMMON
  "OVO RARO",  // S_ITEM_EGG_RARE
  "OVO LENDARIO",  // S_ITEM_EGG_LEGEND
  "Comprado!",  // S_BOUGHT
  "Faltam pontos",  // S_NO_POINTS
  "Acabou - v\240 \205 loja",  // S_NONE_LEFT
  "Pronto!",  // S_USED
  "J\240 est\240 no m\240ximo",  // S_MAXED
  "Saud\240vel!",  // S_NOT_SICK
  "Vale no pr\242ximo ovo",  // S_CHARM_AUTO
  "S\242 sem parceiro",  // S_EGG_NEED_EMPTY
  "Sem parceiro",  // S_NO_PARTNER
  "Escolha um ovo",  // S_PICK_EGG
  "LOJA",  // S_GO_SHOP
  "WI-FI",  // S_WIFI_SETUP
  "Celular: rede TamaPoke",  // S_WIFI_HINT1
  "abra 192.168.4.1",  // S_WIFI_HINT2
  "Wi-Fi salvo",  // S_WIFI_SAVED
  "Feliz Ano Novo!",  // S_HOL_NEWYEAR
  "Feliz Ano Novo Lunar!",  // S_HOL_CNY
  "Festa das Lanternas!",  // S_HOL_LANTERN
  "Feliz Dia do Amor!",  // S_HOL_VALENTINE
  "Feliz P\240scoa!",  // S_HOL_EASTER
  "Feliz Dia das Maes!",  // S_HOL_MOTHER
  "Festa do Barco-Dragao!",  // S_HOL_DRAGONBOAT
  "Feliz Dia dos Pais!",  // S_HOL_FATHER
  "Feliz Dia do Canad\240!",  // S_HOL_CANADA
  "Festival da Lua!",  // S_HOL_MIDAUTUMN
  "Feliz A\207ao de Gra\207as!",  // S_HOL_THANKSGIVING
  "Feliz Halloween!",  // S_HOL_HALLOWEEN
  "Feliz Natal!",  // S_HOL_CHRISTMAS
  "Parab\202ns, %s!",  // S_HOL_BIRTHDAY
  "DEX %s COMPLETA",  // S_REGION_DONE_FMT
  "+%d pts  Ovo shiny!",  // S_REGION_REWARD_FMT
  "LENDARIO SHINY",  // S_ITEM_EGG_REGION
  "Adora a chuva!",  // S_WX_LIKE_RAIN
  "Odeia a chuva...",  // S_WX_HATE_RAIN
  "Neve! Oba!",  // S_WX_LIKE_SNOW
  "Brr... que frio",  // S_WX_COLD
  "Que sol gostoso!",  // S_WX_LIKE_SUN
  "PASSOS HOJE %lu",  // S_STEPS_FMT
  "ALBUM",  // S_ALBUM
  "ALBUM %d",  // S_ALBUM_FMT
  "Sem lembran\207as",  // S_ALBUM_EMPTY
  "Foi morar na fazenda",  // S_END_FAREWELL
  "Fugiu",  // S_END_RUNAWAY
  "Foi solto",  // S_END_RELEASE
  "Foi \205 fazenda",  // S_END_FARM
  "Tranquilo",  // S_NAT_EASY
  "Guloso",  // S_NAT_GLUTTON
  "Brincalhao",  // S_NAT_PLAYFUL
  "Limpo",  // S_NAT_TIDY
  "Molenga",  // S_NAT_LAZY
  "Bom dia!",  // S_SAY_MORNING
  "Que soninho...",  // S_SAY_NIGHT
  "Quero uma fruta...",  // S_SAY_HUNGRY
  "Banho agora?",  // S_SAY_DIRTY
  "Brinca comigo!",  // S_SAY_BORED
  "Que cansa\207o...",  // S_SAY_TIRED
  "Te amo, %s!",  // S_SAY_LOVE
  "Oi!",  // S_SAY_HI
  "Minha barriga ronca",  // S_SAY_GLUTTON
  "Vamos brincar!",  // S_SAY_PLAYFUL
  "Gosto de ficar limpo",  // S_SAY_TIDY
  "S\242 mais 5 minutinhos",  // S_SAY_LAZY
  "Que dia bonito",  // S_SAY_EASY
  "La\207o",  // S_ACC_BOW
  "Flor",  // S_ACC_FLOWER
  "Bon\202",  // S_ACC_CAP
  "Chap\202u bruxa",  // S_ACC_WITCH
  "Cartola",  // S_ACC_TOPHAT
  "Coroa",  // S_ACC_CROWN
  "ACESSORIOS",  // S_ACCESSORIES
  "JA TEM",  // S_OWNED
  "USANDO",  // S_WEARING
  "Colocou!",  // S_PUT_ON
  "Tirou",  // S_TAKE_OFF
  "%s veio visitar!",  // S_VISIT_FMT
  "Sem backup ainda",  // S_NO_BACKUP
  "Restaurar este backup?",  // S_RESTORE_Q
  "Restaurando...",  // S_RESTORING
  "Que bom~",  // S_SAY_STROKE
  "COLHEITA!",  // S_HARVEST
  "+%u pts",  // S_HARVEST_PTS_FMT
  "Hehe~",  // S_SAY_HEAD
  "Hihihi!",  // S_SAY_BELLY
  "Haha, que c\242cegas!",  // S_SAY_TICKLE
  "Ei, para!",  // S_SAY_ANNOYED
  "Uhuuu!",  // S_SAY_SPIN
  "Del\241cia!",  // S_SAY_YUM
  "Que legal!",  // S_SAY_FUN
  "*espregui\207a*",  // S_SAY_STRETCH
  "Tomei meu rem\202dio!",  // S_SAY_SELFMED
  "PO\200AO EVO",  // S_ITEM_POTION_EVO
  "Nao precisa agora",  // S_CANT_USE
  "BLOQUEADA",  // S_REGION_LOCKED
  "Registre todos os Pok\202mon de ovo de",  // S_UNLOCK_HINT
  "NOVA REGIAO!",  // S_REGION_UNLOCK
  "energia cai %u%% mais lento",  // S_FX_STA_FMT
  "alegria cai %u%% mais lento",  // S_FX_VIT_FMT
  "adoece %u%% menos",  // S_FX_RES_FMT
  "%u/%u",  // S_DATE_FMT
  "DOM",  // S_WD_0
  "SEG",  // S_WD_1
  "TER",  // S_WD_2
  "QUA",  // S_WD_3
  "QUI",  // S_WD_4
  "SEX",  // S_WD_5
  "SAB",  // S_WD_6
  "NUMEROS",  // S_STATS
  "Criados",  // S_ST_RAISED
  "Pok\202dex",  // S_ST_DEX
  "Shiny",  // S_ST_SHINY
  "Regioes abertas",  // S_ST_UNLOCKED
  "Regioes feitas",  // S_ST_DONE
  "Melhor seq.",  // S_ST_STREAK
  "Medalhas",  // S_ST_MEDALS
  "Passos",  // S_ST_STEPS
  "Fazenda",  // S_ST_FARM
  "toque: abrir",  // S_TAP_OPEN
  "10.000 passos! +10 pts",  // S_SAY_STEP_BONUS
  "ATIVIDADES",  // S_HUB_TITLE
  "Dormindo...",  // S_ASLEEP
  "p/ direita: voltar",  // S_SWIPE_R_BACK
  "MEGAPEDRA",  // S_ITEM_MEGA_STONE
  "MEGA %s%s",  // S_MEGA_NAME_FMT
  "Sem forma Mega",  // S_MEGA_NO_FORM
  "J\240 \202 Mega",  // S_MEGA_ALREADY
  "MEGAEVOLUIU!",  // S_SAY_MEGA
  "Voltou ao normal",  // S_SAY_MEGA_END
  "100m RASOS",  // S_EV_SPRINT
  "BARREIRAS",  // S_EV_HURDLES
  "50m NADO",  // S_EV_SWIM
  "SALTO LONGO",  // S_EV_LONGJUMP
  "SALTO ALTURA",  // S_EV_HIGHJUMP
  "Pura velocidade",  // S_HOW_SPRINT
  "Velocidade e pulo",  // S_HOW_HURDLES
  "Velocidade e f\223lego",  // S_HOW_SWIM
  "For\207a e velocidade",  // S_HOW_LONGJUMP
  "Pura for\207a",  // S_HOW_HIGHJUMP
  "toque: jogar",  // S_TAP_START
  "VAI!",  // S_GO
  "OURO!",  // S_GOLD
  "PRATA",  // S_SILVER
  "BRONZE",  // S_BRONZE
  "Ganhou uma Megapedra!",  // S_GOT_STONE
  "J\240 ganhou a pedra hoje",  // S_STONE_TODAY
  "%u,%u s",  // S_SECS_FMT
  "%u,%02u m",  // S_METERS_FMT
  "vs %s e %s",  // S_VS_FMT
  "Est\240 cansado",  // S_TOO_TIRED
  "VOCE",  // S_YOU
  "B\223nus: El\202trico, Lutador",  // S_BONUS_SPRINT
  "B\223nus: Lutador, Inseto",  // S_BONUS_HURDLES
  "B\223nus: Agua, Gelo",  // S_BONUS_SWIM
  "B\223nus: Lutador, Voador",  // S_BONUS_LONGJUMP
  "B\223nus: Voador, Ps\241quico",  // S_BONUS_HIGHJUMP
  "Voc\210 +%u%%",  // S_BONUS_UP_FMT
  "Voc\210 -%u%%",  // S_BONUS_DOWN_FMT
  "Na grama: ",  // S_GRASS_FOUND
  "C\242d. passos celular",  // S_ST_PHONE
  "PESOS",  // S_EV_LIFT
  "ESCALADA",  // S_EV_CLIMB
  "MERGULHO",  // S_EV_DIVE
  "PATINA\200AO",  // S_EV_SKATE
  "TOCHA",  // S_EV_TORCH
  "TRILHA",  // S_EV_TRAIL
  "Pura for\207a",  // S_HOW_LIFT
  "For\207a e velocidade",  // S_HOW_CLIMB
  "Pura t\202cnica",  // S_HOW_DIVE
  "Pura velocidade",  // S_HOW_SKATE
  "Puro f\223lego",  // S_HOW_TORCH
  "Um pouco de tudo",  // S_HOW_TRAIL
  "B\223nus: Lutador, Met\240lico, Pedra",  // S_BONUS_LIFT
  "B\223nus Pedra, Terrestre, Inseto",  // S_BONUS_CLIMB
  "B\223nus: Agua, Ps\241quico, Voador",  // S_BONUS_DIVE
  "B\223nus: Gelo, Fada",  // S_BONUS_SKATE
  "B\223nus: Fogo, Dragao",  // S_BONUS_TORCH
  "B\223nus: Sombrio, Fantasma, Veneno",  // S_BONUS_TRAIL
  "%u kg",  // S_KG_FMT
  "%u,%u pts",  // S_PTS_FMT
  "%u:%02u",  // S_MINSEC_FMT
  "GINASIO",  // S_GYMS
  "GINASIO %s",  // S_GYMS_TITLE_FMT
  "Ins\241gnias %u/8",  // S_BADGES_FMT
  "LIGA",  // S_LEAGUE
  "CAMPEAO",  // S_CHAMPION
  "deslize: regioes",  // S_GYMS_HINT
  "Ganhe as 8 ins\241gnias antes",  // S_LEAGUE_LOCKED
  "J\240 tentou hoje",  // S_GYM_TRIED
  "Ganhe a ins\241gnia anterior",  // S_GYM_NEED_BADGE
  "Tenha 2 na fazenda",  // S_NEED_FARM2
  "Elite dos 4",  // S_ELITE
  "Campeao",  // S_CHAMP_ROLE
  "DESAFIAR",  // S_CHALLENGE
  "REVANCHE",  // S_REMATCH
  "ESCOLHA 2",  // S_PICK_TWO
  "AVAN\200AR",  // S_NEXT
  "EQUIPE",  // S_LINEUP
  "Toque no seu e troque",  // S_LINEUP_HINT
  "COME\200AR",  // S_START
  "%s  Rodada %u/3",  // S_ROUND_FMT
  "Ganhou!",  // S_ROUND_WON
  "Perdeu",  // S_ROUND_LOST
  "toque: continuar",  // S_TAP_NEXT
  "Ganhou %s!",  // S_GOT_BADGE_FMT
  "E mais: %s",  // S_ALSO_GOT_FMT
  "Perdeu. Tente de novo amanha",  // S_GYM_LOST
  "CAMPEAO!",  // S_LEAGUE_WON
  "Fim da Liga. Tente amanha",  // S_LEAGUE_LOST
  "Normal",  // S_TY_NORMAL
  "Fogo",  // S_TY_FIRE
  "Agua",  // S_TY_WATER
  "Planta",  // S_TY_GRASS
  "El\202trico",  // S_TY_ELECTRIC
  "Gelo",  // S_TY_ICE
  "Lutador",  // S_TY_FIGHTING
  "Venenoso",  // S_TY_POISON
  "Terrestre",  // S_TY_GROUND
  "Voador",  // S_TY_FLYING
  "Ps\241quico",  // S_TY_PSYCHIC
  "Inseto",  // S_TY_BUG
  "Pedra",  // S_TY_ROCK
  "Fantasma",  // S_TY_GHOST
  "Dragao",  // S_TY_DRAGON
  "Sombrio",  // S_TY_DARK
  "Met\240lico",  // S_TY_STEEL
  "Fada",  // S_TY_FAIRY
  "%u ins\241gnias",  // S_BADGES_TOTAL_FMT
  "LAZER",  // S_HUB_FUN
  "Pesca, pomar, mina...",  // S_HUB_FUN_HINT
  "LAZER  %ld",  // S_FUN_TITLE_FMT
  "POMAR",  // S_FUN_GARDEN
  "PESCA",  // S_FUN_FISH
  "MINA",  // S_FUN_MINE
  "TESOURO",  // S_FUN_QUEST
  "Planta Inseto Terrestre Veneno Fada",  // S_NEED_GARDEN
  "Precisa: Agua Gelo Dragao",  // S_NEED_FISH
  "Precisa: Pedra Met\240lico Lutador Fogo",  // S_NEED_MINE
  "Normal Voador El\202t Ps\241q Fant Sombrio",  // S_NEED_QUEST
  "Podem ir: %u",  // S_FUN_WHO_FMT
  "%u pts",  // S_PTS_COST_FMT
  "Sorte \242tima: raros em dobro!",  // S_LUCK_WON
  "Boa sorte: +1 pr\210mio",  // S_LUCK_PLAYED
  "Sorte normal hoje",  // S_LUCK_NONE
  "QUEM VAI?",  // S_WHO_GOES
  "Ca\207ando tesouros",  // S_AWAY
  "Faltam %u min",  // S_MIN_LEFT_FMT
  "Faltam %u h",  // S_HOURS_LEFT_FMT
  "%u maduras",  // S_RIPE_FMT
  "Voltou! Pegue",  // S_QUEST_BACK
  "PLANTAR",  // S_PLANT
  "REGAR",  // S_WATER
  "COLHEITA",  // S_REAP
  "J\240 regado",  // S_WATERED
  "Madura!",  // S_RIPE
  "Rel\242gio sem hora",  // S_TIME_UNSET
  "LAN\200AR",  // S_CAST
  "Espere o peixe...",  // S_WAIT_BITE
  "J\240! Toque!",  // S_BITE
  "Que peixao!",  // S_GREAT_CATCH
  "S\242 um peixinho",  // S_SMALL_CATCH
  "CAVAR",  // S_DIG
  "Toque na pedra!",  // S_TAP_ROCK
  "PARTIR",  // S_GO_OUT
  "Volta em 1 hora",  // S_BACK_IN_HOUR
  "PEGAR",  // S_CLAIM
  "Algu\202m j\240 saiu",  // S_QUEST_BUSY
  "Ganhou",  // S_LOOT
  "FRUTA FOR",  // S_ITEM_FRUIT_STA
  "FRUTA RES",  // S_ITEM_FRUIT_RES
  "FRUTA VEL",  // S_ITEM_FRUIT_VIT
  "FRUTA OURO",  // S_ITEM_FRUIT_GOLD
  "PEIXE",  // S_ITEM_FISH
  "P\220ROLA",  // S_ITEM_PEARL
  "MEGAFRAGMENTO",  // S_ITEM_SHARD
  "OVO DE AGUA",  // S_ITEM_EGG_WATER
  "OVO FOSSIL",  // S_ITEM_EGG_FOSSIL
  "Cheio hoje: s\242 um lanche",  // S_FRUIT_FULL
  "10 fragmentos = 1 Megapedra",  // S_SHARD_AUTO
  "FOR +3",  // S_FRUIT_STA_UP
  "RES +3",  // S_FRUIT_RES_UP
  "VEL +3",  // S_FRUIT_VIT_UP
  "Tudo +3, que alegria!",  // S_FRUIT_GOLD_UP
  "Que alegria!",  // S_PEARL_HAPPY
  "Nham, cheinho!",  // S_FISH_YUM
  "FAZENDA",  // S_HUB_FARM
  "%u Pok\202mon",  // S_FARM_SUB_FMT
  "RESTAURAR",  // S_RESTORE
  "x%u",  // S_OWN_FMT
  "Bom em: %s, %s",  // S_GOOD_AT_FMT
  "PS %u  ATQ %u  DEF %u  VEL %u",  // S_BASE_FMT
  "FOR %u  RES %u  VEL %u",  // S_TRAIN_FMT
  "Tente outra equipe,",  // S_GYM_TIP1
  "ou treine com frutas",  // S_GYM_TIP2
  "Ins\241gnias",  // S_ST_BADGES
  "T\241tulos da Liga",  // S_ST_CHAMP
  "Achados",  // S_ST_FUN
  "%u h",  // S_HOURS_FMT
  "%u min",  // S_MINS_FMT
  "Comprar: %u pts?",  // S_BUY_FOR_FMT
  "Gastar %u pts?",  // S_SPEND_Q_FMT
  "PONTOS  %ld",  // S_BOOK_FMT
  "Esta semana",  // S_THIS_WEEK
  "Passos +%u  Outros +%u",  // S_BOOK_IN_FMT
  "Loja -%u  Lazer -%u",  // S_BOOK_OUT_FMT
  "Sem. passada: +%u  -%u",  // S_BOOK_LAST_FMT
  "SEM. PASSADA",  // S_WEEK_BANNER
  "Ganhou +%u, gastou %u",  // S_WEEK_SUM_FMT
  "HOQUEI",  // S_HOCKEY_BANNER
  "%u min hoje, +%u pts",  // S_HOCKEY_FMT
  "%u min hoje (j\240 no m\240ximo)",  // S_HOCKEY_MAX_FMT
  "BACKUP",  // S_BACKUP
  "SALVAR JA",  // S_BK_SAVE
  "Salvar novo backup?",  // S_BK_SAVE_Q
  "Backup salvo",  // S_BK_SAVED
  "Backup falhou",  // S_BK_FAIL
  "PREMIO",  // S_REWARD_BANNER
  "+%u pts (%u hoje)",  // S_REWARD_FMT
  "H\242quei +%u  Pr\210mio +%u",  // S_BOOK_EXTRA_FMT
  "Nao evolui dormindo",  // S_EVO_ASLEEP
  "A pr\242xima forma est\240 na fazenda",  // S_EVO_FARM
  "Cidade salva",  // S_PLACE_OK
  "Cidade nao achada",  // S_PLACE_BAD
  "PO\200AO RES",  // S_ITEM_POTION_END
  "ALTO",  // S_VOL_HIGH
  "M\220DIO",  // S_VOL_MED
  "BAIXO",  // S_VOL_LOW
  "%uh %umin para Niv.%u",  // S_NEXT_LVL_H_FMT
  "Registre 10 Pok\202mon de",  // S_UNLOCK_EASY_HINT
  "MENTA",  // S_ITEM_MINT
  "J\240 tem um na fazenda",  // S_FARM_HAS_ONE
  "DOCE BRILHANTE",  // S_ITEM_SHINY_CANDY
  "%s agora \202 brilhante!",  // S_SHINY_NOW_FMT
  "Sem cores brilhantes",  // S_NO_SHINY_ART
  "Provas",  // S_GYM_EVENTS
  "Batalha",  // S_GYM_BATTLE
  "Vit\242ria (%u turnos)",  // S_BATTLE_WON_FMT
  "Derrota (%u turnos)",  // S_BATTLE_LOST_FMT
  "+%u pontos",  // S_BATTLE_POINTS_FMT
  "{1} \032 {2}",  // S_REPLAY_ATTACK
  "{1} derrubou {2}!",  // S_REPLAY_KO
  "{1} usou {2}",  // S_REPLAY_USE
  "{1} acabou",  // S_REPLAY_EXPIRED
  "{1}: HP",  // S_REPLAY_HP
  "{1}: stats",  // S_REPLAY_STATS
  "Batalha!",  // S_REPLAY_START
  " Super eficaz",  // S_REPLAY_SUPER
  " Pouco eficaz",  // S_REPLAY_WEAK
  " Sem efeito",  // S_REPLAY_IMMUNE
  "Toque: r\240pido \372 segure: pular",  // S_REPLAY_HINT
  "Refor\207o",  // S_REPLAY_HELPING_HAND
  "Treinar",  // S_REPLAY_COACHING
  "Pulso de Cura",  // S_REPLAY_HEAL_PULSE
  "Orvalho",  // S_REPLAY_LIFE_DEW
  "Isca",  // S_REPLAY_REDIRECT
  "Refletor",  // S_REPLAY_BARRIER
  "Vento a Favor",  // S_REPLAY_TAILWIND
  "Sala Inversa",  // S_REPLAY_TRICK_ROOM
  "Susto",  // S_REPLAY_FAKE_OUT
  "Intimidar",  // S_REPLAY_INTIMIDATE
  "Resistente",  // S_REPLAY_STURDY
  "Embalo",  // S_REPLAY_MOXIE
  "Proteger",  // S_REPLAY_PROTECT
  "Dan\207a da Chuva",  // S_REPLAY_RAIN
  "Dia de Sol",  // S_REPLAY_SUN
  "Nevasca",  // S_REPLAY_SNOW
  "Afiar",  // S_REPLAY_SHARPEN
  "Recuperar",  // S_REPLAY_RECOVER
  "Provocar",  // S_REPLAY_TAUNT
  "Encanto",  // S_REPLAY_CHARM
  "Invocador",  // S_REPLAY_WEATHER_CALLER
  "For\207a",  // S_REPLAY_POWER
  "Regenerar",  // S_REPLAY_REGEN
  "Coura\207a",  // S_REPLAY_ARMOR
  "Envenenar",  // S_REPLAY_POISON
  "Queimar",  // S_REPLAY_BURN
  "Paralisar",  // S_REPLAY_PARALYZE
  "Dormir",  // S_REPLAY_SLEEP
  "Congelar",  // S_REPLAY_FREEZE
  "Cont\240gio",  // S_REPLAY_CONTACT
  "Relat\242rio da rota",  // S_IDLE_TITLE
  "Lutas: %u  Vit\242rias: %u",  // S_IDLE_FIGHTS_FMT
  "+%u pts",  // S_IDLE_POINTS_FMT
  "Treino: +%u Atq +%u Def +%u Vel",  // S_IDLE_TRAIN_FMT
  "Rota: %s  Nv %u",  // S_IDLE_ROUTE_FMT
  "Rota ligada - Nv %u",  // S_IDLE_ROUTE_ON_FMT
  "Ligar rota",  // S_IDLE_ROUTE_OFF
  "Rota em %s",  // S_IDLE_ROUTE_ELSE_FMT
  "Nenhuma luta ainda",  // S_IDLE_NONE
  "NOVO AMIGO!",  // S_TEAM_NEW_FRIEND
  "UM PRESENTE!",  // S_TEAM_GIFT
  "%s entrou na fazenda!",  // S_TEAM_JOINED_FMT
  "ROTAS",  // S_HUB_ROUTES
  "Lutas f\240ceis em toda parte",  // S_HUB_ROUTES_HINT
  "TORNEIO",  // S_HUB_CUP
  "5 lutas, grandes pr\202mios",  // S_HUB_CUP_HINT
  "Rotas",  // S_ROUTES_TITLE
  "%s  Nv %u",  // S_ROUTE_ROW_FMT
  "AUTO",  // S_ROUTE_AUTO
  "Lutar: custa 2  AUTO: a cada 2h",  // S_ROUTES_HINT
  "Torneio: %s",  // S_CUP_TITLE_FMT
  "Luta %u/5",  // S_CUP_FIGHT_FMT
  "Pr\202mio",  // S_CUP_PRIZE
  "DISCO HABIL.",  // S_ITEM_ABILITY_DISC
  "OVO SHINY",  // S_ITEM_EGG_SHINY
  "Use no Status",  // S_DISC_SOON
  "Pr\242ximo golpe do aliado x1,5",  // S_SK_FX0
  "Aliados +1 Atq/Def, 3 turnos",  // S_SK_FX1
  "Cura metade do HP de um aliado",  // S_SK_FX2
  "Cura um pouco o HP do time",  // S_SK_FX3
  "Atrai ataques, 2 turnos",  // S_SK_FX4
  "Dano pela metade, 3 turnos",  // S_SK_FX5
  "Vel do time x2, 3 turnos",  // S_SK_FX6
  "Inverte a Vel, 4 turnos",  // S_SK_FX7
  "Turno 1: inimigo perde a vez",  // S_SK_FX8
  "Reduz 1 de Atq do inimigo",  // S_SK_FX9
  "Sobrevive a um KO com HP cheio",  // S_SK_FX10
  "+1 Atq a cada KO",  // S_SK_FX11
  "Bloqueia ataques neste turno",  // S_SK_FX12
  "Chuva por 5 turnos",  // S_SK_FX13
  "Sol por 5 turnos",  // S_SK_FX14
  "Neve por 5 turnos",  // S_SK_FX15
  "Sobe 1 o pr\242prio ataque",  // S_SK_FX16
  "Cura metade do HP total",  // S_SK_FX17
  "Inimigo sem suporte, 3 turnos",  // S_SK_FX18
  "Reduz 1 o ataque do inimigo",  // S_SK_FX19
  "Muda o clima por 5 turnos",  // S_SK_FX20
  "Ataques causam x1,1 de dano",  // S_SK_FX21
  "Cura 1/16 do HP por turno",  // S_SK_FX22
  "Recebe x0,9 de dano",  // S_SK_FX23
  "Envenena: -1/8 do HP por turno",  // S_SK_FX24
  "Queima: -1/16 HP e metade do Atq",  // S_SK_FX25
  "Paralisa: lento, perde a vez",  // S_SK_FX26
  "Faz dormir por 1 a 3 turnos",  // S_SK_FX27
  "Congela por ate 3 turnos",  // S_SK_FX28
  "Se atingido, pode dar status",  // S_SK_FX29
  "HP",  // S_SK_HP
  "Atq",  // S_SK_ATK
  "Def",  // S_SK_DEF
  "AtqE",  // S_SK_SPA
  "DefE",  // S_SK_SPD
  "Vel",  // S_SK_SPE
  "Genes %u/%u/%u",  // S_SK_GENES_FMT
  "Suporte",  // S_SK_SUPPORT
  "Passiva",  // S_SK_PASSIVE
  "Nenhuma",  // S_SK_NONE
  "Usar disco",  // S_SK_DISC_BTN
  "Disco: qualquer habilidade",  // S_SK_DISC_ON
  "Cuidar",  // S_SK_CARE
  "Toque numa linha para trocar",  // S_SK_TAP
  "Disco usado!",  // S_SK_DISC_USED
  "Chuva",  // S_BW_RAIN
  "Sol",  // S_BW_SUN
  "Neve",  // S_BW_SNOW
  "Tempestade",  // S_BW_STORM
  "{2} bloqueou o ataque de {1}",  // S_REPLAY_BLOCK
  "Clima: {1}",  // S_REPLAY_WEATHER
  "ENV",  // S_BS_TAG_POISON
  "QUE",  // S_BS_TAG_BURN
  "PAR",  // S_BS_TAG_PARALYSIS
  "SON",  // S_BS_TAG_SLEEP
  "GEL",  // S_BS_TAG_FREEZE
  "{1} nao consegue se mexer!",  // S_REPLAY_SKIP_PAR
  "{1} est\240 dormindo",  // S_REPLAY_SKIP_SLEEP
  "{1} est\240 congelado",  // S_REPLAY_SKIP_FREEZE
  "{1} acordou!",  // S_REPLAY_END_SLEEP
  "{1} descongelou!",  // S_REPLAY_END_FREEZE
  "{1} sofre com o veneno",  // S_REPLAY_DMG_POISON
  "{1} sofre com a queimadura",  // S_REPLAY_DMG_BURN
  "{1} sofre o recuo",  // S_REPLAY_RECOIL
  "Acertou {2} vezes!",  // S_REPLAY_HITS
  "Dojo",  // S_FUN_DOJO
  "Quiz",  // S_FUN_QUIZ
  "Cozinha",  // S_FUN_COOK
  "Safari",  // S_FUN_SAFARI
  "J\240 feito hoje",  // S_LZ_DONE
  "Precisa do SD",  // S_LZ_NEED_SD
  "Dispon\241vel",  // S_LZ_READY
  "Quem treina?",  // S_DOJO_PICK
  "Treinar qual atributo?",  // S_DOJO_STAT
  "Limite de treino de hoje",  // S_DOJO_CAP
  "J\240 est\240 no m\240ximo",  // S_DOJO_MAXED
  "%s +1!",  // S_DOJO_UP_FMT
  "Quem \202 esse Pok\202mon?",  // S_QUIZ_TITLE
  "Pergunta %u de 5",  // S_QUIZ_Q_FMT
  "Certo!",  // S_QUIZ_RIGHT
  "Era %s",  // S_QUIZ_WAS_FMT
  "%u de 5 certas",  // S_QUIZ_SCORE_FMT
  "+%u pontos",  // S_QUIZ_GAIN_FMT
  "5 silhuetas: adivinhe os nomes",  // S_QUIZ_RULES
  "Comida pronta para a pr\242xima luta",  // S_COOK_ACTIVE
  "Faltam ingredientes",  // S_COOK_LACKS
  "Fruta + peixe: b\242nus em uma luta",  // S_COOK_RULES
  "%s pronto!",  // S_COOK_DONE_FMT
  "Ensopado de for\207a",  // S_MEAL_ATK
  "Sopa de guarda",  // S_MEAL_DEF
  "Espeto veloz",  // S_MEAL_SPE
  "Banquete",  // S_MEAL_ALL
  "Apareceu um selvagem!",  // S_SAFARI_WILD
  "Tentar capturar",  // S_SAFARI_TRY
  "Chance de captura %u%%",  // S_SAFARI_CHANCE_FMT
  "Nada por aqui hoje",  // S_SAFARI_NONE
  "Limite semanal do safari",  // S_SAFARI_CAP
  "Voc\210 capturou %s!",  // S_SAFARI_WON_FMT
  "Fugiu...",  // S_SAFARI_LOST
  "Erro ao salvar",  // S_SAFARI_ERR
  "Treinar?",  // S_ASK_DOJO
  "Jogar?",  // S_ASK_QUIZ
  "Cozinhar?",  // S_ASK_COOK
  "Entrar?",  // S_ASK_SAFARI
  "Treinador",  // S_TRAIL_NODE_TRAINER
  "Item",  // S_TRAIL_NODE_ITEM
  "Selvagem",  // S_TRAIL_NODE_WILD
  "L\241der",  // S_TRAIL_NODE_LEADER
  "Trilha %u/10  Itens %u  L\241deres %u",  // S_IDLE_TRAIL_FMT
  "L\241der vencido!",  // S_TRAIL_LEADER_WON
  "Volta ao n\242 1",  // S_TRAIL_BACK
  "Evolui no nv.%u",  // S_EVO_AT_LV_FMT
  "+%u XP cada",  // S_XP_EACH_FMT
  "Nv.%u > Nv.%u!",  // S_LEVEL_UP_FMT
  "%s evoluiu para %s!",  // S_FARM_EVOLVED_FMT
  "Critico!",  // S_REPLAY_CRIT
  "{1} errou {2}!",  // S_REPLAY_MISS
  "{1} usou {2} e errou!",  // S_REPLAY_MOVE_MISS
  "Errou!",  // S_MISS_TAG
  "Pedra de Fogo",  // S_ITEM_STONE_FIRE
  "Pedra da Agua",  // S_ITEM_STONE_WATER
  "Pedra do Trovao",  // S_ITEM_STONE_THUNDER
  "Pedra da Folha",  // S_ITEM_STONE_LEAF
  "Pedra da Lua",  // S_ITEM_STONE_MOON
  "Vitamina de HP",  // S_ITEM_VIT_HP
  "Vitamina AtqE",  // S_ITEM_VIT_SPA
  "Vitamina DefE",  // S_ITEM_VIT_SPD
  "Baga de Cura",  // S_ITEM_BERRY_HEAL
  "Baga Antiestado",  // S_ITEM_BERRY_CURE
  "Ataque X",  // S_ITEM_X_ATTACK
  "Faixa de Poder",  // S_ITEM_HELD_POWER
  "Precisa de uma pedra",  // S_EVO_STONE_ONLY
  "Evolui de dia",  // S_EVO_NEED_DAY
  "Evolui de noite",  // S_EVO_NEED_NIGHT
  "Precisa de vinculo alto",  // S_EVO_NEED_BOND
  "Precisa do relogio",  // S_EVO_NEED_CLOCK
  "Nao faz efeito",  // S_STONE_NOTHING
  "A proxima forma esta na fazenda",  // S_STONE_FARM
  "Agora ele leva",  // S_HELD_ON
  "Guardada",  // S_HELD_OFF
  "Pronto para a proxima luta",  // S_KIT_ON
  "Fora da proxima luta",  // S_KIT_OFF
  "Batalha e Evolucao",  // S_SHOP2_TITLE
  "Verde: boa vantagem  Vermelho: risco",  // S_TEAM_HINT
  "Tras",  // S_POS_BACK
  "Faixa Focal",  // S_ITEM_HELD_SASH
  "Sobras",  // S_ITEM_HELD_LEFTOVERS
  "Placa de Fogo",  // S_ITEM_HELD_PLATE_FIRE
  "Placa de Agua",  // S_ITEM_HELD_PLATE_WATER
  "Placa de Planta",  // S_ITEM_HELD_PLATE_GRASS
  "Placa Eletrica",  // S_ITEM_HELD_PLATE_ELECTRIC
  "Colete Solido",  // S_ITEM_HELD_GUARD_PHYS
  "Colete Especial",  // S_ITEM_HELD_GUARD_SPEC
  "Atq e AtqEsp x1.1",  // S_HELD_FX_POWER
  "HP cheio: sobrevive a KO (1x)",  // S_HELD_FX_SASH
  "Cura 1/16 do HP por turno",  // S_HELD_FX_LEFTOVERS
  "Golpes de Fogo x1.2",  // S_HELD_FX_PLATE_FIRE
  "Golpes de Agua x1.2",  // S_HELD_FX_PLATE_WATER
  "Golpes de Planta x1.2",  // S_HELD_FX_PLATE_GRASS
  "Golpes Eletricos x1.2",  // S_HELD_FX_PLATE_ELECTRIC
  "Dano fisico x0.8",  // S_HELD_FX_GUARD_PHYS
  "Dano especial x0.8",  // S_HELD_FX_GUARD_SPEC
  "Ignora o clima",  // S_HELD_FX_UMBRELLA
  "Seu terreno dura 8 turnos",  // S_HELD_FX_CRYSTAL
  "Golpes de Agua x1.1 na chuva",  // S_HELD_FX_CAPE_RAIN
  "Golpes de Fogo x1.1 no sol",  // S_HELD_FX_CAPE_SUN
  "Golpes de Gelo x1.1 na neve",  // S_HELD_FX_CAPE_SNOW
  "Golpes Eletricos x1.1 na tempestade",  // S_HELD_FX_CAPE_STORM
  "Leva",  // S_HELD_LABEL
  "Baga de Fogo",  // S_ITEM_BERRY_RESIST_FIRE
  "Baga de Agua",  // S_ITEM_BERRY_RESIST_WATER
  "Baga de Planta",  // S_ITEM_BERRY_RESIST_GRASS
  "Corta um golpe super efetivo",  // S_BERRY_RESIST_FX
  "Premio: %s",  // S_LEADER_PRIZE_FMT
  "Premio: %s - recebido",  // S_LEADER_PRIZE_GOT_FMT
  "Premio: %s",  // S_LEADER_PRIZE_WON_FMT
  "Premios: %u",  // S_LEADER_PRIZES_WON_FMT
  "CRIAR",  // S_BREED_BTN
  "CRIACAO",  // S_BREED_TITLE
  "Escolha 2 da fazenda",  // S_BREED_PICK
  "%u/2 escolhidos",  // S_BREED_PICKED_FMT
  "INICIAR",  // S_BREED_START
  "Ovo em %uh %02um",  // S_BREED_LEFT_FMT
  "Criacao iniciada!",  // S_BREED_STARTED
  "Chegou um ovo criado!",  // S_BREED_EGG_SAY
  "Esse par ja criou hoje",  // S_BREED_LIMIT
  "Abra antes os ovos criados",  // S_BREED_FULL
  "Relogio sem hora",  // S_BREED_NO_CLOCK
  "Escolha 2 antes",  // S_BREED_NEED_TWO
  "Pronto em 12 h",  // S_BREED_HINT
  "OVO CRIADO",  // S_ITEM_EGG_BRED
  "Faltam 2 na fazenda",  // S_BREED_NEED_FARM
  "Ovos criados: %u",  // S_BREED_STOCK_FMT
  "%s aprendeu %s!",  // S_MOVE_LEARNED_FMT
  "NOVO",  // S_MOVE_NEW_TAG
  "{1} se segurou com a {2}!",  // S_REPLAY_ITEM_SASH
  "{1} recuperou HP com as {2}",  // S_REPLAY_ITEM_LEFTOVERS
  "{1} comeu a {2} e reduziu o dano!",  // S_REPLAY_ITEM_RESIST
  "{1} comeu a {2} e recuperou HP!",  // S_REPLAY_ITEM_HEAL
  "{1} comeu a {2}: estado bloqueado!",  // S_REPLAY_ITEM_CURE
  "{1} precisa recarregar",  // S_REPLAY_RECHARGE
  "Terreno eletrico",  // S_BT_ELECTRIC
  "Terreno relvado",  // S_BT_GRASSY
  "Terreno de nevoa",  // S_BT_MISTY
  "Terreno psiquico",  // S_BT_PSYCHIC
  "{1} ativo!",  // S_REPLAY_TERRAIN
  "{1} entrou na fase 2!",  // S_REPLAY_PHASE
  "Hora de acelerar. Me acompanhe!",  // S_PHASE_KANTO
  "Ascensao do Dragao! O ceu e meu!",  // S_PHASE_JOHTO
  "Mega poder! Duro como o aco!",  // S_PHASE_HOENN
  "Sinta a terra tremer!",  // S_PHASE_SINNOH
  "Danca das Borboletas! Sinta o calor!",  // S_PHASE_UNOVA
  "Mente calma, campo calmo.",  // S_PHASE_KALOS
  "O poder Z cresce!",  // S_PHASE_ALOLA
  "Dinamax! Campeao nao cai!",  // S_PHASE_GALAR
  "Mudei de estilo. Aguente!",  // S_PHASE_PALDEA
  "Par raro: brilho +1/%u",  // S_BREED_RARE_FMT
  "Golpe: %s",  // S_BREED_MOVE_FMT
  "Passiva: %s",  // S_BREED_PAS_FMT
  "EVOLUCAO",  // S_BAGTAB_EVO
  "TREINO",  // S_BAGTAB_TRAIN
  "BAGAS",  // S_BAGTAB_BERRY
  "SEGURADOS",  // S_BAGTAB_HELD
  "OVOS",  // S_BAGTAB_EGG
  "OUTROS",  // S_BAGTAB_OTHER
  "Nada aqui",  // S_BAG_EMPTY
  "Usar em quem?",  // S_BAG_PICK_TARGET
  "So o parceiro pode usar",  // S_BAG_PARTNER_ONLY
  "PARCEIRO",  // S_BAG_PARTNER_TAG
  "Item para %s",  // S_BAG_FOR_FMT
  "ITEM",  // S_BAG_ITEM_BTN
  "%s pra fazenda",  // S_BAG_STORE_FMT
  "e abrir o ovo?",  // S_BAG_OPEN_EGG
  "%s foi pra fazenda",  // S_BAG_STORED_FMT
  "Fazenda cheia",  // S_FARM_FULL
  "Ninguem pode usar",  // S_BAG_NO_ONE
  "Como?",  // S_EVOS_WHAT
  "%s esta evoluindo!",  // S_EVOS_IS_FMT
  "Parabens!",  // S_EVOS_DONE
  "Toque para cancelar",  // S_EVOS_TAP_CANCEL
  "Toque para continuar",  // S_EVOS_TAP_OK
  "Nao pode evoluir agora",  // S_EVOS_NOT_NOW
  "Fazenda cheia: toque em quem soltar",  // S_FARM_REL_HEAD
  "Fazenda acima do limite: solte %u",  // S_FARM_OVER_FMT
  "Nao da para desfazer",  // S_FARM_REL_NOTE
  "%s foi solto",  // S_RELEASED_FMT
  "COLECAO",  // S_COL_HEAD
  "TIPOS",  // S_COL_BTN
  "Colecao +%s%%",  // S_COL_TAG_FMT
  "Degraus: 3 / 6 / 9 / 12 do tipo",  // S_COL_HINT
  "Conta Nv%d+ na fazenda",  // S_COL_LV_FMT
  "Sombrinha",  // S_ITEM_HELD_UMBRELLA
  "Cristal de Terreno",  // S_ITEM_HELD_CRYSTAL
  "Capa da Chuva",  // S_ITEM_HELD_CAPE_RAIN
  "Capa do Sol",  // S_ITEM_HELD_CAPE_SUN
  "Capa da Neve",  // S_ITEM_HELD_CAPE_SNOW
  "Capa da Tempestade",  // S_ITEM_HELD_CAPE_STORM
  "Time: auto",  // S_RT_TEAM_AUTO
  "Time: seu",  // S_RT_TEAM_SET
  "Escolha ate 2 (nenhum = auto)",  // S_RT_PICK_HINT
  "Salvar",  // S_RT_SAVE
  "Um escolhido nao esta mais",  // S_RT_MISSING
  "Trilha de Kanto",  // S_RN_0
  "Trilha do Bosque",  // S_RN_1
  "Caminho da Praia",  // S_RN_2
  "Passo da Montanha",  // S_RN_3
  "Estrada do Vulcao",  // S_RN_4
  "Campo Aberto",  // S_RN_5
  "Trilha da Neve",  // S_RN_6
  "Trilha de Johto",  // S_RN_7
  "Trilha de Hoenn",  // S_RN_8
  "Trilha de Sinnoh",  // S_RN_9
  "Trilha de Unova",  // S_RN_10
  "Trilha de Kalos",  // S_RN_11
  "Trilha de Alola",  // S_RN_12
  "Trilha de Galar",  // S_RN_13
  "Trilha de Paldea",  // S_RN_14
  "Campo",  // S_BIOME_0
  "Praia",  // S_BIOME_1
  "Bosque",  // S_BIOME_2
  "Vulcao",  // S_BIOME_3
  "Montanha",  // S_BIOME_4
  "Neve",  // S_BIOME_5
  "Misto",  // S_BIOME_ANY
  "Faixa %d  Nv %d+",  // S_RT_BAND_FMT
  "Pede Nv %d",  // S_RT_LOCK_FMT
  "%u/10 volta %u",  // S_RT_NODE_FMT
  "Toque: lutar  Deslize: voltar",  // S_RT_SUB_HINT
  "Faltam %u (%um)",  // S_EN_LACK_M_FMT
  "Faltam %u (%uh%02um)",  // S_EN_LACK_HM_FMT
  "Cheia",  // S_EN_FULL
  "+%u em %s",  // S_EN_NEXT_FMT
  "Energia %u/%u",  // S_EN_BAL_FMT
  "%u en",  // S_EN_COST_FMT
  "Lutar: custa %u en",  // S_EN_ROUTE_COST_FMT
  "%u en + %u pts?",  // S_SPEND_EN_PTS_FMT
  "%u en + %u pts + itens?",  // S_SPEND_EN_COOK_FMT
  "Erro ao salvar energia",  // S_EN_SAVE_ERR
  "ESCOLHER GOLPE",  // S_MP_TITLE
  "%s Nv.%u - Slot %d",  // S_MP_SUB_FMT
  "EM USO",  // S_MP_IN_USE
  "F\241sico",  // S_MP_CAT_PHYS
  "Especial",  // S_MP_CAT_SPEC
  "Estado",  // S_MP_CAT_STAT
  "Pod %u",  // S_MP_PWR_FMT
  "Prec %u%%",  // S_MP_ACC_FMT
  "Prec sempre",  // S_MP_ACC_ALWAYS
  "Prio %+d",  // S_MP_PRIO_FMT
  "Nv %u",  // S_MP_LV_FMT
  "Aprende no Nv %u",  // S_MP_LOCKED_FMT
  "Sem golpes",  // S_MP_EMPTY
  "Perde pr\242ximo turno (recarga)",  // S_MP_FX_RECHARGE
  "El\202t x1,3, sem sono, 5t",  // S_MP_FX_T_ELEC
  "Planta x1,3, +1/16 HP, 5t",  // S_MP_FX_T_GRASS
  "Dragao x0,5, sem status, 5t",  // S_MP_FX_T_MISTY
  "Ps\241q x1,3, sem prio, 5t",  // S_MP_FX_T_PSYCH
  "Recuo 1/4 do dano",  // S_MP_FX_RECOIL_Q
  "Recuo 1/3 do dano",  // S_MP_FX_RECOIL_T
  "Recuo 1/2 do dano",  // S_MP_FX_RECOIL_H
  "Acerta 2 vezes",  // S_MP_FX_HITS2
  "Acerta 2 a 5 vezes",  // S_MP_FX_HITS25
  "Atq +1 ao acertar",  // S_MP_FX_SELF_ATK_UP
  "AtqEsp -2 ao acertar",  // S_MP_FX_SELF_SPA_DOWN
  "Vel -1 ao acertar",  // S_MP_FX_SELF_SPE_DOWN
  "Vel +1 ao acertar",  // S_MP_FX_SELF_SPE_UP
  "Cura 1/2 do dano",  // S_MP_FX_DRAIN
  "TELA",  // S_REST_BTN
  "REPOUSO DA TELA",  // S_REST_TITLE
  "3 s",  // S_REST_3S
  "1 min",  // S_REST_1M
  "10 min",  // S_REST_10M
  "1 h",  // S_REST_1H
  "Lado carregador",  // S_ROT_TITLE
  "Direita",  // S_ROT_RIGHT
  "Embaixo",  // S_ROT_BOTTOM
  "Esquerda",  // S_ROT_LEFT
  "Em cima",  // S_ROT_TOP
  "REVANCHE! Nv.%u/5 (0 en)",  // S_VS_READY_FMT
  "Buscador %u/500 (Nv.%u/5)",  // S_VS_CHARGE_FMT
  "Faltam %u passos",  // S_VS_NEED_STEPS_FMT
  "Buscador pronto! Toque um l\241der vencido",  // S_VS_LIST_READY
  "Buscador: %u/500 passos",  // S_VS_LIST_CHARGE_FMT
  "Buscador pronto! Abra uma regiao",  // S_VS_RT_LIST_READY
  "Ven\207a uma luta nesta regiao antes",  // S_VS_ROUTE_LOCKED
  "REVANCHE PASSOS Nv.%u/5",  // S_VS_GYM_BTN_FMT
  "0 en  Nao gasta intento di\240rio",  // S_VS_GYM_SUB_READY
  "Revanche Nv.%u vencida!",  // S_VS_END_WON_FMT
  "Revanche Nv.%u perdida",  // S_VS_END_LOST_FMT
  "Limite di\240rio de pontos",  // S_VS_DAILY_CAP
  "Erro ao salvar buscador",  // S_VS_SAVE_ERR
  "R%u",  // S_VS_TAG_FMT
  "Manha",  // S_DP_0
  "Dia",    // S_DP_1
  "Tarde",  // S_DP_2
  "Noite",  // S_DP_3
  "Sol",         // S_RWX_SUN
  "Chuva",       // S_RWX_RAIN
  "Neve",        // S_RWX_SNOW
  "Tempestade",  // S_RWX_STORM
  "Surto de %s em %s em %ud",  // S_OB_WARN_FMT
  "Surto! %s em %s",         // S_OB_ACTIVE_FMT
  "Surto: %s chegou!",       // S_OB_JOINED_FMT
  "LISTA",                   // S_FL_BTN
  "Meus Pok\202mon: %u",      // S_FL_HEAD_FMT
  "N\241vel",                 // S_FL_LEVEL
  "Nome",                    // S_FL_NAME
  "Tipo",                    // S_FL_TYPE
  "Favor.",                  // S_FL_FAV
  "Com voc\210",              // S_FL_MINE
  "VOLTAR",                  // S_FL_BACK
};

// Nomes de medalha em suas tres longitudes [medalha].
// Apenas ASCII (verificado por test_i18n.cpp).
static const char *const MED_NAME[MED_COUNT] = {
  "Niv.10", "Niv.20", "Niv.30", "SEQ 7", "LACO", "FORMA MAX", "EM FORMA", "CURADO", "SHINY", "LENDA", "FORTE", "VELOZ", "SEQ 30", "XEQUE-MATE", "NOVO RECORDE"
};
static const char *const MED_LBL[MED_COUNT] = {
  "Niv10", "Niv20", "Niv30", "7DIAS", "LACO", "MAX", "FIT", "CURA", "SHINY", "LENDA", "FOR", "VEL", "30DIAS", "MATE", "MARCA"
};
static const char *const MED_DSC[MED_COUNT] = {
  "NIVEL 10", "NIVEL 20", "NIVEL 30", "SEQ 7 DIAS", "LACO MAX", "FORMA FINAL", "EM FORMA", "FOI CURADO", "FORMA SHINY", "LENDARIO", "FORCA 50", "VELOC. 50", "SEQ 30 DIAS", "VIT. XADREZ", "RECORDE XADREZ"
};

const char *T(StrId id)       { return STRINGS[id]; }
const char *medalName(int i)  { return MED_NAME[i]; }
const char *medalLabel(int i) { return MED_LBL[i]; }
const char *medalDesc(int i)  { return MED_DSC[i]; }
