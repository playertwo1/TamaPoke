// Fase 7.12b: ablacion y palancas de nivel de los gimnasios rivales (docs/battle/EQUILIBRIO-7-12b.md). Herramienta, no entra en `make`.
// Uso: sim_rival_ablate [MASCARAS(8, hex por gimnasio, o 1 digito para todos) [region [nivel [BONUS(8, '5'=0: el nivel de menuGymFoeLevel de hoy, +0..+7; '7' = +2 reproduce la 7.12a) [PCT]]]]]
//   mascara: 1 sin baya, 2 sin objeto, 4 sin pasiva, 8 golpes automaticos (sin plan). BONUS = ajuste por gimnasio sobre menuGymFoeLevel (cada digito: valor - 5 niveles).
//   PCT = MENU_GYM_TRAIN_PCT alternativo. Salida: % de victoria por gimnasio de la region y la media (10 equipos x 125 semillas, treino 30).
// Compilar (MSYS2): g++ -std=c++17 -O2 -include win_compat.h -I shim -I ../sim/third_party/ArduinoJson/src -o build/sim_rival_ablate sim_rival_ablate.cpp shim/shim.cpp ../pet.cpp ../i18n.cpp ../weather.cpp ../holiday.cpp ../stackchan.cpp
#include "../battle_menu.h"
#include "../gyms.h"
#include "../skills.h"
#include "../idle_battle.h"
#include "sim_player_moves.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
static Athlete trained(int16_t dex, uint8_t tr){ Athlete a=athleteOf(dex); a.trAtk=a.trDef=a.trSpe=tr; return a;}
struct Tm { int16_t d[3]; };
static const Tm eq[] = {{{9,3,6}},{{65,94,149}},{{143,130,59}},{{68,131,135}},{{130,196,248}},{{445,448,373}},{{3,143,26}},{{6,12,15}},{{94,208,68}},{{149,87,135}}};
// mask: 1 sin baga, 2 sin item, 4 sin pasiva, 8 golpes automaticos (sin plan)
static int g_pct=55;
static Athlete lead(int16_t dex,uint8_t diff,uint8_t tr,uint8_t avg){Athlete a=leaderAthlete(dex,diff);int t=(int)tr+(int)avg*g_pct/100;if(t>100)t=100;if(t>a.trAtk)a.trAtk=a.trDef=a.trSpe=t;return a;}
static Athlete rival(int mask,int region,int gym,int slot,int16_t dex,uint8_t diff,uint8_t tr,uint8_t avg,uint8_t foeLv){
  Athlete a = lead(dex,diff,tr,avg);
  if(const RivalMon* p=rivalPlan(region,false,gym,slot)){
    RivalMon q=*p;
    if(mask&1) q.kit=0; if(mask&2) q.held=0; if(mask&4) q.passive=0;
    if(mask&8){ q.moves[0]=q.moves[1]=q.moves[2]=q.moves[3]=0; }
    rivalApplyPlan(a,q,foeLv);
  }
  return a;
}
int main(int argc,char**argv){
  const char* ms = argc>1?argv[1]:"00000000"; int mask0=0; const char* bs = argc>4?argv[4]:"55555555"; if(argc>5) g_pct=atoi(argv[5]); int region=argc>2?atoi(argv[2]):0; int L=argc>3?atoi(argv[3]):30;
  double tot=0; int N=0;
  printf("m=%s b=%s r%d Nv%d p%d:",ms,bs,region,L,g_pct);
  for(int g=0;g<8;++g){
    int win=0,n=0;
    for(const Tm&t:eq) for(int k=0;k<125;++k){
      Athlete a[3]; for(int i=0;i<3;++i)a[i]=trained(t.d[i],30);
      const uint16_t lvs[3]={(uint16_t)L,(uint16_t)L,(uint16_t)L};
      simApplyPlayerMoves(a,lvs);
      const int16_t dx[3]={t.d[0],t.d[1],t.d[2]}; const uint8_t bonds[3]={0,0,0};
      const uint8_t diff=gymDifficulty(region,g),avg=menuTeamLevel(lvs,dx),foeLv=menuClampLevel((int)menuGymFoeLevel(avg,g,region)+(bs[g]-'5'));
      Athlete riv[3]; for(int i=0;i<3;++i) riv[i]=rival(strlen(ms)==1?(ms[0]-'0'):(ms[g]>='a'?ms[g]-'a'+10:ms[g]-'0'),region,g,i,GYMS[region][g].leader.team[i],diff,menuTeamTraining(a),avg,foeLv);
      static BattleState s; static BattleLog log; log={};
      battleGymInit(s,a,lvs,bonds,GYMS[region][g].leader.team,diff,1000+k*7919,foeLv,riv,nullptr,BW_NONE,false,true);
      battleRun(s,log); win+=s.winner==0; ++n;
    }
    printf(" %5.1f",100.0*win/n); tot+=win; N+=n;
  }
  printf("  | media %5.2f\n",100.0*tot/N);
}
