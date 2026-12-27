# Pactos de Punição — Fase 1 (v2.4.0)

Modificadores de partida que o jogador liga antes de entrar na fase, inspirados no Pacto de Punição de Hades. Cada Pacto deixa o combate mais difícil e soma bônus na vitória. Pedido e decisões do usuário em 17/12/2026.

**Nível de evidência: compilação + testes de host.** Nada foi instalado nem jogado. Os pontos a validar no aparelho estão no fim.

## Regras (decisões do usuário)

| # | Pacto | Efeito em combate | Bônus na vitória |
|---|---|---|---|
| 0 | Hardcore | Sem renascimento na partida | +30% ouro/EXP e +2 fragmentos |
| 1 | Canhão de Vidro | Dano causado ×1,75; dano recebido ×2 | +25% |
| 2 | Inimigos Blindados | Dano causado ×0,70 | +35% |
| 3 | Golpe Brutal | Dano recebido ×1,6 (inimigos e armadilhas) | +30% |
| 4 | Fúria | +10% de dano a cada 10 abates sem levar dano (até +50%); o golpe que quebra um combo com bônus ativo causa +25% | +25% |

- Os bônus somam, sem teto: os 5 juntos dão **+145%** (o Ritmo Turbo saiu do plano por decisão do usuário; `Time.timeScale` é global e arriscado).
- O bônus vale **só em vitória**, sobre ouro e EXP **de combate** (abates + moedas do chão). Gemas e recompensas de capítulo não recebem bônus. Derrota no boss continua pagando os 100% da v164, sem bônus.
- Os Pactos ficam travados ao entrar na fase (foto tirada em `EnterFight`).
- **Janela de capítulos** (espaço de capítulo: capítulo = região − 1; fronteira = `MaxRegion − 1`, o capítulo mais alto liberado): os Pactos valem em `[max(1, fronteira − 1), fronteira]`. Vencer a fronteira libera o próximo e a janela anda junto.
  - Fora da janela, com algum Pacto ligado, **Jogar e a entrada do chefe ficam bloqueados** com a mensagem "Você não pode iniciar este capítulo com Pactos ativos. Vá para o Capítulo A ou B, ou desative os Pactos." (`UIManager.ShowPopupTips`).
  - Rede de segurança: se uma partida começar fora da janela por outro caminho, os Pactos ficam **suspensos** nela (sem efeito, sem bônus) e o log registra `Pacts suspended for this run`.

## Implementação

| Parte | Arquivo | Conteúdo |
|---|---|---|
| Regras puras | `offline/native/pacts.h`, `tests/pacts_test.cpp` | Definições, multiplicadores em aritmética inteira (milésimos, arredondamento ao mais próximo, mínimo 1, saturação), Fúria, janela, JSON do save e da tela, textos nativos em 16 idiomas |
| Estado e combate | `offline/native/pacts_runtime.h` | `pacts_state.json` com readback, foto `run_mask` no `EnterFight`, ajuste de dano, contador da Fúria sob mutex |
| Home e tela | `offline/native/pacts_home.h`, `offline/assets/ui/pacts.html`, `offline/assets/ui/icon_pacts.png` | Botão com o ícone ao lado do Jogar, selo, bloqueio, ação 401 |
| Bridge | `offline/native/offline_bridge.cpp` | Ligações listadas abaixo |
| Activity | `offline/java/local/kinja/OfflineActivity.java` | Modo `pacts` (modal) e `KinjaBridge.pactsToggle(index)` |
| Backup | `offline/java/local/kinja/BackupStore.java` | `pacts_state.json` opcional, esquema estrito |

Ligações no bridge:

