# Progressão: Builds 2 a 5 e backup traduzido (v159)

Entrega única pedida pelo usuário ("implementa tudo e eu testo só uma vez"). Ela junta as builds 2, 3, 4 e 5 do plano de rebalanceamento e a tradução do menu de backup. O plano original previa uma build por vez. Cada build tem commit próprio, mas o teste em aparelho é um só.

- **Base:** v158 (Build 0 telemetria, Build 1 sem assistência no Cap. 2, título do baú de armas por idioma), testada pelo usuário no telefone ("ta tudo certo"; relato, sem log).
- **Build 6 (P6, derrota paga 50%):** continua **bloqueada**. A telemetria ainda não mostrou se o jogo distingue morte de abandono.
- **Build 0B (desligar moedas do chão):** não entrou. O usuário viu cerca de 620 de ouro ao repetir o Cap. 1 sem marco, então não há sinal de pagamento em dobro.

## Decisões do usuário (13/12/2026)

| Pergunta | Decisão |
|---|---|
| Linha de `TimeGainCfg` usada em P4 e na inatividade | Linha do próprio capítulo (chave = região = capítulo + 1). A inatividade foi corrigida junto: Cap. 11 = 450/h, antes 420/h. |
| P2: primeiras vitórias "presas" | Fechar sem pagar. Os IDs colidem com tabelas de drop de monstro ou não existem. |
| P1: quando a linha L paga | Ao **completar** o nível L, ou seja, ao chegar a L+1. A linha 200, o teto, nunca paga. |
| Ouro ao repetir o Cap. 1 | Cerca de 620, sem duplicação, então a Build 0B não entra. |

## O que mudou

| Build | Commit | Mudança |
|---|---|---|
| 2 (P2) | `01cd547` | `reward_ledger.h` + `offline_save/reward_ledger.json`, exportado no `.kinjabak` como arquivo opcional e validado com rigor em `BackupStore`. Primeira vitória cuja linha de Reward não existe, ou não tem `item_ids`, é fechada sem pagamento. Falha momentânea de leitura continua devida. |
| 3 (P3a+P4) | `9ad6aac` | Gemas por abate fixas em 0/10/20 (comum/elite/chefe), sem escalar. Ouro e EXP por abate = base 5/25/50 × `hour_exp`/150 da linha do capítulo jogado, resolvida no `EnterFight` (qualquer falha = 1,0×). Inatividade usa a linha do próprio capítulo. |
| 4 (P1) | `6e8d33b` | Recompensas de `AccountLevelCfg.reward` (Reward 20009993–20009999): 2.000/3.500/5.000/6.500/8.000 de ouro nos níveis 1–5 e 100 gemas por nível do 31 em diante. A energia +10 de cada linha não é paga. O retroativo é feito no bootstrap: ledger primeiro, depois Coin/Diamond no `seed_player.json`. Cada nova subida paga pelos setters originais. |
| Gemas = ouro/2 (v160) | `9c0d86a` | Desfaz o P3a fixo: gemas por abate = piso(ouro do abate / 2), sobre o ouro já escalado pelo capítulo. |
| Baús (v160) | commit deste relatório | Arma 1008 entra no baú de armas (divina 2%, agora uniforme entre 5) por uma linha `TBContentCfg` 991008 registrada em memória (clone original da 3804, `item_id` 1008). As 5 peças Sanguis entram nos baús de diamante 115/108 (e abertura por chave): depois do sorteio de divina, 3% dos sorteios dão uma Sanguis pelas linhas originais 5111–5130, qualidade 2/3/4 com pesos 72/23/5. Se a linha da 1008 ou as linhas Sanguis falharem, o baú segue com o sorteio anterior e loga o motivo. |
| Itens (v161) | commit deste relatório | Depois do sorteio de divina e de Sanguis, 5% dos sorteios dos baús de diamante 115/108 dão um item. Pesos: chave comum ×2, chave incomum ×1, chave divina ×2 e Pedra da Alma ×5 com 15 cada (linhas originais 4308, 4307, 3566, 4311); com 4 cada, Cristal de Melhoria de Herói, Pedra de Talento ×5, Manual do Herói ×5, Moeda de reviver, as 4 pedras elementais ×5, Ingresso de Boss e Distintivo infinito (linhas 992001–992010 clonadas em memória da 4311). Nenhum baú original tinha linha de item; a entrega por `ItemsInfo` e a tela de resultado com item seguem sem jogo. |
| 5 (P5a) | `2437fb2` | 1 cristal azul (40001) a cada 3 vitórias com capítulo jogado ≥ max(1, capítulo máximo − 5). O cristal entra na lista de recompensas do EndGame (tela de resultado e inventário). O contador fica no ledger e é gravado antes do inventário. Sem teto diário e sem Loja. |
| Backup | `d820787` | Painel nativo (`backup_text.h`) e diálogos Android (`BackupText.java`) nos 16 idiomas do jogo, por `ConfigTool.CurrentLanguageIndex`. O painel é retraduzido a cada abertura do menu principal e da janela. O Java recebe o índice (ação 5 de `backupAction`) e o guarda para a próxima inicialização. As mensagens de erro do `BackupStore` continuam em português no código e são traduzidas por tabela. Mensagens raras mostram uma frase genérica traduzida mais o detalhe original. |

