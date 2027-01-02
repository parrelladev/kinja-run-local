# Builds normais anteriores

Registro histórico: hashes, testes e situação de cada build normal até a v3.2.1, da mais nova para a mais antiga. Saiu do guia em 27/12/2026, sem mudança no texto. A build atual está no [guia](../../MAINTENANCE_GUIDE.md#build-normal-atual); todos os BuildIds estão em [build-history.json](../development/build-history.json).

## Build normal v3.2.1 — compilada, assinada e aberta no BlueStacks; nunca publicada (substituída por v3.3.0)

`v3.2.1`: a v3.2.0, publicada em 27/12/2026, mais a correção do herói que sumia ([HERO_VANISHES](../testing/HERO_VANISHES.md)), a espera pelo motor na abertura ([LOADING_SCREEN](../development/LOADING_SCREEN.md)), os fundos originais nos baús ([HTML_CHESTS_PAUSE](../testing/HTML_CHESTS_PAUSE_V2_5.md)) e o som do especial Celestial ([PRIMORDIAL](../testing/PRIMORDIAL.md)). As regras novas de progressão **não** estão aqui. Commit `9b1b954`, gerada por `new-normal-build.ps1`. Notas em [v3.2.1](../releases/v3.2.1.md). Uma primeira versão, só com a correção do herói, não foi publicada e está no histórico como `v3.2.1-hero-only`.

- APK `build/kinja-run-offline-v3.2.1.apk`, SHA-256 `EFC2C0014BC2F1204628FEA6631E306C2A77C1D521A919959676C4F752126CBF`.
- `libkinjaoffline.so` SHA-256 `789E96A5278D8E65E70B1AC33EA2637DC635622A1EFFE1CFA49E14C441553E9D`, igual à do APK.
- Os 20 testes de host passaram, com os C++ no emulador.
- **APK final no BlueStacks:** chegou à tela de carregamento em 9 de 9 aberturas de perfil vazio (6 com o computador compilando, entre elas a primeira depois de instalar; 3 com o emulador ocupado), com 117 hooks, e à Home na abertura levada até o fim.
- **Cópia de teste do mesmo código:** 5 de 5 aberturas sem as pausas fixas; 4 de 4 pulos forçados normais com a proteção do herói e posição `nan` assim que ela foi desligada; baú de equipamentos ×10 com os fundos do jogo; som do especial tocado, pelo log, no toque (arma 1001).
- Depois de muitas aberturas seguidas o BlueStacks caiu por falta de memória de vídeo (driver da NVIDIA, no registro do Windows). Aberto de novo, a Loja e a partida seguiram normais.
- **Não visto:** celular; atualização por cima de um save de jogador.
- **Não publicar este APK:** a biblioteca tem o layout que pode travar a abertura ([STARTUP_HANG_STACK_WALK](../testing/STARTUP_HANG_STACK_WALK.md)).

## Build normal v3.2.0 — compilada e assinada; publicada no GitHub em 27/12/2026 (substituída por v3.2.1)

`v3.2.0`: tudo desde a v3.1.0. Arqueiro do Bosque ([HERO_ROBIN](../testing/HERO_ROBIN.md)) e Mago das Sombras ([HERO_MAGE](../testing/HERO_MAGE.md)); escolha do primeiro herói ([FIRST_HERO](../testing/FIRST_HERO.md)); escolha de quem recebe os fragmentos ([HERO_FRAGMENTS_V151](../testing/HERO_FRAGMENTS_V151.md)); Lâmina SR ([HERO_BLADE_SR](../testing/HERO_BLADE_SR.md)); desafios refeitos ([CHALLENGES_V3_2](../testing/CHALLENGES_V3_2.md)); abertura mais rápida, imagem de carregamento e botão Baixar ([LOADING_SCREEN](../development/LOADING_SCREEN.md)); rede fechada para anúncios e estatística ([SECURITY](../../SECURITY.md)); ganhos parados sem a Volta Rápida ([IDLE_GAINS_V3_2](../testing/IDLE_GAINS_V3_2.md)); pista errada ao trocar de capítulo ([CHAPTER_TRACK_V3_1](../testing/CHAPTER_TRACK_V3_1.md)); textos corrigidos ([GAME_TEXT_FIXES](../testing/GAME_TEXT_FIXES.md)). Commit `4de2130`, gerada por `new-normal-build.ps1`. Notas em [v3.2.0](../releases/v3.2.0.md).

- APK `build/kinja-run-offline-v3.2.0.apk`, SHA-256 `ABDCB023D68C12ED85D6422F1E26FEA9FFDBAAB6692FB91AA426D3E3100C5660`.
- `libkinjaoffline.so` SHA-256 `3CC2A56D13825BF8DADD1D0230E6506803CADE22AEF401CB87A7F129C87E6812`, igual à do APK.
- Os testes de host passaram, com os C++ no emulador. `test_heroes.py` e `test_first_hero.py` passaram na cópia de teste anterior à aba semanal; ela foi conferida à parte. O usuário testou do zero a `first10` e considerou a versão estável; o ajuste dos prêmios, a escolha dos fragmentos, a rede fechada, os ganhos parados e a aba semanal vieram depois.
- Versões até a v3.1.0 recusam um backup feito aqui, e os desafios delas param com o save novo.

## Build normal v3.1.0 — compilada e assinada; testada pelo usuário (relato) (substituída por v3.2.0)

`v3.1.0`: tudo desde a v3.0.0. Primordial vira Celestial, com visual de cristal; especiais em todos os modos e recarga de 15 s nas armas de combo; baús 3D e Baú de Equipamentos sem itens inúteis e com mais cinco peças; Pactos na fileira da Home, a partir do Capítulo 5; ganhos no resultado do Grande Reino; modificadores do Desafio Diário por dificuldade. Commit `76b4125`, gerada por `new-normal-build.ps1`. Notas em [v3.1.0](../releases/v3.1.0.md).

- APK `build/kinja-run-offline-v3.1.0.apk`, SHA-256 `465027444B35B276EB36A871DF98F177AE7B34647D7DA8E7E7964D8F6C784E02`.
- `libkinjaoffline.so` SHA-256 `31A1031598D4282A17414A29E75C04031DC9DE5E4D69E2006D6B3424BFCB7462`, igual à do APK.
- `BackupStoreTest` passou; nesta build os testes C++ só foram COMPILADOS (BlueStacks fechado). Os 17 rodaram e passaram na `v3.0.0-lab-homerow2`, que só difere no número da versão. O usuário testou a `v3.0.0-lab-celestial6` e relatou tudo certo; a fileira da Home e os Pactos no Capítulo 5 o agente viu no BlueStacks, em pacote de teste. O usuário testou a build e relatou tudo funcional, sem detalhes por item. Limites de cada item nos relatórios.

## Build normal v3.0.0 — compilada, assinada e jogada no BlueStacks em pacote de teste; testada pelo usuário em celular físico (relato) (substituída por v3.1.0)

`v3.0.0`: expansão sobre a v2.6.1, que não chegou a ser publicada no GitHub. Entra o nível Primordial ([PRIMORDIAL](../testing/PRIMORDIAL.md), [PRIMORDIAL_BALANCE](../development/PRIMORDIAL_BALANCE.md)); as correções da v2.6.1 vão junto. Commit `423fcac`, gerada por `new-normal-build.ps1`. Notas em [v3.0.0](../releases/v3.0.0.md).

- APK `build/kinja-run-offline-v3.0.0.apk`, SHA-256 `196CE24C0C8BC03FA2730C4434A22FC51190D9B288149D1C6243C270AE39AB7C`.
- `libkinjaoffline.so` SHA-256 `3D5CA8994CC6FA8C3D2F51E9CD8C2161F61EA94221C1A94DD4849D8A676704EA`, igual à do APK.
- `BackupStoreTest` passou; os testes C++ só COMPILADOS. O agente não instalou o APK final; o usuário relatou o teste em celular físico, sem detalhes por sistema. No BlueStacks, o mesmo código rodou no pacote `com.habby.kinjarun.offline.rc` (fusão, telas em inglês, partidas nos capítulos 30 e 60, atualização por cima da v2.6.1).

## Build normal v2.6.1 — compilada e assinada; correções validadas pelo usuário nas builds de laboratório (substituída por v3.0.0)

`v2.6.1`: bugfix sobre a v2.6.0. (1) Baús do Boss Infinito na tela de resultado ([ENDLESS_BOSS_CHESTS_V2_6](../testing/ENDLESS_BOSS_CHESTS_V2_6.md)); (2) cortina que esconde a tela HTML anterior na troca ([OVERLAY_CURTAIN_V2_6](../testing/OVERLAY_CURTAIN_V2_6.md)). Commit `b21f9f9`, gerada por `new-normal-build.ps1`. Notas em [v2.6.1](../releases/v2.6.1.md).

- APK `build/kinja-run-offline-v2.6.1.apk`, SHA-256 `744E23CC04FF396C99EA59403DA44AE7305F54BD8E7C0BB6621E62848389FEF2`.
- `libkinjaoffline.so` SHA-256 `114498069F70E7BF48214F928F05D0174E719AB8DF0DEFB0AEB0408A383A628C`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou; 14 testes C++ só COMPILADOS. O APK final `v2.6.1` não foi instalado pelo agente; o usuário aprovou as correções na `v2.6.0-lab-boss1` e na `v2.6.0-lab-curtain1`, que só diferem dele no número da versão (a primeira também não tem a cortina). `clean-builds.ps1 -KeepBuildId v2.6.1` executado.

## Build normal v2.6.0 — compilada e assinada; modos e fluxos validados pelo usuário nas builds de laboratório (substituída por v2.6.1)

`v2.6.0`: implementa **5 modos offline de Atividades e Reinos Secretos** em um hub HTML unificado (`assets/ui/activities.html`, 16 idiomas, artes originais 1.9.1 e 39 mapas `sec_Land_101`–`139.webp`, modal animado de abertura de baús e banner pós-partida `lastRun`), interceptando todos os acessos da Home (`OnClickActivityPage`/`OnClickActivity`/`DoStart`) e retornando limpo para a Home (`UIMainPanel.SelectMainTab(2)` + limpeza de painéis órfãos em `GameSceneManager.Exit`) sem sobrepor recompensas nativas: (1) **Confronto Sushi de Baiacu** (`1002`, 2/dia, ouro `60 + cap×4` por abate sem teto, 5 pergaminhos a cada 25 abates ciclando `20001`–`20006` sem teto, roletar buff por 80 gemas); (2) **Boss Infinito** (`2001`, ter/qui/sáb/dom, 2/dia); (3) **Desafio Diário** (`3001`, Cap. 15+, 2 grátis + 1 por 100 gemas, 3 dificuldades travadas após 1ª entrada, 4 buffs diários, 3 baús nos estágios 2/5/11); (4) **Reino Secreto / Santuário da Coragem** (`101`–`130`, 30 fases com 3 estrelas e 3 baús permanentes); (5) **Grande Reino Secreto** (`201`–`220`, Cap. 5+, buffs diários e bônus in-run traduzidos com sprites reais em `pause.html`). Pause HTML (`pause.html`) e Morte/Revive HTML (`death.html`) ativos em todos os 5 modos (sem capítulo da campanha no subtítulo). Merge `cbd6cde`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado original conferido. Notas do release em [docs/releases/v2.6.0.md](../releases/v2.6.0.md).

- APK `build/kinja-run-offline-v2.6.0.apk`, SHA-256 `A850640ACB137D1D5625F397B0B66207D799B87E487E179436DC34E00AEABBCF`.
- `libkinjaoffline.so` SHA-256 `3C6F69968531DDE954A285D3D3A0332AE9046084343098DE4ED0EB6511A13EA7`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (`2.634` asserções, `82` cenários, `41` pontos); 14 testes C++ (incluindo `activity_modes_test` e `secret_modes_test`) só COMPILADOS (NDK x86_64). O APK final `v2.6.0` não foi instalado pelo agente; os 5 modos, o hub HTML, o pause/revive e os retornos limpos foram validados pelo usuário nas builds `v2.6.0-lab-html1`–`v2.6.0-lab-html19`. `clean-builds.ps1 -KeepBuildId v2.6.0` executado.

## Build normal v2.5.1 — compilada e assinada; correções validadas pelo usuário nas builds de laboratório (substituída por v2.6.0)

`v2.5.1`: release de correções de bugs pós-`v2.5.0` + contador permanente de Tempo de Jogo na tela de Backup — (1) hook #59 `UIManager.ClickBack` (`0x125f780`) para o botão Voltar do Android abrir `pause.html` em combate e hook #60 `GameSceneManager.OnNetworkStateChange` (`0x2694170`) neutralizado offline; (2) correção da assinatura `TalentManager.CheckTalentActActive(TalentAct)` em `death_runtime.h` para o 3º revive da árvore de talentos contar e abrir em `death.html`; (3) `persist_local_equipment_wear` passa a chamar `EquipManager.OnWearEquip(EquipPart, int)` para permitir desequipar (`uid == 0`); (4) sincronização automática dos 8 talentos de estrela de cada herói (`HeroTalent` via `HeroTalentCfg`) no boot, aquisição e subida de estrela (`hero_offline.h`, `seed_heroes.json`, `make_god_save.py`); (5) contador permanente `PlayTimeSec` em `challenges_state.json` (retrocompatível em `BackupStore.java`, ligado a `onResume`/`onPause`) exibido em horas inteiras (`Nh`) nos 16 idiomas em `backup.html`. Commit `0f7da73`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado original conferido. Notas do release em [docs/releases/v2.5.1.md](../releases/v2.5.1.md).

- APK `build/kinja-run-offline-v2.5.1.apk`, SHA-256 `C305CF7DE265E507E51C7B89B248554254361E991C7AC128E8A2B40F1C967F92`.
- `libkinjaoffline.so` SHA-256 `7AC0DFBABED8D17A808BDFE571D83760743CF395D415A5EA6A643C59124413E8`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (`2.450` asserções, `82` cenários, `41` pontos); 12 testes C++ só COMPILADOS (NDK x86_64). O APK final `v2.5.1` não foi instalado pelo agente; as correções de Voltar, 3º revive, desequipar e Raise Stars foram validadas pelo usuário nas builds `v2.5.1-lab-back*` e o formato em horas do Tempo de Jogo foi ajustado após teste de `v2.5.1-lab-playtime`.

## Build normal v2.5.0 — compilada e assinada; funcionalidades validadas pelo usuário nas builds de laboratório (substituída por v2.5.1)

`v2.5.0`: reúne a Nova Loja e abertura animada de baús em HTML (`chest_open.js` + GSAP local, novos sprites e nomes nos 16 idiomas; [HTML_CHESTS_PAUSE_V2_5](../testing/HTML_CHESTS_PAUSE_V2_5.md)), pausa da partida em HTML (`pause.html` com cartas de habilidade originais, Pactos e ajustes ao vivo), tela de morte/ressurreição em HTML (`death.html`, hook `GameSceneManager.OnHeroDie` #58 e correção do pause pós-revive; [HTML_DEATH_V2_5](../testing/HTML_DEATH_V2_5.md)), balanceamento completo de pergaminhos (`20001`–`20006`: correção do *pity* Caps. 10+, piso garantido na vitória `+1` a `+6`/tipo, consolação na derrota no boss, HangUp conservador `+1` a `+5`/tipo por 6 h e pacotes nas tarefas diárias + bônus 3/3; [COMBAT_SCROLLS_V2_5](../testing/COMBAT_SCROLLS_V2_5.md)) e integração dos Pactos em Desafios e Conquistas (+3 diárias → 42, +4 famílias / 17 tiers → 237 conquistas, com retrocompatibilidade de backup). Commit `8cb288f`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado original conferido. Notas do release em [docs/releases/v2.5.0.md](../releases/v2.5.0.md).

- APK `build/kinja-run-offline-v2.5.0.apk`, SHA-256 `74897B16FB6C93D97FD53569D4E19EBF70A318E6C88228D22F7BE2D26DBE2E74`.
- `libkinjaoffline.so` SHA-256 `35725045CC03D83D76416DBE788149BAE1BC2B552B972D57CDED46A5934F38FD`, igual à do APK.
- Avisos habituais (`unused parameter 'equipment_rewards'`, 2 `unused function` em `backup_ui.h`, 69 `META-INF`); `BackupStoreTest` passou (`2.450` asserções, `82` cenários, `41` pontos); 12 testes C++ (incluindo `combat_scrolls_test` e `ui_payloads_test`) só COMPILADOS (NDK x86_64). O APK final `v2.5.0` não foi instalado pelo agente; todas as alterações foram validadas pelo usuário no aparelho nas builds de laboratório equivalentes.

## Build normal v2.4.18 — instalada e aprovada pelo usuário; publicada como release (substituída por v2.5.0)

`v2.4.18`: altura da fileira de pílulas do resultado medida no pai do cartão (sem a escala animada), base da faixa lida do `imgSectionBg` e folga mínima de 6 unidades. Commit `f0bee79`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado original conferido.

- APK `build/kinja-run-offline-v2.4.18.apk`, SHA-256 `6EFD85DDD0B1E2A72D77CD86083074001F74012366D89DF709C4ED1E813EDF41`.
- `libkinjaoffline.so` SHA-256 `5A2014C08C65EEE377556E081EAF12E5E5DF52838950CA2906292F2B6F6987DC`, igual à do APK.
- Avisos habituais; testes de host sem falha. Sem instalação.

## Build normal v2.4.17 — instalada pelo usuário (fileira centralizada, encostando nos cartões), substituída por v2.4.18

`v2.4.17`: fileira de pílulas dos Pactos no resultado como filha de `Centent`, com o topo do cartão de ouro convertido por `TransformPoint`/`InverseTransformPoint`. Commit `8275b58`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado original conferido.

- APK `build/kinja-run-offline-v2.4.17.apk`, SHA-256 `074B3BA431F9789FA7DE2DDA5BEBE3EE4FFE5327DC2594A36C61B717BFAE20C4`.
- `libkinjaoffline.so` SHA-256 `E3FFCD75554CFF0515A6E7F133A0C224EF85585B359996B04418794BC477E2FB`, igual à do APK.
- Avisos habituais; testes de host sem falha. Sem instalação.

## Build normal v2.4.16 — instalada pelo usuário (nome "Pactos" aprovado na Home; fileira fora do lugar), substituída por v2.4.17

`v2.4.16`: pílulas dos Pactos no resultado numa fileira acima dos cartões (até 3, com o ícone do item) e nome "Pactos" na Home e no modal nos 16 idiomas. Commit `0e00dc0`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado original conferido.

- APK `build/kinja-run-offline-v2.4.16.apk`, SHA-256 `2A345BC97F5FCF2B6DAE60DCA1CA5C6DC1BDD1417D72F5D0AA338410DA934C58`.
- `libkinjaoffline.so` SHA-256 `8825147931994C7A499F767D4338F385076DEA2472C956A4FB443BD13EF984DD`, igual à do APK.
- Avisos habituais; testes de host sem falha. Sem instalação. Atualiza por cima de v2.4.11–v2.4.15 e de v2.4.8 ou anterior.

## Build normal v2.4.15 — instalada pelo usuário (badge dos Desafios aprovado; pílulas sobrepostas), substituída por v2.4.16

`v2.4.15`: junta as pílulas de EXP e fragmentos do Hardcore na tela de resultado (v2.4.14) e o badge da aba Desafios igual ao das outras abas (cópia do `point` `red_point_new` da aba Loja). Commits `bd58b7a`–`b88570c`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado original conferido.

- APK `build/kinja-run-offline-v2.4.15.apk`, SHA-256 `0B8A80190D57102DD737BB8D09130CE3EDDD7430D1859B42DCA61202070E54F3`.
- `libkinjaoffline.so` SHA-256 `716C1A27FD50DE174818FCFA22301209AAB6049B2EC5F7786FA651D22CFFA384`, igual à do APK.
- Avisos habituais; testes de host sem falha. Sem instalação. Atualiza por cima de v2.4.11–v2.4.13 e de v2.4.8 ou anterior.

## Build normal v2.4.14 — compilada e assinada, não instalada (substituída por v2.4.15 antes de ir ao aparelho)

`v2.4.14`: pílulas de EXP e fragmentos do Hardcore na tela de resultado (`bd58b7a`). APK `DC6CAA600EE14DE012D2F8A31D772A225010A348376336D728CE62816881A8FB`, `.so` `36F203F631354C6295DE8026A5EB66C8E7E556AD20A3CF2515935D059EEDF401`, certificado original conferido.

## Build normal v2.4.13 — instalada pelo usuário (pílula do ouro vista), substituída

`v2.4.13`: ouro vindo dos Pactos na tela de resultado (hooks `UINewFightResult.RefreshPage` `0x10b0468` e `DoUpdate` `0x10b1b10`; pílula "[ícone] +N" sob o cartão de ouro). Commit `ed095b4`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado original conferido.

- APK `build/kinja-run-offline-v2.4.13.apk`, SHA-256 `2332CC9045421FA27935E18047AAE3E908E1F478AD98123CF995D2982D03A05B`.
- `libkinjaoffline.so` SHA-256 `35DBD13EA71818EE125EC814C45D395B8E134EDE7986AA4D3D5F5CCAAE6A5F4F`, igual à do APK.
- Avisos habituais; testes de host sem falha. Sem instalação. Atualiza por cima de v2.4.11/v2.4.12 e de v2.4.8 ou anterior.

## Build normal v2.4.12 — instalada pelo usuário (selo da partida aprovado), substituída por v2.4.13

`v2.4.12`: v2.4.11 com o fundo do selo dos Pactos na partida alargado para 195×53 (cobre o "+"). Commit `32f867d`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado original `7508ca8d…a75b3f` conferido.

- APK `build/kinja-run-offline-v2.4.12.apk`, SHA-256 `163192F30A3E2DD1BC5B069BF61A913F6934D0B9634DB61ADF928A1849D9369D`.
- `libkinjaoffline.so` SHA-256 `6A49FE77C3ABA30CE0100F2C9F8643DF7FD876CC40FA384E6181DF337E3F8D43`, igual à do APK.
- Avisos habituais; testes de host sem falha. Sem instalação. Atualiza por cima de v2.4.11 e de v2.4.8 ou anterior.

## Build normal v2.4.11 — instalada pelo usuário (selo aprovado, "+" fora do fundo), substituída por v2.4.12

`v2.4.11`: **volta à chave original** (certificado `7508ca8d…a75b3f`, recuperada) e selo dos Pactos na partida com os dígitos do próprio contador de moedas (`ui/pacts_pct_<N>.png`). Inclui o novo `icon_challenges.png` e o Save God Mod atualizado pelo usuário. Commits `2d757bb`–`ebe4b10`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 43 arquivos em `assets/ui/` (15 `pacts_pct_*`), certificado original conferido.

- APK `build/kinja-run-offline-v2.4.11.apk`, SHA-256 `969332F28EFA1EBFEE8AFCD5547205B09A90FDCB592DDA0BE3F83FA23990C9D0`.
- `libkinjaoffline.so` SHA-256 `873DD33C497A8C8E3930D4AB7DA2D308D5DD7A19AE3DF8D8C35FBF6C6AD0FFE8`, igual à do APK.
- Avisos habituais; testes de host sem falha. Sem instalação. Atualiza por cima de v2.4.8 ou anterior; sobre v2.4.9/v2.4.10 (chave temporária) exige Backup, desinstalar, instalar e importar.

## Build normal v2.4.10 — instalada pelo usuário (chave temporária), substituída por v2.4.11

`v2.4.10`: selo dos Pactos na partida só com widgets NGUI (fundo `ui/pacts_hud_bg.png` gerado do sprite `tips_bg3`, ícone dos Pactos e "+145%" na fonte das moedas). Primeira build com o checkout autossuficiente (toolchain, NDK, APK original e chave dentro do repositório). Commit `eff12aa`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 28 arquivos em `assets/ui/` (com `pacts_hud_bg.png`), certificado novo conferido.

- APK `build/kinja-run-offline-v2.4.10.apk`, SHA-256 `E5E55C4AC63C0AF575DEF6C15814771D0EEA16C2830A472402CE208F42F91123`.
- `libkinjaoffline.so` SHA-256 `05F9E02E4E6921F7F4A832567FE08124F92058C7A085EF3D0134BF52063410C4`, igual à do APK.
- Avisos habituais; testes de host sem falha. Sem instalação. Atualiza por cima da v2.4.9 (mesma chave).

## Build normal v2.4.9 — instalada pelo usuário (chave nova; selo só com o ícone), substituída por v2.4.10

`v2.4.9`: selo dos Pactos na partida como clone do contador de moedas (`94c247e`) e **chave de laboratório nova** (`03eecf1`, certificado `94a7c2c0…338cdc`). Quem tem uma build anterior precisa exportar o Backup, desinstalar, instalar a v2.4.9 e importar; as seguintes voltam a atualizar por cima. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado novo conferido.

- APK `build/kinja-run-offline-v2.4.9.apk`, SHA-256 `100A53488CF3BF97EFF0F87EA429FD122C18D6FC410731B9FD257DE1FE9B5357`.
- `libkinjaoffline.so` SHA-256 `DACD7156B94F0DB5A1F3E67719C70AF7D75BE14E89962BA607336D0C861323C6`, igual à do APK.
- Avisos habituais; testes de host sem falha. Backup do usuário (`Kinja-Run-20261217-183152.kinjabak`, 14 arquivos) aceito pelo `BackupStore.decode`. Sem instalação.

## Build normal v2.4.8 — compilada e assinada (chave anterior), substituída por v2.4.9

`v2.4.8`: v2.4.7 com o selo dos Pactos na partida mostrando só o bônus ("+145%") na fonte das moedas (`supercell_num`). Commit `a387aac`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado conferido.

- APK `build/kinja-run-offline-v2.4.8.apk`, SHA-256 `0F8A1424758753808C2810DF7AAF0CB44613F3B52FC93E8512E5AB70BA2B9474`.
- `libkinjaoffline.so` SHA-256 `6E83B70D875A70FD4388F9468CC73F7B9DF0515D93598EB2874F75BE6BA3789A`, igual à do APK.
- Avisos habituais; testes de host sem falha (`BackupStoreTest` passou; testes C++ só COMPILADOS). Sem instalação.

## Build normal v2.4.7 — compilada e assinada, substituída por v2.4.8

`v2.4.7`: v2.4.6 mais a correção visual do selo dos Pactos na partida: o fundo `tips_bg3` clonado recebe de volta a escala do `SpriteRenderer` (75×54, x proporcional à largura do texto), ícone do tamanho da moeda (46×52) e texto 28 afastado do ícone. Commit `d1c90c6`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado conferido.

- APK `build/kinja-run-offline-v2.4.7.apk`, SHA-256 `29CDBF69B458C943DF944D6C14D3FFEB9D99E6C96A847C9B033320CD443A7F2F`.
- `libkinjaoffline.so` SHA-256 `73B3FB66B3DFE82C5ABD6E8FABDFB45C0FAEA3F8139C759DFB9441F65AFBB0EF`, igual à do APK.
- Avisos habituais; testes de host sem falha (`BackupStoreTest` passou; testes C++ só COMPILADOS). Sem instalação.

## Build normal v2.4.6 — instalada pelo usuário (selo sem fundo), substituída por v2.4.7

`v2.4.6`: v2.4.5 mais o selo dos Pactos na partida no desenho do contador de moedas (`OfflinePacts.FightBadge`: fundo `tips_bg3` clonado de `imgCoinBg`, ícone dos Pactos no lugar da moeda, texto "2 Pactos +55%"), no lugar da lista de nomes. Commit `f1e39f0`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado conferido.

- APK `build/kinja-run-offline-v2.4.6.apk`, SHA-256 `C6C64FA5CDDF98D5C2468CFA840085E4069878F4292245569C3D499F76BB7228`.
- `libkinjaoffline.so` SHA-256 `65589E53419C0134951D0BAC1AF908FC1DE6D399C7AE4135C5740FB5833DCCA6`, igual à do APK.
- Avisos habituais; testes de host sem falha (`BackupStoreTest` passou; testes C++ só COMPILADOS). Sem instalação. Em aberto: travamento no fim do Capítulo 1 com o Save God Mod (PACTS_V2_4).

## Build normal v2.4.5 — instalada e aprovada pelo usuário, substituída por v2.4.6

`v2.4.5`: v2.4.4 mais o selo do ícone dos Pactos na Home redesenhado na troca de idioma das Configurações (ação 304 chama `pacts_rt::refresh_home_badge()`). Commit `c70d14c`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado conferido.

- APK `build/kinja-run-offline-v2.4.5.apk`, SHA-256 `5A53E68A88C8274A3CDFF9523DFE72BF1B348738428206F86C8E3C7DF12DC6E5`.
- `libkinjaoffline.so` SHA-256 `7969664CA7DF263D93749A439FBC003D30E9F80E46E0A2295A5F4C1E67997163`, igual à do APK.
- Avisos habituais; testes de host sem falha (`BackupStoreTest` passou; testes C++ só COMPILADOS). Sem instalação.

## Build normal v2.4.4 — instalada pelo usuário (roteiro da Fase 2 aprovado), substituída por v2.4.5

`v2.4.4`: **Pactos de Punição, Fase 2** ([PACTS_V2_4](../testing/PACTS_V2_4.md), "Fase 2"): hook novo `UIFightPanel.DoOpen` (`0x27b1594`) com a lista dos Pactos ativos sob o contador de moedas da partida (estrela, título "2 Pactos +55%" e um Pacto por linha; Fúria com o bônus vivo), redesenhada em EnterFight, abates, golpe que quebra a Fúria e revive que tira o Hardcore. Commits `9a8956e`–`1908749`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado conferido.

- APK `build/kinja-run-offline-v2.4.4.apk`, SHA-256 `72EF8204C49CDD60F2B2D497B8A76CDC2ABF870EA1EE87812C17020AA83DE697`.
- `libkinjaoffline.so` SHA-256 `82A16C1AD678E3421252AC478C6DBABBF005A9F1AFD09ED685FB6ABA8A3F671B`, igual à do APK.
- Avisos habituais; testes de host sem falha (`BackupStoreTest` passou; testes C++, incluindo os novos de `pact_hud_text`, só COMPILADOS). Sem instalação: a lista da partida não foi vista no aparelho.

## Build normal v2.4.3 — instalada pelo usuário, substituída por v2.4.4

`v2.4.3`: v2.4.2 mais ajustes do teste em aparelho da v2.4.2 ([PACTS_V2_4](../testing/PACTS_V2_4.md)): botão dos Pactos como ícone lateral (76×85, filho de `Content/Page/Main/Top` no primeiro slot de `leftIconGrid`, `(-282, -408)`, fora do grid) com selo tamanho 20; aviso do Hardcore no revive com pivô e alinhamento centralizados (540×100, tamanho 38). Commit `16db7fe`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado conferido.

- APK `build/kinja-run-offline-v2.4.3.apk`, SHA-256 `6C6ABF8BB3C8E7EE02AAAF9108C4C9AC05EC6DC0CF50A7881C6A01AE24401EE3`.
- `libkinjaoffline.so` SHA-256 `0980C4937F6F132377B1EA281A83EA8EAD8661784797045D882039D3EDE65916`, igual à do APK.
- Avisos habituais; testes de host sem falha (`BackupStoreTest` passou; testes C++ só COMPILADOS). Sem instalação.

## Build normal v2.4.2 — instalada pelo usuário, substituída por v2.4.3

`v2.4.2`: v2.4.1 mais ajustes do teste em aparelho da v2.4.1 ([PACTS_V2_4](../testing/PACTS_V2_4.md), "Observado no aparelho"): botão dos Pactos menor (96×108) em `(-240, 440)`, acima da seta esquerda de capítulo, com selo que encolhe (`ShrinkContent`); aviso vermelho do Hardcore (`OfflinePacts.HardcoreNote`, 16 idiomas) no espaço dos botões escondidos do painel de revive, que some e reativa o Reviver numa partida normal. Commits `9b2a1d6`–`6c7f531`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 27 arquivos em `assets/ui/`, certificado conferido.

- APK `build/kinja-run-offline-v2.4.2.apk`, SHA-256 `EE3919358DF08361D5D6AB0F63546B22ED076E11581215252392C5F09720EFF7`.
- `libkinjaoffline.so` SHA-256 `B631B98C7E2550C2A69BDC814DDA75FCD70F4D30555D8ED12A929350059BC4EB`, igual à do APK.
- Avisos habituais; testes de host sem falha (`BackupStoreTest` passou; testes C++ só COMPILADOS). Sem instalação: posição do botão e aviso do Hardcore ainda não vistos no aparelho.

## Build normal v2.4.1 — instalada pelo usuário, substituída por v2.4.2

`v2.4.1`: v2.4.0 mais ajustes de tela ([PACTS_V2_4](../testing/PACTS_V2_4.md), seção "Ajustes de tela"): modal dos Pactos sem ícone no cabeçalho, subtítulo "Sele pactos e aumente os ganhos" (16 idiomas), ícone dos Pactos nas linhas, bônus em lista (ouro/EXP em cima, fragmentos embaixo), sem botão Fechar no rodapé; botão de fechar com o sprite `new_guanbi` (`icon_close.png`) em Pactos, Backup, Configurações e Probabilidades da Loja. Commits `761e576`–`6119424`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 27 arquivos em `assets/ui/` (com `icon_close.png`, `icon_pacts.png` e `pacts.html` conferidos no APK), certificado conferido.

- APK `build/kinja-run-offline-v2.4.1.apk`, SHA-256 `C56949577F41B026EB17B2A10D913AAFBBCA863104E7335B0560CB03DEB859C5`.
- `libkinjaoffline.so` SHA-256 `9D70F3458EF001B7593382F7B2F9D5E0DE5E91621A673DEE272FDB82EBA4A5E7`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.450 asserções); 10 testes C++ só COMPILADOS. Telas conferidas só no navegador interno. Sem instalação nem jogo.

## Build normal v2.4.0 — compilada e assinada, não instalada (substituída por v2.4.1)

`v2.4.0`: **Pactos de Punição, Fase 1** ([PACTS_V2_4](../testing/PACTS_V2_4.md)): 5 Pactos (Hardcore, Canhão de Vidro, Inimigos Blindados, Golpe Brutal, Fúria) aplicados nos hooks de dano existentes, bônus somado só em vitória sobre ouro/EXP de combate (inclui abate tardio), +2 fragmentos no Hardcore e revive escondido, janela de capítulos `[max(1, fronteira−1), fronteira]` com bloqueio do Jogar e do chefe (hook novo `UIMainPanel.OnClickFightForBoss` `0xfda1a0`), botão com ícone ao lado do Jogar, modal `assets/ui/pacts.html` (16 idiomas) e `pacts_state.json` opcional no Backup. Inclui também o subtítulo do Backup sem "offline" (`2dfd9a8`). Commits `2dfd9a8`–`6dddaa3`, com revisão independente de dois agentes e correções. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 26 arquivos em `assets/ui/` (com `pacts.html` e `icon_pacts.png` conferidos no APK), certificado conferido.

- APK `build/kinja-run-offline-v2.4.0.apk`, SHA-256 `A08F318475B00FA2BEF1D3714C76D849DA65CF4E622059D9CD6A71BA289DEB9A`.
- `libkinjaoffline.so` SHA-256 `268B234E332B6437087206DCE9F7B9A7A6E5D0A9B61F46E6CD7A70A43BA7C1A9`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.450 asserções); 10 testes C++ (incluindo `pacts_test`) só COMPILADOS. Sem instalação nem jogo: roteiro de aparelho em PACTS_V2_4.

