# Placa — Fase 10.A (time das Rotas)

Capturas do simulador: `docs/battle/img/rotas-time-10a/` (script `sim/scripts/rotas-time-10a.txt`).
**Não grava na placa ainda** (D10): vai junto na gravação única F10-Z, depois do aceite da Fase 9.

## O que mudou
- `routeteam.h`: lógica pura que resolve o time das Rotas: **Automático** (favoritos primeiro, depois maior nível, como sempre) ou **elegido** (até 2 da fazenda).
- Tela de Rotas: botão "Team: auto / Team: yours" (canto superior esquerdo). Abre a tela de equipe dos ginásios em modo Rotas ("Pick up to 2 (none = auto)"); "Save" grava; deslizar para a direita sai sem gravar.
- Guarda a **espécie** da ficha (a fazenda é um arquivo por espécie), em NVS `tpidle` chave `rt` (4 bytes). Save antigo não tem a chave: Automático, nada muda. `IdleState` não mudou de tamanho (sem migração).
- Ficha elegida que sumiu (solta, ou evoluiu): a vaga fica vazia e o botão fica âmbar, com aviso ao abrir o seletor; não substitui em silêncio. Sem espécie repetida nem repetindo o companheiro.
- Ginásios e Copa seguem com sua própria seleção (`farmPick`, não persistida). O time das Rotas vale para a luta manual e a automática (ambas usam `idleBuildPet`).

## Roteiro na placa (depois de F10-Z)
1. Rotas → botão Team: escolher 2, Save: o botão vira "yours" e o nível da fila (`Lv`) segue o time.
2. Lutar: XP volta às fichas que lutaram; voltar a Automático (escolher 0 e Save).
3. Soltar um escolhido na fazenda: o botão fica âmbar.

## Não provado
Na placa (toque e desenho). A trilha de início luta em 1v1/2v2, então os 2 da fazenda só aparecem em 3v3 mais adiante na trilha.

## Medido no firmware
- Compila (arduino-cli, FQBN do projeto): flash 2.196.823 B (69%), RAM 91.228 B (27%). Alerta de flash em 80%.
- Testes no PC: 882 passando. Nao gravado na placa (aguarda F10-Z).
