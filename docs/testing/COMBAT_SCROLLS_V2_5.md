# Balanceamento de pergaminhos de combate (Fase 1, v2.5, branch `feature/html-chests-pause`)

Ajuste de progressão dos pergaminhos de equipamento (`20001`–`20006`) em combate, sem alterar saves, `BackupStore.java`, Pactos, HangUp ou textos de interface.

**Estado: compilado, empacotado num APK de laboratório (`build/kinja-run-offline-v2.5.0-lab-scrolls1.apk`, `audit1`, chave de laboratório, sem registro no histórico e sem instalação). Nada foi visto no aparelho.**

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

## Validação

- `offline/native/build-native.ps1`: compilado sem erros (`libkinjaoffline.so` SHA-256 `967FAEED8BFC52212FA0FD0A85061A8658B2652AE775B0A39BA5B10DF2334ED7`, avisos habituais pré-existentes).
- `tests/run-host-tests.ps1`: `BackupStoreTest` **PASSOU**; 12 testes C++ (incluindo o novo `combat_scrolls_test`) **COMPILADOS** com clang do NDK (não executados, sem compilador de host).
- `offline/build.ps1 -PackageApk` (`v2.5.0-lab-scrolls1`, `audit1`): APK assinado (`build/kinja-run-offline-v2.5.0-lab-scrolls1.apk`, SHA-256 `B0E95A284984701C599AB3F5CD6DF599F000333FC97BFCA272D2FBDB1EE65C29`). APK de laboratório anterior (`v2.5.0-lab-death1`) removido.

## A confirmar no aparelho

1. Vencer no Cap. 1–4: tela de resultado exibe todos os 6 tipos de pergaminho (`20001`–`20006`) com mínimo de `+1` cada (+ drops), persistindo após reiniciar.
2. Vencer no Cap. 10–19: mínimo de `+3` de cada tipo (+ drops + pity restaurado sem perder Manuais `6001`).
3. Chegar ao boss e morrer (`boss_partial_payout`): tela de derrota exibe os 6 tipos de pergaminho com os drops da run + metade do piso (`+1` nos Caps. 1–19, `+2` nos Caps. 20–39), persistindo no inventário após reiniciar.
4. Morrer **antes** de chegar ao boss: continua pagando `0` pergaminhos.