## Build normal v2.3.9 — compilada e assinada, não instalada (substituída por v2.4.0)

`v2.3.9`: a verificação de atualização no GitHub (`OfflineActivity.checkGithubUpdateAsync`) passa a rodar **a cada início do processo do jogo**, sem o cache de 12 h que deixava o banner do Backup vazio; o popup "Nova versão" fica adiado 24 h por tag após **Depois**/Voltar (`later_tag`/`later_ms`), e **Ignorar** continua permanente, commit `6a7d043`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 24 arquivos em `assets/ui/`, certificado conferido.

- APK `build/kinja-run-offline-v2.3.9.apk`, SHA-256 `EAE5445845D20E894C9E18E27B60AB9A28BE4FB823FB38B20EE05087775A14A5`.
- `libkinjaoffline.so` SHA-256 `249869D27FF77F643D68DA5D2EA0239EF99D504A4152C7050DE8D6C9F445BCDB`, igual à do APK.
- Avisos habituais (mais `unused function` em `backup_ui.h`, arquivo não alterado); `BackupStoreTest` passou (2.342 asserções); 9 testes C++ só COMPILADOS. Sem instalação nem jogo: consulta, banner e adiamento do popup não observados em aparelho.

## Build normal v2.3.8 — compilada e assinada, não instalada (substituída por v2.3.9)