### Valores de referência (oráculo de `combat_exp_test`)

| Capítulo | `hour_exp` (chave) | Comum / Elite / Chefe (ouro e EXP) | Vitória com 104c/2e/1b |
|---|---|---|---|
| 1 | 150 (2) | 5 / 25 / 50 | 620 |
| 2 | 180 (3) | 6 / 30 / 60 | 744 |
| 11 | 450 (12) | 15 / 75 / 150 | 1.860 |
| 20 | 690 (21) | 23 / 115 / 230 | 2.852 |
| 50 | 1.560 (51) | 52 / 260 / 520 | 6.448 |
| 150 | 4.500 (151) | 150 / 750 / 1.500 | 18.600 |

A composição de inimigos dos capítulos avançados não foi medida, porque a telemetria ainda não foi lida. Se um capítulo tiver o dobro de inimigos, a vitória paga o dobro.

Gemas por abate (v160, decisão do usuário que substitui o P3a fixo): metade do ouro de cada abate, arredondada para baixo. Com a composição do Cap. 1: Cap. 1 = 257 por vitória, Cap. 2 = 372, Cap. 11 = 877, Cap. 20 = 1.373, Cap. 50 = 3.224, Cap. 150 = 9.300. O plano original alertava que isso infla gemas nos capítulos altos; foi escolha consciente do usuário.

Retroativo P1 por nível atual: nv 3 → 5.500 de ouro; nv 15 → 25.000; nv 50 → 25.000 + 1.900 gemas; nv 200 → 25.000 + 16.900 gemas.

## Compatibilidade

- Backups antigos (v155 e anteriores, sem `reward_ledger.json`) importam normalmente. Nesse caso o retroativo do nível é pago uma vez no primeiro boot.
- **Um backup exportado desta build não importa em APKs anteriores**, porque eles recusam o arquivo novo.
- `chapter_rewards.json` não mudou de formato.
- Ledger malformado pausa os pagamentos de nível e de cristal; nunca é zerado.

## Validação

- `BackupStoreTest`: **passou**, 2.238 asserções (antes 2.136), incluindo round-trip e rejeições do ledger e decode de backup sem o ledger.
- `reward_ledger_test`, `combat_exp_test` e `combat_telemetry_test`: **só compilados**. O host não tem compilador C++. As somas do oráculo e do retroativo foram conferidas à parte, em Python.
- `BackupText`: compilado com o JDK do projeto. Uma checagem temporária confirmou 38 textos × 16 idiomas não vazios, o mapeamento de erro, o fallback e a escolha de idioma pelo locale.
- Compilação ARM64 só com o aviso habitual.
- APK QA: ver abaixo. **Sem jogo.**
- Traduções escritas pelo bridge (o jogo não tem textos para o backup): precisam de revisão por falantes nativos. A fonte do jogo pode não ter todos os glifos no rótulo clonado (tailandês, árabe); conferir na tela.

## APK de teste

