# Guia de manutenção do Kinja Run offline

Este guia descreve o **estado atual**: arquitetura, regras, hooks, saves, sistemas, build e testes. Ele substitui o antigo diário de builds. Quando uma informação mudar, **edite a seção correspondente**; não acrescente uma nova seção datada no topo. O detalhe de cada mudança vai para um relatório em `docs/testing/` e para a mensagem de commit.

Histórico, consultado só quando necessário:

- [docs/history/MAINTENANCE_LOG.md](docs/history/MAINTENANCE_LOG.md): o guia anterior, um diário de v31 a v151 com causas, RVAs, retificações e evidências por build.
- [docs/history/FUNCTIONAL_AUDIT.md](docs/history/FUNCTIONAL_AUDIT.md): auditoria funcional no aparelho, por build, com logs, capturas e saldos.
- [docs/history/NATIVE_BRIDGE_LOG.md](docs/history/NATIVE_BRIDGE_LOG.md): o antigo README do bridge, em inglês, até v109.
- [docs/history/REVERSE_ENGINEERING.md](docs/history/REVERSE_ENGINEERING.md) e [docs/history/migration/](docs/history/migration/): a investigação estática inicial e a migração para este checkout.
- `docs/testing/*.md`: um relatório por sistema/build, com contrato, testes e limites. É a fonte primária de cada linha da tabela de sistemas abaixo.

Muitos relatórios antigos citam arquivos em `build/` (logs, capturas) que já foram apagados pelas limpezas autorizadas. As sínteses continuam válidas; os arquivos brutos não existem mais.

## Objetivo e arquitetura

- `offline/` empacota uma Activity JNI e uma biblioteca nativa sobre o APK Unity original. Combate, telas e assets são os do jogo; o bridge substitui as respostas que vinham do servidor por respostas e saves locais.
- APK-alvo: `kinja-run-1-9-1.apk`, SHA-256 `7953eb369ba9b8c814c4736dac4a7e3aa116a5583837f6f12d795ea70c20595e`, cliente IL2CPP ARM64. RVAs, prólogos e conclusões valem **só para essa versão**.
- O código IL2CPP não é reescrito em disco. `offline_bridge.cpp` redireciona entradas de métodos em memória, depois de conferir os 16 bytes do prólogo. `offline/build.ps1` troca manifest/`level0` e adiciona DEX, biblioteca e seeds.

## Regras invariáveis

- Preservar a conferência de hash do APK e de prólogo (`patch_entry`). Nunca atualizar um RVA por tentativa: usar `analysis/il2cpp/dump.cs` e o disassembly do binário correto (`libil2cpp.stripes.so` com XOR **e** permutação, não a antiga `code-analysis.so`).
- Toda chamada a singleton, `runtime_invoke`, callback de manager ou mudança de estado IL2CPP roda na thread Unity. O worker só espera o runtime e instala hooks.
- Não escrever offsets de objetos gerenciados. Usar setters, factories e callbacks originais (por exemplo `ObscuredInt.op_Implicit` + `PlayerDataManager.set_*` + `SyncValueToShow`).
- Transações que gastam ou concedem recursos: validar live × save antes, preparar modelos/JSON antes do gasto, journal + fsync + temp/rename, readback e rollback.
- Saves existentes nunca são substituídos pelos seeds. Reparos são migrações idempotentes no bootstrap. Não pedir para limpar dados.
- Não tratar online, anúncios, compras, correio ou guilda como disponíveis sem uma substituição local documentada.
- Trampolines copiam 16 bytes e retomam em `entry + 16`. Antes de reutilizar, confirmar que as instruções copiadas não usam endereçamento relativo ao PC.

## Armadilhas conhecidas

Erros que já custaram crash ou conclusão errada. Detalhes em [MAINTENANCE_LOG.md](docs/history/MAINTENANCE_LOG.md), na build indicada.

- Não chamar `OpenBoxResp` na compra local de baú: os caches de pool são nulos offline (crashes v58–v62).
- Não fazer hook em `TreasureBoxItem.UpdateItem` para trocar a configuração do cartão (SIGBUS na v86). Para cartões novos, clonar o cartão e **chamar** `UpdateItem` com outro cfg (v153).
- Todo ID de baú mostrado na Loja precisa de registro em `G2C_ShopChestState`; sem ele, `GetShopChestState` devolve nulo e a Loja quebra (v31–v34).
- Ouro 101, gemas 102 e EXP 104 são campos de `PlayerDataManager`, não `PlayerItem`. `AddCoin`/`AddLocalItem` não mudam `GetOwnItemNum`; usar os setters e `SyncValueToShow` (v50/v51).
- `KillEnemy` pode chegar depois de `EndGame`. Creditar só a diferença e manter o `G2C_EndGame` por GC handle para atualizar o resultado (v53/v54).
- O seletor de fusão não desempata por UID: nunca identificar peça pela posição na tela. O `ProtocolManager.HandleEquipOneKeyCompound` legado não é o contrato ET (v102).
- `TalentCostCfg.exp` não é requisito comprovado; não usá-lo para barrar compras (v56).
- HangUp: `OnClickReceive` retorna cedo com `_items` vazia. Não culpar o toque (v41/v42).
- Não varrer a UI recursivamente: crash na v70. Usar caminho exato com `Transform.Find`.
- Os hooks `UISetting.DoOpen`/`DoClose` causaram crash UnityMain/Houdini e foram removidos na v141. Não reintroduzir.
- Revive: não fechar só a UI com um `CloseTween` isolado; o herói pode ficar morto ou sem input.
- Prólogos são comparados como bytes little-endian: a v93 foi recusada por ordem de bytes errada.
- Toques ADB por coordenada já acionaram compras e melhorias sem querer (v72, v75). Conferir a tela antes de tocar.
- Scripts rodam no **Windows PowerShell 5.1** (não há PowerShell 7 aqui). Nele, `Get-Content … | ConvertFrom-Json | Sort-Object` passa o array inteiro como um objeto só: envolver em parênteses (`(… | ConvertFrom-Json) | …`). `-Encoding utf8NoBOM` não existe. `Tee-Object -FilePath` grava UTF-16. `.ps1` com acentos precisa de UTF-8 com BOM. `2>&1` em programa nativo transforma avisos em erro.
- O `WebView` único guarda o último quadro desenhado. Toda abertura passa pela cortina (`raiseCurtain`/`liftCurtainWhenDrawn` em `OfflineActivity`); não torná-lo visível nem mudar o alpha fora dela, senão a tela anterior volta a piscar. Ver [OVERLAY_CURTAIN_V2_6](docs/testing/OVERLAY_CURTAIN_V2_6.md).

## Mapa do repositório

| Caminho | Conteúdo |
|---|---|
| `AGENTS.md` | Regras de trabalho para agentes. |
| `MAINTENANCE_GUIDE.md` | Este guia: estado atual. |
| `offline/native/offline_bridge.cpp` | Bridge principal (~6.200 linhas): API IL2CPP, JSON dos saves, todos os sistemas e `install_hook`. |
| `offline/native/*.h` | Lógica separada. Puros e testáveis no host: `ui_payloads.h` (JSON da revelação de baús, pausa e morte HTML), `chapter_rewards.h`, `hero_fragments.h`, `weapon_chest.h`, `chest_rules.h`, `combat_exp.h`, `combat_scrolls.h`, `combat_telemetry.h`, `reward_ledger.h`, `challenges.h`, `backup_text.h`, `account_progression.h`, `fusion_batch_plan.h`, `pacts.h`, `primordial.h`, `activity_modes.h`, `secret_modes.h`. Ligados ao runtime: `hero_offline.h` (heróis), `challenges_runtime.h` (desafios/WebView), `backup_ui.h`, `backup_items.h`, `backup_regions.h`, `backup_preferences_v2.h`, `pacts_runtime.h` (save e combate dos Pactos), `pacts_home.h` (botão da Home, bloqueio do Jogar e modal), `pause_runtime.h` (pausa da partida em HTML), `death_runtime.h` (tela de morte/ressurreição em HTML), `activity_runtime.h` (Eventos Diários offline), `secret_runtime.h` (Reino Secreto, Grande Reino Secreto e hub HTML `activities.html`), `extra_heroes_runtime.h` (herói 4004; dados gerados em `robin_data.h` e `robin_icons.h`). |
| `offline/java/local/kinja/` | `OfflineActivity` (configura o bridge antes da Unity, cuida do backup/SAF e hospeda o overlay `WebView` local de UI), `BackupStore`, `BackupCatalog` e `BackupText` (textos dos diálogos de backup em 16 idiomas). |
| `offline/assets/seed_*.json` e `offline/assets/ui/` | Estado inicial de um perfil novo, modelos de resposta ET e páginas HTML/CSS/JS offline (empacotadas em `assets/ui/`, incluindo `activities.html` e os 39 mapas `sec_Land_101.webp`–`139.webp`); os modais usam `icon_close.png` (sprite `new_guanbi` do jogo) como botão de fechar. |
| `offline/build.ps1`, `offline/native/build-native.ps1` | Empacotamento/assinatura e compilação ARM64. Ver [offline/BUILDING.md](offline/BUILDING.md) para o contrato do wrapper. |
| `tests/` | Testes de host e o runner único `run-host-tests.ps1` ([tests/README.md](tests/README.md)). |
| `tools/workspace/` | `new-normal-build.ps1` (build normal com conferências), `clean-builds.ps1`, `build-history.ps1`, `paths.ps1`, `check-doc-links.py` e `check-workspace.ps1` (checkout autossuficiente). Índice de todas as ferramentas: [tools/README.md](tools/README.md). |
| `tools/qa/` | `kinja_qa.py` (comandos para a cópia de teste) e `test_heroes.py` (todos os heróis de ponta a ponta) ([QA_CHANNEL](docs/development/QA_CHANNEL.md)). |
| `tools/assets/` | `make_robin_data.py`, `make_robin_model.py` e `make_robin_art.py`: dados, modelo e arte do herói 4004 ([HERO_ROBIN](docs/testing/HERO_ROBIN.md)). `make_mage_*.py`: o mesmo para o 4005 ([HERO_MAGE](docs/testing/HERO_MAGE.md)). Para criar outro: [NEW_HERO](docs/development/NEW_HERO.md). `chests3d/`: modela e renderiza os baús da Loja (WebGL2; passos em [source-art/chests](docs/development/source-art/chests/README.md)). `make_chest_key.py`: desenha a chave única dos baús de Armas e Equipamentos (item 1002; `icon_key.png` e `it_1002.webp`). Só as telas HTML usam essa arte; as telas nativas ainda leem a chave roxa do atlas `ItemIcon`. `make_primordial_text.py`: gera `offline/native/primordial_text.h` a partir de `primordial_i18n.js` (`--check` só compara). `make_pacts_hud_numbers.py`: gera `offline/assets/ui/pacts_pct_<N>.png` e `pacts_hud_bg.png` a partir dos sprites do jogo em `docs/development/source-art/`. `extract_ui_sprites.py`: extrai do APK os ícones originais `eq_*`, `it_*` e `hal_*.webp` (atlases NGUI EquipIcon/ItemIcon/Halidom) usados pela abertura de baús e pela pausa em HTML. |
| `tools/saves/`, `saves/` | Gerador e validador dos backups de teste e os `.kinjabak` versionados: **Save God Mod** e **Save Primordial** (`save-primordial.kinjabak`: seis cópias vermelhas de cada arma, os 150 capítulos abertos e o 80 selecionado, comando no topo do gerador). **Save Robin** (`save-robin.kinjabak`): herói 4004 bloqueado, com fragmentos para liberar e chegar a 8 estrelas; só para builds com ele. **Save Mago** (`save-mago.kinjabak`): o mesmo, com fragmentos do Robin e do Mago. `--awaken --weapon ID` gera um save de teste com as oito armas já Primordiais. |
| `config/` | `local.example.json` (versionado); `local.json` e `signing/` (keystore de laboratório e senha) ficam fora do Git. Conferir com `tools/workspace/check-workspace.ps1`. |
| `docs/` | Índice em [docs/README.md](docs/README.md): `development/` (setup, [RELEASE.md](docs/development/RELEASE.md), [DESIGN_SYSTEM.md](docs/development/DESIGN_SYSTEM.md), `build-history.json`), `testing/` (relatórios, [índice](docs/testing/README.md)), `decisions/`, `history/`. |
| `analysis/` | Relatórios de análise estática ([índice](analysis/README.md)). As extrações grandes (dump, tabelas, `.so` de análise) ficam em `analysis/` fora do Git (ver [SETUP](docs/development/SETUP.md)). |
| `project-atlas/` | Painel local de exploração (somente leitura). Regenerar com `python project-atlas/build_inventory.py`. |
| `build/` | Saídas geradas. Não editar; usar sempre um BuildId novo. |

## Fluxo de inicialização

1. `local.kinja.OfflineActivity` verifica uma importação de backup pendente, depois chama `configure(filesDir, AssetManager)` e só então a Activity Unity original.
2. O worker espera `libil2cpp.so` e o domínio, resolve a base ASLR por `il2cpp_init` e roda `install_hook`.
3. `account_init_hook`, na thread Unity, lê ou cria `files/offline_save/seed_*.json`, roda migrações e reparos e desserializa as respostas ET pelos tipos originais.
4. Os callbacks originais carregam itens, equipamento, talentos, heróis, regiões, tutorial, jogador e baús. Depois vêm UID/PID locais, relógio e status offline.
5. `FuncManager.SetOpeningFunc` recebe a lista de menus local. O callback de jogador conclui o login original.

## Hooks instalados (108)

Fonte: `install_hook()` em `offline_bridge.cpp`. Todos conferem o prólogo de 16 bytes. **Falha:** "aborta" significa que o bridge para (login offline não acontece); "segue" significa só `LOGE` e o jogo continua sem aquela função local. **Original** indica que o hook chama o método original por trampoline.

