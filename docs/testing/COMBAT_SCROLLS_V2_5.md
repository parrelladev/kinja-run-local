# Balanceamento de pergaminhos de combate e inatividade (Fases 1 e 2, v2.5, branch `feature/html-chests-pause`)

Ajuste de progressão dos pergaminhos de equipamento (`20001`–`20006`) em combate (Fase 1) e na inatividade/HangUp (Fase 2), sem alterar formato de saves, `BackupStore.java`, Pactos ou textos de interface.

**Estado:**
- **Fase 1 (combate):** validada pelo usuário no aparelho (`v2.5.0-lab-scrolls1`).
- **Fase 2 (HangUp conservador):** compilada e empacotada no APK de laboratório (`build/kinja-run-offline-v2.5.0-lab-scrolls2.apk`, `audit1`, chave de laboratório, sem registro no histórico e sem instalação). **Ainda não vista no aparelho.**

## Causa observada (1.9.1 + offline)

1. **Bug no *pity* nos Capítulos 10+:** `collect_local_combat_drop` só incrementava `empty_book_rolls_this_run` quando `item_id == 0`. A partir do Capítulo 10, o Manual de Herói (`6001`) ocupa ~50% do peso nas pools de monstros comuns, reduzindo a frequência de `item_id == 0` de ~96% para ~45% e fazendo os Capítulos 10–20 droparem **menos** pergaminhos do que os Capítulos 1–6.
2. **Variância do RNG 1/6:** sem piso fixo por tipo, juntar 14 pergaminhos específicos (`20001` para Arma Lv 23→24) levava 10–15 partidas em cenários de azar ou derrotas.
3. **Derrota no boss pagava 0 pergaminhos:** `pending_run_items` só entrava em `rewards` quando `passed == true`, apesar de `boss_partial_payout` já pagar 100% de ouro/gemas/EXP desde a v164.

## Regra implementada (`offline/native/combat_scrolls.h`)

Toda a regra pura fica em `offline/native/combat_scrolls.h` (testada em `tests/combat_scrolls_test.cpp`) e integrada em `offline/native/offline_bridge.cpp`:

1. **Correção do *pity* nos Caps. 10+ (`scroll_pity_step`):**
   - Em tabelas de monstros comuns elegíveis (`100020`–`100990`, múltiplos de 10), rolagens vazias (`item_id == 0`) **e** rolagens de Manual de Herói (`item_id == 6001`) avançam o contador de *pity* (`empty_book_rolls_this_run`).
   - Ao atingir 10 rolagens elegíveis sem pergaminho, concede `+1` pergaminho (`20001`–`20006`) **sem sobrescrever** o `6001` sorteado naquela morte.
   - Qualquer drop natural de `20001`–`20006` continua zerando o contador.
2. **Piso garantido na Vitória (`victory_scroll_floor`):**
   - Além dos drops de combate da partida, toda vitória soma **`+K` de cada um dos 6 tipos** (`20001`–`20006`), escalando pelo capítulo jogado (`region - 1`):

   | Capítulo jogado | `+K` por tipo (`20001`–`20006`) | Total garantido |
   |---|---:|---:|
   | 1–4 | +1 | +6 |
   | 5–9 | +2 | +12 |
   | 10–19 | +3 | +18 |
   | 20–29 | +4 | +24 |
   | 30–39 | +5 | +30 |
   | 40+ | +6 | +36 |

3. **Consolação na Derrota no Boss (`collect_boss_defeat_scrolls`):**
   - Quando `!passed && hero_reached_boss(roots)` (`boss_partial_payout`):
     - Mantém **100% dos pergaminhos (`20001`–`20006`) dropados pelos mobs** até chegar ao boss (outros itens não-pergaminho continuam exclusivos de vitória).
     - Soma **`max(1, floor(K / 2))` de cada tipo** (`+1` nos Caps. 1–19, `+2` nos Caps. 20–39, `+3` nos Caps. 40+).
   - Tudo entra em `rewards` antes de `persist_local_clear` (persiste em `seed_items.json`), aparece na tela de resultado (`G2C_EndGame.Items`) e sincroniza o inventário vivo via `apply_local_reward_items` (`ItemManager.OnItemInit`), limpando `pending_run_items` em seguida.

> **Desde a v3.2.0** o ganho por hora dobrou, acumula até 12 h e a Volta Rápida saiu: ver [IDLE_GAINS_V3_2](IDLE_GAINS_V3_2.md).

4. **Fase 2 — Inatividade / HangUp conservador (`hangup_scrolls`, ~25%–33% da taxa original):**
   - Por bloco cheio de **6 horas** (ou cada **Volta Rápida** grátis, máx. 3/dia), concede pergaminhos de **cada um dos 6 tipos** (`20001`–`20006`), escalando pelo capítulo selecionado (`CurSelectRegion - 1`):

   | Capítulo selecionado | Por tipo / 6 h | Total / 6 h | Taxa equivalente |
   |---|---:|---:|---:|
   | 1–9 | +1 | +6 | 1/h |
   | 10–19 | +2 | +12 | 2/h (~33% do original) |
   | 20–29 | +3 | +18 | 3/h (~30% do original) |
   | 30–39 | +4 | +24 | 4/h (~25% do original) |
   | 40+ | +5 | +30 | 5/h (~25% do original) |

   - Em coletas parciais (`0 < elapsed < 6 h`), calcula `total = floor(per_6h_per_type * elapsed / 3600)` e distribui de forma determinística entre `20001`–`20006` (rotação por `floor(last_claim / 3600) % 6`), garantindo que a prévia (`hangup_data_hook`) e a coleta (`reward_hangup_hook`) exibam e creditem exatamente os mesmos itens.
   - Em `reward_hangup_hook`, os pergaminhos são preparados em memória, gravados em `seed_items.json`, sincronizados no inventário vivo por `apply_local_reward_items` (`ItemManager.OnItemInit`) e revertidos para `items_before` em caso de falha ao salvar `hangup_local_state.json`.