`v2.3.8`: incorpora a **fonte original da interface 1.9.1** (`Alibaba PuHuiTi 2.0 95 ExtraBold`, extraída de `clientgameobjects0.ht` e otimizada para um subset WOFF2 de 40,6 KB em `assets/ui/kinja_ui.woff2`) nas 4 telas HTML (`shop.html`, `challenges.html`, `backup.html`, `settings.html`) via `@font-face` (`'KinjaUI'`, com fallback nativo do sistema para CJK, coreano, tailandês e árabe) e atualiza a documentação em `DESIGN_SYSTEM.md` e `README.md`, commits `1acc064`–`658e71b`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 24 arquivos em `assets/ui/`, certificado conferido.

- APK `build/kinja-run-offline-v2.3.8.apk`, SHA-256 `27A5B6ADD212A8743E85AF232BF258F3BBFAC3ECC18EC28F07918596E9ABD4CC`.
- `libkinjaoffline.so` SHA-256 `CE12E14B5A62B99D94F6C87CC6060E4C7D4565CC35664125AD700D627688F0B5`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.342 asserções); 9 testes C++ (incluindo `challenges_test`) só COMPILADOS. Sem instalação nem jogo.

## Build normal v2.3.7 — compilada e assinada, não instalada (substituída por v2.3.8)