| Método original | RVA | Handler | Falha | Original | Comportamento offline | Fonte |
|---|---:|---|---|---|---|---|
| `AccountInit` | `0x27972e0` | `account_init_hook` | aborta | não | Login local, bootstrap dos managers, migrações. | este guia |
| `UIMainPanel.OnClickStorageBg` | `0xfca444` | `backup_ui::click` | aborta | não | Menu Backup acima de Configurações. | [MANUAL_BACKUP_V141](docs/testing/MANUAL_BACKUP_V141.md) |
| `UIMainPanel.OnClickSetting` | `0xfcaa88` | `challenges_rt::on_setting_click` | segue | não | Abre o modal HTML de Configurações (`assets/ui/settings.html`) no `WebView` compartilhado (som, música, sensibilidade, 16 idiomas e atalho para Backup), sem tocar `UISetting.DoOpen`/`DoClose`. | este guia |
| `UIMainPanel.OnClickPet` | `0xfd3b8c` | `challenges_rt::on_tab_click` | segue | não | Aba mais à direita do menu inferior (usa `Func 125`): abre o overlay `WebView` local de Desafios e Conquistas (`assets/ui/challenges.html`). | este guia |
| `UIMainPanel.OnClickShop` | `0xfd36c8` | `challenges_rt::on_shop_tab_click` | segue | não | Aba mais à esquerda do menu inferior: abre a Nova Loja em `WebView` local (`assets/ui/shop.html`) com `ImageView` flutuante de `icon_shop.png`. | este guia |
| `UIMainPanel.OnClickUnion` | `0xfc9ef4` | `challenges_rt::on_tab_click` | segue | não | Redireciona clique de Guilda para o overlay local de Desafios e Conquistas. | este guia |
| `UIMainPanel.ResetTab` | `0xfdaa2c` | `challenges_rt::on_reset_tab` | segue | sim | Fecha suavemente os overlays de Desafios ou Loja ao trocar para outra aba da barra inferior. | este guia |
| `UIOpenChest.DoClose` | `0x10c3f38` | `open_chest_do_close_hook` | segue | sim | Só no fluxo nativo da `UIOpenChest` (a Nova Loja não abre mais esse painel desde a v2.5): reabre instantaneamente a Nova Loja HTML (modo `shop_instant`, antes de fechar `UIOpenChest`, sem piscar) com saldos atualizados, exceto quando suprimido por `OnClickAgain`. | este guia |
| `UIOpenChest.OnClickAgain` | `0x10c7afc` | `open_chest_on_click_again_hook` | segue | sim | Fecha o `UIOpenChest` atual (suprimindo reabertura da Nova Loja) antes de executar `local_buy_treasure_chest_hook`, evitando que o `UIManager.Close` posterior aborte a nova abertura e devolva o jogador à Loja. | este guia |
| `UIMainPanel.DoOpen` | `0xfd1bb8` | `main_panel_do_open_hook` | segue | sim | Oculta `imgPower`, Correio e centraliza rótulo do capítulo; cria o botão dos Pactos de Punição na fileira acima do Jogar (`Bottom/mainGrid`, à direita de Ganhos Parados) e atualiza a tarja do bônus. Só se a janela de resultado do Grande Reino não tiver aberto (`UIBigSecretFightResult.DoOpen`), abre o hub de Atividades com o resumo dos ganhos. | log v44/v72/v73; [ACTIVITIES_SUMMARY_V3_0](docs/testing/ACTIVITIES_SUMMARY_V3_0.md); [PACTS_V2_4](docs/testing/PACTS_V2_4.md) |
| `UIMainPanel.DoUpdateScenePlatform` | `0xfcdeec` | `scene_platform_hook` | segue | sim, depois do nosso código | Só guarda o horário da última troca de capítulo, usado por `home_track_ready` no Jogar. | [CHAPTER_TRACK_V3_1](docs/testing/CHAPTER_TRACK_V3_1.md) |
| `UIMainPanel.OnClickFight` | `0xfda1fc` | `main_panel_on_click_fight_hook` | segue | sim | Ignora o toque enquanto a pista da Home não for a do capítulo escolhido (`home_track_ready`; pede a recarga se preciso). Bloqueia o Jogar com mensagem quando há Pactos ligados fora da janela de capítulos (não chama o original); senão loga energia antes/depois. | log v44; [PACTS_V2_4](docs/testing/PACTS_V2_4.md) |
| `UIMainPanel.OnClickFightForBoss` | `0xfda1a0` | `main_panel_on_click_fight_for_boss_hook` | segue | sim | Mesma regra de capítulo dos Pactos na entrada do chefe pela Home (v2.4.0) e a mesma conferência da pista. | [PACTS_V2_4](docs/testing/PACTS_V2_4.md) |
| `UIUnionPanel.DontHaveUnionPartAwake` | `0x186c74c` | `skip_union_online_panel_awake` | segue | não | Ignora warmup de guilda online. | log |
| `UIUnionPanel.InitDontHaveUnionPartInfo` | `0x1870870` | `skip_union_online_panel_refresh` | segue | não | Ignora carga de guilda online. | log |
| `UIUnionPanel.UpdateDontHaveUnionPage` | `0x186e9b8` | `skip_union_online_panel_refresh` | segue | não | Ignora página de guilda online. | log |
| `AdManager.ShowRewardAdWithCallback` | `0xF08120` | `complete_offline_ad_hook` | segue | não | Completa a callback de anúncio sem abrir anúncio (revive etc.). | log v51/v67 |
| `UIResurgenceTips.DoOpen` | `0x145c7d4` | `resurgence_tips_do_open_hook` | segue | sim | Oculta botão de gemas/item e ícone de anúncio, centraliza botão único "Reviver". Com o Pacto Hardcore, esconde também o Reviver, mostra o aviso `OfflinePacts.HardcoreNote` no lugar e deixa só o fechar original (Pular); numa partida normal, esconde o aviso e reativa o Reviver. Mantido como fallback caso `death_rt` não consiga congelar a cena. | [QOL_VERSION_REVIVE_BOSS_V164](docs/testing/QOL_VERSION_REVIVE_BOSS_V164.md), [PACTS_V2_4](docs/testing/PACTS_V2_4.md) |
| `GameSceneManager.OnHeroDie` | `0x26957dc` | `death_rt::on_hero_die_hook` | segue | sim (trampolim) | Único chamador de `UIManager.Open<UIResurgenceTips>()`. Delega ao original em `IsDryRun`, tutorial, `FreeResurgence`, `CanRelay` ou sem slots de revive; nos 3 slots reais (`_resurgence`, talento 109 `talent_reborn`, status `"10"` `fail_gift_reborn`), congela via `ReqPauseFight(self, true)`, aplica as mesmas mutações de estado e abre `assets/ui/death.html` (ação 601 = revive via `OnResurgenceSucceed`; 602 = `FightRecordManager.QuitMidway`). Fallback para o original se o congelamento falhar. Validado no aparelho (v2.5.0). | [HTML_DEATH_V2_5](docs/testing/HTML_DEATH_V2_5.md) |
| `UIFightPanel.OnClickPauseFight` | `0x27b0bb0` | `pause_rt::pause_click_hook` | segue | só se falhar (trampolim) | Não abre a `UIFightPause` (ela aparecia sobre a página no aparelho). Congela por `GameSceneManager.ReqPauseFight(UIFightPanel, true)` e abre `assets/ui/pause.html` com o estado real da run; Continuar = `ReqPauseFight(false)` + `OnUserUnPauseGame`; Encerrar = isso + `FightRecordManager.QuitMidway` + `PlayerCtrl.TriggerFakeDie`. Também cobre a perda de foco (`OnApplicationFocus`). Se o congelamento falhar, roda o original. Validado no aparelho (v2.5.0). | [HTML_CHESTS_PAUSE_V2_5](docs/testing/HTML_CHESTS_PAUSE_V2_5.md) |
| `UIFightPanel.DoUpdate` | `0x27b74dc` | `primordial::do_update_hook` | segue | sim, antes do nosso código | Com arma Primordial equipada: carga, botão com o ícone da arma e os oito especiais. Sem ela, só repassa. Visto no BlueStacks. | [PRIMORDIAL](docs/testing/PRIMORDIAL.md) |
| `UIBase.Update` | `0x141f3c8` | `primordial::base_update_hook` | segue | sim, **depois** do nosso código, por salto (`musttail`) | O mesmo especial em `UIActivityFightPanel` (Reino Secreto), `UIActivity1FightPanel` (Baiacu) e `UIActivityBossFightPanel` (Boss Infinito); nas outras telas, só repassa. Não pode deixar frame na pilha: telas como `UIResourceBar` lançam exceção aqui, e ela atravessando o bridge fecha o app. Visto no BlueStacks. | [PRIMORDIAL](docs/testing/PRIMORDIAL.md) |
| `EquipItem.PrepareEffect` | `0x2c309a8` | `primordial::prepare_effect_hook` | segue | sim, antes do nosso código | Peças vestidas e da fusão: fundo próprio na arma Primordial (cristal desde 26/12/2026). Arma comum Celestial ganha as asas e o brilho das divinas (`UI_special1`): `EquipCfg.special` vale 1 só durante o original e volta a 0. Visto no BlueStacks com o fundo antigo. | [PRIMORDIAL](docs/testing/PRIMORDIAL.md) |
| `EquipCollectItem.PrepareEffect` | `0x2c2b2e8` | `primordial::collect_effect_hook` | segue | sim, antes do nosso código | O mesmo na bolsa e nos detalhes. Inclui as asas e o brilho. Visto no BlueStacks. | [PRIMORDIAL](docs/testing/PRIMORDIAL.md) |
| `UICompoundEquipTips.RefreshGridData` | `0x12f6e78` | `primordial::refresh_grid_hook` | segue | sim, antes do nosso código | Traz para o topo as armas +4 com três cópias. Visto no BlueStacks. | [PRIMORDIAL](docs/testing/PRIMORDIAL.md) |
| `UICompoundEquipTips.OnUpdateItem` | `0x12f7390` | `primordial::fusion_item_hook` | segue | sim, antes do nosso código | Tira o cadeado dessas armas. Visto no BlueStacks. | [PRIMORDIAL](docs/testing/PRIMORDIAL.md) |
| `UICompoundEquipTips.OnClickCompoundEquipItem` | `0x12f9c18` | `primordial::fusion_click_hook` | segue | sim, salvo arma vermelha +4 sem nada selecionado | Abre a janela "Fusão Celestial". Visto no BlueStacks. | [PRIMORDIAL](docs/testing/PRIMORDIAL.md) |
| `UIBigSecretFightResult.DoOpen` | `0x12a1ad0` | `secret_rt::big_result_open_hook` | segue | sim, antes do nosso código | Tela final do Grande Reino, que no original não mostra ganhos: abre por cima a nossa janela com as recompensas; o botão (ação 710) chama o `OnClickClose` original. Só compilado e visto no navegador. | [ACTIVITIES_SUMMARY](docs/testing/ACTIVITIES_SUMMARY_V3_0.md) |
| `UIEquipTips.UpdateTips` | `0x15b1c34` | `primordial::update_tips_hook` | segue | sim, antes do nosso código | Nos detalhes de toda arma: a habilidade como última linha dos Atributos Mágicos, cinza com cadeado até a arma ser Primordial e acesa com check depois. Só na Primordial: nome do nível e "i" na peça. Placa com o cristal celestial (`prim_plaque.png`) no lugar da vermelha e, nas comuns, os enfeites dourados (vistos pelo usuário no jogo) e a etiqueta "Divino" (não vista). Nome da arma em lilás (não visto). | [PRIMORDIAL](docs/testing/PRIMORDIAL.md) |
| `UIEquipTips.OnClickCompound` | `0x15b0a58` | `primordial::click_compound_hook` | segue | sim, salvo arma Primordial | Destino do toque no "i" da peça: abre a explicação do especial. Visto no BlueStacks. | [PRIMORDIAL](docs/testing/PRIMORDIAL.md) |
| `UICompoundEquipResult.ShowEquip` | `0x12f5484` | `primordial::show_equip_hook` | segue | sim, antes do nosso código | Tela de resultado da fusão. Na Primordial, mostra o nível e a habilidade no lugar de Nível Máx. e ATK, que não mudam; na fusão comum seguinte, devolve as linhas (o jogo reaproveita a tela). Visto no BlueStacks. | [PRIMORDIAL](docs/testing/PRIMORDIAL.md) |
| `UICompoundEquipTips.OnClickOneKeyDetail` | `0x12f6b08` | `primordial::guide_click_hook` | substitui | não | "i" da tela Criar: abre "Níveis de fusão" no lugar de `UIOneKeyDetailPanel`. Visto no BlueStacks. | [PRIMORDIAL](docs/testing/PRIMORDIAL.md) |
| `UIManager.ClickBack` | `0x125f780` | `pause_rt::click_back_hook` | segue | sim (trampolim) | Intercepta o botão Voltar do Android durante uma partida normal (`GameSceneManager.InFight` verdadeiro, `SceneDataManager.CurRegion != 1`, `UIFightPanel` aberto e nenhum dos popups de combate `UIActivity7FightPanel`/`UIQuickBuyDiamond`/`UIFightFail`/`UIFightPause` aberto) para abrir `assets/ui/pause.html` em vez de `UIManager.Open<UIFightPause>()`. Nos demais casos (ou se o congelamento falhar), chama o original. **Compilado, sem aparelho.** | [HTML_CHESTS_PAUSE_V2_5](docs/testing/HTML_CHESTS_PAUSE_V2_5.md) |
| `GameSceneManager.OnNetworkStateChange` | `0x2694170` | `pause_rt::network_state_change_hook` | segue | não | Neutraliza o único comportamento do método original (agendar `UIManager.Open<UIFightPause>()` ao perder rede durante uma luta). Impede que troca de Wi-Fi/4G ou modo avião abra o menu de pausa antigo em modo offline. **Compilado, sem aparelho.** | [HTML_CHESTS_PAUSE_V2_5](docs/testing/HTML_CHESTS_PAUSE_V2_5.md) |
| `UIFightPanel.DoOpen` | `0x27b1594` | `fight_panel_do_open_hook` | segue | sim (trampolim) | Cria uma vez por painel, uma linha abaixo do contador de moedas (`Centent/DynamicPanel2/Top`), o selo `OfflinePacts.FightBadge` só com widgets NGUI: fundo `UITexture` com `ui/pacts_hud_bg.png` (sprite `tips_bg3` do jogo, 195×53: altura e borda direita do fundo das moedas, mais largo para caber o "+"), ícone dos Pactos no lugar da moeda e o bônus "+55%" como imagem pré-gerada com os dígitos do próprio contador (`ui/pacts_pct_<N>.png`, de `tools/assets/make_pacts_hud_numbers.py`). Cópias dos `SpriteRenderer` do contador não aparecem no aparelho. Some quando a partida não tem Pactos. |
| `UINewFightResult.RefreshPage` | `0x10b0468` | `result_refresh_page_hook` | segue | sim (trampolim) | Tela de resultado da vitória: tudo o que veio dos Pactos vira uma fileira de pílulas "[ícone dos Pactos] +N [ícone do item]" (até 3: ouro `run_pact_bonus_gold`, EXP `run_pact_bonus_exp` com o sprite "104", fragmentos do Hardcore `run_pact_bonus_fragments` com o ícone do cartão do herói), centralizada no vão entre a faixa do capítulo e a primeira fileira de cartões, como filha de `Centent` (topo do cartão de ouro, achado por `GoodsItem.Cfg.id`, convertido com `TransformPoint`/`InverseTransformPoint`). Números clonados do `txtNum` do cartão. |
| `UINewFightResult.DoUpdate` | `0x10b1b10` | `result_do_update_hook` | segue | sim (trampolim) | Tenta de novo por até 180 quadros se o cartão de ouro ainda não existir no `RefreshPage`. |
| `UITreasureBoxPage.UpdateTreasurePage` | `0x13df2cc` | `show_local_ten_draw_chest` | segue | sim | Ativa o cartão original x10 (`TenDiamondBox`). | log v94 |
| `UITreasureBoxPage.UpdatePage` | `0x13deca0` | `update_page_local_ten_draw_chest` | segue | sim | Reposiciona `BuyCoin`/`imgDownFill` abaixo do x10. | log v94/v97 |
| `UITreasureBoxPage.DoRefreshPage` | `0x13e0ed0` | `refresh_local_ten_draw_chest` | segue | sim | Reaplica o layout do x10 no refresh. | log v97 |
| `UITreasureBoxPage.UpdateBuyDiamond` | `0x13dfb00` | `hide_offline_paid_shop_section` | segue | sim | Oculta ofertas pagas. | log v39 |
| `UITreasureBoxPage.UpdateBuyCoin` | `0x13dfdf0` | `update_shop_daily_claim_ui` | segue | sim | Recupera journal, sincroniza contador e alinha a config para o cartão mostrar 30.000. | log v67; [SHOP_PRICES_V152](docs/testing/SHOP_PRICES_V152.md) |
| `UIProbabilityPanel.UpdatePage` | `0x159c168` | `probability_panel_update_hook` | segue | sim | Regras dos baús 108/115/102/116: troca os textos de Divino por período e de garantia por regras locais, no idioma do jogo. | [CHEST_RULES_V162](docs/testing/CHEST_RULES_V162.md) |
| `PurchaseManager.Purchase(int)` | `0x2aa0120` | `block_offline_purchase` | segue | não | Recusa compra com dinheiro real. | log |
| `TreasureBoxItem.OnOpenByItem` | `0x1341a9c` | `treasure_box_on_open_by_item_hook` | segue | sim | Guarda se o pagamento é Item (chave) ou Currency. | log v97 |
| `ShopManager.BuyTreasureChest` | `0x26d8ad0` | `local_buy_treasure_chest_hook` | segue | sim | Compra local de baús 101/115/108/102/116 (prioriza chave quando disponível). A Nova Loja usa a mesma transação em modo HTML (`html_buy_treasure_chest`, sem `OnBuyTreasureChestSucceed`/`UIOpenChest`; v2.5). | [CHESTS_V148](docs/testing/CHESTS_V148.md), [BUGFIX_GOLD_V163](docs/testing/BUGFIX_GOLD_V163.md) |
| `UIOpenChest.OnChestShowContent` | `0x10c4420` | `open_chest_show_content_hook` | segue | sim | Suprime callback tardio de animação após `_complete == true` (evita travar tela de resultados). | [BUGFIX_GOLD_V163](docs/testing/BUGFIX_GOLD_V163.md) |
| `UIOpenChest.OnTreasureBoxOpenFrame` | `0x10c5954` | `open_chest_open_frame_hook` | segue | sim | Suprime frame de efeito após `_complete == true`. | [BUGFIX_GOLD_V163](docs/testing/BUGFIX_GOLD_V163.md) |
| `UIOpenChest.ShowOpenChestAnim` | `0x10c2fe8` | `open_chest_show_anim_hook` | segue | sim | Garante `btnClose`/`btnCenterClose` ativo, escala 1 e dentro da tela (X/Y) ao concluir (`_complete == true`). | [QOL_VERSION_REVIVE_BOSS_V164](docs/testing/QOL_VERSION_REVIVE_BOSS_V164.md) |
| `UIOpenChest.OnClickChestReusltMask` | `0x10c7a80` | `open_chest_mask_click_hook` | segue | sim | Se `_complete == true`, restaura `btnCenterClose` (ou chama `OnClickClose`) para impedir travamento na tela de resultado. | [QOL_VERSION_REVIVE_BOSS_V164](docs/testing/QOL_VERSION_REVIVE_BOSS_V164.md) |
| `UITreasureBoxPage.OnClickAdCoin` | `0x13e0f80` | `block_shop_ad_coin` | segue | não | Resgate diário local de ouro (o nome do handler é histórico). | log v67 |
| `UITreasureBoxPage.OnClickBuyLotCoin` | `0x13e145c` | `block_shop_coin_exchange_lot` | segue | não | Troca local 100 gemas → 20.000 ouro. | log v77 |
| `UITreasureBoxPage.OnClickBuyHugeCoin` | `0x13e1730` | `block_shop_coin_exchange_huge` | segue | não | Troca local 500 gemas → 118.888 ouro. | log v77 |
| `ResourceManager.FetchPrefabSync` | `0x2899be4` | `extra_heroes::fetch_prefab_hook` | segue (sem ele, os heróis novos ficam fora) | sim, por salto (`musttail`) | Os modelos dos heróis novos (`hero_cat_robin`, `hero_cat_mage` e os `display_`) não existem: busca o modelo do herói 1001 e troca malha e texturas naquela instância. Chamado para todo prefab do jogo; o caminho comum só compara o tamanho do nome. Visto no BlueStacks. | [HERO_ROBIN](docs/testing/HERO_ROBIN.md) |
| `UIHeroInfomation.DoAwake` | `0x13bcccc` | `extra_heroes::hero_screen_awake_hook` | segue | sim, depois do nosso código | Dá ao `heroItem4` e ao `heroItem5` ("???") o componente `UIHeroItem` e os retratos do Robin e do Mago, e faz a fila de cartões arrastar para o lado. Visto no BlueStacks. | [HERO_ROBIN](docs/testing/HERO_ROBIN.md) |
| `UIHeroInfomation.OnClickItemCallBack` | `0x13bf030` | `extra_heroes::hero_card_hook` | segue | sim, depois do nosso código | Traz o cartão do herói escolhido inteiro para a vista, ao abrir a tela e ao tocar. Sem ele a fila ainda arrasta. Visto no BlueStacks. | [HERO_MAGE](docs/testing/HERO_MAGE.md) |
| `UIHeroInfomation.OnClickTrainHero` | `0x13c2b48` | `extra_heroes::train_hook` | segue | sim, antes do nosso código | Devolve a fila de cartões ao início ao abrir o treino, para nenhum sobrar no canto. Visto no BlueStacks. | [HERO_MAGE](docs/testing/HERO_MAGE.md) |
| `UIHeroInfomation.OnClickBack` | `0x13c2c34` | `extra_heroes::train_back_hook` | segue | sim, antes do nosso código | Traz a fila de volta para onde estava. Visto no BlueStacks. | [HERO_MAGE](docs/testing/HERO_MAGE.md) |
| `UISprite.set_spriteName` | `0x16e9a18` | `extra_heroes::set_sprite_name_hook` | segue | sim, por salto | Serve os ícones de cada herói novo de um atlas próprio e devolve o original quando o sprite é reaproveitado. `UISprite.set_atlas` chama este método por dentro: durante a troca o gancho só repassa (`switching_atlas`). Visto no BlueStacks. | [HERO_ROBIN](docs/testing/HERO_ROBIN.md) |
| `ET.TalentHelper.UpgradeTalent` | `0x28fd814` | `local_talent_upgrade_hook` | segue | não | Talentos comuns (101) e azuis (40001). | log v56/v75 |
| `ET.HeroHelper.EquipHero` | `0x296b5b8` | `hero_equip_hook` | segue | não | Seleção de herói. | [HEROES_V126](docs/testing/HEROES_V126.md) |
| `ET.HeroHelper.ExchangeHero` | `0x296b6ac` | `hero_acquire_hook` | segue | não | Obter herói por fragmentos. | [HEROES_V126](docs/testing/HEROES_V126.md) |
| `ET.HeroHelper.HeroLevelUp` | `0x296b7a0` | `hero_level_hook` | segue | não | Nível de herói (ouro + manual 6001). | [HEROES_V126](docs/testing/HEROES_V126.md) |
| `ET.HeroHelper.HeroStarUp` | `0x296b894` | `hero_star_hook` | segue | não | Estrela de herói (fragmentos). | [HEROES_V126](docs/testing/HEROES_V126.md) |
| `ET.EquipHelper.WearEquip` | `0x2c2d014` | `local_wear_equip_hook` | segue | não | Vestir equipamento. | log v67/v68 |
| `ET.EquipHelper.BreakEquip` | `0x2c2d118` | `local_equip_break_hook` | segue | não | Reciclagem individual. | [EQUIPMENT_RECYCLE_V120](docs/testing/EQUIPMENT_RECYCLE_V120.md) |
| `ET.EquipHelper.UpgradeEquip` | `0x2c2d20c` | `local_equip_upgrade_hook` | segue | não | Melhoria unitária. | log v72 |
| `ET.EquipHelper.OneKeyUpgradeEquip` | `0x2c2d300` | `local_equip_onekey_upgrade_hook` | segue | não | Melhoria sequencial do UID escolhido (regra de parada local, não confirmada no original). | log v72/v73 |
| `ET.EquipHelper.CompoundEquip` | `0x2c2d3f4` | `local_equip_compound_hook` | segue | não | Fusão individual. | [FUSION_1_9_1_V102](analysis/native/FUSION_1_9_1_V102.md) |
| `ET.EquipHelper.OneKeyCompoundEquip` | `0x2c2d50c` | `local_equip_onekey_compound_hook` | segue | não | "Unir tudo" com política local autorizada. | [ONEKEY_OFFLINE_V107](analysis/native/ONEKEY_OFFLINE_V107.md) |
| `UICompoundEquipTips.UpdateCompoundList` | `0x12f8530` | `log_fusion_selection_update` | segue | sim | Só observa: loga os UIDs selecionados. | [FUSION_1_9_1_V102](analysis/native/FUSION_1_9_1_V102.md) |
| `ET.HangUpHelper.GetHangUpData` | `0x2964eb0` | `hangup_data_hook` | segue | não | Calcula a recompensa de inatividade local. | log v51 |
| `ET.HangUpHelper.RewardHangUp` | `0x2964f98` | `reward_hangup_hook` | segue | não | Coleta (tipo 0) e Volta Rápida grátis (tipo 1); tipos pagos recusados. | log v51 |
| `ET.FightHelper.EnterFight` | `0x29c3728` | `enter_fight_hook` | segue | não | Entra na fase localmente e guarda o RegionId. | log |
| `ET.FightHelper.KillEnemy` | `0x29c4abc` | `kill_enemy_hook` | segue | não | Ouro/gemas/EXP por kill e drops pendentes. | [COMBAT_EXP_V150](docs/testing/COMBAT_EXP_V150.md) |
| `ET.FightHelper.EndGame` | `0x29c3f44` | `end_game_hook` | segue | não | Vitória/derrota (exige `GetCurPlayerHp() > 0` e `!DropDie`), liquidação, progresso e recompensas. | [CHAPTER_REWARDS_V151](docs/testing/CHAPTER_REWARDS_V151.md), [BUGFIX_GOLD_V163](docs/testing/BUGFIX_GOLD_V163.md) |
| `ET.PlayerVariableHelper.UpdateGuideId` | `0x279b310` | `update_guide_id_hook` | segue | não | Envio dos tutoriais em andamento ao servidor: não faz nada offline. Sem ele, a exceção interrompia a vitória e a tela de prêmios ficava vazia, sem saída (visto e corrigido no BlueStacks, v3.0.0). `GuideIds` são os tutoriais em andamento, não os concluídos. | este guia |
| `ET.FightHelper.Resurgence` | `0x29c54c0` | `resurgence_hook` | segue | não | Revive local via `GameSceneManager.OnResurgenceSucceed`. Revive numa partida Hardcore é aceito, mas tira o Pacto Hardcore da partida. | log v51; [PACTS_V2_4](docs/testing/PACTS_V2_4.md) |
| `FightDataManager.DeductEnemyHp` | `0x27C9D4C` | `deduct_enemy_hp_hook` | segue | sim | Aplica o Primordial (ataque igualado, carga por combo) e depois os Pactos. Aplica os Pactos da partida (Canhão de Vidro ×1,75, Blindados ×0,70, Fúria até +50%); sem Pactos, dano original (assistência do Cap. 2 removida na v157); loga os 8 primeiros golpes no Cap. 2. Build QA heróis: mínimo 1.000.000. | [CHAPTER2_NO_ASSIST_V157](docs/testing/CHAPTER2_NO_ASSIST_V157.md) |
| `FightDataManager.DeductPlayerHp` | `0x27E027C` | `deduct_player_hp_hook` | segue | sim | Noite Eterna reduz o dano à metade. Aplica os Pactos da partida (Canhão de Vidro ×2, Golpe Brutal ×1,6, +25% no golpe que quebra a Fúria), nunca em `force_kill`; sem Pactos, dano original; conta golpes para a telemetria. Build QA heróis: 0. | [CHAPTER2_NO_ASSIST_V157](docs/testing/CHAPTER2_NO_ASSIST_V157.md) |
| `UIActivity1FightPanel.OnClickPauseFight` / `UIActivityFightPanel.OnClickPauseFight` | `0x1164bcc` / `0x1189d88` | `pause_rt::pause_click_hook` | segue | só se falhar | O toque no botão do especial Primordial é tratado antes. Abre `assets/ui/pause.html` em Eventos Diários (Fugu, Boss Infinito, Desafio Diário). | este guia |
| `UIActivity1FightPanel.RefreshSkill` | `0x1165714` | `activity_rt::ui_activity1_refresh_skill_hook` | segue | sim | Oculta botão de anúncio no modal de roletar buffs do Sushi de Baiacu, deixando apenas 80 gemas. | este guia |
| `UIEndlessBossFightResult.ShowResult` | `0x1250e80` | `activity_rt::endless_boss_show_result_hook` | segue | sim | Antes do original, reentrega a `EndlessBossActivity.KillEnemyResp` as respostas de abate da partida; sem isso o original descarta os bosses (`Resp` nulo) e não mostra baús. Só exibição; o crédito é de `EndActivity`. | [ENDLESS_BOSS_CHESTS_V2_6](docs/testing/ENDLESS_BOSS_CHESTS_V2_6.md) |
| `ET.FightHelper` / `ET.ActivityHelper` (Eventos Diários — 13 hooks) | `0x29c382c`..`0x2a5eb40` | `activity_rt::*` | segue | não | `EnterActivity`, `KillActivityEnemy`, `EndActivity`, `UpdateActivityMonsterCount`, `RefreshActivitySkill`, `EnterGlobeFish`, `KillGlobeFishEnemy`, `EndGlobeFish`, `ActivityAddBuff`, `ActivityExtraTime`, `SelectHard`, `GainReward`, `GetActivityExtraReward` (Fugu, Boss Infinito e Desafio Diário). | este guia |
| `ET.FightHelper` / `ET.ActivityHelper` / `ET.RankHelper` (Reinos — 9 hooks) | `0x29c3b28`..`0x28eb61c` | `secret_rt::*` | segue | não | `EnterSecret`, `KillSecretEnemy`, `EndSecret`, `GainSecretReward`, `EnterBigSecret`, `KillBigSecretEnemy`, `EndBigSecret`, `UnchartedTop1RankInfo`, `UnchartedRankInfo` (Reino Secreto 101–130 e Grande Reino Secreto 201–220). | este guia |
| `UIMainPanel.OnClickActivityPage` / `OnClickActivity` | `0xfca0b4` / `0xfc8f80` | `secret_rt::open_activities_hub_hook` | segue | não | Redireciona todos os botões de Atividades da Home para o hub HTML unificado `assets/ui/activities.html`. | este guia |
| `UIMainPanel.DoStart` | `0xfcbde4` | `secret_rt::main_panel_do_start_hook` | segue | sim | Zera `GameSceneManager.EndActivity` antes de `DoStart` para evitar abertura da `UIActivityPanel` legada. | este guia |
| `GameSceneManager.Exit` | `0x269f210` | `secret_rt::game_scene_exit_hook` | segue | sim | Limpa `in_activity_or_secret_run` e fecha painéis órfãos de combate (`UISelectHalidomPanel`, `UIRollHalidomPanel`, `UIRandomBuffPanel`, `UIUnchartedSkillTips`). Depois do Grande Reino, arma a reabertura do hub só se a janela de resultado não mostrou os ganhos. | [ACTIVITIES_SUMMARY_V3_0](docs/testing/ACTIVITIES_SUMMARY_V3_0.md) |
| `BigSecretActivity.<OnUnchartedGetSkill>b__0` | `0xf9bf30` | `secret_rt::uncharted_skill_cb_hook` | segue | sim | Traduz `buffCfg.buff_name`/`buff_desc` via `buff_name_key`/`buff_desc_key` no Grande Reino Secreto e registra o buff bônus para `pause.html`. | este guia |