- `enter_fight_hook`: zera os contadores de combate e chama `pacts_rt::begin_run(region)`, que lê o save e suspende os Pactos fora da janela.
- `deduct_enemy_hp_hook` / `deduct_player_hp_hook` (hooks existentes): `pacts_rt::outgoing_damage` / `incoming_damage`. `force_kill` (quedas, mortes roteirizadas) nunca é alterado.
- `kill_enemy_hook`: soma ouro/EXP do abate em `run_combat_gold`/`run_combat_exp` e avança a Fúria. Um abate que chega depois de um `EndGame` vencido recebe sua parte do bônus antes de atualizar a resposta e liquidar.
- `end_game_hook`: na vitória, as moedas do chão entram no ouro de combate e `top_up_pact_bonus("end_game")` acrescenta o bônus ao total da partida antes de montar a resposta. O cálculo é idempotente: guarda o bônus já somado e acrescenta só a diferença.
- `plan_victory_hero_fragments`: 5 + `pact_extra_fragments` (7 com Hardcore).
- `resurgence_tips_do_open_hook`: com Hardcore, esconde `btnBuy`, `btnResurgence` e `btnAd`; fica só o `btnClose` original (`OnClickClose`, fluxo original de desistência).
- `resurgence_hook`: se um revive chegar mesmo assim numa partida Hardcore, ele é aceito, mas a partida perde o Pacto Hardcore (bônus e +2 fragmentos). Decisão consciente: recusar a resposta local de revive sem conhecer o fluxo que a espera pode deixar a tela escura ou sem input (armadilha do guia). A UI não oferece revive no Hardcore, então esse caminho só existe se algo imprevisto reviver.
- `main_panel_do_open_hook`: `pacts_rt::apply_home_button` cria uma vez o botão `OfflinePacts.Open` (`UITexture` com `icon_pacts.png`, 96×108, em `Content/Page/Main/Bottom/LevelHandle`, posição local `(-290, 270)`) e atualiza o selo: nome do sistema sem Pactos, "2 Pactos +55%" dentro da janela, "Pactos inativos neste capítulo" fora dela.
- O clique do botão usa o mesmo binding do Backup (`UIMainPanel.OnClickStorageBg` → `backup_ui::click`, que despacha pelo nome do objeto). Nenhum hook novo para o botão.
- `main_panel_on_click_fight_hook` (existente) e o **hook novo** `UIMainPanel.OnClickFightForBoss` (`0xfda1a0`, trampoline, prólogo `f44fbea9 fd7b01a9 fd430091 f30301aa` lido do `libil2cpp.stripes.so`, sem instrução PC-relative) chamam `block_fight_entry` e não chamam o original quando bloqueiam.
- JNI `handleChallengesAction`: ações 400–499 vão para `pacts_rt::handle_action` (401 = alternar o Pacto `arg`), na thread Unity.

Save: `offline_save/pacts_state.json` = `{"Version":1,"ActiveMask":N}`, N de 0 a 31 (bit = índice do Pacto). Arquivo ausente = nenhum Pacto. Save malformado desliga os Pactos e registra erro, sem travar o jogo. No Backup é opcional; APKs anteriores à v2.4.0 recusam backups que o tenham, como já acontece com `challenges_state.json`.

Logs `KinjaOffline` úteis: `Pacts active for this run`, `Pacts suspended for this run`, `Pact victory bonus source=…`, `Pact Fury stacks=…`, `Pacts blocked …`, `Pacts toggled …`, `UIResurgenceTips: Hardcore Pact active`.

## Ajustes de tela (pós-v2.4.0, a sair na próxima build)

- O cabeçalho do modal não tem mais o ícone; o subtítulo virou "Sele pactos e aumente os ganhos" (16 idiomas).
- Cada linha de Pacto usa o ícone dos Pactos (`icon_pacts.png`) no lugar do losango vermelho provisório.
- O que o jogador recebe aparece em lista: "+% Ouro/EXP" em cima e "+N fragmentos de herói" embaixo, no Bônus total e na linha do Hardcore.
- O botão "Fechar" do rodapé saiu; o modal fecha pelo X do cabeçalho ou tocando fora dele.
- O X do cabeçalho usa o sprite do jogo `new_guanbi` (`icon_close.png`, 77×77, extraído da galeria `Common_N`), o mesmo usado em Backup, Configurações e nas Probabilidades da Loja.

Conferido só no navegador interno (420×900, português e árabe, sem erros no console). Desafios não tem botão de fechar no HTML (fecha pela aba).

## Revisão independente

Dois revisores (combate/contas/threads e save/Backup/tela/Home) leram a mudança. Confirmaram idempotência do bônus (inclusive abate tardio e liquidação), ausência de bônus em derrota/boss, gemas e capítulo fora, aritmética de `pacts.h`, mutex da Fúria, prólogo do hook novo, contrato JSON entre `pacts.h`, Java e HTML, e restauração do Backup. Corrigido depois da revisão:

- Bloqueio do Jogar também quando o capítulo selecionado não é lido (capítulo 0): antes deixava entrar e só suspendia os Pactos em silêncio. Progresso ilegível (`MaxRegion` ausente) continua sem bloqueio: os Pactos ficam suspensos na partida.
- Botão da Home reativado na abertura seguinte se a primeira criação falhou no meio.
- `pacts_state.json` malformado: o próximo toque num interruptor regrava o arquivo com estado válido (antes o modal ficava travado).
- `last_error` restaurado em volta de todas as leituras auxiliares, para um erro de leitura não aparecer depois como causa de outra falha.

