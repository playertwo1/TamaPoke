# Proposta: restauração segura de backup no TamaPoke

**Estado:** rascunho, somente documentação. Base do fork: `1ea2b5de434e6d76d56d5fb94d5ade772b9cfbfc` (branch `mods`).

## Escopo e origem
A comparação [Mu-Muu:mods…playertwo1:mods](https://github.com/Mu-Muu/TamaPoke/compare/mods...playertwo1:TamaPoke:mods) encontrou 93 commits exclusivos do fork e um do pai direto. O único commit pendente do pai é [4e3306d](https://github.com/Mu-Muu/TamaPoke/commit/4e3306d9677d0d717c46582167145fa5777a4236): preservar um companheiro distinto na restauração e permitir restaurar numa placa nova antes de escolher inicial. O upstream original `socquique/main` é uma linha diferente; esta proposta não sincroniza nenhuma das duas branches inteiras.

## Porte seletivo para revisão
- Adaptar o fluxo de backup para que o início ofereça a restauração somente com backup legível e identificado, com data e confirmação. Se não houver backup válido, iniciar normalmente; não criar inicial descartável.
- No dispositivo em uso, preservar o estado do companheiro ativo antes de restaurar arquivo diferente. Validar o backup antes de alterar dados; falha de gravação, integridade, armazenamento ou leitura deve manter o original e não duplicar registros. Caso a fazenda já contenha a mesma espécie ou esteja cheia, decidir política explícita sem perda silenciosa; não assumir que mesma espécie equivale ao mesmo indivíduo.
- Compatibilidade do formato: manter parser e migração atuais, `PetRec` v9 e os quatro golpes. Adaptar apenas o necessário em `pet.cpp`, `pet.h`, `TamaPoke.ino`, `screens.ino`, `scene.ino` e `touch.ino`, conforme o diff. Testar relógio anterior ao backup sem retroceder relógio válido ou reduzir duração de evolução/tratamento.
- Preservar a remoção de chinês e as traduções vigentes, o balanceamento/fatia 7.7 e a marca do fork. Não importar README chinês, binário `web/firmware/tamapoke.bin`, manifest, assets, sites ou funções de console não necessárias. Preservar atribuição e licença do trecho se portar código.
- Não fazer merge geral, rebase, push em `mods`, flash, publicação ou alteração em saves reais.

## Aceitação
1. Testes host com fixtures de backup anterior, v9 e corrompido; comparar quatro golpes, time, progresso, inventário, fazenda, álbum e o companheiro antes/depois.
2. Fixtures de placa nova, cancelamento, ausência de SD, backup parcial/corrompido, falha de escrita, mesmo indivíduo, mesma espécie, fazenda cheia e relógio desatualizado. Nenhuma ação antes de confirmar e nenhuma perda em caminho de falha.
3. Executar `./test/run_tests.sh --asan`, `python3 tools/test_i18n_formats.py` e build da mesma FQBN/versões de `.github/workflows/ci.yml`. Registrar testes não executados. Teste físico posterior só em backups/SD de laboratório e com autorização.

A sobreposição dos arquivos foi verificada; não houve simulação de merge, implementação ou execução de testes nesta PR.