"log vNN" aponta para a seção da build correspondente em [MAINTENANCE_LOG.md](docs/history/MAINTENANCE_LOG.md) ou [FUNCTIONAL_AUDIT.md](docs/history/FUNCTIONAL_AUDIT.md). Ao adicionar ou remover um hook, atualizar esta tabela no mesmo commit.

## Saves e arquivos privados

Tudo fica no `filesDir` do package, que não é debuggable: `run-as` não lê. Diagnosticar por logs `KinjaOffline`.

| Arquivo (`offline_save/`) | Conteúdo | No Backup |
|---|---|---|
| `seed_player.json` | Nível, EXP, ouro (`Coin`), gemas (`Diamond`), energia | sim |
| `seed_items.json`, `seed_equipment.json` | Inventário e equipamentos | sim |
| `seed_talents.json`, `seed_heroes.json`, `seed_guide.json` | Talentos, heróis, tutorial | sim |
| `seed_regions.json` | Capítulos/regiões vencidos, `MaxRegion` | sim |
| `seed_shop_chests.json` | Estado dos baús da Loja. Os registros 102/116 dos baús de armas são acrescentados só em memória no login, nunca gravados | sim |
| `chapter_rewards.json` | Ledger das recompensas de capítulo já pagas | sim, se existir |
| `reward_ledger.json` | Ledger de recompensas de nível (`level_up:<n>`) e contador de cristais (v159) | sim, se existir; APKs anteriores recusam backups que o tenham |
| `challenges_state.json` | Estado de Desafios Diários (42 no pool, incluindo 3 de Pactos) e Conquistas Permanentes (54 famílias / 237 tiers, incluindo 4 famílias de Pactos); compatível com saves/backups antigos (39/50) | sim, se existir; APKs anteriores recusam backups que o tenham |
| `pacts_state.json` | Pactos de Punição ligados: `{"Version":1,"ActiveMask":0..31}` (v2.4.0); ausente = nenhum | sim, se existir; APKs anteriores recusam backups que o tenham |
| `primordial_state.json` | Armas despertas: `{"Version":1,"WeaponMask":0..255}`, bit = id − 1001; ausente = nenhuma | sim, se existir; APKs até a v2.6.1 recusam backups que o tenham |
| `activity_state.json` | Estado diário dos Eventos Diários (Fugu, Boss Infinito, Desafio Diário, dificuldade travada e baús 2/5/11; v2.6.0) | não (reseta à meia-noite local) |
| `secret_state.json` | Progresso permanente do Reino Secreto (estrelas e baús 101–130) e Grande Reino Secreto (nível 201–220 e buffs diários; v2.6.0) | não (save local em `offline_save/`) |
| `hangup_local_state.json` | Último resgate de inatividade e Volta Rápida | sim, se existir |
| `shop_daily_claim.json` | Data do último resgate diário | sim, se existir |
| `local_preferences.json` | Som, música, sensibilidade, idioma | sim |
| `*_pending*` | Journals de transação (talento, baú, melhoria, heróis, resgate diário), recuperados no boot | não: com um journal pendente, o backup é recusado |
| `last_fight.json` | Diagnóstico da última partida | não |
| `qa_*.json` | Marcadores de preparação QA de uso único | não |

Fora de `offline_save/`: `offline_bootstrap_status.json` (status do bootstrap) e os diagnósticos `kinja_onekey_*.json`, que **nunca** são usados como entrada de inventário. A lista exata do backup está em `BackupStore.java`.

## Estado por sistema

Níveis de evidência: **estática** (tabelas/código), **log** (bridge chamado), **tela** (UI observada), **gameplay** (ação e consequência conferidas, inclusive após reiniciar). "Sem jogo" significa que só houve teste de host e/ou compilação.

