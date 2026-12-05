// Fase 7.12b: palancas de nivel de la Copa (docs/battle/EQUILIBRIO-7-12b.md). Herramienta, no entra en `make`.
// Uso: sim_cup_levels [region [semillas/equipo [MASCARAS(5) [DELTA(5, '3'=0, '2'=-1) [D [K [B(5 digitos)]]]]]]]
//   nivel del rival = media + B[m] + (media-30)/D - K + DELTA[m] (la regla de la 7.12b = D 5, K 4, B 67789; la de la 7.7 = D 4, K 2; desde la 8.4 menuCupFoeLevel usa MENU_REGION_TUNE: ver sim_region_adj.cpp).
//   mascara por miembro: 1 sin baya, 2 sin objeto, 4 sin pasiva, 8 golpes automaticos. Salida: % de campeon (Nv30/50/70/90, treino 40/60) y
//   en que miembro (0..3 alto mando, 4 campeon, 5 = campeon) cae el equipo con treino 40.
// Compilar igual que sim_rival_ablate.cpp.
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
static Athlete trained(int16_t dex, uint8_t tr){ Athlete a=athleteOf(dex); a.trAtk=a.trDef=a.trSpe=tr; return a;}
struct Tm { const char* n; int16_t d[3]; };
static const Tm EQ[] = {{"a",{9,3,6}},{"b",{65,94,149}},{"c",{143,130,59}},{"d",{68,131,135}},{"e",{130,196,248}},{"f",{445,448,373}},{"g",{3,143,26}},{"h",{6,12,15}},{"i",{94,208,68}},{"j",{149,87,135}}};
static int G_D=5,G_K=4; static int G_B[5]={6,7,7,8,9};
static int G_MASK[5]={0,0,0,0,0}; static int G_DELTA[5]={0,0,0,0,0};
static Athlete rival(int region,int m,int slot,int16_t dex,uint8_t foeLv){
  Athlete a = menuCupRival(dex);
  if(const RivalMon* p=rivalPlan(region,true,m,slot)){ RivalMon q=*p; int mask=G_MASK[m];
    if(mask&1) q.kit=0; if(mask&2) q.held=0; if(mask&4) q.passive=0; if(mask&8) q.moves[0]=q.moves[1]=q.moves[2]=q.moves[3]=0;
    rivalApplyPlan(a,q,foeLv,true);}
  return a;
}
static int wins(const Tm&t,int lv,int tr,int region,uint32_t seed){
  Athlete a[3]; for(int i=0;i<3;++i)a[i]=trained(t.d[i],tr);
  const uint16_t lvs[3]={(uint16_t)lv,(uint16_t)lv,(uint16_t)lv}; simApplyAutoMoves(a,lvs);
  const int16_t dx[3]={t.d[0],t.d[1],t.d[2]}; const uint8_t bonds[3]={0,0,0}; const uint8_t avg=menuTeamLevel(lvs,dx);
  for(int m=0;m<5;++m){ uint8_t fl=menuClampLevel((int)avg+G_B[m]+(avg>30?avg-30:0)/G_D-G_K+G_DELTA[m]);
    Athlete r[3]; for(int i=0;i<3;++i) r[i]=rival(region,m,i,LEAGUE[region][m].team[i],fl);
    BattleState s; BattleLog log={};
    battleGymInit(s,a,lvs,bonds,LEAGUE[region][m].team,leagueDifficulty(region,m),seed+m*104729u,fl,r,nullptr,BW_NONE,true,true,PHASE_OF(m,region));
    if(battleRun(s,log)!=0) return m; }
  return 5;
}
int main(int argc,char**argv){
  int region=argc>1?atoi(argv[1]):0; int semi=argc>2?atoi(argv[2]):1000; if(argc>5) G_D=atoi(argv[5]); if(argc>6) G_K=atoi(argv[6]); if(argc>7) for(int m=0;m<5;++m) G_B[m]=argv[7][m]-'0';
  if(argc>3) for(int m=0;m<5;++m) G_MASK[m]=argv[3][m]>='a'?argv[3][m]-'a'+10:argv[3][m]-'0';
  if(argc>4) for(int m=0;m<5;++m) G_DELTA[m]=argv[4][m]-'0'-3; // '3' = 0, '2' = -1 ...
  printf("r%d m=%s d=%s D%d K%d B%d%d%d%d%d:",region,argc>3?argv[3]:"0",argc>4?argv[4]:"33333",G_D,G_K,G_B[0],G_B[1],G_B[2],G_B[3],G_B[4]);
  for(int lv:{30,50,70,90}) for(int tr:{40,60}){ int c=0,n=0; for(const Tm&t:EQ) for(int k=0;k<semi;++k){ c+=wins(t,lv,tr,region,7000+k*7919)==5; ++n;} printf(" Nv%d/t%d %5.2f",lv,tr,100.0*c/n); }
  printf("\n");
  for(int lv:{30,50,70}) { int h[6]={0}; int n=0; for(const Tm&t:EQ) for(int k=0;k<semi;++k){ ++h[wins(t,lv,40,region,7000+k*7919)]; ++n;} printf("  Nv%d t40 cai no membro:",lv); for(int i=0;i<6;++i) printf(" %d:%.1f",i,100.0*h[i]/n); printf("\n"); }
}