`v2.3.7`: simplifica a tela de **Backup** (`backup.html`: remove a nota técnica SHA-256 e `"Formato v2 · Inclui Desafios"`, centralizando o selo `"Offline v2.3.7"` no rodapé), substitui os 4 ícones SVG dos cartões de **Desafios e Conquistas** (`challenges.html`) pelos sprites originais 1.9.1 extraídos de `atlascommon_gallery.html` (`sword` → `icon_sword.png`, `paihang` → `icon_shield.png`, `icon_achieve_1` → `icon_crown.png`, `lv` → `icon_star.png`), e versiona a galeria de sprites em `docs/development/atlascommon_gallery.html`, commits `3de1b02`–`b15303b`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 23 arquivos em `assets/ui/`, certificado conferido.

- APK `build/kinja-run-offline-v2.3.7.apk`, SHA-256 `A47FA92B295E3FA26812F04538F7A07AD914A80E11961A8C0322931E5BB5F188`.
- `libkinjaoffline.so` SHA-256 `F3DA1CDFD1879D1608878488A8CC3F03D521CE0A2AE2828981518C2919C0A0F0`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.342 asserções); 9 testes C++ (incluindo `challenges_test`) só COMPILADOS. Sem instalação nem jogo.

## Build normal v2.3.6 — validada pelo usuário no aparelho (relato: 100% funcional, WebView muito mais leve no Xiaomi 12T)

`v2.3.6`: reverte a tela de carregamento customizada (`splash_offline.jpg`, commit `67cb340`) voltando ao loading original da 1.9.1, mantém a troca de idioma ao vivo em 100% da UI Unity nativa (`d8d45fa`), adiciona **tradução completa dos 16 idiomas em Desafios e Conquistas** (`assets/ui/challenges_i18n.js` cobrindo toda a interface + os 39 desafios diários + as 50 famílias de conquistas + RTL para árabe, alimentado por `langIdx` em `challenges.h` / `challenges_runtime.h`), e aplica **otimização de desempenho do `WebView`** sem reduzir qualidade visual (`OfflineActivity.java`: fundo opaco `#1E337A` nas abas de tela cheia Loja/Desafios, transparente apenas nos modais Backup/Configurações, `LAYER_TYPE_HARDWARE` e `FLAG_HARDWARE_ACCELERATED`), commits `67cb340`–`0b83aea`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 19 arquivos em `assets/ui/`, certificado conferido.