| Sistema | Regra atual | Maior evidência | Pendente | Relatório |
|---|---|---|---|---|
| Login e menus | Login local; menus 101 (Capítulo 1), 102/103 (nível 2), 116 (Capítulo 2); a lista é montada no login | gameplay | Refresh de menu sem reiniciar; capítulos posteriores | [OFFLINE_READINESS_AUDIT](analysis/native/OFFLINE_READINESS_AUDIT.md) |
| Ouro/gemas de combate | Ouro por kill **15/75/150** (3× a base 5/25/50 desde v163) × `hour_exp`/150 da linha `TimeGainCfg` do capítulo jogado (Cap. 1 = 1,0×, Cap. 11 = 3,0×); EXP segue 5/25/50 × escala; gemas = `floor(ouro do kill/2)` sobre o ouro escalado (decisão do usuário); vitória (`CurrentRegion > RegionCount` + `GetCurPlayerHp() > 0` + `!DropDie`, v163) liquida 100%; derrota após chegar ao boss liquida **100%** de ouro/gemas/EXP coletados sem desbloquear capítulo (v164); callback tardio credita só a diferença em vitória | gameplay (relato v163); **v164 sem jogo** | Derrota no boss (100%) v164; atualização tardia da tela de resultado | log v52–v57; [PROGRESSION_V159](docs/testing/PROGRESSION_V159.md), [BUGFIX_GOLD_V163](docs/testing/BUGFIX_GOLD_V163.md), [QOL_VERSION_REVIVE_BOSS_V164](docs/testing/QOL_VERSION_REVIVE_BOSS_V164.md) |
| Moedas do chão | Diferença de `FightDataManager.CoinCount` entra no ouro da vitória | sem jogo | Confirmar se `CoinCount` exclui o ouro de kills | [GROUND_COINS_V151](docs/testing/GROUND_COINS_V151.md) |
| EXP de combate e nível | 5/25/50 EXP por kill, só em vitória; `AccountLevelCfg` converte em níveis | gameplay (QA) | Derrota e callback tardio | [COMBAT_EXP_V150](docs/testing/COMBAT_EXP_V150.md), [ACCOUNT_LEVEL_QA_V116](docs/testing/ACCOUNT_LEVEL_QA_V116.md) |
| Recompensas de capítulo | `GameRegion.first_win_reward`/`progress_reward` pagos uma vez via ledger; migra saves antigos. Desde v159 (P2) a primeira vitória com linha de Reward inexistente ou sem `item_ids` é fechada sem pagamento | sem jogo | Leitura real das tabelas, valores pagos, reinício | [CHAPTER_REWARDS_V151](docs/testing/CHAPTER_REWARDS_V151.md), [PROGRESSION_V159](docs/testing/PROGRESSION_V159.md) |
| Recompensas de nível | P1 (v159): ouro/gemas da linha `AccountLevelCfg.reward` ao completar o nível (2.000–8.000 de ouro nos níveis 1–5; 100 gemas do 31 em diante; energia não paga); retroativo único no bootstrap; ledger `reward_ledger.json` antes do crédito | sem jogo; teste de host só compilado | Roteiro v159 (retroativo, reinício, subida em jogo, backup) | [PROGRESSION_V159](docs/testing/PROGRESSION_V159.md) |
| Cristais azuis por vitória | P5a (v159): +1 item 40001 a cada 3 vitórias com capítulo jogado ≥ max(1, máximo − 5); contador no ledger, entra na lista do EndGame | sem jogo; teste de host só compilado | Roteiro v159 | [PROGRESSION_V159](docs/testing/PROGRESSION_V159.md) |
| Drops | **v2.5 (branch `feature/html-chests-pause`):** `RandomRewardPack` original + correção do pity nos Caps. 10+ (rolagens vazias `0` e Manual `6001` contam para 10 rolagens → `+1` pergaminho `20001`–`20006` sem sobrescrever `6001`); piso garantido na vitória por faixa de capítulo (`+1` a `+6` de cada tipo `20001`–`20006`: Caps. 1–4 `+1`, 5–9 `+2`, 10–19 `+3`, 20–29 `+4`, 30–39 `+5`, 40+ `+6`); derrota após chegar ao boss mantém 100% dos pergaminhos dropados + `max(1, floor(K/2))` de cada tipo (`+1`/`+2`/`+3`) | gameplay (relato do usuário na `v2.5.0-lab-scrolls1`) | — | [COMBAT_SCROLLS_V2_5](docs/testing/COMBAT_SCROLLS_V2_5.md), log v68/v69 |
| Fragmentos de herói | 5 por vitória; após Capítulo 5 vão para o próximo herói a liberar | sem jogo | Tudo em jogo | [HERO_FRAGMENTS_V151](docs/testing/HERO_FRAGMENTS_V151.md) |
| Heróis | Seleção, obter, nível, estrela e desbloqueio automático de `HeroTalent` por estrela (`HeroTalentCfg`, sincronizado no boot em `repair_legacy_hero_stars` e em aquisição/estrela) com tabelas originais e journal | gameplay (QA + desbloqueio dos 8 talentos validado pelo usuário no aparelho) | Falha injetada | [HEROES_V126](docs/testing/HEROES_V126.md), [COMBAT_INVENTORY_V129](docs/testing/COMBAT_INVENTORY_V129.md) |
| Mago das Sombras (herói 4005) | Quinto herói, criado pelo usuário. Estrelas que perseguem inimigos. Mesma execução do Robin (`extra_heroes_runtime.h`). Na v3.2.0, com a tela de heróis original (decisão do usuário) | BlueStacks: `test_heroes.py` com cinco heróis, fila que arrasta, Capítulo 1 até a vitória com fragmentos, oito armas | Celular, outros modos, equilíbrio | [HERO_MAGE](docs/testing/HERO_MAGE.md) |
| Robin (herói 4004) | Quarto herói, um arqueiro cortado do jogo original. Libera com 80 fragmentos 704004 (das vitórias, depois dos outros três); oito talentos de rajada de flechas. Dados em memória: editar `make_robin_data.py` e rodar o script. Se os dados falharem, a sessão abre sem ele e o save não muda | BlueStacks: obter, selecionar, nível, 8 estrelas, reinício, partida e rajadas de 3 e 7 flechas. Aprovado pelo usuário na `v3.1.0-lab-hero3` (relato geral) | Celular físico, equilíbrio, armas e outros modos sem confirmação item por item; "Caminho do Herói" não o conta | [HERO_ROBIN](docs/testing/HERO_ROBIN.md) |
| Talentos | Comuns gastam 101; azuis gastam 40001 | gameplay | Efeito em combate, saldo insuficiente | log v56/v74/v75 |
| Equipamento | Vestir/desequipar (pós-v2.5.0: `persist_local_equipment_wear` invoca `EquipManager.OnWearEquip(EquipPart, int)` para remover do `_wearEquipDic` quando `uid == 0`), melhoria unitária, OneKey, reciclagem individual | gameplay (exceto OneKey; desequipar validado pelo usuário no aparelho) | Semântica exata do OneKey original | [EQUIPMENT_RECYCLE_V120](docs/testing/EQUIPMENT_RECYCLE_V120.md), log v72 |
| Fusão | Individual com receitas `EquipQualityCfg.cost`; "Unir tudo" com política local autorizada | gameplay (individual); log (coletiva) | Coletiva consumindo itens; materiais equipados | [FUSION_1_9_1_V102](analysis/native/FUSION_1_9_1_V102.md), [ONEKEY_OFFLINE_V107](analysis/native/ONEKEY_OFFLINE_V107.md) |
| Loja — baús | **v2.5 (branch `feature/html-chests-pause`; abertura aprovada pelo usuário no aparelho, baú maior e nomes ainda não vistos):** "Baú Simples" (antigo Bronze 101/1010) e "Baú de Equipamentos" (antigo Diamante 115/108) nos 16 idiomas, na Loja e nos Desafios; cartões com os sprites em 122×114 (`bau_madeira/equipamentos/armamentos_1.webp`; **desde 2026-12-26** os 9 quadros são modelos 3D na forma do Diamond Chest original, arte e animação aprovadas pelo usuário na `v3.0.0-lab-chests1`; `--art-x/--art-y` em `shop.html` recentram o desenho no cartão, visto só no navegador; [fonte e gerador](docs/development/source-art/chests/README.md)) e abertura ×1/×10 dentro do `WebView`: a ação 101 compra pelo modo HTML de `local_chest_purchase` (mesmo sorteio, journal e rollback; sem `OnBuyTreasureChestSucceed`, que abre a `UIOpenChest` e faz analytics, missões e conquistas online, mais um `TriggerEvent<T>` não resolvido) e `chest_open.js` (GSAP local) anima as recompensas com nome traduzido (`Util.ToTrans`), raridade pela qualidade (Divino por `special`), sprite real e quantidade; botões Fechar e Usar novamente (com preço e saldo), sons nativos por lista fixa, 16 idiomas. Antes disso: desde **v2.3.0** (corrigido em **v2.3.2**–**v2.3.6**), a aba Loja (`OnClickShop` `0xfd36c8`) abre a **Nova Loja em HTML** (`assets/ui/shop.html`, 16 idiomas, Design System Kinja Run) no `WebView` único compartilhado (fundo opaco `#1E337A`, `LAYER_TYPE_HARDWARE`/`FLAG_HARDWARE_ACCELERATED`) com 3 cartões largos simétricos — **Bronze** (×1 `1.000` ouro / 1 chave `1001`; ×10 `9.000` ouro / 10 chaves `1001`, linha `TreasureBoxCfg 1010` em memória), **Diamante** (×1 `250` gemas / 1 chave `1002`; ×10 `2.200` gemas / 10 chaves `1002`), **Armas** (×1 `250` gemas / 1 chave `1002`; ×10 `2.200` gemas / 10 chaves `1002`), modal `(i)` com probabilidades reais v162, Resgate Diário (`60.000` ouro com contador regressivo ao vivo `⏱ HH:MM:SS`) e trocas simétricas de Gemas→Ouro (`20.000` e `118.888`, sem badge de bônus); `ensure_diamond_chest_key_alignment` alinha `TreasureBoxCfg` `115`/`116` para `open_item_id = 1002` (com fallback para `1004`), `UIOpenChest.OnClickAgain` (`0x10c7afc`) permite abrir consecutivamente sem abortar nem voltar à Loja, `UIOpenChest.DoClose` (`0x10c3f38`) retorna à Nova Loja em modo `shop_instant` (sem piscar), e botões das 4 telas HTML disparam o som nativo `AudioManager.PlaySound("audio_button")` (e `"audio_qianbi"` nos resgates). Regras de sorteio (Divino 2%, Sanguis 3%, 4 itens 2,45%, 8 armas) preservadas no `local_chest_purchase` | gameplay (`v2.3.6` validada no aparelho) | — | [EXPANSION_V2_3](docs/testing/EXPANSION_V2_3.md), [CHESTS_V148](docs/testing/CHESTS_V148.md), [CHEST_RULES_V162](docs/testing/CHEST_RULES_V162.md) |
| Loja — baú de armas | Dois cartões largos (clones do x10 de diamante) com cfg 102/116: 250 💎 por 1 e 2.200 💎 por 10; só armas; divinas 2% (as 5 desde v160; a 1008 por linha `TBContentCfg` 991008 em memória); chave do diamante também abre; título no idioma do jogo (`ConfigTool.CurrentLanguageIndex`, 16 nomes, v158), atualizado ao abrir a Loja. Desde v160 a 1008 também sai (linha `TBContentCfg` 991008 em memória, clone da 3804) e os baús de diamante dão Sanguis em 3% dos sorteios (linhas originais 5111–5130). Desde 26/12/2026 eles também dão as cinco peças comuns que tinham peso 0, e os itens são só chaves e Manual do Herói ×100 ([CHEST_RULES_V162](docs/testing/CHEST_RULES_V162.md)). Desde v162 o botão de regras aparece: Divino 2%, Épico 4,94%, Raro 21,67%, Bom 71,39% e textos locais | tela: v154 funcionou (relato do usuário); imagens fixas da v155 **sem jogo** | Imagem dourada nos cartões de armas e `box2` no diamante x1 (v155); título por idioma (v158, sem jogo); compra e reinício; botão e painel de regras (v162, sem jogo) | [WEAPON_CHEST_V153](docs/testing/WEAPON_CHEST_V153.md), [CHEST_RULES_V162](docs/testing/CHEST_RULES_V162.md) |
| Loja — resgate diário | **60.000 ouro** por dia (`kShopDailyGold`, v163; era 30.000 v151–v162 e 4.000 até v150); `sync_shop_daily_red_point` sincroniza `PlayerDataManager.AdBuyCoinCount` com `shop_daily_claim.json` e invoca `ShopManager.UpdateShopRedPoint()` no `DoOpen`, ao abrir a Loja e imediatamente após o resgate diário; contador ao vivo até meia-noite local (`⏱ HH:MM:SS`) no cartão da Nova Loja | gameplay (`v2.3.6` validada no aparelho) | Virada de meia-noite | log v67; [SHOP_PRICES_V152](docs/testing/SHOP_PRICES_V152.md), [BUGFIX_GOLD_V163](docs/testing/BUGFIX_GOLD_V163.md) |
| Loja — troca de gemas | 100 → 20.000 e 500 → 118.888 ouro | gameplay | Saldo insuficiente, toque duplo | log v77 |
| Inatividade (HangUp) | `TimeGainCfg` pela chave `CurSelectRegion` (linha do próprio capítulo; a anterior só como fallback no fim da tabela), até 6 h; ouro de inatividade **3×** (`kHangUpGoldMultiplier`, v163); Volta Rápida grátis 3/dia. **v2.5.0:** acrescenta pergaminhos (`20001`–`20006`) em taxa conservadora (~25%–33% da original): `+1`/`+2`/`+3`/`+4`/`+5` de cada tipo por 6 h (Caps. 1–9 / 10–19 / 20–29 / 30–39 / 40+), distribuídos de forma determinística entre prévia e coleta, persistidos em `seed_items.json` com rollback e sincronizados via `ItemManager.OnItemInit` | gameplay (validado pelo usuário na v2.5) | — | [COMBAT_SCROLLS_V2_5](docs/testing/COMBAT_SCROLLS_V2_5.md), [PROGRESSION_V159](docs/testing/PROGRESSION_V159.md), [BUGFIX_GOLD_V163](docs/testing/BUGFIX_GOLD_V163.md) |
| Telemetria de combate | Só leitura: uma linha `KINJA_TELEMETRY` por partida (abates por tipo, ouro de abate × chão × marco, sinais de fim, chaves de inatividade); `kEnableCombatTelemetry` em `combat_telemetry.h` (ligada; entra também nas próximas builds normais enquanto for `true`) | compilação (APK QA `qa.telemetry` v156); teste de host só compilado | Logs em jogo: vitória, derrota, abandono | [COMBAT_TELEMETRY_V156](docs/testing/COMBAT_TELEMETRY_V156.md) |
| Revive | **v2.5.0:** `GameSceneManager.OnHeroDie` (`0x26957dc`) congela a cena por `ReqPauseFight` e abre `assets/ui/death.html` (16 idiomas, RTL no árabe, coração oficial `cmn_hpp.webp` do `Common_N`, contagem regressiva de 10 s, selo de renascimentos restantes/última chance pelos 3 slots reais do jogo e modo Hardcore com caveira + "Ver Resultado"), sem abrir `UIResurgenceTips` (nem `UIFightPause`). Reviver (601) libera a pausa e chama `OnResurgenceSucceed` (`DoResurgence` + contagem 3-2-1 nativa `UIResurgenceCountdown`); Desistir/Timeout (602) libera a pausa e chama `FightRecordManager.QuitMidway` (mantendo 100% no boss da v164). `UIResurgenceTips.DoOpen` permanece como fallback | gameplay (validado pelo usuário na v2.5) | — | [HTML_DEATH_V2_5](docs/testing/HTML_DEATH_V2_5.md), [QOL_VERSION_REVIVE_BOSS_V164](docs/testing/QOL_VERSION_REVIVE_BOSS_V164.md) |
| Backup manual | Formato 2, exportação/importação SAF, recuperação transacional; `reward_ledger.json`, `challenges_state.json` e `pacts_state.json` (v2.4.0) opcionais. Subtítulo "Salve e restaure seu progresso" sem "offline" nos 16 idiomas e botão de fechar com o sprite do jogo `new_guanbi` (`icon_close.png`) desde v2.4.1. Desde **v2.3.0** (limpeza do rodapé na **v2.3.7**), clicar em Backup no menu da Home abre o **modal HTML reimaginado** (`assets/ui/backup.html`, 16 idiomas, Design System Kinja Run) no `WebView` único compartilhado com resumo vivo do save (Capítulo, Nível, Conquistas `X/237`, Ouro, Gemas e **Tempo de Jogo** permanente persistido em `PlayTimeSec` de `challenges_state.json` via `onResume`/`onPause`), botões 3D de Exportar/Importar, selo de versão centralizado no rodapé e banner de atualização do GitHub (`parrelladev/kinja-run-local`, silencioso offline). Desde **v2.3.9** a consulta ao GitHub roda a cada início do processo do jogo (sem cache de 12 h), e o popup "Nova versão" é adiado 24 h por tag após **Depois**/Voltar (**Ignorar** silencia a tag para sempre) | gameplay (`v2.3.6` validada no aparelho); **Tempo de Jogo (`PlayTimeSec`) só compilado** | Confirmar Tempo de Jogo no aparelho; testar restore completo entre dois aparelhos | [EXPANSION_V2_3](docs/testing/EXPANSION_V2_3.md), [MANUAL_BACKUP_V141](docs/testing/MANUAL_BACKUP_V141.md), [QOL_VERSION_REVIVE_BOSS_V164](docs/testing/QOL_VERSION_REVIVE_BOSS_V164.md) |
| Configurações | Modal HTML reimaginado (`assets/ui/settings.html`, 16 idiomas, Design System Kinja Run) aberto pelo hook `UIMainPanel.OnClickSetting` (`0xfcaa88`) no `WebView` compartilhado: sliders e toggles ON/OFF de Efeitos Sonoros (`AudioManager.SoundVolume`) e Música (`AudioManager.MusicVolume`), slider de Sensibilidade com reset Padrão 33% (`PlayerDataManager.OperationSensitivity` + `GameEventName.OnSensitivityUpdate`), grade dos 16 idiomas (`ConfigTool.CurrentLanguageIndex`, `PlayerPrefs` `"game_language"`, atualização ao vivo de todos os `UILabel` via `UIFontCarrier.UpdateFontWithLanguage` + `Util.ToTrans(mLanguageKey)`, eventos `ChangeLanguage`/`OnGetRandomShopList`, refresh da aba Desafios, botão Backup e `BackupText`), atalho para Backup, botão "Reportar Bug" (`https://t.me/+qQOFTsU3Vyw0YWFh` via `Intent.ACTION_VIEW`) e som nativo nos cliques | gameplay (`v2.3.6` validada pelo usuário no aparelho) | — | este guia |
| Pausa da partida | **v2.5.0:** botão de pausa do `UIFightPanel`, perda de foco e botão Voltar do Android (`UIManager.ClickBack` `0x125f780`) abrem `assets/ui/pause.html` sobre a cena congelada por `ReqPauseFight`, sem abrir a `UIFightPause` original (`OnNetworkStateChange` `0x2694170` neutralizado offline). Aba Partida: capítulo, fase/onda (sem ouro, decisão do usuário), Pactos da run com o bônus somado com acúmulos da Fúria, habilidades de `HalidomManager.SelectHalidomIds` como cartas com a moldura original escolhida como em `UpdateSkillBg`, ícone normalizado, estrelas de nível, nível, ×N e nome/descrição traduzidos pelo jogo, cartão de inspeção. Aba Ajustes: som, música e sensibilidade pelas ações 301–303 (igual ao `settings.html`). Encerrar com confirmação; Voltar fecha a confirmação ou continua. 16 idiomas, RTL. Outras telas de luta mantêm a pausa nativa | gameplay (validado pelo usuário no aparelho) | — | [HTML_CHESTS_PAUSE_V2_5](docs/testing/HTML_CHESTS_PAUSE_V2_5.md) |
| Desafios e Conquistas | Aba direita (`OnClickPet` `0xfd3b8c` / `OnClickUnion`, menu `125`, ícone customizado `icon_challenges.png` em `UITexture` inativo + `ImageView` flutuante `FIT_CENTER` ativo, badge vermelho igual ao das outras abas (cópia do `point` `red_point_new` 40×44 da aba Loja, desde v2.4.15), rótulo nos 16 idiomas) abre `WebView` único compartilhado 100% offline (`assets/ui/challenges.html` + `assets/ui/challenges_i18n.js`, 16 idiomas completos com RTL para árabe, sprites originais 1.9.1 nos cartões na **v2.3.7** + `icon_pacts.png` na **v2.5.0**, Design System Kinja Run, `onPause`/`onResume`, fundo opaco `#1E337A` nas abas cheias e `LAYER_TYPE_HARDWARE`/`FLAG_HARDWARE_ACCELERATED`) acima da barra inferior persistente com transição CSS deslizante e fechamento automático em `UIMainPanel.ResetTab` (`0xfdaa2c`): **42 desafios diários** (3/dia + bônus 3/3; todas as diárias e o bônus 3/3 dão pergaminhos equilibrados nos 6 tipos `20001`–`20006` desde **v2.5.0**, exibidos agrupados numa pílula de livro, e 3 novas diárias de Pactos) e **237 conquistas permanentes** em 54 famílias (incluindo 4 famílias de Pactos / 17 tiers na **v2.5.0**); persistência idempotente em `challenges_state.json` retrocompatível com 39/50 | gameplay (validado pelo usuário na v2.5) | — | [EXPANSION_V2_3](docs/testing/EXPANSION_V2_3.md), [COMBAT_SCROLLS_V2_5](docs/testing/COMBAT_SCROLLS_V2_5.md), [DESIGN_SYSTEM.md](docs/development/DESIGN_SYSTEM.md) |
| Pactos de Punição | Botão na fileira acima do Jogar (Atividades, Ganhos Parados, Pactos; mesma caixinha cinza, centralizada pela `UIGrid` do jogo), que só aparece ao chegar no Capítulo 5 (`kPactUnlockChapter`), abre o modal HTML `assets/ui/pacts.html` (16 idiomas). 5 Pactos: Hardcore (sem revive, +30% e +2 fragmentos), Canhão de Vidro (dano ×1,75 / recebido ×2, +25%), Inimigos Blindados (dano ×0,70, +35%), Golpe Brutal (recebido ×1,6, +30%), Fúria (+10% a cada 10 abates sem dano, até +50%, +25%). Bônus soma (+145% com os 5), só em vitória, sobre ouro/EXP de combate. Valem nos capítulos `[max(1, fronteira−1), fronteira]`; fora disso Jogar/chefe ficam bloqueados com mensagem e, por segurança, a partida roda sem Pactos. Com Pactos ligados, o bônus "+55%" aparece na tarja da caixinha, em vermelho fora da janela de capítulos. Na partida (Fase 2), selo "+55%" sob as moedas, no desenho e com os dígitos do contador de moedas (v2.4.11). Na tela de resultado, uma fileira de pílulas acima dos cartões marca o ouro, o EXP e os fragmentos do Hardcore que vieram dos Pactos (v2.4.16; pílulas sob os cartões vistas na v2.4.15). **Fase 3 (v2.5.0):** 3 missões diárias (`d_pact_win_1`, `d_pact_multi_1`, `d_pact_hardcore_1`) e 4 famílias de conquistas permanentes (`a_pact_clears`, `a_pact_multi`, `a_pact_hardcore`, `a_pact_all`, 17 tiers) em Desafios e Conquistas (16 idiomas, `icon_pacts.png`). Nome na tela e na Home: só "Pactos" nos 16 idiomas (v2.4.16). Save `pacts_state.json` | gameplay (Fases 1, 2 e 3 validadas pelo usuário no aparelho até v2.5.0) | Pílula dos fragmentos do Hardcore no aparelho; travamento no fim do Capítulo 1 com a primeira versão do Save God Mod (sem logcat, aberto) | [PACTS_V2_4](docs/testing/PACTS_V2_4.md), [PACTS_HOME_V2_4](analysis/native/PACTS_HOME_V2_4.md), [COMBAT_SCROLLS_V2_5](docs/testing/COMBAT_SCROLLS_V2_5.md) |
| Nível Primordial ("Celestial" para o jogador) | Arma vermelha +4 e três cópias vermelhas, na tela de fusão ("Criar"), viram a arma Primordial: fundo cristal colorido e um especial próprio. O nome Celestial, o fundo e as cores peroladas foram vistos só no navegador, não no jogo. O botão aparece nas partidas de todos os modos com ela equipada (campanha, eventos e Reinos), com a mesma condição de carga em todos; as armas de combo recarregam por 15 s depois do efeito: escurecido enquanto carrega, cor normal quando disponível. O dano do especial é o maior entre parte do ataque e parte da vida do alvo ([PRIMORDIAL_BALANCE](docs/development/PRIMORDIAL_BALANCE.md)). Estado por id de arma; a qualidade continua 15. Textos nas 16 línguas em uma fonte só, `primordial_i18n.js`: depois de editá-la, rode `tools/assets/make_primordial_text.py`, que gera `primordial_text.h` (o `run-host-tests.ps1` confere). | BlueStacks: fusão com consumo das cópias, fundo, botão, carga, os oito especiais (animações também em grupo e no chefe, na arena), tela de níveis e habilidade nos detalhes, nas 16 línguas; danos medidos no capítulo 30; nos cinco modos fora da campanha, botão, carga e disparo com a arma 1001, e com a 1008 no Boss Infinito. Todos os modos e a recarga: testados pelo usuário na `v3.0.0-lab-celestial6` (relato). Celular físico: testado pelo usuário na campanha (relato, sem detalhes) | Equilíbrio em partidas completas e desempenho medido no celular; ver a lista do relatório | [PRIMORDIAL](docs/testing/PRIMORDIAL.md) |
| Atividades e Reinos Secretos | **v2.6.0:** hub HTML unificado `assets/ui/activities.html` (16 idiomas, layout 1:1 com artes originais e 39 mapas `sec_Land_101`–`139.webp`, modal animado de baús e resumo `lastRun`), interceptando todos os acessos da Home (`OnClickActivityPage`/`OnClickActivity`/`DoStart`) e retornando limpo para a Home (`UIMainPanel.SelectMainTab(2)`) sem cobrir recompensas nativas nem deixar painéis de combate órfãos (`GameSceneManager.Exit`). **5 modos offline:** (1) **Confronto Sushi de Baiacu** (`1002`, 2/dia, ouro `60 + cap×4` por abate sem teto, 5 pergaminhos a cada 25 abates ciclando `20001`–`20006` sem teto, roletar buff por 80 gemas); (2) **Boss Infinito** (`2001`, ter/qui/sáb/dom, 2/dia; **v2.6.1:** baús da tela de resultado corrigidos e aprovados pelo usuário na `v2.6.0-lab-boss1`, ver [ENDLESS_BOSS_CHESTS_V2_6](docs/testing/ENDLESS_BOSS_CHESTS_V2_6.md)); (3) **Desafio Diário** (`3001`, Cap. 15+, 2 grátis + 1 por 100 gemas, 3 dificuldades travadas após 1ª entrada, 4 buffs diários, 3 baús de gemas nos estágios 2/5/11); (4) **Reino Secreto / Santuário da Coragem** (`101`–`130`, 30 fases com missões de 3 estrelas e 3 baús permanentes); (5) **Grande Reino Secreto** (`201`–`220`, desbloqueado no Cap. 5, buffs diários e bônus in-run traduzidos em `pause.html` com sprites reais). Pause HTML e Morte/Revive HTML ativos em todos os 5 modos **Após v3.0.0:** ao fechar a tela final do Grande Reino, que não mostra prêmios, o hub reabre na aba dele com o resumo; o Desafio Diário lista 2/3/4 modificadores em Normal/Difícil/Pesadelo, como o original | gameplay (validado pelo usuário no aparelho até `v2.6.0-lab-html19`); baús do Boss Infinito: relato do usuário na `v2.6.0-lab-boss1` | Detalhar o teste do resumo do Grande Reino e dos modificadores por nível (relato geral positivo na `v3.0.0-lab-summary1`); troca de nível sem voltar ao topo (só navegador, sem jogo). Incluir `secret_state.json` no Backup `.kinjabak` em release futuro (se desejado) | [ACTIVITIES_SUMMARY_V3_0](docs/testing/ACTIVITIES_SUMMARY_V3_0.md) |
| Serviços online | Compras bloqueadas; Correio oculto; guilda ignorada; SDKs ainda tentam rede | tela/log | Sem substituto local de correio/guilda | log v69–v73 |
| Sem rota offline | `DifficultPass`, contagem de derrotas, dias de login, tutorial (`GuideIds`) | estática | Decisão do usuário | [CHAPTER_REWARDS_V151](docs/testing/CHAPTER_REWARDS_V151.md) |

## Packages e perfis

| Package | Uso |
|---|---|
| `com.habby.kinjarun.offline.audit1` | **Perfil normal do usuário.** Builds normais desde v112; seeds normais, sem defines QA. |
| `com.habby.kinjarun.offline.lab6` | Perfil antigo de laboratório (até v107), designado como perfil QA com recursos abundantes. Não representa progressão natural. |
| `com.habby.kinjarun.offline.qa.*` | Perfis isolados de teste com fixtures: `expmigration`, `expreward`, `expcombat`, `equipbreak`, `heroes`, `chests.{below,exact,above}`, `backup.{source,destination}`. `build.ps1` recusa fixtures fora do package exato. |

Todas as builds usam o keystore de laboratório original (certificado SHA-256 `7508ca8d…a75b3f`), em `config/signing/` dentro do checkout (ignorado pelo Git; senha no arquivo ao lado). Em 2026-12-17 a chave foi apagada junto com a pasta `build` do acervo e recuperada no mesmo dia (Windows File Recovery); nesse intervalo **v2.4.9 e v2.4.10** saíram com uma chave temporária (`94a7c2c0…338cdc`, guardada em `config/signing/retired-94a7c2c0-2026-12-17/`). Quem instalou uma dessas duas precisa exportar o Backup, desinstalar, instalar a build seguinte e importar; quem está em v2.4.8 ou anterior atualiza por cima. Atualizar com o mesmo package e certificado preserva o save. **Guarde uma cópia de `config/signing/` fora do computador.**

## Build

Configuração da máquina: [docs/development/SETUP.md](docs/development/SETUP.md). Passo a passo da build normal: [docs/development/RELEASE.md](docs/development/RELEASE.md). Resumo:

```powershell
./tools/workspace/new-normal-build.ps1 -BuildId <vNNN-descricao> -DryRun   # só conferências e testes
./tools/workspace/new-normal-build.ps1 -BuildId <vNNN-descricao>           # gera, confere e registra
```

- O script exige main limpa, usa o package da última build normal do histórico, recusa BuildId repetido, roda os testes, compila sem QA e empacota. Depois confere certificado, `.so` e seeds dentro do APK e acrescenta a entrada em `build-history.json`. Não instala, não commita e não faz push.
- Opções QA de compilação (`-QaMaxProfile`, `-QaFusionRepeats`, `-QaHeroCombat`) e fixtures de `build.ps1` são só para packages QA, chamando `build-native.ps1` e `build.ps1` diretamente.
- `build-native.ps1 -PrimordialFast` gera `libkinjaoffline-primordial-fast.so` (carga 30 vezes menor, especial automático, log), usada só em cópias de teste por `build.ps1 -NativeLibrary`; `new-normal-build.ps1` nunca a inclui.
- `build-native.ps1 -QaChannel` gera `libkinjaoffline-qa-channel.so`, com o canal de testes: o PC manda comandos para a cópia de teste e lê o estado em texto. `build.ps1` só a aceita em pacotes `*.qa.*`. Preferir isso a toques por posição: [QA_CHANNEL](docs/development/QA_CHANNEL.md).
- `build-native.ps1 -ExtraHeroesOff` gera `libkinjaoffline-extra-heroes-off.so`, sem os heróis novos, para testar o login com eles no save.
- `build-native.ps1 -PrimordialArena` gera `libkinjaoffline-primordial-arena.so`, a "Arena Primordial": inimigos que não morrem, especial sempre pronto e botões TROCAR e FASE. `build.ps1` só a aceita no pacote `com.habby.kinjarun.offline.primordial`. Uso em [PRIMORDIAL](docs/testing/PRIMORDIAL.md).
- Avisos esperados: `unused parameter 'equipment_rewards'` e 69 linhas `META-INF … not protected by signature`.
- Instalação: manual pelo usuário, ou `adb install -r` no mesmo package quando autorizado.
- Depois que o usuário terminar os testes: `./tools/workspace/clean-builds.ps1 -KeepBuildId <build-normal-atual>` (`-WhatIf` antes). O APK precisa estar com o nome original.