- `build/kinja-run-offline-lab-v159-progression-qa.apk`, package **`com.habby.kinjarun.offline.qa.progression`**, assinado com a chave de desenvolvimento. Instala como um app separado: não toca no `audit1`.
- APK SHA-256 `5E02AFF9B14E1930433211A4B6C94799AF115EDA4EC48069B5807C89F5FF6C45`.
- `lib/arm64-v8a/libkinjaoffline.so` SHA-256 `9A16F9D608CDB6ECDD56FD6503F09D4814B731E4F968255C2F2B100C29ED125E`, igual à `.so` do diretório da build. O `build.ps1` compila a própria `.so` a partir do código de `d820787` (flags `-g`/`-static-libstdc++`); por isso o hash difere da `build-native.ps1`.
- Os commits das Builds 2, 3 e 4 não foram compilados um a um; a compilação ARM64 e o APK correspondem à árvore final.

### APK v161 (use este)

- `build/kinja-run-offline-lab-v161-progression-items-qa.apk`, package **`qa.progression`** (instala por cima da v159/v160). Inclui tudo da v160 mais os itens nos baús de diamante.
- APK SHA-256 `6058DC0BCF73585B818B8DB708D6776DE544146AC54D70D2998D0E5EED9729EB`; `.so` embutida `783785721AFC67CF535FC2979B70C0D878C9A2DBC237DEE7A57C59E569D462D6`, igual à da build.
- Validação: compilação ARM64 com o aviso habitual; `BackupStoreTest` passou; `weapon_chest_test` só compilado. Sem jogo.

### APK v160 (substituído pela v161)

- `build/kinja-run-offline-lab-v160-progression-chests-qa.apk`, mesmo package **`qa.progression`**: instala por cima da v159 mantendo os dados do app de teste. Inclui tudo da v159 + gemas = ouro/2 + 1008 e Sanguis nos baús.
- APK SHA-256 `47B8D57994F047E17835EDEDF898F6FEEAA79D62202D48E5D79B788EBD984355`; `.so` embutida `39F6BBA41B098D4AF81C84BB4DB5E9006B2CF20C4133D2FD7F45CBBC1C6FBC18`, igual à do diretório da build.
- Validação: compilação ARM64 com o aviso habitual; `BackupStoreTest` passou; `weapon_chest_test` e `combat_exp_test` só compilados. A linha 991008 e as Sanguis na tela de resultado **não foram vistas em jogo**.

### Itens que continuam sem sair de baú (v161)

| Itens | Motivo |
|---|---|
| 103 Energia | Fica em `seed_player.json` (`Power`), não no inventário; o caminho de baú grava só `ItemsInfo`. |
| 500100–500312 avatares e molduras (tipo 8) | Sistema de perfil separado (`Icon`/`IconFrame` do jogador); 500200 é a ação "desequipar", não um item. |
| 601001, 604002, 604003 itens de herói (tipo 9) | Liberam herói, guardado em `seed_heroes.json`; os heróis já saem pelos fragmentos. |
| 200001–200004 e 300101–300504 pacotes e equipamento aleatório (tipo 10) | Precisam de um fluxo de abertura que o offline não tem; os equipamentos já saem diretamente. |
| 8010101–8030107 e 9010101–9030107 recompensas e fragmentos de recompensa (tipos 11/12) | Sistema de recompensas (Bounty) online, sem substituto local. |
| 10001–10003 moedas do carnaval | Evento online, sem uso offline. |
| 21001–24002 cartas de herói | Sem ícone e sem nome; quebrariam a tela de resultado. |

O uso offline dos itens que passaram a sair, exceto as chaves, não foi verificado. Eles entram na mochila, mas o sistema que os consome pode ser online.

## Roteiro único no telefone (sem adb)

Anote os números antes e depois de cada passo. Prints ajudam.

