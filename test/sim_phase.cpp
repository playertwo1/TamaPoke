// Fase 8.14: cuanto entra la fase 2 de los campeones y que cambia en la lucha del campeon (docs/battle/CAMPEOES-8-14.md). Herramienta, no entra en `make`.
// Uso: sim_phase [semillas/equipo=300] -> por region: % de las luchas contra el campeon (equipo fresco, 10 equipos de referencia, Nv30/50/70, treino 40/60,
//      el nivel del rival = menuCupFoeLevel) donde la fase entra, victoria del jugador sin y con fase, turno medio de entrada y log maximo.
// Compilar igual que sim_region_adj.cpp.
#include "../battle_menu.h"
#include "../gyms.h"
#include "../skills.h"
#include "../idle_battle.h"
#include "sim_player_moves.h"
#include <cstdio>
#include <cstdlib>
static Athlete trained(int16_t dex, uint8_t tr){ Athlete a=athleteOf(dex); a.trAtk=a.trDef=a.trSpe=tr; return a;}
struct Tm { int16_t d[3]; };
static const Tm EQ[] = {{{9,3,6}},{{65,94,149}},{{143,130,59}},{{68,131,135}},{{130,196,248}},{{445,448,373}},{{3,143,26}},{{6,12,15}},{{94,208,68}},{{149,87,135}}};
static const char* NOME[9]={"Blue","Lance","Steven","Cynthia","Alder","Diantha","Kukui","Leon","Geeta"};
int main(int argc,char**argv){
  const int semi=argc>1?atoi(argv[1]):300;
  printf("%-8s %6s %8s %8s %7s %6s %6s\n","campeao","fases%","vit.sem%","vit.com%","dif.","turno","log");
  const int only=argc>2?atoi(argv[2]):-1;
  for(int region=0;region<9;++region){ if(only>=0&&region!=only) continue;
    int n=0,trig=0,w0=0,w1=0,wTrig0=0,wTrig1=0,turns=0,maxLog=0;
    for(int lv:{30,50,70}) for(int tr:{40,60}) for(const Tm&t:EQ) for(int k=0;k<semi;++k){
      Athlete a[3]; for(int i=0;i<3;++i)a[i]=trained(t.d[i],tr);
      const uint16_t lvs[3]={(uint16_t)lv,(uint16_t)lv,(uint16_t)lv}; simApplyAutoMoves(a,lvs);
      const int16_t dx[3]={t.d[0],t.d[1],t.d[2]}; const uint8_t bonds[3]={0,0,0}; const uint8_t avg=menuTeamLevel(lvs,dx);
      const uint8_t fl=menuCupFoeLevel(avg,4,region);
      Athlete r[3]; for(int i=0;i<3;++i) r[i]=menuCupRivalAt(region,4,i,LEAGUE[region][4].team[i],fl);
      const uint32_t seed=7000+k*7919+4*104729u;
      static BattleState s0,s1; static BattleLog l0,l1; l0={}; l1={};
      battleGymInit(s0,a,lvs,bonds,LEAGUE[region][4].team,leagueDifficulty(region,4),seed,fl,r,nullptr,BW_NONE,true,true,-1);
      battleGymInit(s1,a,lvs,bonds,LEAGUE[region][4].team,leagueDifficulty(region,4),seed,fl,r,nullptr,BW_NONE,true,true,region);
      battleRun(s0,l0); battleRun(s1,l1);
      ++n; w0+=s0.winner==0; w1+=s1.winner==0; if(l1.n>maxLog) maxLog=l1.n;
      if(s1.phaseDone){ ++trig; turns+=s1.phaseTurn; wTrig0+=s0.winner==0; wTrig1+=s1.winner==0; }
    }
    printf("%-8s %6.1f %8.2f %8.2f %7.2f %6.1f %6d   (con fase: vit. %.1f -> %.1f %%)\n",NOME[region],100.0*trig/n,100.0*w0/n,100.0*w1/n,100.0*(w1-w0)/n,trig?(double)turns/trig:0.0,maxLog,
      trig?100.0*wTrig0/trig:0.0,trig?100.0*wTrig1/trig:0.0);
  }
}