5. **Desafios Diários (pergaminhos equilibrados) e Pactos Fase 3 (`challenges.h`, `challenges_runtime.h`, `BackupStore.java`, `challenges_i18n.js`):**
   - **Pergaminhos em todas as tarefas diárias e no Bônus 3/3:**
     - `kind 0`: Ouro + **`+2` de cada um dos 6 tipos** (`20001`–`20006` = 12 totais).
     - `kind 1` (Ouro + Gemas), `kind 2` (Gemas + Cristal), `kind 3` (Ouro + Manuais): acrescentam **`+1` de cada tipo** (`6` totais).
     - **Bônus Diário 3/3:** Chave Divina + 2 Cristais + **`+2` de cada tipo** (`12` totais).
     - `serialize_ui_rewards` agrupa as 6 entradas `20001`–`20006` numa única pílula `{type:"book", amount:6|12}` na UI, creditando todos os 6 tipos no inventário ao resgatar.
   - **Missões Diárias de Pactos (pool 39 → 42, 14 por slot, índices 39..41 preservando 0..38):**
     - `d_pact_win_1` (Slot 0): *"Pacto Selado"* — vencer 1 capítulo com ≥ 1 Pacto ativo.
     - `d_pact_multi_1` (Slot 1): *"Aposta Alta"* — vencer 1 capítulo com 2+ Pactos ativos.
     - `d_pact_hardcore_1` (Slot 2): *"Sem Segunda Chance"* — vencer 1 capítulo com o Pacto Hardcore ativo.
   - **Conquistas Permanentes de Pactos (50 → 54 famílias, 220 → 237 tiers, 4 novos `ChallengeStat` 39..42):**
     - `a_pact_clears` (*"Portador dos Pactos"*, `combat`, 5 tiers: 1/5/15/35/75 vitórias com ≥ 1 Pacto).
     - `a_pact_multi` (*"Fardo Pesado"*, `skill`, 4 tiers: 1/5/15/30 vitórias com 3+ Pactos).
     - `a_pact_hardcore` (*"Voto Hardcore"*, `skill`, 4 tiers: 1/5/15/30 vitórias com Hardcore).
     - `a_pact_all` (*"Mestre da Punição"*, `skill`, 4 tiers: 1/3/10/20 vitórias com todos os 5 Pactos).
   - `parse_challenges_state` e `BackupStore.java` aceitam tanto saves/backups antigos (39 `Stats` / 50 `AchClaimed`) quanto novos (43 / 54). Ícone `pact` em `challenges.html` atualizado para `icon_pacts.png`, e traduções nos 16 idiomas acrescentadas em `challenges_i18n.js` (apenas pt e en revisados).

## Validação

- `offline/native/build-native.ps1`: compilado sem erros (`libkinjaoffline.so` SHA-256 `E5E4335A76D8CC559B4424FE002E83927E12024E9FC29314827E94456141AF6B`, avisos habituais pré-existentes).
- `tests/run-host-tests.ps1`: `BackupStoreTest` **PASSOU** (2.450 asserções); 12 testes C++ (incluindo `combat_scrolls_test` Fases 1–2 e `challenges_test` com 42 diárias, 237 conquistas, pergaminhos nas diárias, Pactos e migração 39/50) **COMPILADOS** com clang do NDK (não executados, sem compilador de host).
- `offline/build.ps1 -PackageApk` (`v2.5.0-lab-pacts3`, `audit1`): APK assinado (`build/kinja-run-offline-v2.5.0-lab-pacts3.apk`, SHA-256 `BA12459FB6C3C0F3863D72C3820C9594DC3FCD8994A7D6C8AF02B56B9E1D40DB`). APK de laboratório anterior (`v2.5.0-lab-scrolls2`) removido.
- **No aparelho (relato do usuário):** Fase 1 (combate), tela de morte HTML e pausa HTML validadas na `v2.5.0-lab-scrolls1`.

## A confirmar no aparelho (Fase 2 HangUp + Diárias/Pactos Fase 3)

1. Abrir o painel de Inatividade (`UITimeGainPanel`) após ≥ 30–60 min acumulados e usar **Volta Rápida** grátis: confirmar ícones de pergaminhos, crédito no inventário e persistência após reiniciar.
2. Abrir **Desafios e Conquistas**: confirmar pílula de pergaminhos (`6` ou `12`) em todas as 3 diárias e no Bônus 3/3; ao resgatar, conferir se todos os 6 tipos (`20001`–`20006`) sobem no inventário.
3. Na aba **Conquistas**, conferir o total `X / 237` e as 4 novas famílias de Pactos com `icon_pacts.png` (`Portador dos Pactos`, `Fardo Pesado`, `Voto Hardcore`, `Mestre da Punição`); vencer 1 capítulo com Pactos ativos e conferir o progresso/resgate.
4. Exportar e reimportar um Backup no aparelho para confirmar a validação de `challenges_state.json` com 43 `Stats` / 54 `AchClaimed`.