- APK `build/kinja-run-offline-v2.3.6.apk`, SHA-256 `9C62DAE6C2BB51C52885D308F8CFAFF6E66DC48B584BF6DAF95F4E06B1850049`.
- `libkinjaoffline.so` SHA-256 `364061DF8167BF618F62A15A6A2FAC58320BAD5360F7DD51FF3B23AF69B3442D`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.342 asserções); 9 testes C++ (incluindo `challenges_test`) só COMPILADOS. Sem instalação nem jogo.

## Build normal v2.3.5 — instalada pelo usuário (relato: troca de idioma ao vivo OK; splash customizada revertida em v2.3.6)

`v2.3.5`: corrige a **troca de idioma ao vivo** em toda a interface Unity nativa (não apenas nas páginas HTML) reproduzindo o fluxo completo de `LanguageBtnItem.OnClickLanguage` (`0x280FBD4`) em `challenges_runtime.h` (`refresh_all_ui_labels_for_language` via `UnityEngine.Object.FindObjectsOfType(typeof(UILabel), true)` + `UIFontCarrier.UpdateFontWithLanguage` + `Util.ToTrans(mLanguageKey)` + eventos `ChangeLanguage`/`OnGetRandomShopList` + `backup_ui::initialize`), e substitui a **tela de carregamento inicial** pela arte customizada **Kinja Run Offline** (`assets/ui/splash_offline.jpg` exibida em `OfflineActivity.showStartupSplash()` com fade-out automático em `UIMainPanel.DoOpen` via JNI `dismissSplash()`, fallback pós-`bootstrapComplete` e reciclagem imediata do bitmap), commits `d8d45fa`–`a8bbcb2`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 19 arquivos em `assets/ui/`, certificado conferido.

- APK `build/kinja-run-offline-v2.3.5.apk`, SHA-256 `5A875E34770916092230B4253A6AE2C4E680F59F749E3E4E2450E8E2E13DEDB6`.
- `libkinjaoffline.so` SHA-256 `8230C3EA16F4A5D4BB8F66F50AC0AB4EC92B48FE4A87EDC8173766E3A2621DD4`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.342 asserções); 9 testes C++ (incluindo `challenges_test`) só COMPILADOS. Sem instalação nem jogo.

## Build normal v2.3.4 — instalada pelo usuário (relato: sons OK; troca de idioma ao vivo corrigida em v2.3.5)

`v2.3.4`: adiciona **som nativo de clique** (`AudioManager.PlaySound("audio_button")` + `"audio_qianbi"` nos resgates) em todas as páginas HTML (`shop.html`, `challenges.html`, `backup.html`, `settings.html`), **contador regressivo ao vivo** (`⏱ HH:MM:SS` até meia-noite local) no cartão de Resgate Diário da Nova Loja, remove o badge `+19%` do pacote de `118.888` ouro (simetria visual dos cartões de troca) e **remodela a página de Configurações** (`assets/ui/settings.html`, 16 idiomas, Design System Kinja Run, aberta via hook #52 `UIMainPanel.OnClickSetting` `0xFCAA88` sem tocar `UISetting.DoOpen`/`DoClose`) com sliders + toggles ON/OFF de Efeitos Sonoros e Música, slider de Sensibilidade com reset Padrão (33%), grade dos 16 idiomas ao vivo, atalho de Backup e botão "Reportar Bug" apontando para o grupo dedicado no Telegram (`https://t.me/+qQOFTsU3Vyw0YWFh`), commits `3d5cbc1`–`20c0721`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 18 arquivos em `assets/ui/`, certificado conferido.

- APK `build/kinja-run-offline-v2.3.4.apk`, SHA-256 `EF23FF513304D43CFD76F4C56083B164CE5EBE5E5F9C5971842D43592A40201D`.
- `libkinjaoffline.so` SHA-256 `34E11EB520A0B0F261B7D5B185B06B65E3F118FBEBEB4075BFF41CAD5E087E2D`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.342 asserções); 9 testes C++ (incluindo `challenges_test`) só COMPILADOS. Sem instalação nem jogo.

## Build normal v2.3.3 — validada pelo usuário no aparelho (relato)

`v2.3.3`: corrige 4 bugs da Nova Loja e dos baús relatados pós-`v2.3.2` — (1) **retorno pós-compra sem piscar**: `open_chest_do_close_hook` reabre a Nova Loja em modo `shop_instant` (`OfflineActivity.java` + `shop.html` `enterInstant()`) antes de fechar `UIOpenChest`, eliminando o flash da Unity e o slide-out/slide-in; (2) **notificação da loja presa após resgate diário**: `sync_shop_daily_red_point` sincroniza `PlayerDataManager.AdBuyCoinCount` com `shop_daily_claim.json` e invoca `ShopManager.UpdateShopRedPoint()` no `DoOpen`, ao abrir a Loja e imediatamente após o resgate diário; (3) **Chave Especial (`1002`) no Baú de Diamante ×1 (`115`) e Armas ×10 (`116`)**: `ensure_diamond_chest_key_alignment` alinha `TreasureBoxCfg` `115`/`116` de `open_item_id = 1004` para `1002` em memória (com fallback para `1004` em `local_chest_purchase`); (4) **botão "Usar novamente" nos baús**: novo hook com trampoline em `UIOpenChest.OnClickAgain` (`0x10c7afc`) fecha o `UIOpenChest` atual (suprimindo reabertura da Nova Loja) antes de executar `local_buy_treasure_chest_hook`, permitindo aberturas consecutivas sem abortar nem devolver à Loja; adiciona logs `LOGE` de recusa em upgrade/fusão de equipamentos, commits `0957b07` / `2c40150`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado conferido.

- APK `build/kinja-run-offline-v2.3.3.apk`, SHA-256 `1B6828976C0EAFB6EC8EB7202F84DBF7F53404FC341C330A5D6416C147ACA61A`.
- `libkinjaoffline.so` SHA-256 `5218D3EC8642163AAEF117901F1DF273FBBCD41C0405EB2E39A836F0C24AC0D8`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.342 asserções); 9 testes C++ (incluindo `challenges_test`) só COMPILADOS. Sem instalação nem jogo.

## Build normal v2.3.2 — validada pelo usuário no aparelho (relato)

`v2.3.2`: corrige os 4 pontos observados na `v2.3.1` — (1) **Baú de Bronze ×10 (`1010`)**: substitui as 4 verificações remanescentes de `chest_id != 101` por `!bronze_chest` em `local_chest_purchase` (que antes reprovavam o pool `1010` esperando `divine_weight == 32`) e adiciona restauração automática da Loja HTML se qualquer compra de baú falhar antes de abrir `UIOpenChest`, impedindo travamentos; (2) **centralização exata dos ícones ativos (Loja e Desafios)**: usa o centro final exato da placa ativa 1.9.1 (`13,15%` à esquerda na Loja, `86,85%` à direita em Desafios), imune à largura pré-tween do `ResetTab`; (3) **alinhamento do escudo-pergaminho inativo**: ajusta `localPosition.y` de `60.0` para `6.0` (`136×136`) para não cortar no topo da barra; (4) **notificação vermelha `[!]` (`red_point`) na aba de Desafios**: cria `OfflineChallengesRed` sob `tabActivity/togActivity` e atualiza automaticamente via `claimable_daily_count + claimable_achievement_count > 0` ao abrir a Home, trocar de aba, resgatar recompensas ou registrar combate/baú, commits `fbeec6f` / `a423dc2`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 17 arquivos em `assets/ui/`, certificado conferido.

- APK `build/kinja-run-offline-v2.3.2.apk`, SHA-256 `FF2761883556F0B847102ADFAABD3288D05E0BBD4CBCA4CEFFAFCCA114C7DE9B`.
- `libkinjaoffline.so` SHA-256 `BE09DC3658CDE4A21603E5ECE0DF535D6E2FBE3AC66EFE8BFA8672956DA15F89`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.342 asserções); 9 testes C++ (incluindo `challenges_test`) só COMPILADOS. Sem instalação nem jogo.

## Build normal v2.3.1 — instalada pelo usuário (relato/captura: tamanho dos ícones e escudo OK; centralização, red-dot e Bronze x10 corrigidos em v2.3.2)

`v2.3.1`: corrige os dois bugs encontrados na `v2.3.0` e aplica o ícone customizado de escudo-pergaminho na aba de Desafios — (1) **Baú de Bronze ×10 (`1010`)**: registra uma linha `TreasureBoxCfg` `1010` em memória (`ensure_cloned_bronze_ten_box`, clone da `101` com `item_nums = 10`, `cost_coin = 9000`, `open_item_id = 1001`) para que `UIOpenChest` renderize a grade nativa de 10 itens corretamente; (2) **tamanho dos ícones ativos (Loja e Desafios)**: calcula o retângulo da `ImageView` flutuante diretamente a partir da altura estática da placa da barra (`bar_h × 0,68`, sobressaindo `0,14 × bar_h` acima do topo da barra), ficando imune ao `TweenScale` inicial do `ResetTab`; (3) **ícone customizado de Desafios (`assets/ui/icon_challenges.png`)**: carregado em runtime na barra inativa da Unity via `UITexture` + `Texture2D` + `ImageConversion.LoadImage` e exibido na `ImageView` flutuante quando ativo, commit `e31d927`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 17 arquivos em `assets/ui/`, certificado conferido.

- APK `build/kinja-run-offline-v2.3.1.apk`, SHA-256 `9D95A866FD8B62E66B03215ACCFEDCA214D98ABE3A75EB8DA40F667788B6507E`.
- `libkinjaoffline.so` SHA-256 `5763FE88BFE1C48ECAB59A65F73D31B3BAEA09E4795F2E496053218B7B0D8F8F`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.342 asserções); 9 testes C++ (incluindo `challenges_test`) só COMPILADOS. Sem instalação nem jogo.