Limites aceitos e conhecidos:

- O selo da Home não muda ao trocar o capítulo selecionado sem sair da Home; o bloqueio no Jogar é a regra que vale e corrige o selo.
- `OnClickHardModel` (modo difícil, `0xfc9390`) não é bloqueado: o modo difícil (`DifficultPass`) não tem rota offline. Se alguma partida começar por outro caminho fora da janela, os Pactos ficam suspensos nela.
- `pacts_state.json` malformado também faz a exportação de Backup recusar o save até um toque num interruptor regravar o arquivo. O bridge só grava o arquivo de forma atômica, então isso exige edição externa.

## Testes

- `tests/pacts_test.cpp`: somas (145 e 55), fatores combinados, Fúria (10/20/50/60 abates e quebra), janela (fronteiras 1, 2 e 7), JSON de ida e volta e inválido, JSON da tela, textos nos 16 idiomas. **Só COMPILADO** (sem compilador de host nem `-Serial`).
- `BackupStoreTest`: casos novos de `pacts_state.json` (ida e volta, ausente, 11 formas malformadas). **PASSOU**, 2.450 asserções.
- `pacts.html`: conferida no navegador embutido em 1080×2400, em português e árabe (RTL), com bridge falso: interruptor → `pactsToggle` → novo estado, aviso fora da janela, console sem erros. Os outros 14 idiomas só foram conferidos no código.
- Bridge: compilado com o clang do NDK, sem avisos novos.

## Observado no aparelho (v2.4.1, capturas do usuário)

- Home: o botão aparece com o ícone e o selo "Pacto +30%", mas em `(-290, 270)` cobria a seta esquerda de capítulo e o selo saía pela borda esquerda. Corrigido depois: botão menor (96×108) em `(-240, 440)`, acima da seta e à esquerda do temporizador; selo de 230 de largura com `ShrinkContent`.
- Partida com Hardcore começou normalmente no Capítulo 16 (dentro da janela). Ainda não há lista de Pactos durante a partida (Fase 2).
- Painel de revive no Hardcore: contagem e "Pular" aparecem, os botões de reviver ficaram escondidos, mas a metade de baixo do painel ficava vazia. Corrigido depois: um rótulo clonado de `txtAd` (sem âncora) mostra o aviso do Hardcore nos 16 idiomas; numa partida normal seguinte o rótulo é escondido e o botão Reviver volta a ser ativado (o painel pode ser reaproveitado).
- Não observado ainda: o que acontece ao fim da contagem ou ao tocar em Pular.

## Observado no aparelho (v2.4.2, capturas do usuário)

- Home: botão acima da seta, livre dela e do temporizador, selo "1 Pacto +30%" inteiro, mas o ícone ficou grande. O usuário pediu o padrão dos ícones laterais do jogo original (coluna à esquerda, sob a barra do topo). Corrigido depois: filho de `Content/Page/Main/Top` na posição do primeiro slot de `leftIconGrid` `(-282, -408)`, fora do grid, ícone 76×85 e selo 20.
- Revive no Hardcore: o aviso apareceu, mas o clone de `txtAd` manteve pivô à esquerda e o texto saiu pela borda direita. Corrigido depois: pivô e alinhamento centralizados antes de dimensionar (540×100, tamanho 38, `ShrinkContent`) e posicionar em `(0, -110)`.

## Observado no aparelho (v2.4.3)

- O usuário aprovou o ícone na coluna lateral e o aviso do Hardcore ("ficou bom"), sem novas capturas.
- Ainda não observados: bloqueio do Jogar fora da janela, Pular/fim da contagem em derrota, bônus na vitória e Backup com `pacts_state.json`.

## Observado no aparelho (v2.4.4)

- O usuário passou todo o roteiro da Fase 2 e relatou tudo certo: lista sob as moedas sem cobrir nada e legível, Fúria subindo com abates e zerando com golpe, lista ausente sem Pactos e fora da janela, "Hardcore" saindo da lista após revive.
- Problema: o texto sob o ícone lateral da Home não mudava ao trocar o idioma nas Configurações (o modal mudava). Causa: o selo é texto nativo, redesenhado só em `UIMainPanel.DoOpen`, no toque dos interruptores e no bloqueio; a troca de idioma (ação 304 em `challenges_runtime.h`) não reabre a Home e `refresh_all_ui_labels_for_language` só atualiza rótulos com chave de idioma. Corrigido na v2.4.5: a ação 304 chama `pacts_rt::refresh_home_badge()`.

