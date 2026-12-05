# Duas reservas de energia: Rotas e Lazer

## Experiência de jogo
Limitar sequências de lutas e atividades sem travar os cuidados básicos do pet. Cada reserva começa com saldo próprio e recupera pontos a cada hora até seu teto. Uma atividade nunca usa saldo da outra, não há transferência e não existe segundo saldo por rota ou região.

| Reserva | Saldo inicial e teto | Recarga | Custo inicial sugerido |
| --- | --- | --- | --- |
| Energia de Rotas | 10/10 | +2 por hora | 2 por luta iniciada (manual ou automática) |
| Energia de Lazer | 8/8 | +2 por hora | 1 Quiz; 2 Culinária; 2 Treino/Dojo; 3 Safari |

Valores são proposta para playtest, centralizados em constantes, não uma nova configuração na UI. Abrir menu, navegar, ver replay, cuidar do pet, cancelar antes de iniciar ou receber erro de pré-requisito não custa. Vitória e derrota custam igual. Ginásios, Copa e minijogos fora do menu Lazer não entram nesta entrega. Inventariar as atividades atuais para rotular o custo de cada uma e não cobrar o mesmo fluxo duas vezes.

Mostrar saldo, custo e tempo até a próxima recarga na tela correspondente. Antes de iniciar, se faltar saldo, informar quanto falta e quando a ação estará disponível, sem débito ou progresso. Manter Energia do Pet/indicador de cuidados, pontos de recompensa, ingredientes e limites de atividade como recursos distintos; explicitar na confirmação quando uma atividade ainda consome moeda ou ingrediente. Para as lutas de rota, a nova reserva passa a ser a fonte do débito por luta, sem descontar a mesma ação também da energia de cuidado do pet; não modificar outros usos dela.

## Onde integrar
- `routes.ino::routeFight`, `idle_battle.h::idleFight/idleAdvance` e `idle.ino`: usar a mesma regra na rota manual, automática e recuperação offline, inclusive tentativa válida de chefe de trilha. Orçamento compartilhado com todas as variantes de #11, independente do time de #9. Validar saldo e debitar no ponto onde a luta passa a valer; não cobrar a abertura do seletor de time nem o replay.
- `lazer_ui.ino` / `fun.ino`: validar saldo, limites, ingredientes e demais requisitos antes de consolidar. Se persistência falhar, informar erro; não realizar débito reiterado no mesmo evento, nem gerar prêmio em duplicidade. Documentar o commit da sessão (reserva e ação vinculadas ao mesmo ID) e recuperação de interrupção; evitar sobrescrever saldo mais recente a partir de snapshot velho.

## Tempo e persistência
Manter saldo e marca de recarga separados em armazenamento versionado. Usar tempo decorrido inteiro por bloco de uma hora, carregar a fração restante enquanto houver espaço e não guardar crédito acima do teto; ao sair de cheia, a nova hora começa quando gasta. Recarga acontece com o aparelho desligado quando houver RTC/hora validada; enquanto ligado, usar tempo monotônico se a hora de parede não for válida. Mudança de fuso não altera saldo; relógio que volta não concede pontos e salto suspeito não gera ações nem recarga retroativa sem revalidar. Não zerar nem reabastecer ao reiniciar. Migrar saves antigos uma única vez com os saldos iniciais; não tocar em dados do pet, da Fazenda ou do progresso.

Reconciliar agenda automática em ordem cronológica dentro dos limites offline existentes: avançar recargas só até o horário de cada luta agendada, aplicar o custo antes do resultado, pular se faltar energia sem empilhar a cobrança/luta para depois. Ao terminar, avançar a reserva até agora. Não creditar as horas finais antes de simular lutas passadas. Exibir resumo de consumo automático, com opção existente de desligar a automação; nada de duas reservas de Rotas (manual/auto).

## Aceite
- Cinco lutas iniciais de custo 2; sexta bloqueada sem gasto/progresso; após uma hora válida volta a caber uma luta. Sessão de Lazer não altera Rotas e vice-versa.
- 59:59 vs 60:00, teto, longos períodos offline, reinício, relógio inválido/retrocesso/avanço, backup e save antigo. Mesma agenda e Seed produzem o mesmo saldo/resultado online e no catch-up permitido.
- Testar confirmação dupla, falha de gravação/queda de energia ao iniciar, cancelar, ingredientes ausentes, recompensa e replay. Nenhuma cobrança por um evento duplicado e nenhuma luta/atividade válida grátis por outro atalho.
- Rodar testes nativos e simulador e testar comportamento na placa, inclusive recuperação de RTC usando a opção de repouso da #7.

Especificação de implementação; sem alterações no firmware nesta PR.