## Build normal v2.3.0 — instalada pelo usuário (relato/captura: Loja HTML, Backup HTML e baús OK; Bronze x10 e tamanho dos ícones ativos corrigidos em v2.3.1)

`v2.3.0`: unifica o overlay em **um único `WebView` compartilhado** (`OfflineActivity`, com `onPause()`/`onResume()`) servindo 3 telas 100% offline em 16 idiomas — **Desafios e Conquistas** (`challenges.html`), **Nova Loja** (`shop.html`, hook `UIMainPanel.OnClickShop` `0xFD36C8` + `UIOpenChest.DoClose` `0x10C3F38` para retorno automático após a animação de baú, com 3 cartões simétricos incluindo **Baú de Bronze ×10** id `1010` por `9.000` ouro ou 10 chaves `1001`, modal `(i)` com probabilidades v162, Resgate Diário e trocas de Gemas→Ouro) e **Backup reimaginado** (`backup.html`, resumo vivo do save, Exportar/Importar SAF, selo `v2.3.0` e banner de atualização GitHub) — e corrige a distorção do ícone flutuante da aba ativa usando `ImageView.ScaleType.FIT_CENTER` (`icon_cup.png` em Desafios, `icon_shop.png` na Loja), commit `f5c4322`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 16 arquivos em `assets/ui/`, certificado conferido.

- APK `build/kinja-run-offline-v2.3.0.apk`, SHA-256 `4769F427CB71A3BC438C046E10F33509CD6A4396C382ACE4540E3652D4DD9215`.
- `libkinjaoffline.so` SHA-256 `E34430B59B49063B8E6A988F21A5AA66FCA0421854E0A284E31D9B93AA4AF65A`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.342 asserções); 9 testes C++ (incluindo `challenges_test`) só COMPILADOS. Sem instalação nem jogo.

## Build normal v2.2.6 — instalada pelo usuário (relato/captura); substituída por v2.3.0

`v2.2.6`: oculta o ícone ativo duplicado da Unity (`Enable/imgIcon (4)` via `SetActive(false)`) e centraliza o `X` da `ImageView` flutuante de `icon_cup.png` diretamente sobre o centro da placa ativa direita (`screenW - barW/2`), deixando um único troféu centralizado em cima de "Desafios" sobressaindo por cima da página HTML, commit `2a1dbf0`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 9 arquivos em `assets/ui/`, certificado conferido.

- APK `build/kinja-run-offline-v2.2.6.apk`, SHA-256 `9581881F0756364067BF50A9CC35471D379FAE3F0EF250F342F4350AE8DAABD9`.
- `libkinjaoffline.so` SHA-256 `5E46EEDCF2B53982698F89AE8B814E427BE9D7484750F819FE2B68934F7F4F80`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.342 asserções); 9 testes C++ (incluindo `challenges_test`) só COMPILADOS. Sem instalação nem jogo.

## Build normal v2.2.5 — instalada pelo usuário (relato/captura); substituída por v2.2.6

`v2.2.5`: corrige a resolução de `get_worldCorners` de `UIRect` (método abstrato que falhava no `il2cpp_runtime_invoke`) para `UIWidget.get_worldCorners` (override concreto) e adiciona `setElevation(100f)` na `ImageView` flutuante de `icon_cup.png`, fazendo a medição real da barra e do ícone ativo funcionar para o troféu sobressair por cima da página HTML de Desafios, commit `05f0e8a`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 9 arquivos em `assets/ui/`, certificado conferido.

- APK `build/kinja-run-offline-v2.2.5.apk`, SHA-256 `D4EE8DF7BAF059A01519D392E643A0ECE0A7AF4F4B3EE3A7C6703F0F93FDDF2A`.
- `libkinjaoffline.so` SHA-256 `FE1A90CC2B4D59CF6B6D562846ADFCF41A7B3C2113558D2D844D173A9CFDB6A5`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.342 asserções); 9 testes C++ (incluindo `challenges_test`) só COMPILADOS. Sem instalação nem jogo.

## Build normal v2.2.4 — instalada pelo usuário (relato/captura); substituída por v2.2.5

`v2.2.4`: troca o ícone da 5ª aba (**Desafios e Conquistas**) para `cup` (`60×67` escalado para `124×138`, rótulo traduzido nos 16 idiomas), adiciona `ImageView` flutuante não-clicável (`assets/ui/icon_cup.png`) projetada pelos `worldCorners` de `Enable/imgIcon (4)` para o troféu sobressair por cima da página HTML igual às abas nativas, e adiciona `onPause()`/`onResume()` no `WebView` para zero custo em segundo plano, commit `3c7374e`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 9 arquivos em `assets/ui/`, certificado conferido.

- APK `build/kinja-run-offline-v2.2.4.apk`, SHA-256 `98A49A8A3E9D4D18514915FB47239ECCFF043F2B7726520C189FBEF535B1E5CF`.
- `libkinjaoffline.so` SHA-256 `F0DCBA01078F4FEF68557ED4A79E666F2E364207BC8B29DC3EEF1A2E8FB1798F`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.342 asserções); 9 testes C++ (incluindo `challenges_test`) só COMPILADOS. Sem instalação nem jogo.

## Build normal v2.2.3 — instalada e validada pelo usuário (relato/captura); substituída por v2.2.4

`v2.2.3`: medição universal e exata da altura da barra inferior para o overlay `WebView` de **Desafios e Conquistas** (projeta `tabActivity/Enable.worldCorners[1]` pela câmera NGUI via `Camera.WorldToScreenPoint` e converte para a altura real de `android.R.id.content` em `OfflineActivity`, eliminando a fresta em qualquer resolução/proporção de aparelho) e ajuste final do ícone `jiangbei` para `154×120` com `localPosition.y = 56.0` na aba inativa para alinhar à linha de base dos outros 4 ícones, commit `ea21462`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 8 arquivos em `assets/ui/`, certificado conferido.

- APK `build/kinja-run-offline-v2.2.3.apk`, SHA-256 `ACC9128644DB992268629CF36D5CC7C92FE73BE867D5B5C3F14DEF0873AB2260`.
- `libkinjaoffline.so` SHA-256 `D1C7251285DBB76E96C81D48245C8D3888745CC9520AA09629325176A28F66E3`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.342 asserções); 9 testes C++ (incluindo `challenges_test`) só COMPILADOS. Sem instalação nem jogo.

## Build normal v2.2.2 — instalada pelo usuário (relato/capturas); substituída por v2.2.3

`v2.2.2`: remove a animação `ViewPropertyAnimator` do `WebView` Android (que congelava sobre o `SurfaceView` da Unity até minimizar/reabrir) e move o slide lateral (`translate3d(100% → 0%)`, `220ms`) para dentro do CSS do Chromium com `WebView` fixo em `translationX = 0` e fundo transparente; reduz a margem inferior para `145` unidades NGUI (~`7,8%`, fechando a última fresta sobre a barra escura) e ajusta `jiangbei` para `136×106`, commit `d944943`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 8 arquivos em `assets/ui/`, certificado conferido.

- APK `build/kinja-run-offline-v2.2.2.apk`, SHA-256 `2DEFD67B25B9BC7C8EF745608DC0D3C3843CF6C787824FF2E1349BC16B90A87B`.
- `libkinjaoffline.so` SHA-256 `7C255CDED4CF2521B2B0F8276BD598A815ED735C95377A1AB81F3E9B1C192CFD`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.342 asserções); 9 testes C++ (incluindo `challenges_test`) só COMPILADOS. Sem instalação nem jogo.

## Build normal v2.2.1 — instalada pelo usuário (relato/capturas); substituída por v2.2.2

`v2.2.1`: corrige o layout e a animação da 5ª aba (**Desafios e Conquistas**) observados na `v2.2.0` — dispara o slide lateral (`widthPixels → 0`, `240ms`) após o layout (`wv.post`) garantindo `translationX = 0` sem travar no meio, reduz a margem inferior para `160` unidades NGUI (~`8,4%` da altura, rente à barra escura de abas sem fresta) e redimensiona `jiangbei` para `118×92` nos dois estados para alinhar aos outros 4 ícones da barra, commit `29de53d`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 8 arquivos em `assets/ui/`, certificado conferido.

- APK `build/kinja-run-offline-v2.2.1.apk`, SHA-256 `3AF0F1FDB25A59D10D20D7957FFDDFF286C16EAD4DFBB9D27DB03AD535BF6D39`.
- `libkinjaoffline.so` SHA-256 `1655A556E593DC5708515B9B278043546D1BF9326BD1C0F6540F1C5CF2F6AC33`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.342 asserções); 9 testes C++ (incluindo `challenges_test`) só COMPILADOS. Sem instalação nem jogo.

## Build normal v2.2.0 — instalada pelo usuário (relato/capturas); substituída por v2.2.1

`v2.2.0`: polimento nativo da aba **Desafios e Conquistas** — troca o ícone da 5ª aba para `jiangbei` (`togActivity/imgIcon` e `Enable/imgIcon (4)`) com rótulo `"Desafios"` / `"Challenges"`, substitui os SVGs de recursos/recompensas no `challenges.html` pelos PNGs originais recortados dos atlases do jogo (`coin`, `diamond`, `endless_stone`, `jiangbei`, `1002`, `book_4`, `hero_exp`), remove o botão `✕`, mantém a barra inferior do jogo sempre visível/clicável (`bottomMargin` calculado dinamicamente por `UIRoot.activeHeight` × `Screen.height`) com transição deslizante (`220ms`) e fecha automaticamente ao trocar de aba via trampoline em `UIMainPanel.ResetTab` (`0xFDAA2C`), commit `1f72201`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 8 arquivos em `assets/ui/`, certificado conferido.

- APK `build/kinja-run-offline-v2.2.0.apk`, SHA-256 `8CEA7B300E8594B50D29FEB8E9F41EEC86C47B6A7385253C82DD65EDD4F0C2FD`.
- `libkinjaoffline.so` SHA-256 `5FBECB7909ED72E5FF999553D1B76496642CC4E82F22117398E4222FF12005F8`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.342 asserções); 9 testes C++ (incluindo `challenges_test`) só COMPILADOS. Sem instalação nem jogo.