## Testes de host

`./tests/run-host-tests.ps1` roda tudo e mostra PASSOU, FALHOU, COMPILADO ou IGNORADO por teste. Detalhes e como escrever um teste: [tests/README.md](tests/README.md).

| Teste | Cobre |
|---|---|
| `tests/backup` (`BackupStoreTest`) | Codec, validação e transação do backup |
| `tests/chapter_rewards_test.cpp` | Planejador de recompensas de capítulo |
| `tests/hero_fragments_test.cpp` | Destino dos fragmentos (com o Robin) e linhas e ícones gerados dele |
| `tests/chest_rules_test.cpp` | Taxas e textos do painel de regras dos baús |
| `tests/combat_exp_test.cpp` | EXP de combate; escala P4 por capítulo e gemas = ouro/2 |
| `tests/combat_scrolls_test.cpp` | Pergaminhos de combate (`20001`–`20006`): pity com `6001`, pisos por capítulo na vitória, consolação na derrota no boss e HangUp conservador (Fases 1 e 2) |
| `tests/combat_telemetry_test.cpp` | Telemetria de combate (acumuladores e linhas) |
| `tests/reward_ledger_test.cpp` | Ledger de recompensas, retroativo de nível (P1) e janela de cristais (P5a) |
| `tests/challenges_test.cpp` | Catálogo de 237 conquistas (54 famílias, com Pactos) e 42 diárias (com pergaminhos e Pactos), eventos, resgates idempotentes, retrocompatibilidade 39/50 e JSON |
| `tests/account_progression_test.cpp` | Conversão EXP → nível (fixture gerada da tabela local `analysis/bundles/tables`) |
| `tests/pacts_test.cpp` | Pactos de Punição: bônus, dano, Fúria, janela de capítulos, JSON e textos |
| `tests/primordial_test.cpp` | Nível Primordial: carga, combo, dano (por `static_assert`, na compilação) e JSON |
| `tests/ui_payloads_test.cpp` | Revelação de baús, pausa e morte HTML: raridades, preço do "Usar novamente", nomes de sprite, escape JSON, UTF-8 para JNI, lista de sons e payloads (`reveal_json`, `pause_json`, `death_json`) |
| `tests/activity_modes_test.cpp` | Eventos Diários (`activity_modes.h`): calendário, entradas diárias, ouro/pergaminhos sem teto do Fugu, Desafio Diário (dificuldade travada, baús 2/5/11) e persistência JSON |
| `tests/secret_modes_test.cpp` | Reinos Secretos (`secret_modes.h`): condições de 3 estrelas, baús permanentes 101–130, progressão 201–220 do Grande Reino e persistência JSON |

**Limite conhecido:** esta máquina não tem compilador C++ de host e o usuário preferiu não instalar. Sem `-Serial`, os testes C++ ficam COMPILADOS (clang do NDK), não executados. Com `-Serial <BlueStacks>`, rodam no emulador sem instalar APK. Registrar o resultado real ao validar uma build. O bridge em si (hooks, JSON dos saves) não tem teste de host.

## Quando o usuário relatar um erro

1. Resumir o sintoma de forma reproduzível: tela, ação, esperado, visto, build.
2. Separar protótipo de navegador e APK. No APK, mapear texto/botão à classe em `dump.cs` e às tabelas antes de editar.
3. Reconstruir a sequência: caller → método/manager → callback → persistência → atualização visual.
4. Ler o código do fluxo e os logs `KinjaOffline`. Separar causa provada de hipótese.
5. Fazer a menor mudança que corrija a causa, preservando rotas originais de UI e lifecycle.
6. Compilar e empacotar com BuildId novo quando autorizado. Não dizer "corrigido" se só compilou.
7. Atualizar a linha do sistema e a tabela de hooks neste guia, e criar ou atualizar o relatório em `docs/testing/`.

| Sintoma | Primeiro ponto |
|---|---|
| Para em "Cannot Resolve destination Host" | É a build offline? `offline_bootstrap_status.json`, sucesso do `AccountInit`. |
| Home com cadeados | Log `Local menu progression`, IDs de `SetOpeningFunc`, `Level`/`IsPass` do save. |
| Botão abre painel vazio ou com erro | `FunctionCfg`, dependência remota, NRE no log Unity. Botão visível não é serviço implementado. |
| Moeda ou recompensa não aparece | `kill_enemy_hook`, `end_game_hook`, callback ET, inventário persistido, ID do item. |
| Boss Infinito termina sem baús | Log `EndActivity(2001)` e `EndlessBoss result: replayed N/N` (só prova que o hook rodou; N/N sem baús = `InstanceId` divergente ou boss fora de `KillBossList`); ver [ENDLESS_BOSS_CHESTS_V2_6](docs/testing/ENDLESS_BOSS_CHESTS_V2_6.md). |
| Grande Reino termina sem mostrar ganhos | Log `EndBigSecret(...) gold=... gems=...` (crédito) e `Grand Realm result window opened` (tela); ver [ACTIVITIES_SUMMARY_V3_0](docs/testing/ACTIVITIES_SUMMARY_V3_0.md). |
| Vitória contada como derrota, ou corrida presa no trecho inicial, "Fase 1/10" | Pista da Home de outro capítulo: log `Home track at …: built=… selected=…`; ver [CHAPTER_TRACK_V3_1](docs/testing/CHAPTER_TRACK_V3_1.md). |
| Capítulo não avança | `fight_won`, `persist_local_clear`, `MaxRegion`, `refresh_local_regions`. |
| Revive deixa tela escura ou sem input | Ordem de `OnResurgenceSucceed` e da coroutine original; não fechar só a UI. |
| Item ganho só aparece depois de comprar na Loja | Reconciliação por `OnItemInit` (resolvida na v129; ver [COMBAT_INVENTORY_V129](docs/testing/COMBAT_INVENTORY_V129.md)). |

Quando faltar informação, fazer uma pergunta curta e específica e continuar o que não depende dela.

## Build normal atual

### Build normal v3.2.0 — compilada e assinada; o arquivo final ainda não foi instalado

`v3.2.0`: tudo desde a v3.1.0. Dois heróis novos, o Arqueiro do Bosque ([HERO_ROBIN](docs/testing/HERO_ROBIN.md)) e o Mago das Sombras ([HERO_MAGE](docs/testing/HERO_MAGE.md)); fila de heróis que arrasta para o lado; correção da pista errada ao trocar de capítulo ([CHAPTER_TRACK_V3_1](docs/testing/CHAPTER_TRACK_V3_1.md)); as oito armas Celestiais na lista de níveis de fusão ([PRIMORDIAL](docs/testing/PRIMORDIAL.md)). Commit `4f2a411`, gerada por `new-normal-build.ps1`. Notas em [v3.2.0](docs/releases/v3.2.0.md).

- APK `build/kinja-run-offline-v3.2.0.apk`, SHA-256 `9AFFC8A09A6654652AA5F8F09BE4444CBB9C52111F1D491BA442EA58A5F5654B`.
- `libkinjaoffline.so` SHA-256 `50032B7F629FF459FEFA14F71BEFB20225275D632DC293C05F3C0F5F2C463C40`, igual à do APK.
- Os 19 testes de host passaram, com os C++ no emulador. O usuário testou a `v3.1.0-lab-mage4`, que só difere no número da versão, e relatou que passou, sem detalhes por item.
- Versões até a v3.1.0 recusam um backup com os heróis novos.

### Build normal v3.1.0 — compilada e assinada; testada pelo usuário (relato) (substituída por v3.2.0)

`v3.1.0`: tudo desde a v3.0.0. Primordial vira Celestial, com visual de cristal; especiais em todos os modos e recarga de 15 s nas armas de combo; baús 3D e Baú de Equipamentos sem itens inúteis e com mais cinco peças; Pactos na fileira da Home, a partir do Capítulo 5; ganhos no resultado do Grande Reino; modificadores do Desafio Diário por dificuldade. Commit `76b4125`, gerada por `new-normal-build.ps1`. Notas em [v3.1.0](docs/releases/v3.1.0.md).

- APK `build/kinja-run-offline-v3.1.0.apk`, SHA-256 `465027444B35B276EB36A871DF98F177AE7B34647D7DA8E7E7964D8F6C784E02`.
- `libkinjaoffline.so` SHA-256 `31A1031598D4282A17414A29E75C04031DC9DE5E4D69E2006D6B3424BFCB7462`, igual à do APK.
- `BackupStoreTest` passou; nesta build os testes C++ só foram COMPILADOS (BlueStacks fechado). Os 17 rodaram e passaram na `v3.0.0-lab-homerow2`, que só difere no número da versão. O usuário testou a `v3.0.0-lab-celestial6` e relatou tudo certo; a fileira da Home e os Pactos no Capítulo 5 o agente viu no BlueStacks, em pacote de teste. O usuário testou a build e relatou tudo funcional, sem detalhes por item. Limites de cada item nos relatórios.

### Build normal v3.0.0 — compilada, assinada e jogada no BlueStacks em pacote de teste; testada pelo usuário em celular físico (relato) (substituída por v3.1.0)

`v3.0.0`: expansão sobre a v2.6.1, que não chegou a ser publicada no GitHub. Entra o nível Primordial ([PRIMORDIAL](docs/testing/PRIMORDIAL.md), [PRIMORDIAL_BALANCE](docs/development/PRIMORDIAL_BALANCE.md)); as correções da v2.6.1 vão junto. Commit `423fcac`, gerada por `new-normal-build.ps1`. Notas em [v3.0.0](docs/releases/v3.0.0.md).

- APK `build/kinja-run-offline-v3.0.0.apk`, SHA-256 `196CE24C0C8BC03FA2730C4434A22FC51190D9B288149D1C6243C270AE39AB7C`.
- `libkinjaoffline.so` SHA-256 `3D5CA8994CC6FA8C3D2F51E9CD8C2161F61EA94221C1A94DD4849D8A676704EA`, igual à do APK.
- `BackupStoreTest` passou; os testes C++ só COMPILADOS. O agente não instalou o APK final; o usuário relatou o teste em celular físico, sem detalhes por sistema. No BlueStacks, o mesmo código rodou no pacote `com.habby.kinjarun.offline.rc` (fusão, telas em inglês, partidas nos capítulos 30 e 60, atualização por cima da v2.6.1).

### Build normal v2.6.1 — compilada e assinada; correções validadas pelo usuário nas builds de laboratório (substituída por v3.0.0)

`v2.6.1`: bugfix sobre a v2.6.0. (1) Baús do Boss Infinito na tela de resultado ([ENDLESS_BOSS_CHESTS_V2_6](docs/testing/ENDLESS_BOSS_CHESTS_V2_6.md)); (2) cortina que esconde a tela HTML anterior na troca ([OVERLAY_CURTAIN_V2_6](docs/testing/OVERLAY_CURTAIN_V2_6.md)). Commit `b21f9f9`, gerada por `new-normal-build.ps1`. Notas em [v2.6.1](docs/releases/v2.6.1.md).

- APK `build/kinja-run-offline-v2.6.1.apk`, SHA-256 `744E23CC04FF396C99EA59403DA44AE7305F54BD8E7C0BB6621E62848389FEF2`.
- `libkinjaoffline.so` SHA-256 `114498069F70E7BF48214F928F05D0174E719AB8DF0DEFB0AEB0408A383A628C`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou; 14 testes C++ só COMPILADOS. O APK final `v2.6.1` não foi instalado pelo agente; o usuário aprovou as correções na `v2.6.0-lab-boss1` e na `v2.6.0-lab-curtain1`, que só diferem dele no número da versão (a primeira também não tem a cortina). `clean-builds.ps1 -KeepBuildId v2.6.1` executado.

### Build normal v2.6.0 — compilada e assinada; modos e fluxos validados pelo usuário nas builds de laboratório (substituída por v2.6.1)

`v2.6.0`: implementa **5 modos offline de Atividades e Reinos Secretos** em um hub HTML unificado (`assets/ui/activities.html`, 16 idiomas, artes originais 1.9.1 e 39 mapas `sec_Land_101`–`139.webp`, modal animado de abertura de baús e banner pós-partida `lastRun`), interceptando todos os acessos da Home (`OnClickActivityPage`/`OnClickActivity`/`DoStart`) e retornando limpo para a Home (`UIMainPanel.SelectMainTab(2)` + limpeza de painéis órfãos em `GameSceneManager.Exit`) sem sobrepor recompensas nativas: (1) **Confronto Sushi de Baiacu** (`1002`, 2/dia, ouro `60 + cap×4` por abate sem teto, 5 pergaminhos a cada 25 abates ciclando `20001`–`20006` sem teto, roletar buff por 80 gemas); (2) **Boss Infinito** (`2001`, ter/qui/sáb/dom, 2/dia); (3) **Desafio Diário** (`3001`, Cap. 15+, 2 grátis + 1 por 100 gemas, 3 dificuldades travadas após 1ª entrada, 4 buffs diários, 3 baús nos estágios 2/5/11); (4) **Reino Secreto / Santuário da Coragem** (`101`–`130`, 30 fases com 3 estrelas e 3 baús permanentes); (5) **Grande Reino Secreto** (`201`–`220`, Cap. 5+, buffs diários e bônus in-run traduzidos com sprites reais em `pause.html`). Pause HTML (`pause.html`) e Morte/Revive HTML (`death.html`) ativos em todos os 5 modos (sem capítulo da campanha no subtítulo). Merge `cbd6cde`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado original conferido. Notas do release em [docs/releases/v2.6.0.md](docs/releases/v2.6.0.md).

- APK `build/kinja-run-offline-v2.6.0.apk`, SHA-256 `A850640ACB137D1D5625F397B0B66207D799B87E487E179436DC34E00AEABBCF`.
- `libkinjaoffline.so` SHA-256 `3C6F69968531DDE954A285D3D3A0332AE9046084343098DE4ED0EB6511A13EA7`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (`2.634` asserções, `82` cenários, `41` pontos); 14 testes C++ (incluindo `activity_modes_test` e `secret_modes_test`) só COMPILADOS (NDK x86_64). O APK final `v2.6.0` não foi instalado pelo agente; os 5 modos, o hub HTML, o pause/revive e os retornos limpos foram validados pelo usuário nas builds `v2.6.0-lab-html1`–`v2.6.0-lab-html19`. `clean-builds.ps1 -KeepBuildId v2.6.0` executado.

### Build normal v2.5.1 — compilada e assinada; correções validadas pelo usuário nas builds de laboratório (substituída por v2.6.0)

`v2.5.1`: release de correções de bugs pós-`v2.5.0` + contador permanente de Tempo de Jogo na tela de Backup — (1) hook #59 `UIManager.ClickBack` (`0x125f780`) para o botão Voltar do Android abrir `pause.html` em combate e hook #60 `GameSceneManager.OnNetworkStateChange` (`0x2694170`) neutralizado offline; (2) correção da assinatura `TalentManager.CheckTalentActActive(TalentAct)` em `death_runtime.h` para o 3º revive da árvore de talentos contar e abrir em `death.html`; (3) `persist_local_equipment_wear` passa a chamar `EquipManager.OnWearEquip(EquipPart, int)` para permitir desequipar (`uid == 0`); (4) sincronização automática dos 8 talentos de estrela de cada herói (`HeroTalent` via `HeroTalentCfg`) no boot, aquisição e subida de estrela (`hero_offline.h`, `seed_heroes.json`, `make_god_save.py`); (5) contador permanente `PlayTimeSec` em `challenges_state.json` (retrocompatível em `BackupStore.java`, ligado a `onResume`/`onPause`) exibido em horas inteiras (`Nh`) nos 16 idiomas em `backup.html`. Commit `0f7da73`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado original conferido. Notas do release em [docs/releases/v2.5.1.md](docs/releases/v2.5.1.md).

- APK `build/kinja-run-offline-v2.5.1.apk`, SHA-256 `C305CF7DE265E507E51C7B89B248554254361E991C7AC128E8A2B40F1C967F92`.
- `libkinjaoffline.so` SHA-256 `7AC0DFBABED8D17A808BDFE571D83760743CF395D415A5EA6A643C59124413E8`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (`2.450` asserções, `82` cenários, `41` pontos); 12 testes C++ só COMPILADOS (NDK x86_64). O APK final `v2.5.1` não foi instalado pelo agente; as correções de Voltar, 3º revive, desequipar e Raise Stars foram validadas pelo usuário nas builds `v2.5.1-lab-back*` e o formato em horas do Tempo de Jogo foi ajustado após teste de `v2.5.1-lab-playtime`.

### Build normal v2.5.0 — compilada e assinada; funcionalidades validadas pelo usuário nas builds de laboratório (substituída por v2.5.1)

