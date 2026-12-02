# Registro de decisões

Formato: número · data · decisão · motivo. Uma decisão nova pode substituir uma antiga; nesse caso, a antiga é marcada como **substituída**.

## D1 · 2026-12-01 · Só contra a CPU, na placa
Não haverá PvP nem luta entre aparelhos (`link.cpp` fica de fora).
**Motivo:** escopo menor e foco no idle solo.

## D2 · 2026-12-01 · Formato triplo (3 em campo)
Os 3 de cada lado lutam ao mesmo tempo, em vez de um de cada vez com troca.
**Motivo:** é o que dá sentido às habilidades de suporte (curar, reforçar, proteger aliados).

## D3 · 2026-12-01 · Kit = ataque + suporte + passiva
Golpes e habilidades reais da espécie, mapeados para efeitos implementados; padrão por tipo quando não houver nenhum.
**Motivo:** cada espécie fica com uma identidade fiel aos jogos, sem precisar de uma tabela completa de golpes.

## D4 · 2026-12-01 · Perder não pune o pet
A derrota custa só energia.
**Motivo:** respeita a filosofia do fork, em que pular uma atividade nunca prejudica o pet.

## D5 · 2026-12-01 · Motor puro e determinístico
O `battle.h` não depende da tela, usa semente fixa e grava um log. A tela só reproduz o log.
**Motivo:** permite testar no PC (`test/`), simular o equilíbrio e reproduzir as lutas.

## Em aberto

- [ ] A batalha substitui as Provas nos ginásios ou convive com elas? (Proposta: convive, por opção.)
- [ ] Validar a lista dos 12 efeitos do MVP.
- [ ] Validar o suporte padrão por tipo.
- [ ] Ataque padrão com poder fixo 60 ou variando por estágio de evolução?
