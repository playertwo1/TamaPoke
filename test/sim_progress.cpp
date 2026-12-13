// Balanceamento da progressao (docs/battle/PROGRESSAO.md). Ferramenta, nao entra em `make`.
// Uso: sim_progress f  -> para cada luta, % de vitoria por nivel fixo do lider (acha o nivel que da ~60 %)
//      sim_progress v  -> confere a tabela de progress.h: % no nivel recomendado, 4 abaixo e 4 acima
// Times de gente comum: 3 linhas sorteadas (comuns/raras das regioes ja abertas) na forma que teriam
// naquele nivel. Compilar como sim_region_adj.cpp.
#include "../battle_menu.h"
#include "../gyms.h"
#include "../idle_battle.h"
#include "../progress.h"
#include "sim_player_moves.h"
#include <cstdio>
#include <cstring>
static uint32_t R; static uint32_t rnd(){ R=idleHash(R+0x1234567); return R; }
static int16_t pick(int region,int lv){
  for(;;){ int16_t d=1+rnd()%REGIONS[region].last;
    if(DEX_TBL[d].rarity!=R_COMUN&&DEX_TBL[d].rarity!=R_RARO) continue;
    for(int g=0;g<4&&DEX_TBL[d].evolvesTo&&DEX_TBL[d].evolveLevel&&DEX_TBL[d].evolveLevel<=lv;++g) d=DEX_TBL[d].evolvesTo;
    if(d<=BATTLE_COUNT) return d; } }
// i 0..7 ginasio, 8..12 liga
static double win(int region,int i,int lv,int f[3],int teams,int seeds){
  int w=0,n=0; const bool lg=i>=8; const int m=i-8;
  const GymPerson&p=lg?LEAGUE[region][m]:GYMS[region][i].leader;
  for(int t=0;t<teams;++t){ R=idleHash(t*7919+region*131);
    Athlete a[3]; const uint16_t lvs[3]={(uint16_t)lv,(uint16_t)lv,(uint16_t)lv}; const uint8_t b[3]={40,0,0};
    for(int k=0;k<3;++k){ a[k]=athleteOf(pick(region,lv)); int tr=k?lv/4:lv/2; a[k].trAtk=a[k].trDef=a[k].trSpe=tr; }
    simApplyAutoMoves(a,lvs);
    const uint8_t fl[3]={(uint8_t)f[0],(uint8_t)f[1],(uint8_t)f[2]}; const uint8_t diff=lg?leagueDifficulty(region,m):gymDifficulty(region,i);
    Athlete rv[3]; for(int k=0;k<3;++k) rv[k]=lg?menuCupRivalAt(region,m,k,p.team[k],f[k]):progGymRival(region,i,k,p.team[k],diff,f[k]);
    for(int s=0;s<seeds;++s){ static BattleState st; static BattleLog log; log={};
      battleGymInit(st,a,lvs,b,p.team,diff,1000+s*7919+t*31,f[2],rv,nullptr,BW_NONE,true,true,lg&&m==4?region:-1,fl);
      w+=battleRun(st,log)==0; ++n; } }
  return 100.0*w/n; }
static int rec(int r,int i){ if(r==0) return i<8?12+3*i:35+(i-8)/4; int s=34+(r-1)*8; return i<8?s+i:s+8+(i-8)/4; }
static void lv3(int F,int i,int f[3]){ for(int k=0;k<3;++k){ f[k]=F-(i<8?2-k:0); if(f[k]<1)f[k]=1; } }
int main(int c,char**v){
  if(v[1][0]=='f') for(int r=0;r<9;++r) for(int i=0;i<13;++i){ int L=rec(r,i); printf("r%d %2d rec%3d:",r,i,L);
    for(int d=-12;d<=4;d+=2){ int F=L+d; if(F<1||F>100) {printf("   --");continue;} int f[3]={F,F,F}; printf(" %d=%2.0f",F,win(r,i,L,f,60,4)); } puts(""); }
  if(v[1][0]=='t') for(int r=0;r<9;++r){ int top=0; printf("  {"); for(int i=0;i<13;++i){ if(i==8) top=0; int L=rec(r,i); int lo=L-(i<8?8:12), F=L; if(F>100)F=100;
    for(;F>lo;--F){ int f[3]; lv3(F,i,f); if(win(r,i,L,f,80,4)>=(i<8?60:76)) break; } if(F<top)F=top; top=F; printf("%d%s",F,i<12?", ":""); fflush(stdout);} printf("},\n"); }
  if(v[1][0]=='v') for(int r=0;r<9;++r) for(int i=0;i<13;++i){ int F=PROG_LEVEL[r][i]; int f[3]; for(int k=0;k<3;++k) f[k]=progSlotLevel(F,k,i>=8); int L=rec(r,i);
    printf("r%d %2d lider%3d rec%3d: -5=%2.0f rec=%2.0f +5=%2.0f +10=%2.0f\n",r,i,F,L,win(r,i,L-5,f,60,4),win(r,i,L,f,60,4),win(r,i,L+5>100?100:L+5,f,60,4),win(r,i,L+10>100?100:L+10,f,60,4)); }
}
