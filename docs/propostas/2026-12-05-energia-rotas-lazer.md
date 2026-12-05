# Duas reservas de energia: Rotas e Lazer

## Experiência de jogo
Limitar sequências de lutas e atividades sem travar os cuidados básicos do pet. Cada reserva começa com saldo próprio e recupera pontos a cada hora até seu teto. Uma atividade nunca usa saldo da outra, não há transferência e não existe segundo saldo por rota ou região. **O teto é rígido:** Rotas nunca guarda mais que 20 e Lazer nunca guarda mais que 8, mesmo depois de dias sem jogar. Toda recarga acima do teto é descartada; não existe saldo oculto, crédito retroativo ou bônus por voltar. Com a reserva cheia (20 pontos) e lutas de custo 2, o máximo é de dez lutas sem esperar nova recarga, somando manuais e automáticas.

| Reserva | Saldo inicial / teto | Recarga | Custo inicial sugerido |
| --- | --- | --- | --- |
| Energia de Rotas | 10 iniciais / teto de 20 | +2 por hora | 2 por luta iniciada (manual ou automática) |
| Energia de Lazer | 8/8 | +2 por hora | 1 Quiz; 2 Culinária; 2 Treino/Dojo; 3 Safari |

Valores são proposta para playtest, centralizados em constantes, não uma nova configuração na UI. Abrir menu, navegar, ver replay, cuidar do pet, cancelar antes de iniciar ou receber erro de pré-requisito não custa. Vitória e derrota custam igual. Ginásios, Copa e minijogos fora do menu Lazer não entram nesta entrega. Inventariar as atividades atuais para rotular o custo de cada uma e não cobrar o mesmo fluxo duas vezes.

Mostrar saldo, custo e tempo até a próxima recarga na tela correspondente. Antes de iniciar, se faltar saldo, informar quanto falta e quando a ação estará disponível, sem débito ou progresso. Manter Energia do Pet/indicador de cuidados, pontos de recompensa, ingredientes e limites de atividade como recursos distintos; explicitar na confirmação quando uma atividade ainda consome moeda ou ingrediente. Para as lutas de rota, a nova reserva passa a ser a fonte do débito por luta, sem descontar a mesma ação também da energia de cuidado do pet; não modificar outros usos dela.

## Onde integrar
- `routes.ino::routeFight`, `idle_battle.h::idleFight/idleAdvance` e `idle.ino`: usar a mesma regra na rota manual e na automática, inclusive tentativa válida de chefe de trilha. Retirar a recuperação offline de lutas desse fluxo, sem remover a recarga offline da reserva. Orçamento compartilhado com todas as variantes de #11, independente do time de #9. Validar saldo e debitar no ponto onde a luta passa a valer; não cobrar a abertura do seletor de time nem o replay.
- `lazer_ui.ino` / `fun.ino`: validar saldo, limites, ingredientes e demais requisitos antes de consolidar. Se persistência falhar, informar erro; não realizar débito reiterado no mesmo evento, nem gerar prêmio em duplicidade. Documentar o commit da sessão (reserva e ação vinculadas ao mesmo ID) e recuperação de interrupção; evitar sobrescrever saldo mais recente a partir de snapshot velho.

## Tempo e persistência
Manter saldo e marca de recarga separados em armazenamento versionado. Usar tempo decorrido inteiro por bloco de uma hora, carregar a fração restante enquanto houver espaço e não guardar crédito acima do teto; ao sair de cheia, a nova hora começa quando gasta. Recarga acontece com o aparelho desligado quando houver RTC/hora validada; enquanto ligado, usar tempo monotônico se a hora de parede não for válida. Mudança de fuso não altera saldo; relógio que volta não concede pontos e salto suspeito não gera ações nem recarga retroativa sem revalidar. Não zerar nem reabastecer ao reiniciar. Migrar saves antigos uma única vez com os saldos iniciais; não tocar em dados do pet, da Fazenda ou do progresso.

**Sem fila de lutas perdidas.** Com a placa desligada, só a reserva recupera até o teto: nenhuma luta é simulada. No boot/retorno de uma interrupção, descartar todos os horários vencidos e agendar o próximo horário futuro na cadência normal; nada de executar a mais antiga ou de rodar várias num loop. Enquanto a placa estiver ligada, a rota automática continua na cadência normal, uma luta por vez, debitando da mesma barra das lutas manuais. Se faltar energia no horário, pular sem criar fila nem cobrar. Sem XP, recompensas, progresso ou replay para horários descartados. O tempo desligado não cancela o automático escolhido pelo jogador. Se a placa ficou ligada e o automático já consumiu pontos regularmente, mostrar o saldo real, não reabastecer como bônus por voltar.

## Aceite
- Com 10 pontos iniciais cabem cinco lutas de custo 2. Com a reserva cheia cabem dez; a 11ª fica bloqueada sem gasto/progresso e, após uma hora válida, volta a caber uma luta. Sessão de Lazer não altera Rotas e vice-versa.
- 59:59 vs 60:00, teto, longos períodos offline, reinício, relógio inválido/retrocesso/avanço, backup e save antigo. Com a reserva zerada, desligar por 48 horas e voltar com relógio válido: saldo 20/20 de Rotas e até 8/8 de Lazer, zero lutas retroativas e no máximo dez lutas seguidas sem recarga. Repetir com sete dias, com automático ligado antes do desligamento e com vários horários vencidos. Sem hora válida, não conceder recarga offline até revalidar. Verificar que só o próximo horário futuro pode acionar o automático.
- Testar confirmação dupla, falha de gravação/queda de energia ao iniciar, cancelar, ingredientes ausentes, recompensa e replay. Nenhuma cobrança por um evento duplicado e nenhuma luta/atividade válida grátis por outro atalho.
- Rodar testes nativos e simulador e testar comportamento na placa, inclusive recuperação de RTC usando a opção de repouso da #7.

Especificação de implementação; sem alterações no firmware nesta PR.