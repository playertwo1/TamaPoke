# Roteiro de teste na placa 4 e aceite da Fase 8 (frente D, fatia 8.16)

Escrito em 2026-12-05. Firmware: 2.107.571 B de flash (66%), 89.676 B de RAM (27%). Grave como no bloco 0 do [roteiro 1](PLACA-FASE8-1.md) (sem apagar o save; faça uma cópia antes: esta frente muda o formato do save da fazenda, `PetRec` v9 → v10, e a migração é automática).

**Equilíbrio final (simulador, 9 regiões):** ginásios 40,9-45,8%, Copa 15,2-39,5%, Rotas 75,4-81,9%, economia 50,1 / 63,4 / 94,3 pontos/dia a 12 lutas/dia. Tabelas por região: [EQUILIBRIO-8-4.md](EQUILIBRIO-8-4.md), [TERRENOS-8-13.md](TERRENOS-8-13.md), [CAMPEOES-8-14.md](CAMPEOES-8-14.md), [HERANCA-8-15.md](HERANCA-8-15.md).

## Parte 1: o que testar (uma sessão)

| Ação | Esperado |
|---|---|
| Boot com o save antigo (de antes da 8.15) | Bicho, pontos, fazenda, ovos criados e criação em andamento intactos (migração) |
| Replay de luta com um Pokémon que tem golpe forte (Hiper Raio, Giga Impacto...) | Depois do golpe, no turno seguinte: "X precisa recarregar" e ele não ataca |
| Luta em que alguém usa um golpe de terreno | Linha "Terreno ... ativo!" e o terreno aparece no cabeçalho por ~5 turnos; efeito conforme a tabela de `TERRENOS-8-13.md` |
| Copa até o campeão (qualquer região) | Quando o ás do campeão cai abaixo de 50%: "X entrou na fase 2!" e a frase do campeão; o efeito vale (estágios, golpe, cura ou terreno) |
| Fazenda → CRIAR com um par de espécies raras | A tela mostra "Par raro: brilho +1/24" e o golpe/passiva que o ovo traz |
| Ovo criado → abrir | Nasce a forma base; a ficha oferece o golpe herdado (montável) e a passiva herdada, se houve |
| Reiniciar a placa no meio de uma criação | Contagem continua e o ovo/herança chegam iguais |
| Velocidade do replay e textos | Sem cortes de texto nem ação rápida demais |

## Parte 2: aceite da fase (D13)

**Joga 3 dias seguidos na placa sem travar nem perder save**, com a versão final. Anote por dia: houve travada, reinício inesperado, tela preta ou perda de pontos/bicho? Bateria ao fim do dia? Se não tiver nenhum desses nos 3 dias, a Fase 8 está aceita. Qualquer falha vira correção e o relógio dos 3 dias recomeça.

Relate por linha "bateu" / "não bateu: o que vi", mais a sensação de dificuldade (fácil / certa / difícil) e o resultado dos 3 dias.