`v2.5.0`: reúne a Nova Loja e abertura animada de baús em HTML (`chest_open.js` + GSAP local, novos sprites e nomes nos 16 idiomas; [HTML_CHESTS_PAUSE_V2_5](docs/testing/HTML_CHESTS_PAUSE_V2_5.md)), pausa da partida em HTML (`pause.html` com cartas de habilidade originais, Pactos e ajustes ao vivo), tela de morte/ressurreição em HTML (`death.html`, hook `GameSceneManager.OnHeroDie` #58 e correção do pause pós-revive; [HTML_DEATH_V2_5](docs/testing/HTML_DEATH_V2_5.md)), balanceamento completo de pergaminhos (`20001`–`20006`: correção do *pity* Caps. 10+, piso garantido na vitória `+1` a `+6`/tipo, consolação na derrota no boss, HangUp conservador `+1` a `+5`/tipo por 6 h e pacotes nas tarefas diárias + bônus 3/3; [COMBAT_SCROLLS_V2_5](docs/testing/COMBAT_SCROLLS_V2_5.md)) e integração dos Pactos em Desafios e Conquistas (+3 diárias → 42, +4 famílias / 17 tiers → 237 conquistas, com retrocompatibilidade de backup). Commit `8cb288f`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado original conferido. Notas do release em [docs/releases/v2.5.0.md](docs/releases/v2.5.0.md).

- APK `build/kinja-run-offline-v2.5.0.apk`, SHA-256 `74897B16FB6C93D97FD53569D4E19EBF70A318E6C88228D22F7BE2D26DBE2E74`.
- `libkinjaoffline.so` SHA-256 `35725045CC03D83D76416DBE788149BAE1BC2B552B972D57CDED46A5934F38FD`, igual à do APK.
- Avisos habituais (`unused parameter 'equipment_rewards'`, 2 `unused function` em `backup_ui.h`, 69 `META-INF`); `BackupStoreTest` passou (`2.450` asserções, `82` cenários, `41` pontos); 12 testes C++ (incluindo `combat_scrolls_test` e `ui_payloads_test`) só COMPILADOS (NDK x86_64). O APK final `v2.5.0` não foi instalado pelo agente; todas as alterações foram validadas pelo usuário no aparelho nas builds de laboratório equivalentes.

### Build normal v2.4.18 — instalada e aprovada pelo usuário; publicada como release (substituída por v2.5.0)

`v2.4.18`: altura da fileira de pílulas do resultado medida no pai do cartão (sem a escala animada), base da faixa lida do `imgSectionBg` e folga mínima de 6 unidades. Commit `f0bee79`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado original conferido.

- APK `build/kinja-run-offline-v2.4.18.apk`, SHA-256 `6EFD85DDD0B1E2A72D77CD86083074001F74012366D89DF709C4ED1E813EDF41`.
- `libkinjaoffline.so` SHA-256 `5A2014C08C65EEE377556E081EAF12E5E5DF52838950CA2906292F2B6F6987DC`, igual à do APK.
- Avisos habituais; testes de host sem falha. Sem instalação.

### Build normal v2.4.17 — instalada pelo usuário (fileira centralizada, encostando nos cartões), substituída por v2.4.18

`v2.4.17`: fileira de pílulas dos Pactos no resultado como filha de `Centent`, com o topo do cartão de ouro convertido por `TransformPoint`/`InverseTransformPoint`. Commit `8275b58`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado original conferido.

- APK `build/kinja-run-offline-v2.4.17.apk`, SHA-256 `074B3BA431F9789FA7DE2DDA5BEBE3EE4FFE5327DC2594A36C61B717BFAE20C4`.
- `libkinjaoffline.so` SHA-256 `E3FFCD75554CFF0515A6E7F133A0C224EF85585B359996B04418794BC477E2FB`, igual à do APK.
- Avisos habituais; testes de host sem falha. Sem instalação.

### Build normal v2.4.16 — instalada pelo usuário (nome "Pactos" aprovado na Home; fileira fora do lugar), substituída por v2.4.17

`v2.4.16`: pílulas dos Pactos no resultado numa fileira acima dos cartões (até 3, com o ícone do item) e nome "Pactos" na Home e no modal nos 16 idiomas. Commit `0e00dc0`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado original conferido.

- APK `build/kinja-run-offline-v2.4.16.apk`, SHA-256 `2A345BC97F5FCF2B6DAE60DCA1CA5C6DC1BDD1417D72F5D0AA338410DA934C58`.
- `libkinjaoffline.so` SHA-256 `8825147931994C7A499F767D4338F385076DEA2472C956A4FB443BD13EF984DD`, igual à do APK.
- Avisos habituais; testes de host sem falha. Sem instalação. Atualiza por cima de v2.4.11–v2.4.15 e de v2.4.8 ou anterior.

### Build normal v2.4.15 — instalada pelo usuário (badge dos Desafios aprovado; pílulas sobrepostas), substituída por v2.4.16

`v2.4.15`: junta as pílulas de EXP e fragmentos do Hardcore na tela de resultado (v2.4.14) e o badge da aba Desafios igual ao das outras abas (cópia do `point` `red_point_new` da aba Loja). Commits `bd58b7a`–`b88570c`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado original conferido.

- APK `build/kinja-run-offline-v2.4.15.apk`, SHA-256 `0B8A80190D57102DD737BB8D09130CE3EDDD7430D1859B42DCA61202070E54F3`.
- `libkinjaoffline.so` SHA-256 `716C1A27FD50DE174818FCFA22301209AAB6049B2EC5F7786FA651D22CFFA384`, igual à do APK.
- Avisos habituais; testes de host sem falha. Sem instalação. Atualiza por cima de v2.4.11–v2.4.13 e de v2.4.8 ou anterior.

### Build normal v2.4.14 — compilada e assinada, não instalada (substituída por v2.4.15 antes de ir ao aparelho)

`v2.4.14`: pílulas de EXP e fragmentos do Hardcore na tela de resultado (`bd58b7a`). APK `DC6CAA600EE14DE012D2F8A31D772A225010A348376336D728CE62816881A8FB`, `.so` `36F203F631354C6295DE8026A5EB66C8E7E556AD20A3CF2515935D059EEDF401`, certificado original conferido.

### Build normal v2.4.13 — instalada pelo usuário (pílula do ouro vista), substituída

`v2.4.13`: ouro vindo dos Pactos na tela de resultado (hooks `UINewFightResult.RefreshPage` `0x10b0468` e `DoUpdate` `0x10b1b10`; pílula "[ícone] +N" sob o cartão de ouro). Commit `ed095b4`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado original conferido.

- APK `build/kinja-run-offline-v2.4.13.apk`, SHA-256 `2332CC9045421FA27935E18047AAE3E908E1F478AD98123CF995D2982D03A05B`.
- `libkinjaoffline.so` SHA-256 `35DBD13EA71818EE125EC814C45D395B8E134EDE7986AA4D3D5F5CCAAE6A5F4F`, igual à do APK.
- Avisos habituais; testes de host sem falha. Sem instalação. Atualiza por cima de v2.4.11/v2.4.12 e de v2.4.8 ou anterior.

### Build normal v2.4.12 — instalada pelo usuário (selo da partida aprovado), substituída por v2.4.13

`v2.4.12`: v2.4.11 com o fundo do selo dos Pactos na partida alargado para 195×53 (cobre o "+"). Commit `32f867d`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado original `7508ca8d…a75b3f` conferido.

- APK `build/kinja-run-offline-v2.4.12.apk`, SHA-256 `163192F30A3E2DD1BC5B069BF61A913F6934D0B9634DB61ADF928A1849D9369D`.
- `libkinjaoffline.so` SHA-256 `6A49FE77C3ABA30CE0100F2C9F8643DF7FD876CC40FA384E6181DF337E3F8D43`, igual à do APK.
- Avisos habituais; testes de host sem falha. Sem instalação. Atualiza por cima de v2.4.11 e de v2.4.8 ou anterior.

### Build normal v2.4.11 — instalada pelo usuário (selo aprovado, "+" fora do fundo), substituída por v2.4.12

`v2.4.11`: **volta à chave original** (certificado `7508ca8d…a75b3f`, recuperada) e selo dos Pactos na partida com os dígitos do próprio contador de moedas (`ui/pacts_pct_<N>.png`). Inclui o novo `icon_challenges.png` e o Save God Mod atualizado pelo usuário. Commits `2d757bb`–`ebe4b10`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 43 arquivos em `assets/ui/` (15 `pacts_pct_*`), certificado original conferido.

- APK `build/kinja-run-offline-v2.4.11.apk`, SHA-256 `969332F28EFA1EBFEE8AFCD5547205B09A90FDCB592DDA0BE3F83FA23990C9D0`.
- `libkinjaoffline.so` SHA-256 `873DD33C497A8C8E3930D4AB7DA2D308D5DD7A19AE3DF8D8C35FBF6C6AD0FFE8`, igual à do APK.
- Avisos habituais; testes de host sem falha. Sem instalação. Atualiza por cima de v2.4.8 ou anterior; sobre v2.4.9/v2.4.10 (chave temporária) exige Backup, desinstalar, instalar e importar.

### Build normal v2.4.10 — instalada pelo usuário (chave temporária), substituída por v2.4.11

`v2.4.10`: selo dos Pactos na partida só com widgets NGUI (fundo `ui/pacts_hud_bg.png` gerado do sprite `tips_bg3`, ícone dos Pactos e "+145%" na fonte das moedas). Primeira build com o checkout autossuficiente (toolchain, NDK, APK original e chave dentro do repositório). Commit `eff12aa`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 28 arquivos em `assets/ui/` (com `pacts_hud_bg.png`), certificado novo conferido.

- APK `build/kinja-run-offline-v2.4.10.apk`, SHA-256 `E5E55C4AC63C0AF575DEF6C15814771D0EEA16C2830A472402CE208F42F91123`.
- `libkinjaoffline.so` SHA-256 `05F9E02E4E6921F7F4A832567FE08124F92058C7A085EF3D0134BF52063410C4`, igual à do APK.
- Avisos habituais; testes de host sem falha. Sem instalação. Atualiza por cima da v2.4.9 (mesma chave).

### Build normal v2.4.9 — instalada pelo usuário (chave nova; selo só com o ícone), substituída por v2.4.10

`v2.4.9`: selo dos Pactos na partida como clone do contador de moedas (`94c247e`) e **chave de laboratório nova** (`03eecf1`, certificado `94a7c2c0…338cdc`). Quem tem uma build anterior precisa exportar o Backup, desinstalar, instalar a v2.4.9 e importar; as seguintes voltam a atualizar por cima. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado novo conferido.

- APK `build/kinja-run-offline-v2.4.9.apk`, SHA-256 `100A53488CF3BF97EFF0F87EA429FD122C18D6FC410731B9FD257DE1FE9B5357`.
- `libkinjaoffline.so` SHA-256 `DACD7156B94F0DB5A1F3E67719C70AF7D75BE14E89962BA607336D0C861323C6`, igual à do APK.
- Avisos habituais; testes de host sem falha. Backup do usuário (`Kinja-Run-20261217-183152.kinjabak`, 14 arquivos) aceito pelo `BackupStore.decode`. Sem instalação.

### Build normal v2.4.8 — compilada e assinada (chave anterior), substituída por v2.4.9

`v2.4.8`: v2.4.7 com o selo dos Pactos na partida mostrando só o bônus ("+145%") na fonte das moedas (`supercell_num`). Commit `a387aac`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado conferido.

- APK `build/kinja-run-offline-v2.4.8.apk`, SHA-256 `0F8A1424758753808C2810DF7AAF0CB44613F3B52FC93E8512E5AB70BA2B9474`.
- `libkinjaoffline.so` SHA-256 `6E83B70D875A70FD4388F9468CC73F7B9DF0515D93598EB2874F75BE6BA3789A`, igual à do APK.
- Avisos habituais; testes de host sem falha (`BackupStoreTest` passou; testes C++ só COMPILADOS). Sem instalação.

### Build normal v2.4.7 — compilada e assinada, substituída por v2.4.8

`v2.4.7`: v2.4.6 mais a correção visual do selo dos Pactos na partida: o fundo `tips_bg3` clonado recebe de volta a escala do `SpriteRenderer` (75×54, x proporcional à largura do texto), ícone do tamanho da moeda (46×52) e texto 28 afastado do ícone. Commit `d1c90c6`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado conferido.

- APK `build/kinja-run-offline-v2.4.7.apk`, SHA-256 `29CDBF69B458C943DF944D6C14D3FFEB9D99E6C96A847C9B033320CD443A7F2F`.
- `libkinjaoffline.so` SHA-256 `73B3FB66B3DFE82C5ABD6E8FABDFB45C0FAEA3F8139C759DFB9441F65AFBB0EF`, igual à do APK.
- Avisos habituais; testes de host sem falha (`BackupStoreTest` passou; testes C++ só COMPILADOS). Sem instalação.

### Build normal v2.4.6 — instalada pelo usuário (selo sem fundo), substituída por v2.4.7

`v2.4.6`: v2.4.5 mais o selo dos Pactos na partida no desenho do contador de moedas (`OfflinePacts.FightBadge`: fundo `tips_bg3` clonado de `imgCoinBg`, ícone dos Pactos no lugar da moeda, texto "2 Pactos +55%"), no lugar da lista de nomes. Commit `f1e39f0`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado conferido.

- APK `build/kinja-run-offline-v2.4.6.apk`, SHA-256 `C6C64FA5CDDF98D5C2468CFA840085E4069878F4292245569C3D499F76BB7228`.
- `libkinjaoffline.so` SHA-256 `65589E53419C0134951D0BAC1AF908FC1DE6D399C7AE4135C5740FB5833DCCA6`, igual à do APK.
- Avisos habituais; testes de host sem falha (`BackupStoreTest` passou; testes C++ só COMPILADOS). Sem instalação. Em aberto: travamento no fim do Capítulo 1 com o Save God Mod (PACTS_V2_4).

### Build normal v2.4.5 — instalada e aprovada pelo usuário, substituída por v2.4.6

`v2.4.5`: v2.4.4 mais o selo do ícone dos Pactos na Home redesenhado na troca de idioma das Configurações (ação 304 chama `pacts_rt::refresh_home_badge()`). Commit `c70d14c`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado conferido.

- APK `build/kinja-run-offline-v2.4.5.apk`, SHA-256 `5A53E68A88C8274A3CDFF9523DFE72BF1B348738428206F86C8E3C7DF12DC6E5`.
- `libkinjaoffline.so` SHA-256 `7969664CA7DF263D93749A439FBC003D30E9F80E46E0A2295A5F4C1E67997163`, igual à do APK.
- Avisos habituais; testes de host sem falha (`BackupStoreTest` passou; testes C++ só COMPILADOS). Sem instalação.

### Build normal v2.4.4 — instalada pelo usuário (roteiro da Fase 2 aprovado), substituída por v2.4.5

`v2.4.4`: **Pactos de Punição, Fase 2** ([PACTS_V2_4](docs/testing/PACTS_V2_4.md), "Fase 2"): hook novo `UIFightPanel.DoOpen` (`0x27b1594`) com a lista dos Pactos ativos sob o contador de moedas da partida (estrela, título "2 Pactos +55%" e um Pacto por linha; Fúria com o bônus vivo), redesenhada em EnterFight, abates, golpe que quebra a Fúria e revive que tira o Hardcore. Commits `9a8956e`–`1908749`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado conferido.

- APK `build/kinja-run-offline-v2.4.4.apk`, SHA-256 `72EF8204C49CDD60F2B2D497B8A76CDC2ABF870EA1EE87812C17020AA83DE697`.
- `libkinjaoffline.so` SHA-256 `82A16C1AD678E3421252AC478C6DBABBF005A9F1AFD09ED685FB6ABA8A3F671B`, igual à do APK.
- Avisos habituais; testes de host sem falha (`BackupStoreTest` passou; testes C++, incluindo os novos de `pact_hud_text`, só COMPILADOS). Sem instalação: a lista da partida não foi vista no aparelho.

### Build normal v2.4.3 — instalada pelo usuário, substituída por v2.4.4

`v2.4.3`: v2.4.2 mais ajustes do teste em aparelho da v2.4.2 ([PACTS_V2_4](docs/testing/PACTS_V2_4.md)): botão dos Pactos como ícone lateral (76×85, filho de `Content/Page/Main/Top` no primeiro slot de `leftIconGrid`, `(-282, -408)`, fora do grid) com selo tamanho 20; aviso do Hardcore no revive com pivô e alinhamento centralizados (540×100, tamanho 38). Commit `16db7fe`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado conferido.

- APK `build/kinja-run-offline-v2.4.3.apk`, SHA-256 `6C6ABF8BB3C8E7EE02AAAF9108C4C9AC05EC6DC0CF50A7881C6A01AE24401EE3`.
- `libkinjaoffline.so` SHA-256 `0980C4937F6F132377B1EA281A83EA8EAD8661784797045D882039D3EDE65916`, igual à do APK.
- Avisos habituais; testes de host sem falha (`BackupStoreTest` passou; testes C++ só COMPILADOS). Sem instalação.

### Build normal v2.4.2 — instalada pelo usuário, substituída por v2.4.3

`v2.4.2`: v2.4.1 mais ajustes do teste em aparelho da v2.4.1 ([PACTS_V2_4](docs/testing/PACTS_V2_4.md), "Observado no aparelho"): botão dos Pactos menor (96×108) em `(-240, 440)`, acima da seta esquerda de capítulo, com selo que encolhe (`ShrinkContent`); aviso vermelho do Hardcore (`OfflinePacts.HardcoreNote`, 16 idiomas) no espaço dos botões escondidos do painel de revive, que some e reativa o Reviver numa partida normal. Commits `9b2a1d6`–`6c7f531`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 27 arquivos em `assets/ui/`, certificado conferido.

- APK `build/kinja-run-offline-v2.4.2.apk`, SHA-256 `EE3919358DF08361D5D6AB0F63546B22ED076E11581215252392C5F09720EFF7`.
- `libkinjaoffline.so` SHA-256 `B631B98C7E2550C2A69BDC814DDA75FCD70F4D30555D8ED12A929350059BC4EB`, igual à do APK.
- Avisos habituais; testes de host sem falha (`BackupStoreTest` passou; testes C++ só COMPILADOS). Sem instalação: posição do botão e aviso do Hardcore ainda não vistos no aparelho.

### Build normal v2.4.1 — instalada pelo usuário, substituída por v2.4.2

`v2.4.1`: v2.4.0 mais ajustes de tela ([PACTS_V2_4](docs/testing/PACTS_V2_4.md), seção "Ajustes de tela"): modal dos Pactos sem ícone no cabeçalho, subtítulo "Sele pactos e aumente os ganhos" (16 idiomas), ícone dos Pactos nas linhas, bônus em lista (ouro/EXP em cima, fragmentos embaixo), sem botão Fechar no rodapé; botão de fechar com o sprite `new_guanbi` (`icon_close.png`) em Pactos, Backup, Configurações e Probabilidades da Loja. Commits `761e576`–`6119424`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 27 arquivos em `assets/ui/` (com `icon_close.png`, `icon_pacts.png` e `pacts.html` conferidos no APK), certificado conferido.

- APK `build/kinja-run-offline-v2.4.1.apk`, SHA-256 `C56949577F41B026EB17B2A10D913AAFBBCA863104E7335B0560CB03DEB859C5`.
- `libkinjaoffline.so` SHA-256 `9D70F3458EF001B7593382F7B2F9D5E0DE5E91621A673DEE272FDB82EBA4A5E7`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.450 asserções); 10 testes C++ só COMPILADOS. Telas conferidas só no navegador interno. Sem instalação nem jogo.

### Build normal v2.4.0 — compilada e assinada, não instalada (substituída por v2.4.1)

`v2.4.0`: **Pactos de Punição, Fase 1** ([PACTS_V2_4](docs/testing/PACTS_V2_4.md)): 5 Pactos (Hardcore, Canhão de Vidro, Inimigos Blindados, Golpe Brutal, Fúria) aplicados nos hooks de dano existentes, bônus somado só em vitória sobre ouro/EXP de combate (inclui abate tardio), +2 fragmentos no Hardcore e revive escondido, janela de capítulos `[max(1, fronteira−1), fronteira]` com bloqueio do Jogar e do chefe (hook novo `UIMainPanel.OnClickFightForBoss` `0xfda1a0`), botão com ícone ao lado do Jogar, modal `assets/ui/pacts.html` (16 idiomas) e `pacts_state.json` opcional no Backup. Inclui também o subtítulo do Backup sem "offline" (`2dfd9a8`). Commits `2dfd9a8`–`6dddaa3`, com revisão independente de dois agentes e correções. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 26 arquivos em `assets/ui/` (com `pacts.html` e `icon_pacts.png` conferidos no APK), certificado conferido.

- APK `build/kinja-run-offline-v2.4.0.apk`, SHA-256 `A08F318475B00FA2BEF1D3714C76D849DA65CF4E622059D9CD6A71BA289DEB9A`.
- `libkinjaoffline.so` SHA-256 `268B234E332B6437087206DCE9F7B9A7A6E5D0A9B61F46E6CD7A70A43BA7C1A9`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.450 asserções); 10 testes C++ (incluindo `pacts_test`) só COMPILADOS. Sem instalação nem jogo: roteiro de aparelho em PACTS_V2_4.

### Build normal v2.3.9 — compilada e assinada, não instalada (substituída por v2.4.0)

`v2.3.9`: a verificação de atualização no GitHub (`OfflineActivity.checkGithubUpdateAsync`) passa a rodar **a cada início do processo do jogo**, sem o cache de 12 h que deixava o banner do Backup vazio; o popup "Nova versão" fica adiado 24 h por tag após **Depois**/Voltar (`later_tag`/`later_ms`), e **Ignorar** continua permanente, commit `6a7d043`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 24 arquivos em `assets/ui/`, certificado conferido.

- APK `build/kinja-run-offline-v2.3.9.apk`, SHA-256 `EAE5445845D20E894C9E18E27B60AB9A28BE4FB823FB38B20EE05087775A14A5`.
- `libkinjaoffline.so` SHA-256 `249869D27FF77F643D68DA5D2EA0239EF99D504A4152C7050DE8D6C9F445BCDB`, igual à do APK.
- Avisos habituais (mais `unused function` em `backup_ui.h`, arquivo não alterado); `BackupStoreTest` passou (2.342 asserções); 9 testes C++ só COMPILADOS. Sem instalação nem jogo: consulta, banner e adiamento do popup não observados em aparelho.

### Build normal v2.3.8 — compilada e assinada, não instalada (substituída por v2.3.9)

`v2.3.8`: incorpora a **fonte original da interface 1.9.1** (`Alibaba PuHuiTi 2.0 95 ExtraBold`, extraída de `clientgameobjects0.ht` e otimizada para um subset WOFF2 de 40,6 KB em `assets/ui/kinja_ui.woff2`) nas 4 telas HTML (`shop.html`, `challenges.html`, `backup.html`, `settings.html`) via `@font-face` (`'KinjaUI'`, com fallback nativo do sistema para CJK, coreano, tailandês e árabe) e atualiza a documentação em `DESIGN_SYSTEM.md` e `README.md`, commits `1acc064`–`658e71b`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 24 arquivos em `assets/ui/`, certificado conferido.

- APK `build/kinja-run-offline-v2.3.8.apk`, SHA-256 `27A5B6ADD212A8743E85AF232BF258F3BBFAC3ECC18EC28F07918596E9ABD4CC`.
- `libkinjaoffline.so` SHA-256 `CE12E14B5A62B99D94F6C87CC6060E4C7D4565CC35664125AD700D627688F0B5`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.342 asserções); 9 testes C++ (incluindo `challenges_test`) só COMPILADOS. Sem instalação nem jogo.

### Build normal v2.3.7 — compilada e assinada, não instalada (substituída por v2.3.8)

`v2.3.7`: simplifica a tela de **Backup** (`backup.html`: remove a nota técnica SHA-256 e `"Formato v2 · Inclui Desafios"`, centralizando o selo `"Offline v2.3.7"` no rodapé), substitui os 4 ícones SVG dos cartões de **Desafios e Conquistas** (`challenges.html`) pelos sprites originais 1.9.1 extraídos de `atlascommon_gallery.html` (`sword` → `icon_sword.png`, `paihang` → `icon_shield.png`, `icon_achieve_1` → `icon_crown.png`, `lv` → `icon_star.png`), e versiona a galeria de sprites em `docs/development/atlascommon_gallery.html`, commits `3de1b02`–`b15303b`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 23 arquivos em `assets/ui/`, certificado conferido.

