# Ideias do pokeemerald-expansion para o TamaPoke

Fonte: docs do repositório rh-hideout/pokeemerald-expansion (`docs/SUMMARY.md` e as páginas abaixo), lidas em 2026-12-05.
**Lido:** FEATURES, 7 tutoriais de batalha/IA, 13 de mundo/sistema, STYLEGUIDE, scope, merge checklist, testing system, quickstart, changelogs 1.17.0 e 1.18.0 (o 1.17.0 veio truncado).
**Não lido:** instalação, changelogs anteriores a 1.17, código-fonte (regras numéricas de Tera/Dynamax/Z-Move não estão nas docs). Nenhuma ideia abaixo está decidida: são insumos para um próximo questionário.

## Prioridade alta (encaixam no que já existe)
1. **Personalidade da IA por bits** (`AI_FLAG_*`): um mapa de bits por líder/campeão (`CHECK_BAD_MOVE` não gastar turno em imunidade, `TRY_TO_FAINT` prioriza KO, `VIABILITY`, `HP_AWARE`, `RISKY`/`CONSERVATIVE`, `ACE_POKEMON` o último do time só entra no fim). Dificuldade por *informação*: `ASSUME_STAB` → `KNOW_OPPONENT_PARTY` → `OMNISCIENT`. Cabe em 1 byte/uint16 por líder e daria identidade aos 9 campeões sem mexer na tabela de níveis.
2. **Escolher 3 de N antes do desafio** (`Bring X Pick Y`): levar 5–6 da fazenda e escolher 3 no "team preview"; cláusulas de espécie repetida e de item repetido; a IA monta o time por pontos (+5 vence 1v1, +2 defesa de tipo, +2 ataque super efetivo, +1 mais rápido). Serviria também como *sugestão* ao jogador. Casa com a fazenda de 30.
3. **Painel de estado da luta com timers** (`Battle Status Menu`): por Pokémon, setas de estágio, status com turnos restantes, faixa de clima/terreno com `restantes/total` (já existem `wxT` e `terrainT`, e agora o Cristal faz o terreno durar 8); mostrar habilidade/item do rival só depois de revelados.
4. **Testes pelo que o jogador vê**, não pelo estado interno: `ASSUME` (pula o teste se uma premissa de dados mudar), `PARAMETRIZE`, `KNOWN_FAILING` com número de issue, filtro por prefixo. Tornaria os ~880 testes menos frágeis a ajuste de dados.

## Prioridade média
5. **Clima diário por semente do RTC com pool por bioma/região** (`Dynamic Weather`) em vez de só o clima real; e **encontros por faixa do dia** (Morning/Day/Evening/Night) com fallback explícito (`OW_TIME_OF_DAY_FALLBACK`) para as Rotas.
6. **Evento raro com aviso** (`Mass Outbreak`): uma espécie aparece muito (probabilidade % de substituir o encontro normal, duração em dias) avisada com ~2 dias de antecedência.
7. **Revanche por passos** (`Vs. Seeker`): recarga de 100 passos, 31% de chance por treinador derrotado, sequência de até 5 times por treinador. Casa com as Rotas e os passos do relógio.
8. **Loja liberada por marcos** (`Dynamic Shop`): critério por nº de insígnias / flag / contador (ex.: Pokémon na fazenda, tipos completos da coleção).
9. **Pool de time por líder com tags** (`Lead`, `Ace`, `Weather Setter`, máximo 1 por tag; `itemClause`; semente consistente por save para o time não mudar ao recarregar).
10. **Safari com orçamento** (`startingSteps`/`startingBalls`/`catchMultiplier`, motivo da saída registrado, RETIRE mantendo parte do ganho).
11. **Falas de líder por evento** (primeiro crítico, super efetivo, último Pokémon com HP baixo), uma vez por luta; os mesmos eventos servem de base para marcas no replay.
12. **Sleep Clause** (no máximo um rival dormindo por vez) e **cap de nível por tier da Copa**; **Ace** como último do campeão.

## Prioridade baixa / só se sobrar espaço
13. **Seguidor ativo**: um Pokémon da fazenda que se recolhe e reaparece; time ativo de 3 e reserva sem XP.
14. **Comportamento por espécie** (`approach`/`flee`/`chase`) na cena da fazenda (temperamento como campo de dados, hoje os bichos só vagam).
15. **Encontros ponderados por repetição** no pool e filtro por faixa de BST como "poder" ligado ao nível do jogador; `perfectIvCount` para raros.
16. **TMs na Bolsa que ensinam golpes** e espécies "aprendem tudo" como recompensa rara.
17. **Gimmick único por luta** (`GIMMICK_*` com `CanActivate`): um recurso especial por batalha, p. ex. a Capa/Terra do jogador como "carga" — só se o dono quiser mecânica nova; as docs não dão as regras numéricas.
18. **Tint noturno** com poucas cores que "acendem" à noite (DNS) — barato na tela do ESP32.

## Processo
- **`SCOPE.md`** com três listas (dentro / fora / precisa discutir) contra feature creep.
- **Checklist de merge** adaptado: compila do zero; testes; **provado na placa** (não só no simulador); não quebra save sem migração; changelog marcando mudanças de save (a doc usa 📜).
- **Config central de balanceamento** (um header com as constantes de cada mecânica) e **modo dev** que pula menus, desligado em release.
- **Cuidado com o save**: as docs avisam várias vezes que contagens e features de save mudam o tamanho — mesma regra do `ITEM_COUNT` e do `bag` que seguimos na 9.C.
