# Correções de combate/baús e ajuste de ouro (v163)

Relato de jogador (15/12/2026) cobrindo três defeitos e um ajuste de economia de ouro, aprovado pelo usuário para aplicação conjunta.

## 1. Capítulo desbloqueado ao morrer

- **Sintoma:** ao morrer por volta da 7ª onda (observado entre os capítulos 13→14 e 15→16, de forma intermitente), o capítulo seguinte era desbloqueado como se o jogador tivesse vencido.
- **Causa provada:** `fight_won()` em `offline/native/offline_bridge.cpp` inferia vitória apenas por `FightDataManager.CurrentRegion > FightDataManager.RegionCount`, sem conferir se o herói estava vivo. No cliente original 1.9.1 (`GameSceneManager.OnGetFightResult`, RVA `0x26962c8`–`0x26963c4`), a vitória exige `FightDataManager.GetCurPlayerHp() > 0`.
- **Correção:** `fight_won()` agora exige `FightDataManager.GetCurPlayerHp() > 0` e `!GameSceneManager.DropDie` além de `current_region > region_count`, registrando em log quando `current_region > region_count` ocorre com o herói morto.

## 2. Chaves roxas ilimitadas no "Abrir de novo" do Baú de Diamante

- **Sintoma:** ao abrir o Baú de Diamante e receber chaves roxas, continuar clicando em "Abrir de novo" dentro da tela de resultado permitia abrir repetidamente acumulando chaves sem descontá-las; só ao voltar à Loja e abrir pelo cartão a chave era descontada.
- **Causa provada:** `treasure_box_on_open_by_item_hook` só marcava `chest_payment_context = 3` (pagamento por chave) durante `TreasureBoxItem.OnOpenByItem` (cartão da Loja). O botão "Abrir de novo" (`UIOpenChest.OnClickAgain`, RVA `0x10C7AFC`) verifica `ItemManager.GetOwnItemNum(Cfg.open_item_id) > 0` e chama `ShopManager.BuyTreasureChest` diretamente, chegando com `payment_state == 0` em `local_chest_purchase`, que caía na rota de moeda sem debitar a chave.
- **Correção:** em `local_chest_purchase`, quando `payment_state == 0` e `open_item_id > 0`, o bridge verifica o saldo vivo do item e seleciona automaticamente a rota de chave (`pay_with_item = true`) sempre que houver chaves suficientes para o sorteio (`>= draw_count`), mantendo a mesma prioridade do servidor original.

## 3. Tela de resultados do Baú de Diamante presa quando só vêm itens verdes

- **Sintoma:** ao abrir um Baú de Diamante sem item raro (ex.: só itens verdes), o jogador ficava preso na tela de resultados e precisava usar o botão Voltar do Android/BlueStacks para sair.
- **Causa provável (estática, a confirmar em jogo):** em `UIOpenChest.OnClickSkip` (`0x10C2F74`) e `ShowOpenChestAnim` (`0x10C32B0`), quando todos os itens têm `quality <= 3`, o skip pula direto para a tela final (`_complete = true`) e restaura os botões. Porém, os callbacks de animação `UIOpenChest.OnChestShowContent` (`0x10C4420`) e `UIOpenChest.OnTreasureBoxOpenFrame` (`0x10C5954`) não checam `_complete`; se dispararem após o resumo, reativam o overlay/máscara sobre a tela, e `OnClickChestReusltMask` (`0x10C7ACC`) retorna cedo quando `_complete == true`.
- **Correção:** dois hooks com trampoline (prólogo verificado de 16 bytes, sem instruções PC-relative) em `UIOpenChest.OnChestShowContent` (`0x10C4420`) e `UIOpenChest.OnTreasureBoxOpenFrame` (`0x10C5954`) retornam imediatamente quando `_complete != 0`.

## 4. Ajuste de economia de ouro

Pedido do usuário (15/12/2026) para tornar a progressão offline mais fluida:

- **Ouro por abate (3×):** base sobe de `5 / 25 / 50` para `15 / 75 / 150` em `offline/native/combat_exp.h` (`kKillGoldMultiplier = 3`), mantendo a escala P4 (`× hour_exp / 150` da linha `TimeGainCfg` do capítulo jogado). O EXP por abate permanece `5 / 25 / 50 × escala`.
- **Gemas por abate:** mantidas em `floor(ouro do abate / 2)` sobre o novo ouro escalado (decisão explícita do usuário).
  - Oráculo (104 comuns / 2 elites / 1 chefe): Cap. 1 = 1.860 ouro / 877 gemas; Cap. 11 = 5.580 ouro / 2.737 gemas; Cap. 20 = 8.556 ouro / 4.225 gemas.
- **Ouro de inatividade (HangUp, 3×):** `get_hangup_rates` aplica `kinja::scale_hangup_gold(hour_gold)` (`kHangUpGoldMultiplier = 3`, com saturação segura para `hour_gold * 6`), afetando a coleta normal e a Volta Rápida grátis (6 h).
- **Resgate diário da Loja:** `kShopDailyGold` sobe de `30.000` para **`60.000`** (mantendo `30.000` e `4.000` aceitos na recuperação de journals pendentes de builds anteriores, e alinhando o cartão da Loja para exibir `60.000`).

## Build normal v163

- `v163-bugfix-ouro` (`com.habby.kinjarun.offline.audit1`, sem QA, commit `a519064`), gerada por `new-normal-build.ps1` com certificado de laboratório conferido e 13 seeds iguais a `offline/assets`.
- APK: `build/kinja-run-offline-lab-v163-bugfix-ouro.apk`, SHA-256 `7E2B8ED564B212295B5AF138CE24B8D75C1FEB8EEA166483B4B506F9F59E9ABF`.
- `libkinjaoffline.so`: SHA-256 `7C56241101904FE120F90A328C288DB97BA768C9505AAF3E4653BED428F2EEC1` (igual à do APK).
- Não instalada nem testada em jogo.

## Validação

- **Compilação ARM64:** `libkinjaoffline.so` compilada sem novos avisos (apenas o aviso habitual de `equipment_rewards`).
- **Testes de host:** `BackupStoreTest` passou; `combat_exp_test` atualizado com o novo oráculo 3× e `scale_hangup_gold` (compilado com clang do NDK; não executado no host sem compilador nativo).
- **Sem jogo:** nenhuma das 4 alterações foi validada em gameplay ou tela ainda.

## Como testar

1. Morrer em combate em capítulos avançados (ex.: Cap. 13–16) e conferir que o capítulo seguinte não é desbloqueado e que o log `Local completion inference` mostra `hp=0` e `passed=0`.
2. Abrir Baú de Diamante tendo chaves roxas (e/ou ganhando chaves roxas no sorteio) e clicar em **Abrir de novo** várias vezes: o saldo de chaves deve diminuir a cada abertura até acabar, passando então a cobrar gemas.
3. Abrir Baú de Diamante (inclusive clicando em Skip quando só vierem itens verdes/azuis) e conferir que o botão de fechar/voltar funciona normalmente sem precisar do botão Voltar do Android.
4. Conferir ouro e gemas por vitória (~3× ouro e ~3× gemas sobre a v160), ouro de inatividade/Volta Rápida (3×) e cartão/crédito do resgate diário da Loja (`60.000`).
