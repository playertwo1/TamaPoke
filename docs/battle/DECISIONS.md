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

## D6 · 2026-12-02 · Batalha convive com Provas nos ginásios
Nos ginásios (sem amigo conectado), o jogador alterna entre Provas (padrão) e Batalha; ambos compartilham a tentativa diária e o fechamento de insígnias/Liga ([INTEGRATION.md](INTEGRATION.md)).
**Motivo:** preserva o modo original do fork sem obrigar ninguém a migrar.

## D7 · 2026-12-02 · Lista fechada dos 12 efeitos do MVP
Os 12 efeitos da Fase 2 (Reforço, Treinar, Cura, Orvalho, Isca, Barreira, Vento a favor, Sala inversa, Susto, Intimidar, Resistente e Embalo) foram validados e implementados em `battle.h` ([EFFECTS.md](EFFECTS.md), [SPEC.md](SPEC.md)).
**Motivo:** entrega sinergia 3v3 completa com orçamento compacto de Flash/RAM; novos efeitos ficam para a Fase 6.

## D8 · 2026-12-02 · Suporte padrão por tipo validado
Espécies sem golpe de suporte mapeado usam o suporte padrão do tipo principal em `TYPE_DEFAULT_SUPPORT` ([DATA.md](DATA.md), [EFFECTS.md](EFFECTS.md)).
**Motivo:** garante papel tático para todas as 1025 espécies sem inflar `battle_data.h`.

## D9 · 2026-12-02 · Ataque padrão com poder fixo 60
Todo ataque básico usa poder fixo 60, tipo principal e STAB de 3/2 ([SPEC.md](SPEC.md)).
**Motivo:** mantém o equilíbrio previsível (validado em 10 mil lutas simuladas); golpes de poder variável ficam para a Fase 6.

## Em aberto

- [ ] Definir a arquitetura e os limites da Fase 6 (status, mapa de rotas e clima) antes de implementar.