## Observado no aparelho (v2.4.5)

- O usuário testou e aprovou: morte com Pactos (painel de revive e fim da partida), início de novas fases, troca de idioma (selo da Home acompanha) e a lista dentro da partida.
- Não relatados explicitamente: bônus de ouro/EXP na tela de vitória (+2 fragmentos no Hardcore), bloqueio do Jogar num capítulo fora da janela e Backup com `pacts_state.json`.

## Save de teste

Para testar os Pactos sem dificuldade de combate: `.local/saves/save-god-mod.kinjabak` (variante `--guides fresh --account-level 100` de `tools/saves/make_god_save.py`, que substituiu a primeira versão e a v2 separada; aceito pelo `BackupStore.decode` de produção via `tools/saves/validate.ps1`). Importar pela tela de Backup **substitui o progresso atual**: exporte antes um backup do save atual. Não importado no aparelho ainda.

## Travamento no fim do Capítulo 1 com o Save God Mod (aberto)

Relato do usuário (v2.4.5, Save God Mod, os 5 Pactos ligados): ao matar o chefe do Capítulo 1 o herói ficou caindo sem parar; "finalizar a partida" congelou o jogo na tela de recompensas do Capítulo 1. Sem logcat (aparelho não conectado), causa não rastreada e nenhum código alterado. Hipóteses: (1) save sintético com todos os tutoriais concluídos e o fim do capítulo dependente de um tutorial; (2) conta no nível 200 e a conferência do EXP aplicado falhando no nível máximo; (3) Pactos (menos provável: roteiro da v2.4.4 passou). Isolamento pedido: mesmo save sem Pactos, e `.local/saves/save-god-mod-v2.kinjabak` (tutoriais como perfil novo, conta nível 100, resto no máximo) com os Pactos.

## Observado no aparelho (bônus, bloqueio e Backup)

O usuário conferiu e aprovou: vitória com Pactos traz ouro e EXP maiores na tela de resultado e +2 fragmentos com Hardcore; com Pacto ligado, Jogar num capítulo antigo mostra a mensagem de bloqueio e não abre a fase; backup exportado com Pactos ligados e importado de volta mantém os Pactos. Com isso, todo o roteiro da Fase 1 passou no aparelho.

## A validar no aparelho

Já passaram no aparelho (relatos e capturas do usuário): ícone, selo e nome "Pactos" na Home, troca de idioma, modal, bloqueio do Jogar fora da janela, revive no Hardcore (aviso, Pular e derrota sem travar), morte e novas fases, bônus de ouro/EXP e +2 fragmentos na vitória, Backup com `pacts_state.json`, selo "+145%" na partida igual ao das moedas, pílula do ouro no resultado e fileira centralizada (v2.4.17).

Na v2.4.18 (captura do usuário, Capítulo 4, duas fileiras de cartões): fileira centralizada no vão entre a faixa e os cartões, sem encostar, com as pílulas de ouro (+3897, ícone de moeda) e de EXP (+1299, ícone de EXP). Aprovada ("ficou perfeito").

Pendentes:

1. Pílula dos fragmentos do Hardcore (ícone do fragmento): ainda não vista numa vitória com Hardcore.
2. Travamento no fim do Capítulo 1 com a primeira versão do Save God Mod (todos os tutoriais concluídos, conta nível 200): causa não rastreada, sem logcat; o save versionado hoje é a variante com tutoriais de perfil novo e nível 100.

## Fase 2: lista na partida (v2.4.4)

- Hook novo `UIFightPanel.DoOpen` (`0x27b1594`, `protected override void DoOpen()`; prólogo `ff0303d1 e82b00fd fc6f06a9 fa6707a9` lido do `libil2cpp.so` do APK 1.9.1, sem instrução relativa ao PC).
- Layout lido do prefab `UIFightPanel` (`clientgameobjectsui2.ht`, UnityPy): o contador de moedas é `Centent/DynamicPanel2/Top/txtKillEnemyCount` em `(293.8, -140.4)`, ícone da moeda em x +24.4, fundo 163×53. Abaixo dele, à direita, só há widgets inativos numa partida normal.
- A lista é o objeto `OfflinePacts.FightHud`, filho desse `Top`: estrela (`icon_pacts.png`, 36×40) em `(318, -200)`, embaixo da moeda, e rótulo `Text` clonado de `txtWaveLevelTips` (sem âncora, pivô TopRight, alinhado à direita, `ResizeFreely`, tamanho 24) com canto superior direito em `(294, -182)`.
- Conteúdo (`kinja::pact_hud_text`): título dourado "2 Pactos +55%" e um Pacto por linha em vermelho, na ordem dos Pactos, com os mesmos nomes do modal; a Fúria mostra "+20%" quando tem stacks. Sem Pactos na partida (nenhum ligado ou suspensos pela janela), a lista some.
- Redesenho por `hud_dirty`: `EnterFight` (o painel pode abrir antes ou depois dele; a lista é criada no que vier por último), mudança de stacks da Fúria, golpe que quebra o combo e revive que tira o Hardcore. Tudo na thread Unity.
- Estado: compilado; `pact_hud_text` coberto em `pacts_test.cpp` (só compilado). Não visto no aparelho: posição real sob a moeda, legibilidade, fonte nos 16 idiomas e se `DoOpen` roda a cada partida.

