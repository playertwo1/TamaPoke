# Plano de implementação — o que falta da Fase 7 (7.12 a 7.15)

Escrito em 2026-12-04. Fonte: `docs/battle/ROADMAP-FASE7.md`. 7.0 (teste na placa) depende do usuário e do cabo: fica de fora e continua pendente.

## Como cada fatia roda

1. Branch `fase7-N-nome` a partir da `mods`.
2. Um subagente (Claude ou Codex, o que tiver mais cota no momento: `quota_suggest_target` para Claude; Codex gpt-6.2-sol/high) faz a fatia com o contrato abaixo. Sem commit, sem trocar de branch, sem `screens.ino`.
3. Eu confiro (testes, capturas, diff), marco a linha no roadmap e fecho com a skill `fechar-etapa` (commit, merge `--no-ff` na `mods`, push no `origin`, apaga a branch).
4. Próxima fatia. Parada: se a cota restante dos dois provedores cair abaixo de **10%** (reserva do roteador) antes de dar para terminar a fatia, paro e relato.

Ferramentas: testes sem WSL com `bash test/win_tests.sh` (≈1 min, ignora `test_walltime`); com WSL, `make -C test`. Simulador: `cmake --build sim/build` (MSYS2 ucrt64), scripts em `sim/scripts`, `--headless --script ARQ --shots DIR`, o primeiro clique numa tela só acorda. Firmware (`arduino-cli`) só roda no WSL: se o WSL estiver parado, relatar `NOT_RUN` (não é motivo de parar).

## Decisões tomadas (o usuário delegou; vetáveis)

- **IA dos líderes (D?)**: usa a mesma IA de golpe e alvo dos Pokémon (7.4). A dificuldade vem do time montado (golpes, item, posição), não de uma IA trapaceira.
- **7.13**: sem revisão manual no meio do caminho: as regras de personalidade geram os 45 times, o documento `docs/battle/elite-campeoes.md` lista os 45 para o usuário vetar depois; a linha do roadmap fica "feita, revisão do usuário pendente".
- **7.14**: o prêmio é um item do catálogo existente (itens segurados, bagas, pedras) escolhido por regra do tipo do líder, entregue uma vez (marca de 117 bits salva); sem item novo no motor.
- **7.15**: a criação é testada só no PC e no simulador (a placa é a 7.0).

## Fatias

### 7.12a — Dados do time rival (motor e gerador)
- Cada membro de um time rival passa a ter 4 golpes, passiva, item segurado e opcionalmente 1 baga, em vez do conjunto automático da 7.7 (`battleGymInit`/`idle_battle.h`). Posição: o 3º do time fica atrás (7.9).
- `tools/gen_gyms.py` monta isso pelo tema do líder/liga (tipo): regras reconhecíveis (por exemplo: o golpe do tipo com STAB, um de cobertura, um de status do tema; item e baga pelo papel: atacante, parede, suporte). Cada líder tem um "plano" de uma linha.
- Relatório gerado (`docs/battle/lideres-planos.md`): uma linha por líder (117) com o plano.
- Teste: dados válidos para os 117 (índices de golpe/item dentro do rango, golpes que a espécie pode aprender ou da lista curada), determinismo, mesmo resultado entre `gen_gyms.py` e o que o jogo carrega.
- Prova: `win_tests.sh`; simulador mostrando a tela de um líder.

### 7.12b — Equilíbrio por ginásio
- Simulação de vitória por ginásio (Kanto a Paldea) com os times novos: alvo ginásios 39–50%, Copa 12–40%, Rotas 56–82%, economia 44–99 pontos/dia com 12 lutas/dia.
- Ajuste do menor conjunto de constantes/regras do gerador até entrar na faixa; tabela por região.

### 7.13 — Elite e campeões
- Os 45 times (Elite dos Quatro e campeões) ganham personalidade: golpe de assinatura, item e baga fixos escolhidos pelo gerador com regras mais específicas; documento `docs/battle/elite-campeoes.md` com os 45.
- Teste e simulação: faixa de vitória desses times.

### 7.14 — Prêmio de líder
- Primeira vitória de cada ginásio, elite e campeão entrega 1 item (regra acima), uma só vez, salvo em NVS (117 bits) e no backup; entra na ficha de medalhas com o nome do item.
- Testes: não repete, persiste, migração do save (versão antiga sem a marca).

### 7.15 — Criação na fazenda
- Tela para escolher 2 Pokémon da fazenda; espera ~12 h; 1 ovo que herda a natureza de um pai e 3 genes; limite de 1 ovo por dia por par.
- Testes de herança (natureza, genes), de tempo e do limite; save migrado.
- Prova só no PC e no simulador (placa = 7.0).

## Registro de execução

(preenchido a cada fatia fechada)
