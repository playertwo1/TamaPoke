# Ajustes da Fase 8 depois do teste na placa (8.17 a 8.19)

Escrito em 2026-12-05, depois que o dono testou a Fase 8 na placa ("tudo bateu", luta a 0,7x aprovada) e pediu dois ajustes. Decisões dele (perguntas de 2026-12-05):

- **Bolsa:** botão na tela principal abre uma Bolsa própria (hoje ela é uma página escondida da loja, deslizando à esquerda). Itens por abas de tipo.
- **Usar item:** dois caminhos: (a) escolher o item na Bolsa e depois o Pokémon alvo (companheiro ou da fazenda); (b) a partir do Pokémon (ficha), escolher o item.
- **Ovos raros e lendários:** abrem a qualquer momento; se há companheiro, ele vai para a fazenda e o ovo vira o novo (com confirmação).
- **Legibilidade:** os números das telas de status estão pequenos demais para ler.
- **Fazenda:** cenário de fundo com arte própria e os Pokémon da fazenda andando nele, ao vivo. Arte nova pedida ao Codex (`docs/arte/PROMPT-CODEX-FAZENDA.md`).

## Fatias

| Fatia | Resultado | Pronto quando |
|---|---|---|
| 8.17 Bolsa (**feita 2026-12-05**: `bag.h`/`bag.ino`, botão na principal, abas, item→alvo, botão ITEM na ficha, ovos a qualquer momento; 851 testes; firmware 67%; `BOLSA-8-17.md`) | Botão Bolsa na tela principal; abas; item → alvo; ficha do Pokémon com "Item"; ovos abrem a qualquer momento com confirmação | Telas no simulador (EN e PT) com toque; testes de uso (pedra, menta, vitamina, segurado, baga, ovo com companheiro); o save não muda de formato (ou migra com teste); a antiga página de Bolsa da loja some ou aponta para a nova |
| 8.18 Números legíveis (**feita 2026-12-05**: atributos, HP do replay, níveis e quantidades em tamanho 2; `NUMEROS-8-18.md`; 851 testes; firmware 67%; álbum e cozinha sem captura, conferir na placa) | Status e ficha com números maiores | Capturas antes/depois; tamanho de fonte mínimo definido; nada cortado em 240 px |
| 8.19 Fazenda viva (**feita 2026-12-05** com fundo provisório no código: `farm_scene.h`, até 10 bichos andando por página, toque abre a ficha; 863 testes; firmware 67%; `FAZENDA-8-19.md`; arte do Codex ainda não chegou) | Cenário de fundo e Pokémon da fazenda andando | Depende da arte (`docs/arte/fazenda`). Se a arte não chegou: fundo provisório desenhado no código e bichos andando; troca de arte depois |

Execução como nas fatias anteriores (branch, subagente escolhido pela cota, conferência, `fechar-etapa`). Novo teste na placa ao fim.
