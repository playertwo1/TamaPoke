# TamaPoke: direção visual e sprites de Rotas, Ginásios e Lazer

> **Responsável exclusivo: Codex.** A pedido do Rafael, todo trabalho de sprites, retratos, ícones ilustrados, poses/animações, miniaturas, tiles, cenários e pipeline de assets do TamaPoke deve ficar com o Codex. Só o Codex implementa, altera, testa e faz a revisão visual dessas entregas. Outros agentes não devem executar nem receber subtarefas dessa trilha. Se as PRs #7, #9, #11 e #12 precisarem mudar arte ou renderização de sprites, deixem essa parte para o Codex, mantendo lógica e contratos separados. Sem Codex disponível, deixar pendente e avisar Rafael, sem trocar de executor. A aprovação final continua sendo do Rafael.

## Resultado esperado

Uma primeira fatia jogável com três telas que não parecem a mesma lista pintada de outra cor. Preservar a estética de portátil retrô: pixel art nítida, silhuetas legíveis em miniatura, fundo escuro confortável no AMOLED, sem filtros que borrem pixels. Preservar os fluxos, saves e regras atuais. A PR de especificação não inclui arte nova nem muda firmware.

### Rotas: entender a trilha só de olhar

- Piloto com três cartões da mesma faixa quando a #11 estiver disponível: **mata**, **caverna** e **margem de rio** são conceitos provisórios; usar os nomes e biomas reais do catálogo. Cada cenário deve ter silhueta própria: copa/grama; rocha/entrada; margem/água. Cenário não é fonte única de informação.
- Hierarquia do cartão: **nome e nível** → **marcadores de encontros** → **estado/progresso**. Separar miniatura e texto, para nunca cobrir contraste. Criar marcadores distintos para encontro selvagem, treinador e chefe, adequados à lógica existente. Rota bloqueada usa cadeado e texto, não apenas desaturação.
- Em paralelo à #11, usar os dados reais da lista atual ou fixtures somente no simulador; não inventar uma nova rota no firmware por causa do mockup. Em #9/#12, usar slots e ícones existentes até o Codex conectar os novos assets.

### Ginásios: reconhecer o líder e ler a luta

- Entregar um piloto: cartão com busto legível do líder, emblema e tipo; aplicar o cenário temático da mesma arena na entrada e no replay, sem fundo atrás de números ou barra de HP.
- Prototipar Idle, Attack e Hurt no fluxo PMD/TPK2 já usado por `gyms_sprites.ino`. Manter os pés na mesma linha de base entre quadros, distinguir o impacto do ataque do dano recebido e evitar recorte nas duas posições do replay.
- A duração visual acompanha o replay, sem alterar ordem, alvo, dano ou resultado. Com animação faltante, usar Idle; sem sprite carregável, usar miniatura/silhueta. Quando o fundo específico não existir, manter o cenário atual.

### Lazer: distinguir atividades de imediato

- Criar ícones próprios, no mesmo grid e com peso visual consistente, para **Quiz, Dojo, Culinária e Safari**. Proposta de leitura: interrogação/cartão, alvo de treino, panela, binóculos/pegadas. Testar rótulos PT-BR, custo e estado indisponível com a faixa de energia da #12 quando disponível.
- Provar **uma** pose curta do Pokémon num resultado de atividade antes de animar as demais. A pose é feedback, não parte da regra; jogar sem asset deve continuar possível. Nada de iniciar animação ou atividade só por abrir a tela.

## Processo de produção para o Codex

1. **Levantamento e linha de base.** Fotografar ou capturar as telas atuais; conferir resolução/orientação, área útil, layout e formato aceito pelo projeto e pela placa alvo, sem assumir que os comentários históricos de outra revisão descrevem o hardware. Inventariar fontes, licença e lugares de carga atuais. Registrar capturas a partir da mesma cena, estado e resolução para comparação.
2. **Folha de estudo antes de desenhar em massa.** Mostrar, lado a lado, três cartões de Rota, um cartão e um quadro de replay de Ginásio, os quatro ícones de Lazer e uma tira de quadros da pose piloto. Incluir visual em escala nativa (1×) e ampliação inteira para inspeção. Validar que os assets funcionam sem zoom e que destaque/seleção se distinguem sem cor. Ajustar a folha antes de gerar variantes.
3. **Pipeline e inventário.** Guardar fontes editáveis e exportáveis em caminhos identificados pelo projeto; usar nearest-neighbor/escala inteira, transparência consistente, âncora por asset e IDs estáveis. Documentar tamanho nativo, frames e duração, ponto de ancoragem, autoria/licença, fonte e fallback num manifesto. Exports reproduzíveis, sem depender de download no firmware. Usar criação própria ou assets com permissão verificável para essa redistribuição. Não copiar ROM, sprites ou bundles da referência; não assumir que licença de código cobre arte.
4. **Integração.** Reusar PMD/TPK2 onde couber, carregar sob demanda, manter footprint limitado e descarregar ao sair. Não alocar a cada frame, não bloquear toque com leitura de SD e não redesenhar todo o cenário para animar um sprite. Diminuir densidade/frames ou reutilizar fundos se ultrapassar o orçamento medido. Manter estado e layout funcionais com zero assets opcionais. No repouso da #7, reutilizar o Pokémon atual com variante leve; sem efeito que degrade a economia de tela.
5. **Expansão só após o piloto.** Validar um caso real por tela, só então ampliar biomas, líderes e poses. Fazer commits separados de fontes/exports, integração e validação. Mudanças de balanceamento, economia, ganho de XP e lógica do time não entram aqui.

## Evidências para considerar entregue

- README ou relatório de revisão com antes/depois das três telas, tira de frames e pelo menos um replay curto, nas mesmas condições da linha de base. Capturas com navegação e texto PT-BR legíveis, incluindo bloqueado, selecionado e detalhe cheio de texto. Sem tocar nas regras/gestos.
- Rodar a verificação documentada em `sim/README.md`; validar build do firmware e, em placa, testar a alternância entre as três telas e o retorno ao Pokémon. Comparar tempo de entrada, tempo por quadro/FPS em trechos animados, RAM/PSRAM livre e tamanho do build com a base. Registrar números e explicar regressões; não aprovar travamentos, flicker, cortes ou perda de resposta ao toque.
- Testar com SD ausente, asset ilegível, animação parcial e trocas repetidas de tela; sem crash, vazamento crescente ou UI em branco. Verificar que nenhum save/progresso mudou pelos testes visuais. Se a placa não estiver disponível, marcar **PENDENTE NA PLACA**, não dar como validado.
- Codex entrega lista de assets, créditos, arquivos editáveis, evidências e limites. Outros agentes não fecham o critério visual no lugar dele.

Referências: [índice do pokeemerald-expansion](https://github.com/rh-hideout/pokeemerald-expansion/blob/master/docs/SUMMARY.md) e [guia de retratos de treinadores](https://github.com/rh-hideout/pokeemerald-expansion/blob/master/docs/tutorials/how_to_trainer_front_pic.md), para estudar registro de arte, IDs e integração desacoplada. Adaptar a abordagem ao ESP32/AMOLED, sem portar os assets ou a ROM.