## Build normal v2.1.2 — instalada e validada pelo usuário (relato); substituída por v2.2.0

`v2.1.2`: corrige o resgate de itens em **Desafios e Conquistas** (`challenges_runtime.h` agora soma e persiste os itens em `seed_items.json` via `json_add_item` antes de chamar `apply_local_reward_items`, com rollback completo se falhar — desbloqueando conquistas com Chave Divina `1002` e creditando de fato Cristais/Livros/Manuais no inventário) e ajusta o espaçamento entre os filtros roláveis e o selo `X / 220` em `challenges.html`, commit `f7bcc7e`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, `assets/ui/challenges.html` empacotado, certificado conferido.

- APK `build/kinja-run-offline-v2.1.2.apk`, SHA-256 `4B31F8B38578A777275B3022B337DD3F6D16D66D9AC5237EEF1E4B9D00DE1BF8`.
- `libkinjaoffline.so` SHA-256 `D5A6DDB9D11EBDB95C6E273E250247A7C0E4DAB851935031E4F64081492D1444`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.342 asserções); 9 testes C++ (incluindo `challenges_test`) só COMPILADOS. Sem instalação nem jogo.

## Build normal v2.1.1 — instalada pelo usuário (relato/captura); substituída por v2.1.2

`v2.1.1`: corrige o gatilho da aba mais à direita da barra inferior para **Desafios e Conquistas** (remove menu `104` que expunha Eventos Diários/Sushi de Baiacu; libera menu `125` e faz hook em `UIMainPanel.OnClickPet` `0xFD3B8C`, método real da 5ª aba comprovado por disassembly do `libil2cpp.stripes.so`), commit `b85931e`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, `assets/ui/challenges.html` empacotado, certificado conferido.

- APK `build/kinja-run-offline-v2.1.1.apk`, SHA-256 `97D0E985A5495640728ED35C9F4C40BAEFE5C8EE84A8CF00D4F15693EE0D4044`.
- `libkinjaoffline.so` SHA-256 `70F6F66A11D738B265FDE7E895E6C8ECADC7AFD17C52FC7A5CCFB0A1CE84F970`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.342 asserções); 9 testes C++ (incluindo `challenges_test`) só COMPILADOS. Sem instalação nem jogo.

## Build normal v2.1.0 — instalada pelo usuário (relato); substituída por v2.1.1

`v2.1.0`: v2.0.5 mais sistema offline completo de **Desafios e Conquistas** na aba direita (`UIMainPanel.OnClickToActivity` `0xFCC5AC` e `UIMainPanel.OnClickUnion` `0xFC9EF4`, menu `104` liberado) abrindo overlay `WebView` 100% offline (`assets/ui/challenges.html`, Design System oficial em [DESIGN_SYSTEM.md](../development/DESIGN_SYSTEM.md)): **39 desafios diários** (3/dia + bônus 3/3) e **220 conquistas permanentes** (50 famílias em 6 categorias), persistência idempotente em `challenges_state.json` (opcional no Backup), rastreamento em combate/loja/forja/talentos/HangUp e resgate transacional na thread Unity, commits `0b86849` / `4f6d66a`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, `assets/ui/challenges.html` empacotado, certificado conferido.

- APK `build/kinja-run-offline-v2.1.0.apk`, SHA-256 `C5E2A4F3B5134EDA9A59A8E70A25AAF9BEEA3C46D6EF533B8CDD7FF63100A6C7`.
- `libkinjaoffline.so` SHA-256 `467F843D0C2C8E2346468465A7D083228EFB5C67055EBFB1B0A6E7108361CCEF`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.342 asserções); 9 testes C++ (incluindo `challenges_test`) só COMPILADOS. Sem instalação nem jogo.

## Build normal v2.0.5 — instalada e validada pelo usuário (relato); `build/` limpo

`v2.0.5`: v2.0.4 mais ajuste de espaçamento vertical na Loja (`kShopTenDrawTopGap = 33.0f` acima de `TenDiamondBox`, posicionando-o em `y = -727.0f` e deslocando igualmente os cartões de armas, `BuyCoin` e `imgDownFill` sem alterar o vão de 33 unidades entre os cartões largos; [QOL_VERSION_REVIVE_BOSS_V164](../testing/QOL_VERSION_REVIVE_BOSS_V164.md)), commit `f077a20`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado conferido.

- APK `build/kinja-run-offline-v2.0.5.apk`, SHA-256 `6DCA60BF5F25D1D384946B7DDD2AB42629CF0501FD9668423FB18178F2CCC528`.
- `libkinjaoffline.so` SHA-256 `3463D695881C587BDD38EEABCE7AA06B2D4745E0ECD6CDC5B13495973B836E9D`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.238 asserções); 8 testes C++ só COMPILADOS. O usuário validou em jogo o aviso de nova versão (v2.0.4 detectando o release `v2.0.5` no GitHub) e o espaçamento da Loja na v2.0.5. `clean-builds.ps1 -KeepBuildId v2.0.5` executado.

## Build normal v2.0.4 — instalada e validada pelo usuário (relato); `build/` limpo

`v2.0.4`: v2.0.3 mais correção definitiva do botão **Confirmar** na tela de resultado dos baús x10 (`open_chest_show_anim_hook` passa a checar eixo X `|x| > 500`, eixo Y e `localScale == 0`, e `open_chest_mask_click_hook` em `UIOpenChest.OnClickChestReusltMask` `0x10C7A80` restaura `btnCenterClose` ou fecha via `OnClickClose` ao tocar na tela quando `_complete == true`; [QOL_VERSION_REVIVE_BOSS_V164](../testing/QOL_VERSION_REVIVE_BOSS_V164.md)), commit `d947f1f`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado conferido.

- APK `build/kinja-run-offline-v2.0.4.apk`, SHA-256 `61B7405DA86541E8B53DBA11E848A26E1085FC8B1029DA04F64745AA9D95D392`.
- `libkinjaoffline.so` SHA-256 `F7192ABD0C9FC3EE174F96978E9446F71A6EE631FB2366E88DF97010A6CB2C52`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.238 asserções); 8 testes C++ só COMPILADOS. O usuário instalou e validou as correções e melhorias em jogo (único item ainda não observado em tela: o pop-up do verificador de atualização do GitHub, que aguarda um release futuro `> v2.0.4`). `clean-builds.ps1 -KeepBuildId v2.0.4` executado.

## Build normal v2.0.3 — compilada e assinada; instalada pelo usuário (relato)

`v2.0.3`: v2.0.2 mais correção de `BackupStore.java` para aceitar `Amount = 60000` em `shop_daily_claim.json` (desbloqueando boot/restauração após resgate diário de 60.000), hook pós-`UIOpenChest.ShowOpenChestAnim` (`0x10C2FE8`) garantindo botão de fechar visível ao concluir (`_complete == true`), e ajuste do espaçamento vertical da janela de Backup (`Frame` 890 / `Body` 744; [QOL_VERSION_REVIVE_BOSS_V164](../testing/QOL_VERSION_REVIVE_BOSS_V164.md)), commit `49fdc22`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado conferido.

- APK `build/kinja-run-offline-v2.0.3.apk`, SHA-256 `DB9D3516A926C78705BC73CE8061E72C8A12D4C4D4F14AA4B91995FDEE719BBD`.
- `libkinjaoffline.so` SHA-256 `114CC1D155211C6C5B7A11702C1186EA31303621EE58E9EFFA34D3CDFAD93292`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.238 asserções); simulação de `BackupStore.boot()` com `60.000` + backup real do usuário passou; 8 testes C++ só COMPILADOS. Sem instalação nem jogo.

## Build normal v2.0.2 — compilada e assinada, não instalada

`v2.0.2`: v2.0.1 mais nome do app instalado alterado para `Kinja Run Offline` (sem `Lab`) e `android:versionName` no manifest sincronizado com o `BuildId` (`2.0.2`), igualando *Informações do app* no Android ao painel de Backup e ao verificador GitHub ([QOL_VERSION_REVIVE_BOSS_V164](../testing/QOL_VERSION_REVIVE_BOSS_V164.md)), commit `0b182df`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado conferido.

- APK `build/kinja-run-offline-v2.0.2.apk`, SHA-256 `98D58442733DF5D3BE5F980F6F5C48D29945FC3D9F22111BC477EC535EA9FDAC`.
- `libkinjaoffline.so` SHA-256 `72446719D58E4760AA4057AECFC6C52C5C50FE06D9588746DB9AF7F996C800F5`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.238 asserções); 8 testes C++ (incluindo `combat_exp_test`) só COMPILADOS. Sem instalação nem jogo.

## Build normal v2.0.1 — compilada e assinada, não instalada

`v2.0.1`: v2.0 mais correção do layout do botão único de Renascimento (oculta `50% HP`, amplia botão verde para `460×108` e centraliza **"Reviver"** nos 16 idiomas com `SetAnchor` + `Pivot.Center` + `Alignment.Center`, fonte 44) e versão `2.0.1` no Backup e no verificador GitHub ([QOL_VERSION_REVIVE_BOSS_V164](../testing/QOL_VERSION_REVIVE_BOSS_V164.md)), commit `59de89e`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado conferido.

- APK `build/kinja-run-offline-v2.0.1.apk`, SHA-256 `E3F75049F9298D6876F76EAC02A8F17CC3E496C84303683D14B1AA7A6934593F`.
- `libkinjaoffline.so` SHA-256 `368EBA29C189BB42D1F6BBDD6CF3630C48C41174F61A2EAB0F1FFD2A3BACC409`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.238 asserções); 8 testes C++ (incluindo `combat_exp_test`) só COMPILADOS. Sem instalação nem jogo.

## Build normal v2.0 — compilada e assinada, não instalada

`v2.0`: mesma base funcional da `v1.64` adotando o versionamento público `2.0` (`Offline versão 2.0` no painel Backup, verificador GitHub Releases em `parrelladev/kinja-run-local` com semver `v2.x`/`v2.x.y`, 100% de ouro/gemas/EXP coletados ao chegar no boss sem derrotá-lo e botão único centralizado "Reviver"; [QOL_VERSION_REVIVE_BOSS_V164](../testing/QOL_VERSION_REVIVE_BOSS_V164.md)), commit `fa0db10`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado conferido.