- APK `build/kinja-run-offline-v2.3.7.apk`, SHA-256 `A47FA92B295E3FA26812F04538F7A07AD914A80E11961A8C0322931E5BB5F188`.
- `libkinjaoffline.so` SHA-256 `F3DA1CDFD1879D1608878488A8CC3F03D521CE0A2AE2828981518C2919C0A0F0`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.342 asserções); 9 testes C++ (incluindo `challenges_test`) só COMPILADOS. Sem instalação nem jogo.

### Build normal v2.3.6 — validada pelo usuário no aparelho (relato: 100% funcional, WebView muito mais leve no Xiaomi 12T)

`v2.3.6`: reverte a tela de carregamento customizada (`splash_offline.jpg`, commit `67cb340`) voltando ao loading original da 1.9.1, mantém a troca de idioma ao vivo em 100% da UI Unity nativa (`d8d45fa`), adiciona **tradução completa dos 16 idiomas em Desafios e Conquistas** (`assets/ui/challenges_i18n.js` cobrindo toda a interface + os 39 desafios diários + as 50 famílias de conquistas + RTL para árabe, alimentado por `langIdx` em `challenges.h` / `challenges_runtime.h`), e aplica **otimização de desempenho do `WebView`** sem reduzir qualidade visual (`OfflineActivity.java`: fundo opaco `#1E337A` nas abas de tela cheia Loja/Desafios, transparente apenas nos modais Backup/Configurações, `LAYER_TYPE_HARDWARE` e `FLAG_HARDWARE_ACCELERATED`), commits `67cb340`–`0b83aea`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 19 arquivos em `assets/ui/`, certificado conferido.

- APK `build/kinja-run-offline-v2.3.6.apk`, SHA-256 `9C62DAE6C2BB51C52885D308F8CFAFF6E66DC48B584BF6DAF95F4E06B1850049`.
- `libkinjaoffline.so` SHA-256 `364061DF8167BF618F62A15A6A2FAC58320BAD5360F7DD51FF3B23AF69B3442D`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.342 asserções); 9 testes C++ (incluindo `challenges_test`) só COMPILADOS. Sem instalação nem jogo.

### Build normal v2.3.5 — instalada pelo usuário (relato: troca de idioma ao vivo OK; splash customizada revertida em v2.3.6)

`v2.3.5`: corrige a **troca de idioma ao vivo** em toda a interface Unity nativa (não apenas nas páginas HTML) reproduzindo o fluxo completo de `LanguageBtnItem.OnClickLanguage` (`0x280FBD4`) em `challenges_runtime.h` (`refresh_all_ui_labels_for_language` via `UnityEngine.Object.FindObjectsOfType(typeof(UILabel), true)` + `UIFontCarrier.UpdateFontWithLanguage` + `Util.ToTrans(mLanguageKey)` + eventos `ChangeLanguage`/`OnGetRandomShopList` + `backup_ui::initialize`), e substitui a **tela de carregamento inicial** pela arte customizada **Kinja Run Offline** (`assets/ui/splash_offline.jpg` exibida em `OfflineActivity.showStartupSplash()` com fade-out automático em `UIMainPanel.DoOpen` via JNI `dismissSplash()`, fallback pós-`bootstrapComplete` e reciclagem imediata do bitmap), commits `d8d45fa`–`a8bbcb2`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 19 arquivos em `assets/ui/`, certificado conferido.

- APK `build/kinja-run-offline-v2.3.5.apk`, SHA-256 `5A875E34770916092230B4253A6AE2C4E680F59F749E3E4E2450E8E2E13DEDB6`.
- `libkinjaoffline.so` SHA-256 `8230C3EA16F4A5D4BB8F66F50AC0AB4EC92B48FE4A87EDC8173766E3A2621DD4`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.342 asserções); 9 testes C++ (incluindo `challenges_test`) só COMPILADOS. Sem instalação nem jogo.

### Build normal v2.3.4 — instalada pelo usuário (relato: sons OK; troca de idioma ao vivo corrigida em v2.3.5)

`v2.3.4`: adiciona **som nativo de clique** (`AudioManager.PlaySound("audio_button")` + `"audio_qianbi"` nos resgates) em todas as páginas HTML (`shop.html`, `challenges.html`, `backup.html`, `settings.html`), **contador regressivo ao vivo** (`⏱ HH:MM:SS` até meia-noite local) no cartão de Resgate Diário da Nova Loja, remove o badge `+19%` do pacote de `118.888` ouro (simetria visual dos cartões de troca) e **remodela a página de Configurações** (`assets/ui/settings.html`, 16 idiomas, Design System Kinja Run, aberta via hook #52 `UIMainPanel.OnClickSetting` `0xFCAA88` sem tocar `UISetting.DoOpen`/`DoClose`) com sliders + toggles ON/OFF de Efeitos Sonoros e Música, slider de Sensibilidade com reset Padrão (33%), grade dos 16 idiomas ao vivo, atalho de Backup e botão "Reportar Bug" apontando para o grupo dedicado no Telegram (`https://t.me/+qQOFTsU3Vyw0YWFh`), commits `3d5cbc1`–`20c0721`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 18 arquivos em `assets/ui/`, certificado conferido.

- APK `build/kinja-run-offline-v2.3.4.apk`, SHA-256 `EF23FF513304D43CFD76F4C56083B164CE5EBE5E5F9C5971842D43592A40201D`.
- `libkinjaoffline.so` SHA-256 `34E11EB520A0B0F261B7D5B185B06B65E3F118FBEBEB4075BFF41CAD5E087E2D`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.342 asserções); 9 testes C++ (incluindo `challenges_test`) só COMPILADOS. Sem instalação nem jogo.

### Build normal v2.3.3 — validada pelo usuário no aparelho (relato)

`v2.3.3`: corrige 4 bugs da Nova Loja e dos baús relatados pós-`v2.3.2` — (1) **retorno pós-compra sem piscar**: `open_chest_do_close_hook` reabre a Nova Loja em modo `shop_instant` (`OfflineActivity.java` + `shop.html` `enterInstant()`) antes de fechar `UIOpenChest`, eliminando o flash da Unity e o slide-out/slide-in; (2) **notificação da loja presa após resgate diário**: `sync_shop_daily_red_point` sincroniza `PlayerDataManager.AdBuyCoinCount` com `shop_daily_claim.json` e invoca `ShopManager.UpdateShopRedPoint()` no `DoOpen`, ao abrir a Loja e imediatamente após o resgate diário; (3) **Chave Especial (`1002`) no Baú de Diamante ×1 (`115`) e Armas ×10 (`116`)**: `ensure_diamond_chest_key_alignment` alinha `TreasureBoxCfg` `115`/`116` de `open_item_id = 1004` para `1002` em memória (com fallback para `1004` em `local_chest_purchase`); (4) **botão "Usar novamente" nos baús**: novo hook com trampoline em `UIOpenChest.OnClickAgain` (`0x10c7afc`) fecha o `UIOpenChest` atual (suprimindo reabertura da Nova Loja) antes de executar `local_buy_treasure_chest_hook`, permitindo aberturas consecutivas sem abortar nem devolver à Loja; adiciona logs `LOGE` de recusa em upgrade/fusão de equipamentos, commits `0957b07` / `2c40150`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado conferido.

- APK `build/kinja-run-offline-v2.3.3.apk`, SHA-256 `1B6828976C0EAFB6EC8EB7202F84DBF7F53404FC341C330A5D6416C147ACA61A`.
- `libkinjaoffline.so` SHA-256 `5218D3EC8642163AAEF117901F1DF273FBBCD41C0405EB2E39A836F0C24AC0D8`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.342 asserções); 9 testes C++ (incluindo `challenges_test`) só COMPILADOS. Sem instalação nem jogo.

### Build normal v2.3.2 — validada pelo usuário no aparelho (relato)

`v2.3.2`: corrige os 4 pontos observados na `v2.3.1` — (1) **Baú de Bronze ×10 (`1010`)**: substitui as 4 verificações remanescentes de `chest_id != 101` por `!bronze_chest` em `local_chest_purchase` (que antes reprovavam o pool `1010` esperando `divine_weight == 32`) e adiciona restauração automática da Loja HTML se qualquer compra de baú falhar antes de abrir `UIOpenChest`, impedindo travamentos; (2) **centralização exata dos ícones ativos (Loja e Desafios)**: usa o centro final exato da placa ativa 1.9.1 (`13,15%` à esquerda na Loja, `86,85%` à direita em Desafios), imune à largura pré-tween do `ResetTab`; (3) **alinhamento do escudo-pergaminho inativo**: ajusta `localPosition.y` de `60.0` para `6.0` (`136×136`) para não cortar no topo da barra; (4) **notificação vermelha `[!]` (`red_point`) na aba de Desafios**: cria `OfflineChallengesRed` sob `tabActivity/togActivity` e atualiza automaticamente via `claimable_daily_count + claimable_achievement_count > 0` ao abrir a Home, trocar de aba, resgatar recompensas ou registrar combate/baú, commits `fbeec6f` / `a423dc2`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 17 arquivos em `assets/ui/`, certificado conferido.

- APK `build/kinja-run-offline-v2.3.2.apk`, SHA-256 `FF2761883556F0B847102ADFAABD3288D05E0BBD4CBCA4CEFFAFCCA114C7DE9B`.
- `libkinjaoffline.so` SHA-256 `BE09DC3658CDE4A21603E5ECE0DF535D6E2FBE3AC66EFE8BFA8672956DA15F89`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.342 asserções); 9 testes C++ (incluindo `challenges_test`) só COMPILADOS. Sem instalação nem jogo.

### Build normal v2.3.1 — instalada pelo usuário (relato/captura: tamanho dos ícones e escudo OK; centralização, red-dot e Bronze x10 corrigidos em v2.3.2)

`v2.3.1`: corrige os dois bugs encontrados na `v2.3.0` e aplica o ícone customizado de escudo-pergaminho na aba de Desafios — (1) **Baú de Bronze ×10 (`1010`)**: registra uma linha `TreasureBoxCfg` `1010` em memória (`ensure_cloned_bronze_ten_box`, clone da `101` com `item_nums = 10`, `cost_coin = 9000`, `open_item_id = 1001`) para que `UIOpenChest` renderize a grade nativa de 10 itens corretamente; (2) **tamanho dos ícones ativos (Loja e Desafios)**: calcula o retângulo da `ImageView` flutuante diretamente a partir da altura estática da placa da barra (`bar_h × 0,68`, sobressaindo `0,14 × bar_h` acima do topo da barra), ficando imune ao `TweenScale` inicial do `ResetTab`; (3) **ícone customizado de Desafios (`assets/ui/icon_challenges.png`)**: carregado em runtime na barra inativa da Unity via `UITexture` + `Texture2D` + `ImageConversion.LoadImage` e exibido na `ImageView` flutuante quando ativo, commit `e31d927`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 17 arquivos em `assets/ui/`, certificado conferido.

- APK `build/kinja-run-offline-v2.3.1.apk`, SHA-256 `9D95A866FD8B62E66B03215ACCFEDCA214D98ABE3A75EB8DA40F667788B6507E`.
- `libkinjaoffline.so` SHA-256 `5763FE88BFE1C48ECAB59A65F73D31B3BAEA09E4795F2E496053218B7B0D8F8F`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.342 asserções); 9 testes C++ (incluindo `challenges_test`) só COMPILADOS. Sem instalação nem jogo.

### Build normal v2.3.0 — instalada pelo usuário (relato/captura: Loja HTML, Backup HTML e baús OK; Bronze x10 e tamanho dos ícones ativos corrigidos em v2.3.1)

`v2.3.0`: unifica o overlay em **um único `WebView` compartilhado** (`OfflineActivity`, com `onPause()`/`onResume()`) servindo 3 telas 100% offline em 16 idiomas — **Desafios e Conquistas** (`challenges.html`), **Nova Loja** (`shop.html`, hook `UIMainPanel.OnClickShop` `0xFD36C8` + `UIOpenChest.DoClose` `0x10C3F38` para retorno automático após a animação de baú, com 3 cartões simétricos incluindo **Baú de Bronze ×10** id `1010` por `9.000` ouro ou 10 chaves `1001`, modal `(i)` com probabilidades v162, Resgate Diário e trocas de Gemas→Ouro) e **Backup reimaginado** (`backup.html`, resumo vivo do save, Exportar/Importar SAF, selo `v2.3.0` e banner de atualização GitHub) — e corrige a distorção do ícone flutuante da aba ativa usando `ImageView.ScaleType.FIT_CENTER` (`icon_cup.png` em Desafios, `icon_shop.png` na Loja), commit `f5c4322`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 16 arquivos em `assets/ui/`, certificado conferido.

- APK `build/kinja-run-offline-v2.3.0.apk`, SHA-256 `4769F427CB71A3BC438C046E10F33509CD6A4396C382ACE4540E3652D4DD9215`.
- `libkinjaoffline.so` SHA-256 `E34430B59B49063B8E6A988F21A5AA66FCA0421854E0A284E31D9B93AA4AF65A`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.342 asserções); 9 testes C++ (incluindo `challenges_test`) só COMPILADOS. Sem instalação nem jogo.

### Build normal v2.2.6 — instalada pelo usuário (relato/captura); substituída por v2.3.0

`v2.2.6`: oculta o ícone ativo duplicado da Unity (`Enable/imgIcon (4)` via `SetActive(false)`) e centraliza o `X` da `ImageView` flutuante de `icon_cup.png` diretamente sobre o centro da placa ativa direita (`screenW - barW/2`), deixando um único troféu centralizado em cima de "Desafios" sobressaindo por cima da página HTML, commit `2a1dbf0`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 9 arquivos em `assets/ui/`, certificado conferido.

- APK `build/kinja-run-offline-v2.2.6.apk`, SHA-256 `9581881F0756364067BF50A9CC35471D379FAE3F0EF250F342F4350AE8DAABD9`.
- `libkinjaoffline.so` SHA-256 `5E46EEDCF2B53982698F89AE8B814E427BE9D7484750F819FE2B68934F7F4F80`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.342 asserções); 9 testes C++ (incluindo `challenges_test`) só COMPILADOS. Sem instalação nem jogo.

### Build normal v2.2.5 — instalada pelo usuário (relato/captura); substituída por v2.2.6

`v2.2.5`: corrige a resolução de `get_worldCorners` de `UIRect` (método abstrato que falhava no `il2cpp_runtime_invoke`) para `UIWidget.get_worldCorners` (override concreto) e adiciona `setElevation(100f)` na `ImageView` flutuante de `icon_cup.png`, fazendo a medição real da barra e do ícone ativo funcionar para o troféu sobressair por cima da página HTML de Desafios, commit `05f0e8a`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 9 arquivos em `assets/ui/`, certificado conferido.

- APK `build/kinja-run-offline-v2.2.5.apk`, SHA-256 `D4EE8DF7BAF059A01519D392E643A0ECE0A7AF4F4B3EE3A7C6703F0F93FDDF2A`.
- `libkinjaoffline.so` SHA-256 `FE1A90CC2B4D59CF6B6D562846ADFCF41A7B3C2113558D2D844D173A9CFDB6A5`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.342 asserções); 9 testes C++ (incluindo `challenges_test`) só COMPILADOS. Sem instalação nem jogo.

### Build normal v2.2.4 — instalada pelo usuário (relato/captura); substituída por v2.2.5

`v2.2.4`: troca o ícone da 5ª aba (**Desafios e Conquistas**) para `cup` (`60×67` escalado para `124×138`, rótulo traduzido nos 16 idiomas), adiciona `ImageView` flutuante não-clicável (`assets/ui/icon_cup.png`) projetada pelos `worldCorners` de `Enable/imgIcon (4)` para o troféu sobressair por cima da página HTML igual às abas nativas, e adiciona `onPause()`/`onResume()` no `WebView` para zero custo em segundo plano, commit `3c7374e`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 9 arquivos em `assets/ui/`, certificado conferido.

- APK `build/kinja-run-offline-v2.2.4.apk`, SHA-256 `98A49A8A3E9D4D18514915FB47239ECCFF043F2B7726520C189FBEF535B1E5CF`.
- `libkinjaoffline.so` SHA-256 `F0DCBA01078F4FEF68557ED4A79E666F2E364207BC8B29DC3EEF1A2E8FB1798F`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.342 asserções); 9 testes C++ (incluindo `challenges_test`) só COMPILADOS. Sem instalação nem jogo.

### Build normal v2.2.3 — instalada e validada pelo usuário (relato/captura); substituída por v2.2.4

`v2.2.3`: medição universal e exata da altura da barra inferior para o overlay `WebView` de **Desafios e Conquistas** (projeta `tabActivity/Enable.worldCorners[1]` pela câmera NGUI via `Camera.WorldToScreenPoint` e converte para a altura real de `android.R.id.content` em `OfflineActivity`, eliminando a fresta em qualquer resolução/proporção de aparelho) e ajuste final do ícone `jiangbei` para `154×120` com `localPosition.y = 56.0` na aba inativa para alinhar à linha de base dos outros 4 ícones, commit `ea21462`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 8 arquivos em `assets/ui/`, certificado conferido.

- APK `build/kinja-run-offline-v2.2.3.apk`, SHA-256 `ACC9128644DB992268629CF36D5CC7C92FE73BE867D5B5C3F14DEF0873AB2260`.
- `libkinjaoffline.so` SHA-256 `D1C7251285DBB76E96C81D48245C8D3888745CC9520AA09629325176A28F66E3`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.342 asserções); 9 testes C++ (incluindo `challenges_test`) só COMPILADOS. Sem instalação nem jogo.

### Build normal v2.2.2 — instalada pelo usuário (relato/capturas); substituída por v2.2.3

`v2.2.2`: remove a animação `ViewPropertyAnimator` do `WebView` Android (que congelava sobre o `SurfaceView` da Unity até minimizar/reabrir) e move o slide lateral (`translate3d(100% → 0%)`, `220ms`) para dentro do CSS do Chromium com `WebView` fixo em `translationX = 0` e fundo transparente; reduz a margem inferior para `145` unidades NGUI (~`7,8%`, fechando a última fresta sobre a barra escura) e ajusta `jiangbei` para `136×106`, commit `d944943`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 8 arquivos em `assets/ui/`, certificado conferido.

- APK `build/kinja-run-offline-v2.2.2.apk`, SHA-256 `2DEFD67B25B9BC7C8EF745608DC0D3C3843CF6C787824FF2E1349BC16B90A87B`.
- `libkinjaoffline.so` SHA-256 `7C255CDED4CF2521B2B0F8276BD598A815ED735C95377A1AB81F3E9B1C192CFD`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.342 asserções); 9 testes C++ (incluindo `challenges_test`) só COMPILADOS. Sem instalação nem jogo.

### Build normal v2.2.1 — instalada pelo usuário (relato/capturas); substituída por v2.2.2

`v2.2.1`: corrige o layout e a animação da 5ª aba (**Desafios e Conquistas**) observados na `v2.2.0` — dispara o slide lateral (`widthPixels → 0`, `240ms`) após o layout (`wv.post`) garantindo `translationX = 0` sem travar no meio, reduz a margem inferior para `160` unidades NGUI (~`8,4%` da altura, rente à barra escura de abas sem fresta) e redimensiona `jiangbei` para `118×92` nos dois estados para alinhar aos outros 4 ícones da barra, commit `29de53d`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 8 arquivos em `assets/ui/`, certificado conferido.

- APK `build/kinja-run-offline-v2.2.1.apk`, SHA-256 `3AF0F1FDB25A59D10D20D7957FFDDFF286C16EAD4DFBB9D27DB03AD535BF6D39`.
- `libkinjaoffline.so` SHA-256 `1655A556E593DC5708515B9B278043546D1BF9326BD1C0F6540F1C5CF2F6AC33`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.342 asserções); 9 testes C++ (incluindo `challenges_test`) só COMPILADOS. Sem instalação nem jogo.

### Build normal v2.2.0 — instalada pelo usuário (relato/capturas); substituída por v2.2.1

`v2.2.0`: polimento nativo da aba **Desafios e Conquistas** — troca o ícone da 5ª aba para `jiangbei` (`togActivity/imgIcon` e `Enable/imgIcon (4)`) com rótulo `"Desafios"` / `"Challenges"`, substitui os SVGs de recursos/recompensas no `challenges.html` pelos PNGs originais recortados dos atlases do jogo (`coin`, `diamond`, `endless_stone`, `jiangbei`, `1002`, `book_4`, `hero_exp`), remove o botão `✕`, mantém a barra inferior do jogo sempre visível/clicável (`bottomMargin` calculado dinamicamente por `UIRoot.activeHeight` × `Screen.height`) com transição deslizante (`220ms`) e fecha automaticamente ao trocar de aba via trampoline em `UIMainPanel.ResetTab` (`0xFDAA2C`), commit `1f72201`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, 8 arquivos em `assets/ui/`, certificado conferido.

