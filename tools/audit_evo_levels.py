#!/usr/bin/env python3
"""Compara los niveles de evolucion de dex.h con PokeAPI (pokemon_evolution.csv, en tools/downloads/pokeapi).
Solo mira aristas evolvesTo; las ramas extra (DEX_BRANCHES) van a nivel de la principal. Uso: python tools/audit_evo_levels.py"""
import csv,re,collections,sys
sys.path.insert(0,'tools')
D='tools/downloads/pokeapi/'
ev=list(csv.DictReader(open(D+'pokemon_evolution.csv',encoding='utf-8')))
sp={int(r['id']):r for r in csv.DictReader(open(D+'pokemon_species.csv',encoding='utf-8'))}
rows=re.findall(r'\{ "([^"]+)", (\d+), (\d+), (R_\w+),.*?// (\d+) ',open('dex.h',encoding='utf-8').read())
tbl={int(i):(n,int(e),int(l)) for n,e,l,r,i in rows}
br=collections.defaultdict(list)
for f,t in re.findall(r'\{ (\d+), (\d+) \},',open('dex.h',encoding='utf-8').read().split('DEX_BRANCHES')[1]): br[int(f)].append(int(t))
# real: por (from,to): lista de reglas
real=collections.defaultdict(list)
for r in ev:
    to=int(r['evolved_species_id']); frm=sp[to]['evolves_from_species_id']
    if not frm: continue
    real[(int(frm),to)].append(r)
def desc(r):
    s=[]
    if r['minimum_level']: s.append('nv'+r['minimum_level'])
    for k,l in [('trigger_item_id','item'),('minimum_happiness','feliz'),('time_of_day','hora'),('known_move_id','mov'),('held_item_id','held'),('trade_species_id','troca+'),('location_id','lugar'),('party_species_id','party'),('relative_physical_stats','stats'),('minimum_beauty','beleza'),('gender_id','gen')]:
        if r[k]: s.append(f'{l}={r[k]}')
    if r['evolution_trigger_id']=='2': s.append('TROCA')
    return ','.join(s) or r['evolution_trigger_id']
bad=[]
for i,(n,e,l) in sorted(tbl.items()):
    for to in ([e] if e else [])+br.get(i,[]):
        rules=real.get((i,to))
        if not rules: bad.append((i,n,to,tbl[to][0] if to in tbl else '?',l,'sem regra real')); continue
        lv=[int(r['minimum_level']) for r in rules if r['minimum_level']]
        if lv:
            if to==e and l!=min(lv): bad.append((i,n,to,tbl[to][0],l,'real '+'/'.join(desc(r) for r in rules)))
        else:
            if to==e: bad.append((i,n,to,tbl[to][0],l,'real(nao-nivel) '+'/'.join(desc(r) for r in rules)))
lvl_ok=sum(1 for i,(n,e,l) in tbl.items() if e and any(r['minimum_level'] for r in real.get((i,e),[])))
print(f'evoluciones por nivel revisadas: {lvl_ok}; con nivel distinto del real: {sum(1 for b in bad if b[5].startswith("real "))}; sin nivel real (piedra, cambio, vinculo...): {sum(1 for b in bad if b[5].startswith("real("))}; sin regla: {sum(1 for b in bad if b[5]=="sem regra real")}')
for b in bad: print(*b,sep=' | ')