## Fase 2, novo desenho na partida (v2.4.6)

Pedido do usuário: a lista de nomes ficava feia; o indicador deve copiar o contador de moedas (ícone, fundo escuro e número), com o ícone dos Pactos e "X Pactos +Y%".

- Objeto `OfflinePacts.FightBadge`, filho de `Centent/DynamicPanel2/Top`, uma linha abaixo do contador (`y = -204`; o contador está em `-140.4` com fundo de 53 de altura).
- `Bg`: clone de `txtKillEnemyCount/imgCoinBg` (sprite `tips_bg3` do próprio contador), altura 53, borda direita fixa em `342.7` como a do contador; a largura é a do texto + 110 (mínimo 163), lida de `UIWidget.get_width` depois do texto (estimativa por caracteres se a leitura falhar).
- `Icon`: `icon_pacts.png` 56×63 em `x = 318.2`, onde fica a moeda.
- `Text`: clone de `txtWaveLevelTips` (contorno do jogo), branco, tamanho 30, pivô Right e alinhamento à direita, borda direita em `293.8` como o número das moedas, `ResizeFreely`.
- Conteúdo: `kinja::pact_badge_text` ("1 Pacto +30%", "5 Pactos +145%"), o mesmo do selo da Home. Os nomes por linha e o bônus vivo da Fúria saíram; `pact_hud_text` foi removido (`pact_name` fica, com teste).
- Estado: compilado; não visto no aparelho.

## Selo da partida: correção do visual (v2.4.7)

Captura do usuário na v2.4.6: o texto "5 Pactos +145%" apareceu, mas sem o fundo escuro, e o ícone (56×63) ficou grande e encostado no texto.

- Causa do fundo: `imgCoinBg` e `imgCoin` não são desenhados pela geometria do NGUI, e sim por `SpriteRenderer` (componentes lidos do prefab). O tamanho visível vem da escala do transform (fundo 75×54 para 163×53 unidades, moeda 60×60), não de `SetDimensions`. `NGUITools.AddChild` zera a escala do clone para 1, e o fundo ficou microscópico.
- Correção: o clone recebe de volta a escala do original; para alargar, a escala x é `75 × largura / 163`, com a borda direita fixa em `342.7`.
- Ícone do tamanho da moeda (46×52); texto tamanho 28 com borda direita em `289`, para não encostar no ícone.
- O número das moedas usa uma fonte bitmap de dígitos (`txtKillEnemyCount`, `mFont` 7175…), sem letras; o texto dos Pactos continua na fonte de contorno do jogo ("Fase 1/10").
- Estado: compilado; não visto no aparelho.

## Selo da partida só com o bônus (v2.4.8)

Pedido do usuário: mostrar só a porcentagem, porque os Pactos já foram escolhidos antes da partida.

- Texto `kinja::pact_hud_percent` ("+30%" a "+145%"), sem idioma.
- Rótulo clonado de `ProgressPage/txtFeverTimePercent`, que usa a fonte bitmap das moedas `supercell_num` (`clientgameobjectsui1.ht`; caracteres ` %+-.0123456789KSks`), sem filhos. Tamanho 35 e borda direita em `293.8`, iguais ao número das moedas. O fundo fica no mínimo de 163, igual ao do contador.
- `pacts_test.cpp` confere que todos os 31 textos possíveis só usam caracteres da fonte (só compilado).
- Estado: compilado; não visto no aparelho.

## Selo da partida como cópia do contador de moedas (v2.4.9)

Captura da v2.4.8: fonte e ícone iguais aos das moedas, mas o fundo escuro ainda não aparecia (mesmo com a escala do `SpriteRenderer` restaurada). Causa do fundo invisível não confirmada (sem logcat). Pedido do usuário: replicar o elemento e mudar só a função.

