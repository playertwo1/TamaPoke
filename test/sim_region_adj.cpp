// Fase 8.4: palancas de nivel por region (docs/battle/EQUILIBRIO-8-4.md). Herramienta, no entra en `make`.
// Uso: sim_region_adj g REGION BASE STEP [semillas/equipo=125] [niveles=30,60] -> ginasios: media de los 8 (treino 30); nivel del rival = menuGymFoeLevel - BASE - (media-30)/STEP (STEP 0 = sin escala)
//      sim_region_adj r REGION [semillas-gimnasio=125 [semillas-copa=1000]]  -> las dos con menuGymFoeLevel/menuCupFoeLevel de verdad (tabla de battle_menu.h)
//      sim_region_adj c REGION K D [semillas/equipo=1000] [DELTA(5 digitos, '3'=0 '4'=+1 '2'=-1 por miembro)]  -> Copa: % de campeon (treino 40 y 60), ajuste = (media-30)/D - K
//   K y D con los defectos de hoy: K 4 D 5. Equipos y semillas = test_menu.cpp (10 equipos; Copa 7000+k*7919, ginasios 1000+k*7919).
// Compilar (MSYS2): g++ -std=c++17 -O2 -include win_compat.h -I shim -I ../sim/third_party/ArduinoJson/src -o build/sim_region_adj sim_region_adj.cpp shim/shim.cpp ../pet.cpp ../i18n.cpp ../weather.cpp ../holiday.cpp ../stackchan.cpp
#include "../battle_menu.h"
#include "../gyms.h"
#include "../skills.h"
#include "../idle_battle.h"
#include "sim_player_moves.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
// 8.14: la fase 2 del campeon (m = 4) entra salvo con -DNOPHASE (la medida de "antes")
#ifdef NOPHASE
#define PHASE_OF(m,region) -1
#else
#define PHASE_OF(m,region) ((m)==4?(region):-1)
#endif
// 9.B: SIM_COL=n (decimas de %) da el bonus de coleccion a los 3 del jugador (50 = 12 del tipo, el peor caso); sin la variable = 0, como siempre
static Athlete trained(int16_t dex, uint8_t tr){ Athlete a=athleteOf(dex); a.trAtk=a.trDef=a.trSpe=tr; const char* c=getenv("SIM_COL"); if(c) a.col=(uint8_t)atoi(c); return a;}
struct Tm { int16_t d[3]; };
static const Tm EQ[] = {{{9,3,6}},{{65,94,149}},{{143,130,59}},{{68,131,135}},{{130,196,248}},{{445,448,373}},{{3,143,26}},{{6,12,15}},{{94,208,68}},{{149,87,135}}};
static double gymMean(int region,int L,int base,int step,int semi){
  int win=0,n=0;
  for(int g=0;g<8;++g) for(const Tm&t:EQ) for(int k=0;k<semi;++k){
    Athlete a[3]; for(int i=0;i<3;++i)a[i]=trained(t.d[i],30);
    const uint16_t lvs[3]={(uint16_t)L,(uint16_t)L,(uint16_t)L}; simApplyPlayerMoves(a,lvs);
    const int16_t dx[3]={t.d[0],t.d[1],t.d[2]}; const uint8_t bonds[3]={0,0,0};
    const uint8_t diff=gymDifficulty(region,g),avg=menuTeamLevel(lvs,dx);
    const int off=-base-((step>0&&avg>30)?(avg-30)/step:0);
    const uint8_t foeLv=menuClampLevel((int)(avg+MENU_GYM_BONUS_FIRST+g)+off);
    Athlete riv[3]; for(int i=0;i<3;++i) riv[i]=menuGymRival(region,g,i,GYMS[region][g].leader.team[i],diff,menuTeamTraining(a),avg,foeLv);
    static BattleState s; static BattleLog log; log={};
    battleGymInit(s,a,lvs,bonds,GYMS[region][g].leader.team,diff,1000+k*7919,foeLv,riv,nullptr,BW_NONE,false,true);
    battleRun(s,log); win+=s.winner==0; ++n; }
  return 100.0*win/n;
}
// modo 'r': usa menuGymFoeLevel / menuCupFoeLevel de verdad (battle_menu.h con la tabla por region)
static double gymReal(int region,int L,int semi){
  int win=0,n=0;
  for(int g=0;g<8;++g) for(const Tm&t:EQ) for(int k=0;k<semi;++k){
    Athlete a[3]; for(int i=0;i<3;++i)a[i]=trained(t.d[i],30);
    const uint16_t lvs[3]={(uint16_t)L,(uint16_t)L,(uint16_t)L}; simApplyPlayerMoves(a,lvs);
    const int16_t dx[3]={t.d[0],t.d[1],t.d[2]}; const uint8_t bonds[3]={0,0,0};
    const uint8_t diff=gymDifficulty(region,g),avg=menuTeamLevel(lvs,dx),foeLv=menuGymFoeLevel(avg,g,region);
    Athlete riv[3]; for(int i=0;i<3;++i) riv[i]=menuGymRival(region,g,i,GYMS[region][g].leader.team[i],diff,menuTeamTraining(a),avg,foeLv);
    static BattleState s; static BattleLog log; log={};
    battleGymInit(s,a,lvs,bonds,GYMS[region][g].leader.team,diff,1000+k*7919,foeLv,riv,nullptr,BW_NONE,true,true);
    battleRun(s,log); win+=s.winner==0; ++n; }
  return 100.0*win/n;
}
static int cupReal(const Tm&t,int lv,int tr,int region,uint32_t seed){
  Athlete a[3]; for(int i=0;i<3;++i)a[i]=trained(t.d[i],tr);
  const uint16_t lvs[3]={(uint16_t)lv,(uint16_t)lv,(uint16_t)lv}; simApplyAutoMoves(a,lvs);
  const int16_t dx[3]={t.d[0],t.d[1],t.d[2]}; const uint8_t bonds[3]={0,0,0}; const uint8_t avg=menuTeamLevel(lvs,dx);
  for(int m=0;m<CUP_FIGHTS;++m){ const uint8_t fl=menuCupFoeLevel(avg,m,region);
    Athlete r[3]; for(int i=0;i<3;++i) r[i]=menuCupRivalAt(region,m,i,LEAGUE[region][m].team[i],fl);
    static BattleState s; static BattleLog log; log={};
    battleGymInit(s,a,lvs,bonds,LEAGUE[region][m].team,leagueDifficulty(region,m),seed+m*104729u,fl,r,nullptr,BW_NONE,true,true,PHASE_OF(m,region));
    if(battleRun(s,log)!=0) return m; }
  return 5;
}
static int G_K=4,G_D=5; static int G_DL[5]={0,0,0,0,0};
static int cupWins(const Tm&t,int lv,int tr,int region,uint32_t seed){
  Athlete a[3]; for(int i=0;i<3;++i)a[i]=trained(t.d[i],tr);
  const uint16_t lvs[3]={(uint16_t)lv,(uint16_t)lv,(uint16_t)lv}; simApplyAutoMoves(a,lvs);
  const int16_t dx[3]={t.d[0],t.d[1],t.d[2]}; const uint8_t bonds[3]={0,0,0}; const uint8_t avg=menuTeamLevel(lvs,dx);
  for(int m=0;m<CUP_FIGHTS;++m){ uint8_t fl=menuClampLevel((int)avg+MENU_CUP_BONUS[m]+(avg>30?avg-30:0)/G_D-G_K+G_DL[m]);
    Athlete r[3]; for(int i=0;i<3;++i) r[i]=menuCupRivalAt(region,m,i,LEAGUE[region][m].team[i],fl);
    static BattleState s; static BattleLog log; log={};
    battleGymInit(s,a,lvs,bonds,LEAGUE[region][m].team,leagueDifficulty(region,m),seed+m*104729u,fl,r,nullptr,BW_NONE,true,true,PHASE_OF(m,region));
    if(battleRun(s,log)!=0) return m; }
  return 5;
}
int main(int argc,char**argv){
  if(argc<4) return 1;
  const char mode=argv[1][0]; const int region=atoi(argv[2]);
  if(mode=='r'){ int gs=atoi(argv[3]); int cs=argc>4?atoi(argv[4]):1000; // r REGION semillas-gym semillas-copa
    printf("r%d gym(tr30):",region); for(int L:{30,45,60,80}) printf(" Nv%d %5.2f",L,gymReal(region,L,gs));
    printf(" | copa:"); for(int lv:{30,50,70}) for(int tr:{40,60}){ int c=0,n=0; for(const Tm&t:EQ) for(int k=0;k<cs;++k){ c+=cupReal(t,lv,tr,region,7000+k*7919)==5; ++n;} printf(" Nv%d/t%d %5.2f",lv,tr,100.0*c/n); }
    printf("\n"); return 0; }
  if(mode=='g'){ int base=atoi(argv[3]); int step=atoi(argv[4]); int semi=argc>5?atoi(argv[5]):125;
    char lv[64]; snprintf(lv,sizeof lv,"%s",argc>6?argv[6]:"30,60");
    printf("gym r%d base%d step%d:",region,base,step);
    for(char*t=strtok(lv,",");t;t=strtok(nullptr,",")){ int L=atoi(t); printf(" Nv%d %5.2f",L,gymMean(region,L,base,step,semi)); }
    printf("\n"); return 0; }
  G_K=atoi(argv[3]); G_D=argc>4?atoi(argv[4]):5; int semi=argc>5?atoi(argv[5]):1000; if(argc>6) for(int m=0;m<5;++m) G_DL[m]=argv[6][m]-'3';
  printf("cup r%d K%d D%d dl=%s:",region,G_K,G_D,argc>6?argv[6]:"33333");
  for(int lv:{30,50,70}) for(int tr:{40,60}){ int c=0,n=0; for(const Tm&t:EQ) for(int k=0;k<semi;++k){ c+=cupWins(t,lv,tr,region,7000+k*7919)==5; ++n;} printf(" Nv%d/t%d %5.2f",lv,tr,100.0*c/n); }
  printf("\n");
}
