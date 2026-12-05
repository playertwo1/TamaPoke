# Placa — Fase 9.C (itens de campo)

Capturas do simulador: `docs/battle/img/campo-9c/` (script `sim/scripts/campo-9c.txt`).

## O que mudou
- Seis objetos novos que o bicho segura (aba **Segurados** da Bolsa; ficam no fim dos enums, a mochila e as fichas antigas continuam valendo):
  - **Sombrinha**: quem a leva ignora o clima (nem bônus nem castigo, nos golpes que dá e nos que recebe).
  - **Cristal de terreno**: o terreno criado pelo portador dura 8 turnos em vez de 5.
  - **Capa da Chuva / do Sol / da Neve / da Tempestade**: +10% (×11/10) nos golpes de Água / Fogo / Gelo / Elétrico **só enquanto esse clima está ativo**, por cima do ×1,5 do clima.
- Não se vendem: saem como prêmio da Copa. O sorteio agora tem 10 casas de peso igual (as 4 de antes, com o amuleto/ovo shiny na mesma casa, mais os 6 novos). Se cair um objeto de campo que você já tem (na mochila ou na mão de alguém... do parceiro), sorteia de novo uma única vez.
- Ícones provisórios desenhados por código; a arte vem do Codex (grupo 7 de `docs/arte/PROMPT-CODEX-PENDENTES.md`).

## Roteiro na placa
1. Ganhar a Copa até sair um item de campo (ou usar o console `BAG 47..52 n`): aparece na aba Segurados.
2. Pôr na ficha do parceiro: o toast mostra o efeito; a ficha mostra "Holds <nome> <efeito>".
3. Luta com chuva/sol real e a Capa certa: o dano sobe um pouco; a Sombrinha tira o castigo do Fogo na chuva.

## Não provado na placa
Tempo de desenho dos ícones novos, efeito em luta real (só testes de PC), sorteio da Copa na prática.