- `OfflinePacts.FightBadge` agora é um clone do `txtKillEnemyCount` inteiro (rótulo `supercell_num` 35, pivô Right, e os filhos `imgCoinBg`, `imgCoin`, `NumberRenderer`), em `(293.8, -204)`. `NGUITools.AddChild` só zera o transform da raiz; os filhos ficam com escala, posição e renderer originais.
- `imgCoin` e `NumberRenderer` são desativados no clone; o ícone dos Pactos (UITexture 46×52, profundidade 95) fica em `x = 24.4`, onde estava a moeda.
- O texto do rótulo é `pact_hud_percent` ("+145%"), tamanho 35. O fundo não é alterado ("+145%" cabe no fundo de 163 do contador).
- Estado: compilado; não visto no aparelho.

## Selo da partida só com widgets NGUI (v2.4.10)

Captura da v2.4.9 (clone do contador inteiro): só o ícone dos Pactos apareceu; nem o fundo nem o texto.

- Conclusões dos testes no aparelho: cópias dos filhos `SpriteRenderer` do contador (`imgCoinBg`, `imgCoin`) não aparecem (v2.4.6 e v2.4.9), e os dígitos das moedas são desenhados pelo `NumberRenderer`, não pelo `UILabel` (o clone com o `NumberRenderer` desativado não mostrou texto). Aparecem os widgets NGUI comuns: `UITexture` (ícone) e `UILabel` na fonte das moedas (v2.4.8).
- Fundo: `assets/ui/pacts_hud_bg.png`, gerado do próprio sprite `tips_bg3` do jogo (`clienttextures7a.ht`, 75×55, preto com alfa 92, bordas de 9 fatias 18/19; fonte em `docs/development/source-art/tips_bg3_source.png`) esticado para 163×53 em 2× com os cantos preservados. `UITexture` 163×53 em `(261.2, -204)`, mesmo tamanho e posição do fundo das moedas, uma linha abaixo.
- Ícone em `(318.2, -204)` (46×52); texto "+145%" clonado de `txtFeverTimePercent` (`supercell_num`, 35, pivô Right) com borda direita em `290`.
- `load_icon_texture` virou `load_ui_texture(asset, handle)`, usado pelo ícone e pelo fundo.
- Estado: compilado; não visto no aparelho.

## Selo da partida com os dígitos do jogo (v2.4.11)

Captura da v2.4.10: fundo, ícone e posição certos; o "+145%" (rótulo `supercell_num`) tinha contorno mais grosso, sem a sombra de baixo, e um pouco maior que o número das moedas.

- Causa: o `UILabel` do contador (`txtKillEnemyCount`) fica desativado no prefab (`m_Enabled` 0); os dígitos são os sprites `InGameNumbers_0..9` (`clienttextures62.ht`, 84 px, corpo branco de 73 px, contorno preto de ~5 px e 1 px a mais embaixo) desenhados pelo `NumberRenderer`. O rótulo usado como modelo tinha `mEffectDistance` 3×3.
- `tools/assets/make_pacts_hud_numbers.py` gera `ui/pacts_pct_<N>.png` para os 15 bônus possíveis (somas lidas da tabela `PactDef` de `pacts.h`: 25, 30, 35, 50, 55, 60, 65, 80, 85, 90, 95, 110, 115, 120, 145) com esses sprites; "+" e "%" vêm da `supercell_num` (atlas `Common_N`) escalados para o corpo dos dígitos, com contorno de 6 px e 1 px de sombra embaixo. Fontes em `docs/development/source-art/in-game-numbers/`.
- No selo, o `Text` virou `UITexture` com a imagem do bônus da partida, altura 32 (o número das moedas tem ~34), largura proporcional ao PNG, borda direita em `290`.
- Estado: compilado; não visto no aparelho.

## Fundo do selo mais largo (v2.4.12)

Captura da v2.4.11: dígitos iguais aos das moedas; o "+" ficava fora do fundo escuro (largura 163, a do fundo das moedas). O fundo agora tem 195 de largura, mesma altura (53) e mesma borda direita (`342.7`) do fundo das moedas, e cobre o "+145%" (126 unidades a partir de x≈164) com folga parecida com a do número das moedas. `ui/pacts_hud_bg.png` passou a ser gerado por `tools/assets/make_pacts_hud_numbers.py` (9 fatias de `tips_bg3`, cantos preservados). Estado: compilado; não visto no aparelho.

## Ouro dos Pactos na tela de resultado (v2.4.13)

Pedido do usuário: no resultado, mostrar quanto do ouro ganho veio dos Pactos, em moedas, com o símbolo dos Pactos (captura da tela: cartões de ouro, gemas e fragmentos sob a faixa "Capítulo 1").