- APK `build/kinja-run-offline-v2.2.0.apk`, SHA-256 `8CEA7B300E8594B50D29FEB8E9F41EEC86C47B6A7385253C82DD65EDD4F0C2FD`.
- `libkinjaoffline.so` SHA-256 `5FBECB7909ED72E5FF999553D1B76496642CC4E82F22117398E4222FF12005F8`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.342 asserções); 9 testes C++ (incluindo `challenges_test`) só COMPILADOS. Sem instalação nem jogo.

### Build normal v2.1.2 — instalada e validada pelo usuário (relato); substituída por v2.2.0

`v2.1.2`: corrige o resgate de itens em **Desafios e Conquistas** (`challenges_runtime.h` agora soma e persiste os itens em `seed_items.json` via `json_add_item` antes de chamar `apply_local_reward_items`, com rollback completo se falhar — desbloqueando conquistas com Chave Divina `1002` e creditando de fato Cristais/Livros/Manuais no inventário) e ajusta o espaçamento entre os filtros roláveis e o selo `X / 220` em `challenges.html`, commit `f7bcc7e`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, `assets/ui/challenges.html` empacotado, certificado conferido.

- APK `build/kinja-run-offline-v2.1.2.apk`, SHA-256 `4B31F8B38578A777275B3022B337DD3F6D16D66D9AC5237EEF1E4B9D00DE1BF8`.
- `libkinjaoffline.so` SHA-256 `D5A6DDB9D11EBDB95C6E273E250247A7C0E4DAB851935031E4F64081492D1444`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.342 asserções); 9 testes C++ (incluindo `challenges_test`) só COMPILADOS. Sem instalação nem jogo.

### Build normal v2.1.1 — instalada pelo usuário (relato/captura); substituída por v2.1.2

`v2.1.1`: corrige o gatilho da aba mais à direita da barra inferior para **Desafios e Conquistas** (remove menu `104` que expunha Eventos Diários/Sushi de Baiacu; libera menu `125` e faz hook em `UIMainPanel.OnClickPet` `0xFD3B8C`, método real da 5ª aba comprovado por disassembly do `libil2cpp.stripes.so`), commit `b85931e`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, `assets/ui/challenges.html` empacotado, certificado conferido.

- APK `build/kinja-run-offline-v2.1.1.apk`, SHA-256 `97D0E985A5495640728ED35C9F4C40BAEFE5C8EE84A8CF00D4F15693EE0D4044`.
- `libkinjaoffline.so` SHA-256 `70F6F66A11D738B265FDE7E895E6C8ECADC7AFD17C52FC7A5CCFB0A1CE84F970`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.342 asserções); 9 testes C++ (incluindo `challenges_test`) só COMPILADOS. Sem instalação nem jogo.

### Build normal v2.1.0 — instalada pelo usuário (relato); substituída por v2.1.1

`v2.1.0`: v2.0.5 mais sistema offline completo de **Desafios e Conquistas** na aba direita (`UIMainPanel.OnClickToActivity` `0xFCC5AC` e `UIMainPanel.OnClickUnion` `0xFC9EF4`, menu `104` liberado) abrindo overlay `WebView` 100% offline (`assets/ui/challenges.html`, Design System oficial em [DESIGN_SYSTEM.md](docs/development/DESIGN_SYSTEM.md)): **39 desafios diários** (3/dia + bônus 3/3) e **220 conquistas permanentes** (50 famílias em 6 categorias), persistência idempotente em `challenges_state.json` (opcional no Backup), rastreamento em combate/loja/forja/talentos/HangUp e resgate transacional na thread Unity, commits `0b86849` / `4f6d66a`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, `assets/ui/challenges.html` empacotado, certificado conferido.

- APK `build/kinja-run-offline-v2.1.0.apk`, SHA-256 `C5E2A4F3B5134EDA9A59A8E70A25AAF9BEEA3C46D6EF533B8CDD7FF63100A6C7`.
- `libkinjaoffline.so` SHA-256 `467F843D0C2C8E2346468465A7D083228EFB5C67055EBFB1B0A6E7108361CCEF`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.342 asserções); 9 testes C++ (incluindo `challenges_test`) só COMPILADOS. Sem instalação nem jogo.

### Build normal v2.0.5 — instalada e validada pelo usuário (relato); `build/` limpo

`v2.0.5`: v2.0.4 mais ajuste de espaçamento vertical na Loja (`kShopTenDrawTopGap = 33.0f` acima de `TenDiamondBox`, posicionando-o em `y = -727.0f` e deslocando igualmente os cartões de armas, `BuyCoin` e `imgDownFill` sem alterar o vão de 33 unidades entre os cartões largos; [QOL_VERSION_REVIVE_BOSS_V164](docs/testing/QOL_VERSION_REVIVE_BOSS_V164.md)), commit `f077a20`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado conferido.

- APK `build/kinja-run-offline-v2.0.5.apk`, SHA-256 `6DCA60BF5F25D1D384946B7DDD2AB42629CF0501FD9668423FB18178F2CCC528`.
- `libkinjaoffline.so` SHA-256 `3463D695881C587BDD38EEABCE7AA06B2D4745E0ECD6CDC5B13495973B836E9D`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.238 asserções); 8 testes C++ só COMPILADOS. O usuário validou em jogo o aviso de nova versão (v2.0.4 detectando o release `v2.0.5` no GitHub) e o espaçamento da Loja na v2.0.5. `clean-builds.ps1 -KeepBuildId v2.0.5` executado.

### Build normal v2.0.4 — instalada e validada pelo usuário (relato); `build/` limpo

`v2.0.4`: v2.0.3 mais correção definitiva do botão **Confirmar** na tela de resultado dos baús x10 (`open_chest_show_anim_hook` passa a checar eixo X `|x| > 500`, eixo Y e `localScale == 0`, e `open_chest_mask_click_hook` em `UIOpenChest.OnClickChestReusltMask` `0x10C7A80` restaura `btnCenterClose` ou fecha via `OnClickClose` ao tocar na tela quando `_complete == true`; [QOL_VERSION_REVIVE_BOSS_V164](docs/testing/QOL_VERSION_REVIVE_BOSS_V164.md)), commit `d947f1f`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado conferido.

- APK `build/kinja-run-offline-v2.0.4.apk`, SHA-256 `61B7405DA86541E8B53DBA11E848A26E1085FC8B1029DA04F64745AA9D95D392`.
- `libkinjaoffline.so` SHA-256 `F7192ABD0C9FC3EE174F96978E9446F71A6EE631FB2366E88DF97010A6CB2C52`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.238 asserções); 8 testes C++ só COMPILADOS. O usuário instalou e validou as correções e melhorias em jogo (único item ainda não observado em tela: o pop-up do verificador de atualização do GitHub, que aguarda um release futuro `> v2.0.4`). `clean-builds.ps1 -KeepBuildId v2.0.4` executado.

### Build normal v2.0.3 — compilada e assinada; instalada pelo usuário (relato)

`v2.0.3`: v2.0.2 mais correção de `BackupStore.java` para aceitar `Amount = 60000` em `shop_daily_claim.json` (desbloqueando boot/restauração após resgate diário de 60.000), hook pós-`UIOpenChest.ShowOpenChestAnim` (`0x10C2FE8`) garantindo botão de fechar visível ao concluir (`_complete == true`), e ajuste do espaçamento vertical da janela de Backup (`Frame` 890 / `Body` 744; [QOL_VERSION_REVIVE_BOSS_V164](docs/testing/QOL_VERSION_REVIVE_BOSS_V164.md)), commit `49fdc22`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado conferido.

- APK `build/kinja-run-offline-v2.0.3.apk`, SHA-256 `DB9D3516A926C78705BC73CE8061E72C8A12D4C4D4F14AA4B91995FDEE719BBD`.
- `libkinjaoffline.so` SHA-256 `114CC1D155211C6C5B7A11702C1186EA31303621EE58E9EFFA34D3CDFAD93292`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.238 asserções); simulação de `BackupStore.boot()` com `60.000` + backup real do usuário passou; 8 testes C++ só COMPILADOS. Sem instalação nem jogo.

### Build normal v2.0.2 — compilada e assinada, não instalada

`v2.0.2`: v2.0.1 mais nome do app instalado alterado para `Kinja Run Offline` (sem `Lab`) e `android:versionName` no manifest sincronizado com o `BuildId` (`2.0.2`), igualando *Informações do app* no Android ao painel de Backup e ao verificador GitHub ([QOL_VERSION_REVIVE_BOSS_V164](docs/testing/QOL_VERSION_REVIVE_BOSS_V164.md)), commit `0b182df`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado conferido.

- APK `build/kinja-run-offline-v2.0.2.apk`, SHA-256 `98D58442733DF5D3BE5F980F6F5C48D29945FC3D9F22111BC477EC535EA9FDAC`.
- `libkinjaoffline.so` SHA-256 `72446719D58E4760AA4057AECFC6C52C5C50FE06D9588746DB9AF7F996C800F5`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.238 asserções); 8 testes C++ (incluindo `combat_exp_test`) só COMPILADOS. Sem instalação nem jogo.

### Build normal v2.0.1 — compilada e assinada, não instalada

`v2.0.1`: v2.0 mais correção do layout do botão único de Renascimento (oculta `50% HP`, amplia botão verde para `460×108` e centraliza **"Reviver"** nos 16 idiomas com `SetAnchor` + `Pivot.Center` + `Alignment.Center`, fonte 44) e versão `2.0.1` no Backup e no verificador GitHub ([QOL_VERSION_REVIVE_BOSS_V164](docs/testing/QOL_VERSION_REVIVE_BOSS_V164.md)), commit `59de89e`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado conferido.

- APK `build/kinja-run-offline-v2.0.1.apk`, SHA-256 `E3F75049F9298D6876F76EAC02A8F17CC3E496C84303683D14B1AA7A6934593F`.
- `libkinjaoffline.so` SHA-256 `368EBA29C189BB42D1F6BBDD6CF3630C48C41174F61A2EAB0F1FFD2A3BACC409`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.238 asserções); 8 testes C++ (incluindo `combat_exp_test`) só COMPILADOS. Sem instalação nem jogo.

### Build normal v2.0 — compilada e assinada, não instalada

`v2.0`: mesma base funcional da `v1.64` adotando o versionamento público `2.0` (`Offline versão 2.0` no painel Backup, verificador GitHub Releases em `parrelladev/kinja-run-local` com semver `v2.x`/`v2.x.y`, 100% de ouro/gemas/EXP coletados ao chegar no boss sem derrotá-lo e botão único centralizado "Reviver"; [QOL_VERSION_REVIVE_BOSS_V164](docs/testing/QOL_VERSION_REVIVE_BOSS_V164.md)), commit `fa0db10`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado conferido.

- APK `build/kinja-run-offline-v2.0.apk`, SHA-256 `24475060DE687B0DF605F57894845A98C00C75F42EEC4E463EF22BC2D7BBC3AD`.
- `libkinjaoffline.so` SHA-256 `602AB3A104727ED253DA30FA03DE5C733A133E7929373E43D38B65B111E4E3BF`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.238 asserções); 8 testes C++ (incluindo `combat_exp_test`) só COMPILADOS. Sem instalação nem jogo.

### Build normal v1.64 — compilada e assinada, não instalada

`v1.64`: v163 mais versão exibida no painel de Backup (`Offline versão 1.64`), verificador silencioso de GitHub Releases (`parrelladev/kinja-run-local/releases/latest`), 100% de ouro/gemas/EXP coletados ao chegar no boss sem derrotá-lo (sem liberar próximo capítulo), botão único centralizado "Reviver" em `UIResurgenceTips.DoOpen` e nomenclatura simplificada do APK (`kinja-run-offline-<versao>.apk`; [QOL_VERSION_REVIVE_BOSS_V164](docs/testing/QOL_VERSION_REVIVE_BOSS_V164.md)), commit `2c84c0d`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado conferido.

- APK `build/kinja-run-offline-v1.64.apk`, SHA-256 `9D91C35C000192ECA21E0FD4205759C984B38E9431D970743BDC95755EE8226C`.
- `libkinjaoffline.so` SHA-256 `49D256ED4324D7E8C6093CEB92D71ECB2B68E4DAE0F3A91D29B30C970EB69D72`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.238 asserções); 8 testes C++ (incluindo `combat_exp_test`) só COMPILADOS. Sem instalação nem jogo.

### Build normal v163 — compilada e assinada, não instalada

`v163-bugfix-ouro`: v162 mais correção do desbloqueio de capítulo em derrota (`fight_won` exige `GetCurPlayerHp() > 0` e `!DropDie`), rota automática de chave no "Abrir de novo" (`UIOpenChest.OnClickAgain`), guardas contra travamento de `UIOpenChest` após `_complete == true`, ouro 3× em combate (gemas = ouro/2 mantidas) e inatividade, e resgate diário da Loja em 60.000 ([BUGFIX_GOLD_V163](docs/testing/BUGFIX_GOLD_V163.md)), commit `a519064`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado conferido.

- APK `build/kinja-run-offline-lab-v163-bugfix-ouro.apk`, SHA-256 `7E2B8ED564B212295B5AF138CE24B8D75C1FEB8EEA166483B4B506F9F59E9ABF`.
- `libkinjaoffline.so` SHA-256 `7C56241101904FE120F90A328C288DB97BA768C9505AAF3E4653BED428F2EEC1`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou (2.238 asserções); 8 testes C++ (incluindo `combat_exp_test`) só COMPILADOS. Sem instalação nem jogo.

### Build normal v162 — compilada e assinada, não instalada

`v162-regras-baus`: v156 mais o painel de regras dos baús (taxas reais do diamante e do baú de armas, textos locais de Divino e garantia, botão de regras nos cartões de armas; [CHEST_RULES_V162](docs/testing/CHEST_RULES_V162.md)), commit `3b00001`. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado conferido.

- APK `build/kinja-run-offline-lab-v162-regras-baus.apk`, SHA-256 `C32A747E27749182CF2D00FF75D39B02CFDAF638F5DA8CB60F70109B75D86ACC`.
- `libkinjaoffline.so` SHA-256 `63817AB1A667E83A581CDD4990D5AF0EA885B5C90017D6A76BD796DE51D82B76`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou; testes C++ (incluindo `chest_rules_test`) só COMPILADOS. Sem instalação nem jogo.

### Build normal v156 — compilada e assinada, não instalada

`v156-progressao-baus`: o mesmo código da QA v161 (`73c9cc9`). Inclui telemetria somente leitura, Builds 1 a 5 da progressão, backup no idioma do jogo, gemas por abate = ouro/2, arma 1008 e Sanguis nos baús e 14 itens nos baús de diamante ([PROGRESSION_V159](docs/testing/PROGRESSION_V159.md)). O usuário relatou que a QA v161 (`qa.progression`) está "totalmente funcional"; não houve roteiro por sistema registrado nem logs. Gerada por `new-normal-build.ps1`: `audit1`, sem QA, 13 seeds iguais, certificado conferido.

- APK `build/kinja-run-offline-lab-v156-progressao-baus.apk`, SHA-256 `DE3E514FDDFF08A17BA1662550153F42E0B271AC5A9927E2886E90A235B59AB9`.
- `libkinjaoffline.so` SHA-256 `635999176EDE6BB4E83354CFAB48873EBB6B98A146A4B8681833586ACD3DFFC6`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou; testes C++ só COMPILADOS.

### Build normal v155 — compilada e assinada, não instalada nem testada

`v155-chest-pictures`: imagem dourada (`Ui_BOX_5`) nos cartões do baú de armas e imagem fixa `box2` no diamante x1 ([WEAPON_CHEST_V153](docs/testing/WEAPON_CHEST_V153.md)). `new-normal-build.ps1`: `audit1`, sem QA, seeds iguais, certificado conferido.

- APK `build/kinja-run-offline-lab-v155-chest-pictures.apk`, SHA-256 `134BD75BAA0DFA22D181D039091D508B55E590943938B6979C72377894091D03`.
- `libkinjaoffline.so` SHA-256 `5ECA1FF02426B4A2A7A609CCD095F2665C89723925DAA5728AA3E3D9DB753026`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou; testes C++ só COMPILADOS.

### Build normal v154 — compilada e assinada, não instalada nem testada

`v154-weapon-chest-wide-layout`: corrige o layout do baú de armas visto na v153 (cartões largos, Ouro desce por linha mostrada; [WEAPON_CHEST_V153](docs/testing/WEAPON_CHEST_V153.md)). Gerada por `new-normal-build.ps1`: `audit1`, sem QA, seeds iguais, certificado conferido.

- APK `build/kinja-run-offline-lab-v154-weapon-chest-wide-layout.apk`, SHA-256 `460CAF2DAE1A9855323F5AE6D593F0D1EE5587BB5CAA8BD9430835B980486169`.
- `libkinjaoffline.so` SHA-256 `FC96E83C286F5DA28D1180926ABAD8F412BE96051FD3BFEC38F64EBE36D5A5A4`, igual à do APK.
- Avisos habituais; `BackupStoreTest` passou; testes C++ só COMPILADOS.

### Build normal v153 — compilada e assinada, não instalada nem testada

`v153-weapon-chest-cards`: baú de armas na Loja (unitário e x10, [WEAPON_CHEST_V153](docs/testing/WEAPON_CHEST_V153.md)), sobre tudo da v152. Gerada por `new-normal-build.ps1`: package `audit1`, sem QA, 13 seeds iguais a `offline/assets`, certificado de laboratório conferido.

- APK `build/kinja-run-offline-lab-v153-weapon-chest-cards.apk`, SHA-256 `5D3F4F841AC9F895293F6D64F6067115303D2433F141FB709F3511C412C1C564`.
- `libkinjaoffline.so` SHA-256 `9FC9E864C16B60D152C7201971804838FB8E7D7AA99D997B37A34FBB2F20F7F0`, igual à do APK.
- Avisos: os habituais (`equipment_rewards` e 69 `META-INF`).
- Testes: `BackupStoreTest` passou; os 5 testes C++ (incluindo `weapon_chest_test`) só COMPILADOS.
- O usuário optou por instalar direto no celular, sem QA no BlueStacks. Cartões, layout e compra nunca foram vistos rodando. `clean-builds` ainda não rodou.

### Build normal v152 — compilada e assinada, não instalada nem testada

`v152-shop-daily-display-bronze-1000`: cartão do ouro diário com 30.000 e bronze a 1.000 ([SHOP_PRICES_V152](docs/testing/SHOP_PRICES_V152.md)), sobre tudo da v151. Gerada por `new-normal-build.ps1`, na primeira execução completa do script. Package `audit1`, sem QA, 13 seeds iguais a `offline/assets`, certificado de laboratório conferido.

- APK `build/kinja-run-offline-lab-v152-shop-daily-display-bronze-1000.apk`, SHA-256 `B027287A8CAB6AC70CDA57209EF129D86D92F9C20E79FF55D5B9E45C304AFAFD`.
- `libkinjaoffline.so` SHA-256 `184393B0F86B30ED1A200856AFCBDDA34E0BFF569075DE4FC4CF7848ED09A895`, igual à do APK.
- Avisos: os habituais (`equipment_rewards` e 69 `META-INF`).
- Testes: `BackupStoreTest` passou (2136/82/41); os 4 testes C++ só COMPILADOS.
- Sem instalação nem jogo. `clean-builds` ainda não rodou.

### Build normal v151 — compilada e assinada; instalada pelo usuário (relato), sem QA por sistema

`v151-chapter-rewards-fragments-coins` reúne recompensas de capítulo, moedas do chão, fragmentos de herói e resgate diário de 30.000 ouro. Package `audit1`, sem defines QA, seeds idênticos a `offline/assets`, sem fixtures; certificado igual ao da v150.

- APK `build/kinja-run-offline-lab-v151-chapter-rewards-fragments-coins.apk`, SHA-256 `944BB5644FEE1D797E8327E60802214C6F1DD7668E694DF9DE13408B022F7958`.
- `libkinjaoffline.so` SHA-256 `815D2268E9BD85F9029870BC4CCA4BB5CF763E5FE04BC29D4844F0190C89461C`, igual ao que está no APK.
- Avisos: parâmetro não usado `equipment_rewards` (`offline_bridge.cpp:1360`) e os 69 avisos `META-INF` habituais do apksigner.
- Testes: `BackupStoreTest` passou (2136 verificações, 82 cenários, 41 pontos). `chapter_rewards_test` e `hero_fragments_test` só compilaram com o NDK.
- O agente não instalou a build e não houve QA. O usuário a instalou depois e relatou que funcionou, sem detalhes por sistema; os itens "sem jogo" da tabela acima continuam pendentes até confirmação específica. `clean-builds` ainda não rodou.
