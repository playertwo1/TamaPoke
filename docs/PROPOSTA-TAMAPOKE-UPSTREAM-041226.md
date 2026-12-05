# Port seletivo do upstream TamaPoke — 04/12/2026

**Status:** estudo, sem alteração do firmware. **Base:** [`playertwo1/TamaPoke:mods` em `54d1ee1`](https://github.com/playertwo1/TamaPoke/tree/54d1ee1c4cb2ab256f388f13318263e926071b27). Comparação com o [head upstream fixado `496a568`](https://github.com/playertwo1/TamaPoke/compare/54d1ee1c4cb2ab256f388f13318263e926071b27...Mu-Muu:496a568377b0bcc18a25ff2339ccaef69495cced): 149 commits só no fork e 6 só naquele head, ancestral comum `561d375`. A branch `main` upstream não representa esse corte.

## Decisão por commit

| Origem | O que entrega | Decisão para `mods` |
| --- | --- | --- |
| [664bc23](https://github.com/Mu-Muu/TamaPoke/commit/664bc2354caf87414f691b332ffb5254d498cc48) | Supressão de toques que vazam entre telas, pareamento, estado de visitas, caixa postal e reembolso de presentes | **Adaptar só a ideia de guarda de toque**, se reproduzida em camadas ainda existentes: diálogos da pesca/fazenda, menu/loja e confirmação de backup. Não importar os módulos de Amigos, correio, visita ou o worker. |
| [e482d2c](https://github.com/Mu-Muu/TamaPoke/commit/e482d2c902446e40c6e64aa68fb4d264bed086e5) | Regras de mesma espécie, empates em corridas, correção de restauração, relógio e despertar | **Priorizar os deltas isolados de temporização** em pesca/animação e esclarecer a janela de toque no despertar. Não tocar em corridas, troca de espécie ou prosseguir com uma restauração paralela à [PR #3](https://github.com/playertwo1/TamaPoke/pull/3). |
| [f38b7f4](https://github.com/Mu-Muu/TamaPoke/commit/f38b7f485748110542e40f23e8acf5ecbecb6653) | Documentação de visitas/trocas e versão | **Não portar** a documentação nem o bump do original. Atualizar apenas notas EN/PT sobre alterações efetivamente feitas no fork. |
| [496a568](https://github.com/Mu-Muu/TamaPoke/commit/496a568377b0bcc18a25ff2339ccaef69495cced) | Binário e manifesto do web installer | **Não portar.** Artefato upstream não equivale a build verificável da placa 2,16 do fork. |

O [README do fork](https://github.com/playertwo1/TamaPoke/blob/54d1ee1c4cb2ab256f388f13318263e926071b27/README.md#why-this-fork) registra que Amigos e eventos esportivos foram retirados intencionalmente e saves antigos seguem carregando. A consulta aos caminhos `guest.cpp`, `mail.cpp` e `friend_play.ino` no head fixado não encontrou esses arquivos. Reintroduzir Amigos/trocas seria uma decisão de produto separada, com desenho de preservação do save, não uma exigência deste port.

## Evidência e plano de implementação

1. **Relógio e energia (primeiro):** [`fun.ino:514`](https://github.com/playertwo1/TamaPoke/blob/54d1ee1c4cb2ab256f388f13318263e926071b27/fun.ino#L514) usa `ms >= fsBite`; [`pet_anim.ino:446`](https://github.com/playertwo1/TamaPoke/blob/54d1ee1c4cb2ab256f388f13318263e926071b27/pet_anim.ino#L446) usa `now > beh.until`. Confirmar a regressão com relógio falso antes de substituir por comparação modular coerente com o helper existente de `pet.h` (preservar sentinelas e duração). Em `power.h`, reproduzir amostra de tempo anterior ao toque após atraso de 1 s, comparando com inatividade real longa; não mudar os estágios de brilho.
2. **Toque (segundo, PR separado):** usar somente camadas efetivamente existentes no fork. Reproduzir duplo toque que confirme algo na tela recém-aberta e provar que o primeiro toque intencional após a transição, arrasto e gestos de toque longo permanecem válidos. Não copiar `tapLayers()` referenciando funções removidas. Não aplicar 600 ms globalmente sem verificar a experiência no 480×480.
3. **Restauro:** deixar a correção de identidade do indivíduo com a #3. Usar fixture sintética compatível com `PetRec` v9 para validar o comportamento em conjunto, sem mudar schema NVS, backup, conteúdo de SD ou dados reais. Revalidar `mods` e #3 por SHA antes de qualquer patch e manter separado o motor atual (etapas 8.14–8.17), incluindo 4 golpes e locale EN/PT.

## Checklist de aceite para o código futuro

- `./test/run_tests.sh --asan` com o harness do fork; cobrir antes/no ponto/depois do rollover e o despertar sem confundir o toque com 49 dias de inatividade.
- `python3 tools/test_i18n_formats.py` e build Arduino para o FQBN da [pipeline do fork](https://github.com/playertwo1/TamaPoke/blob/54d1ee1c4cb2ab256f388f13318263e926071b27/.github/workflows/ci.yml); registrar o SHA, comandos e resultados.
- Conferência física posterior aprovada pelo dono: toque duplo e intencional, despertar, pesca/fazenda e retomada de animação. Sem flash, release, merge/rebase geral ou texto chinês neste trabalho.
- Manter atribuição da origem e conferir licença por arquivo antes de copiar trechos; não reutilizar binários ou assets neste port.

**Validação deste PR:** leitura dos quatro diffs upstream, comparação de heads e revisão dos pontos atuais de `mods`. Build, suíte host e placa: **NOT_RUN** (somente documentação).