- Tela `UINewFightResult` (`clientgameobjectsuib3.ht`): os cartões são `GoodsItem` clonados em `Centent/PageObj` (cartão `tuqi_0` 138×138, ícone `imgIconBg/imgIcon`, número `imgIconBg/imgNumBg/txtNum`, fonte TTF 25 com contorno).
- Hooks novos (prólogos lidos do `libil2cpp.so`, sem instrução relativa ao PC): `RefreshPage` `0x10b0468` (`ff8303d1 e923076d fc6f08a9 fa6709a9`) e `DoUpdate` `0x10b1b10` (`e80f1dfc f44f01a9 fd7b02a9 fd830091`).
- O cartão de ouro é achado percorrendo os filhos de `PageObj` e chamando a propriedade pública `GoodsItem.IconWidget` → `UISprite.spriteName` == "101" (ícone do item 101 na `ItemCfg`), sem ler campos privados.
- Pílula `OfflinePacts.ResultGold`, filha do cartão (acompanha animações), 104 unidades abaixo do centro: fundo `pacts_hud_bg.png`, ícone dos Pactos 34×38 e "+N" clonado do `txtNum` do cartão (tamanho 26), centralizados. N = `run_pact_bonus_gold`, o ouro que o bônus somou na partida (já incluído no total do cartão). Sem bônus (derrota, sem Pactos), nada aparece.
- `DoUpdate` tenta de novo por até 180 quadros se o cartão ainda não existir.
- Estado: compilado; não visto no aparelho.

## Tudo o que vem dos Pactos marcado no resultado (v2.4.14)

Captura da v2.4.13: a pílula "+2675" apareceu sob o cartão de ouro (4.520 = 1.845 de base + 2.675 dos 5 Pactos). Pedido do usuário: tudo o que vem dos Pactos precisa de sinalização. Os Pactos dão ouro e EXP de combate na vitória e +2 fragmentos com Hardcore; gemas e cristais azuis (a cada 3 vitórias e prêmios de capítulo) não recebem bônus.

- Cartões identificados pela propriedade pública `GoodsItem.Cfg` (linha `Item` da `ItemCfg`) e seu campo público `id`, no lugar do nome do sprite.
- Ouro: como na v2.4.13. EXP: não tem cartão nessa tela (vai para a barra da conta); uma segunda pílula sob o cartão de ouro, 52 unidades abaixo da primeira, com o ícone de EXP: clone do `imgIcon` do cartão com o sprite "104" (o atlas `ItemIcon` tem 101 e 104). Valor `run_pact_bonus_exp`.
- Fragmentos: `plan_victory_hero_fragments` grava `run_pact_fragment_item` (o `fragment_id` do herói) e `run_pact_bonus_fragments` (2 com Hardcore, 0 se o Hardcore caiu por revive); pílula "+2" sob esse cartão. Zerados em `EnterFight`.
- Estado: compilado; não visto no aparelho.

## Fileira de pílulas e nome "Pactos" (v2.4.16)

Captura da v2.4.15 (Capítulo 2, duas fileiras de cartões): as pílulas sob o cartão de ouro cobriam a segunda fileira. O badge novo dos Desafios foi aprovado.

- Máximo de pílulas: 3 (ouro, EXP e fragmentos do Hardcore), os únicos ganhos com bônus.
- Agora formam uma fileira centralizada no vão entre a faixa do capítulo (`imgSectionBg`, base em y 143,8 de `Centent`, 113,8 em `PageObj`) e o topo da primeira fileira de cartões (posição lida do cartão de ouro por `Transform.localPosition`; `y = (y_cartão + 69 + 113,8) / 2`). Na captura, o vão tinha cerca de 98 unidades; a pílula tem 46.
- Cada pílula leva o ícone do que representa, copiado do `imgIcon` dos cartões: moeda (cartão 101), EXP (mesmo ícone com o sprite "104") e o fragmento do herói (cartão do `fragment_id`). Espaço de 16 entre pílulas.
- Nome encurtado a pedido do usuário ("Pactos de Punição" ficava grande sob o ícone da Home): `pact_home_label` e o título do modal passam a "Pactos" nos 16 idiomas, com a mesma palavra do selo da Home ("契约", "Pacts", "パクト", "Пакты", "العقود", "Paktlar" etc.). O aviso de bloqueio em turco deixou de citar "Ceza Paktları". Títulos conferidos no navegador interno (pt, en, ar, ja).
- Estado: compilado; não visto no aparelho.