- APK `build/kinja-run-offline-v2.0.apk`, SHA-256 `24475060DE687B0DF605F57894845A98C00C75F42EEC4E463EF22BC2D7BBC3AD`.
- `libkinjaoffline.so` SHA-256 `602AB3A104727ED253DA30FA03DE5C733A133E7929373E43D38B65B111E4E3BF`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.238 asserções); 8 testes C++ (incluindo `combat_exp_test`) só COMPILADOS. Sem instalação nem jogo.

## Build normal v1.64 — compilada e assinada, não instalada

`v1.64`: v163 mais versão exibida no painel de Backup (`Offline versão 1.64`), verificador silencioso de GitHub Releases (`parrelladev/kinja-run-local/releases/latest`), 100% de ouro/gemas/EXP coletados ao chegar no boss sem derrotá-lo (sem liberar próximo capítulo), botão único centralizado "Reviver" em `UIResurgenceTips.DoOpen` e nomenclatura simplificada do APK (`kinja-run-offline-<versao>.apk`; [QOL_VERSION_REVIVE_BOSS_V164](../testing/QOL_VERSION_REVIVE_BOSS_V164.md)), commit `2c84c0d`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado conferido.

- APK `build/kinja-run-offline-v1.64.apk`, SHA-256 `9D91C35C000192ECA21E0FD4205759C984B38E9431D970743BDC95755EE8226C`.
- `libkinjaoffline.so` SHA-256 `49D256ED4324D7E8C6093CEB92D71ECB2B68E4DAE0F3A91D29B30C970EB69D72`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.238 asserções); 8 testes C++ (incluindo `combat_exp_test`) só COMPILADOS. Sem instalação nem jogo.

## Build normal v163 — compilada e assinada, não instalada

`v163-bugfix-ouro`: v162 mais correção do desbloqueio de capítulo em derrota (`fight_won` exige `GetCurPlayerHp() > 0` e `!DropDie`), rota automática de chave no "Abrir de novo" (`UIOpenChest.OnClickAgain`), guardas contra travamento de `UIOpenChest` após `_complete == true`, ouro 3× em combate (gemas = ouro/2 mantidas) e inatividade, e resgate diário da Loja em 60.000 ([BUGFIX_GOLD_V163](../testing/BUGFIX_GOLD_V163.md)), commit `a519064`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado conferido.

- APK `build/kinja-run-offline-lab-v163-bugfix-ouro.apk`, SHA-256 `7E2B8ED564B212295B5AF138CE24B8D75C1FEB8EEA166483B4B506F9F59E9ABF`.
- `libkinjaoffline.so` SHA-256 `7C56241101904FE120F90A328C288DB97BA768C9505AAF3E4653BED428F2EEC1`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.238 asserções); 8 testes C++ (incluindo `combat_exp_test`) só COMPILADOS. Sem instalação nem jogo.

## Build normal v162 — compilada e assinada, não instalada

`v162-regras-baus`: v156 mais o painel de regras dos baús (taxas reais do diamante e do baú de armas, textos locais de Divino e garantia, botão de regras nos cartões de armas; [CHEST_RULES_V162](../testing/CHEST_RULES_V162.md)), commit `3b00001`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado conferido.

- APK `build/kinja-run-offline-lab-v162-regras-baus.apk`, SHA-256 `C32A747E27749182CF2D00FF75D39B02CFDAF638F5DA8CB60F70109B75D86ACC`.
- `libkinjaoffline.so` SHA-256 `63817AB1A667E83A581CDD4990D5AF0EA885B5C90017D6A76BD796DE51D82B76`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou; testes C++ (incluindo `chest_rules_test`) só COMPILADOS. Sem instalação nem jogo.

## Build normal v156 — compilada e assinada, não instalada

`v156-progressao-baus`: o mesmo código da QA v161 (`73c9cc9`). Inclui telemetria somente leitura, Builds 1 a 5 da progressão, backup no idioma do jogo, gemas por abate = ouro/2, arma 1008 e Sanguis nos baús e 14 itens nos baús de diamante ([PROGRESSION_V159](../testing/PROGRESSION_V159.md)). O usuário relatou que a QA v161 (`qa.progression`) está "totalmente funcional"; não houve roteiro por sistema registrado nem logs. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado conferido.

- APK `build/kinja-run-offline-lab-v156-progressao-baus.apk`, SHA-256 `DE3E514FDDFF08A17BA1662550153F42E0B271AC5A9927E2886E90A235B59AB9`.
- `libkinjaoffline.so` SHA-256 `635999176EDE6BB4E83354CFAB48873EBB6B98A146A4B8681833586ACD3DFFC6`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou; testes C++ só COMPILADOS.

## Build normal v155 — compilada e assinada, não instalada nem testada

`v155-chest-pictures`: imagem dourada (`Ui_BOX_5`) nos cartões do baú de armas e imagem fixa `box2` no diamante x1 ([WEAPON_CHEST_V153](../testing/WEAPON_CHEST_V153.md)). `new-normal-build.ps1`: `audit1`, sem QA, seeds iguais, certificado conferido.

- APK `build/kinja-run-offline-lab-v155-chest-pictures.apk`, SHA-256 `134BD75BAA0DFA22D181D039091D508B55E590943938B6979C72377894091D03`.
- `libkinjaoffline.so` SHA-256 `5ECA1FF02426B4A2A7A609CCD095F2665C89723925DAA5728AA3E3D9DB753026`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou; testes C++ só COMPILADOS.

## Build normal v154 — compilada e assinada, não instalada nem testada

`v154-weapon-chest-wide-layout`: corrige o layout do baú de armas visto na v153 (cartões largos, Ouro desce por linha mostrada; [WEAPON_CHEST_V153](../testing/WEAPON_CHEST_V153.md)). Gerada por `new-normal-build.ps1`: `audit1`, sem QA, seeds iguais, certificado conferido.

- APK `build/kinja-run-offline-lab-v154-weapon-chest-wide-layout.apk`, SHA-256 `460CAF2DAE1A9855323F5AE6D593F0D1EE5587BB5CAA8BD9430835B980486169`.
- `libkinjaoffline.so` SHA-256 `FC96E83C286F5DA28D1180926ABAD8F412BE96051FD3BFEC38F64EBE36D5A5A4`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou; testes C++ só COMPILADOS.

## Build normal v153 — compilada e assinada, não instalada nem testada

`v153-weapon-chest-cards`: baú de armas na Loja (unitário e x10, [WEAPON_CHEST_V153](../testing/WEAPON_CHEST_V153.md)), sobre tudo da v152. Gerada por `new-normal-build.ps1`: package `audit1`, sem QA, 13 seeds iguais a `offline/assets`, certificado de laboratório conferido.

- APK `build/kinja-run-offline-lab-v153-weapon-chest-cards.apk`, SHA-256 `5D3F4F841AC9F895293F6D64F6067115303D2433F141FB709F3511C412C1C564`.
- `libkinjaoffline.so` SHA-256 `9FC9E864C16B60D152C7201971804838FB8E7D7AA99D997B37A34FBB2F20F7F0`, igual à do APK.
- Avisos: os habituais (`equipment_rewards` e 69 `META-INF`).
- Testes: `BackupStoreTest` passou; os 5 testes C++ (incluindo `weapon_chest_test`) só COMPILADOS.
- O usuário optou por instalar direto no celular, sem QA no BlueStacks. Cartões, layout e compra nunca foram vistos rodando. `clean-builds` ainda não rodou.

## Build normal v152 — compilada e assinada, não instalada nem testada

`v152-shop-daily-display-bronze-1000`: cartão do ouro diário com 30.000 e bronze a 1.000 ([SHOP_PRICES_V152](../testing/SHOP_PRICES_V152.md)), sobre tudo da v151. Gerada por `new-normal-build.ps1`, na primeira execução completa do script. Package `audit1`, sem QA, 13 seeds iguais a `offline/assets`, certificado de laboratório conferido.

- APK `build/kinja-run-offline-lab-v152-shop-daily-display-bronze-1000.apk`, SHA-256 `B027287A8CAB6AC70CDA57209EF129D86D92F9C20E79FF55D5B9E45C304AFAFD`.
- `libkinjaoffline.so` SHA-256 `184393B0F86B30ED1A200856AFCBDDA34E0BFF569075DE4FC4CF7848ED09A895`, igual à do APK.
- Avisos: os habituais (`equipment_rewards` e 69 `META-INF`).
- Testes: `BackupStoreTest` passou (2136/82/41); os 4 testes C++ só COMPILADOS.
- Sem instalação nem jogo. `clean-builds` ainda não rodou.

## Build normal v151 — compilada e assinada; instalada pelo usuário (relato), sem QA por sistema

`v151-chapter-rewards-fragments-coins` reúne recompensas de capítulo, moedas do chão, fragmentos de herói e resgate diário de 30.000 ouro. Package `audit1`, sem defines QA, seeds idênticos a `offline/assets`, sem fixtures; certificado igual ao da v150.

- APK `build/kinja-run-offline-lab-v151-chapter-rewards-fragments-coins.apk`, SHA-256 `944BB5644FEE1D797E8327E60802214C6F1DD7668E694DF9DE13408B022F7958`.
- `libkinjaoffline.so` SHA-256 `815D2268E9BD85F9029870BC4CCA4BB5CF763E5FE04BC29D4844F0190C89461C`, igual ao que está no APK.
- Avisos: parâmetro não usado `equipment_rewards` (`offline_bridge.cpp:1360`) e os 69 avisos `META-INF` habituais do apksigner.
- Testes: `BackupStoreTest` passou (2136 verificações, 82 cenários, 41 pontos). `chapter_rewards_test` e `hero_fragments_test` só compilaram com o NDK.
- O agente não instalou a build e não houve QA. O usuário a instalou depois e relatou que funcionou, sem detalhes por sistema; os itens "sem jogo" da tabela acima continuam pendentes até confirmação específica. `clean-builds` ainda não rodou.
