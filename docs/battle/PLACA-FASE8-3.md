# Roteiro de teste na placa 3 (frente C, fatia 8.11)

Escrito em 2026-12-04. Firmware: 2.064.567 B de flash (65%), 89.588 B de RAM (27%) medidos na 8.9. Grave como no bloco 0 do [roteiro 1](PLACA-FASE8-1.md) (sem apagar o save). A 8.10 (arte do Codex ligada) ficou de fora porque a arte não chegou; tudo abaixo é texto e avisos.

| Ação | Esperado |
|---|---|
| Replay de uma luta de ginásio | Cada ataque mostra "X usou GOLPE" (PT) / "X used MOVE" (EN) acima da barra; a linha cabe na tela com nomes longos |
| Golpe que erra | "X usou GOLPE e errou!" |
| Subir de nível com um Pokémon que aprende golpe (ex.: Charmander nv 23→24 aprende Talho) | Resultado da Rota e comemoração de nível mostram "X aprendeu GOLPE!"; mais de um golpe: os 2 primeiros e "+N" |
| Ficha do Pokémon que acabou de aprender | Marca NEW/NOVO no golpe novo (some ao reiniciar) |
| Luta contra um time com Faixa Focal | Quando ele aguenta o golpe com 1 de HP, aparece a linha do item |
| Pokémon com Sobras | Aviso de cura quando o HP sobe (cai na última ação do turno, pode vir com golpe de outro) |
| Golpe super eficaz contra um Pokémon com baga de resistência | Linha "comeu a Baga de ... e reduziu o dano" |
| Velocidade do replay | Ainda boa a 0,7×? Com os avisos de item, nenhuma ação passa rápido demais para ler? |

Relate por linha "bateu" ou "não bateu: o que vi". Atenção a texto cortado, linhas sobrepostas e ações que passam rápido demais.