## Fileira no referencial da tela (v2.4.17)

Captura da v2.4.16 (Capítulo 3, duas fileiras): o nome "Pactos" na Home ficou certo; a fileira de pílulas apareceu na altura da segunda fileira de cartões e deslocada para a direita, saindo da tela. O valor do ouro (+4323) estava certo. Causa: a fileira era filha do pai dos cartões e usava a `localPosition` do cartão de ouro, mas esse pai tem origem e escala próprias em tempo de execução (o prefab não mostra isso).

- A fileira agora é filha de `Centent` (centro da tela, mesmo referencial da faixa do capítulo). O topo do cartão de ouro (`(0, 69, 0)` no cartão) é levado para `Centent` com `Transform.TransformPoint` e `InverseTransformPoint`; `y = (topo + 143,8) / 2`, `x = 0`.
- Estado: compilado; não visto no aparelho.

## Altura da fileira (v2.4.18)

Captura da v2.4.17 (Capítulo 4): fileira centralizada na horizontal e abaixo da faixa, mas encostando no topo dos cartões (centro por volta de 100 px; o meio do vão, entre ~47 px e ~108 px, seria ~78 px).

- Hipótese mais provável: os cartões entram com animação de escala e a medida pegava o cartão ainda encolhido. O topo agora é `localPosition + (0, 69)` no pai do cartão, convertido para `Centent`, sem passar pela escala do próprio cartão.
- A base da faixa é lida do próprio `imgSectionBg` (ponto `(0, -45)`) em vez do valor fixo 143,8 (que fica como reserva).
- Folga mínima: a pílula não fica a menos de 6 unidades do topo dos cartões, se a faixa deixar espaço.
- O log registra o topo dos cartões e a base da faixa usados.
- Estado: compilado; não visto no aparelho.

## Fases seguintes

- Fase 3: missões de Pactos na aba Desafios (categoria nova em `challenges.h`).

## Botão na fileira da Home (após v3.0.0)

A pedido do usuário, o botão saiu da coluna esquerda e virou o terceiro da fileira acima do Jogar: Atividades, Ganhos Parados, Pactos.

- `OfflinePacts.Open` agora é filho de `Content/Page/Main/Bottom/mainGrid`, a `UIGrid` do jogo (pivô central, célula de 132, ignora inativos, ordem dos filhos). `Reposition` centraliza a fileira com um, dois ou três botões, então perfis novos também ficam certos.
- Caixinha: clone de `btnActivityPage/imgIcon`, cópia inativa da arte `huodong_kuang` que os vizinhos desenham como malha; espelhada, porque neles a sombra cai para a esquerda.
- O nome "Pactos" saiu. Com Pactos ligados, a tarja de Ganhos Parados (`txtHangUpCountDown`, clonada) mostra o bônus, "+55%": branco quando vale no capítulo escolhido, vermelho quando não vale. Sem Pactos, só o ícone. Como antes, a tarja não muda ao trocar de capítulo sem sair da Home.
- **Visto no BlueStacks, em pacote de teste:** perfil novo (Pactos sozinho no centro), save avançado (os três alinhados, 132 px entre eles), toque nos Pactos e em Atividades, tarja vermelha com dois Pactos no capítulo 10. Depois, no Capítulo 5: tarja branca e toque em Ganhos Parados. Não vistos: celular físico e outra proporção de tela.

## Liberação no Capítulo 5 (após v3.0.0)

Decisão do usuário: os Pactos abrem ao chegar no Capítulo 5 (`kPactUnlockChapter` em `pacts.h`), entre Ganhos Parados (Capítulo 2 vencido) e Atividades (Capítulo 7).

- Antes disso o botão da Home não é criado, um Pacto ligado no save não tem efeito na partida e não bloqueia o Jogar. O save não é alterado.
- **Desafios Diários:** os 3 de Pactos (índices 39 a 41) não saem; a vaga recebe outro da mesma categoria. Se o Capítulo 5 for alcançado num dia em que a vaga seria de Pactos, o desafio troca: um já completo continua completo, e o progresso parcial do antigo não vale para o novo (`sync_profile_snapshots`). O fim de cada partida agora sincroniza o capítulo antes de contar o progresso. As 4 conquistas de Pactos continuam visíveis.
- **Validação:** testes de host (um ano de sorteios, com a troca no meio do dia); no BlueStacks, botão ausente num save do Capítulo 4 e presente num do Capítulo 5. Não vistos: a liberação ao vencer o Capítulo 4 jogando, e um Pacto ligado num save abaixo do 5.