1. **No app atual (audit1):** anote nível, ouro, gemas, cristais azuis e o capítulo máximo. Exporte um backup.
2. **Instale o APK `qa.progression`**, abra-o e importe esse backup. O jogo fecha; reabra.
3. **Retroativo de nível:** o ouro deve subir 25.000 (se você já passou do nível 5) e as gemas, 100 × (nível − 31) se o nível for maior que 31. Exemplo: nível 40 → +900 gemas. Nada mais muda.
4. **Feche e reabra o jogo duas vezes:** ouro e gemas devem ficar iguais (não paga de novo).
5. **Idioma do backup:** troque o idioma do jogo nas Configurações e abra o menu Backup. Título, textos e Exportar/Importar devem aparecer no idioma escolhido. O botão "Backup" do menu só é retraduzido quando a tela principal reabre: se ele continuar no idioma antigo, saia para outra tela e volte. Toque em Exportar e confira se o diálogo do Android também está traduzido. Volte para português.
6. **Cap. 1 (fora da janela de cristal se seu máximo for ≥ 7):** vença uma vez. O ouro da vitória deve ficar em cerca de 620 e as gemas em cerca de 257 (metade do ouro de abate, como antes). O contador de cristal não aparece na tela; se o Cap. 1 tivesse contado, o cristal do passo 7 viria já na 2ª vitória, não na 3ª.
7. **Um capítulo já vencido perto do topo (de preferência o máximo já concluído), 3 vitórias seguidas.** Evite a primeira vitória de um capítulo novo, que pode pagar cristais de marco e confundir a contagem.
   - Na 1ª e na 2ª, nenhum cristal extra.
   - Na 3ª, deve aparecer **+1 cristal azul** na tela de resultado e no saldo. A entrega pela lista de recompensas da vitória nunca foi vista em jogo: se o cristal não aparecer, feche e reabra o jogo e confira o saldo antes de marcar falha.
   - O ouro e o EXP de cada vitória devem ficar bem acima do Cap. 1. Exemplo: no Cap. 11, cerca de 3× o Cap. 1 para a mesma quantidade de inimigos.
   - As gemas de abate crescem junto: cerca de metade do ouro de abate de cada vitória.
8. **Contador sobrevive ao reinício:** vença 2 vezes no capítulo máximo, feche e reabra, vença a 3ª. O cristal deve vir na 3ª.
9. **Subida de nível em jogo:** quando a conta subir de nível, o saldo deve ganhar +100 gemas se o nível que você completou for 31 ou mais (ou o ouro da linha, se for 1–5), uma única vez.
10. **Inatividade:** colete a inatividade com o capítulo máximo selecionado. A taxa por hora deve ser a da linha do próprio capítulo; no Cap. 11, 450/h em vez de 420/h.
11. **Backup da nova build:** exporte, importe o mesmo arquivo e reabra. Ouro, gemas e cristais devem ficar como estavam antes do export, sem nenhum pagamento repetido. **Esse backup não importa no APK atual do `audit1`**: guarde o backup exportado no passo 1 para voltar.
12. **Baús (v160):**
   - **Sanguis:** abra baús de diamante. Uma peça Sanguis (armadura, colar, anel, botas ou calça Sanguinária) sai em cerca de 3% dos sorteios, ou seja, mais ou menos uma a cada 3 ou 4 aberturas x10. Confira tela de resultado, inventário e se dá para vestir.
   - **Arma 1008 (Abate Cinzento):** sai em só 0,4% dos sorteios do baú de armas (2% divina × 1/5), cerca de uma a cada 25 aberturas x10. Não dá para conferir por sorte num teste curto. Se o registro da linha em memória falhar, o único sinal é um log, e o baú segue normal sem a 1008. Sem adb, isso parece azar. Registro e tela de resultado da 1008 seguem **não validados**.
   - **Itens (v161):** cerca de 1 em cada 2 aberturas x10 de diamante traz um item. Em 2/3 dos casos é uma chave ou Pedra da Alma; no resto, um dos 10 itens novos. Confira se o item aparece na tela de resultado e na mochila, e se a quantidade fica certa depois de fechar e reabrir o jogo. Uma chave ganha deve abrir o baú correspondente pela rota de chave.
   - Se a tela de resultado travar ou mostrar um item errado, anote o baú e o item.

Se algum número fugir do esperado, anote o passo, o valor visto e o esperado.

## Pendências

- Gate de composição de inimigos e gate de derrota × abandono: dependem dos logs `KINJA_TELEMETRY` (BlueStacks ou adb).
- Build 6 bloqueada.
- Revisão das traduções do backup e do título do baú de armas.
- Promover para o `audit1` só depois do roteiro acima.
