# Telemetria de combate e auditoria estática — Build 0 (P9) sobre a v155

Primeira build do plano de rebalanceamento aprovado pelo comitê (handoff "Especificação de Implementação — Rebalanceamento da Progressão"). **Nenhuma regra de recompensa mudou**: nenhum valor pago, nenhum schema de save e nenhum hook novo. A build só observa as partidas e escreve uma linha de log por partida.

Origem de cada número:

- **[tabela]**: tabelas 1.9.1 do acervo (`<archiveRoot>/analysis/bundles/tables/clientdata.ht`).
- **[código]**: lido no bridge.
- **[jogo]**: observado em partida. Ainda não há dado de jogo desta build.

## 1. Auditoria estática

### 1.1 `AccountLevelCfg` (insumo da Build 4, P1)

`AccountLevelCfg.reward` aponta para linhas de `Reward` (`RewardCfgData`). [tabela]

| Níveis | Linha `Reward` | Conteúdo |
|---|---|---|
| 1 | 20009993 | 2.000 ouro, 10 energia |
| 2 | 20009994 | 3.500 ouro, 10 energia |
| 3 | 20009995 | 5.000 ouro, 10 energia |
| 4 | 20009996 | 6.500 ouro, 10 energia |
| 5 | 20009997 | 8.000 ouro, 10 energia |
| 6–30 | 20009998 | só 10 energia |
| 31–200 | 20009999 | 100 gemas, 10 energia |

- Níveis 1–5: **25.000 ouro no total**, em valores diferentes por nível. Não são 25.000 por nível.
- Níveis 6–30: nada além de energia, que é infinita offline. Na prática, zero.
- Gemas: **níveis 31 a 200 inclusive**, 170 níveis × 100 = 17.000 gemas. O handoff dizia 31–199. O nível 200 tem `cost_exp = 999.999.999` (teto) e a mesma recompensa.
- **Em aberto para a Build 4:** a linha L paga ao *chegar* no nível L ou ao *completar* o nível L? Isso muda o intervalo do backfill (por exemplo, se o nível 1 inicial já conta). Nenhum código do cliente sobre isso foi lido.

### 1.2 `GameRegion` / `Reward`: primeiras vitórias (insumo da Build 2, P2)

`GameRegion.section` confirma: **Capítulo N = região N+1** (região 12 tem `section "11"`). [tabela]

O planejador atual só aceita recompensas fixas. A primeira vitória das regiões 2–5 é um item conhecido (baús 100001–100004). Nas demais, `first_win_reward_type = 1` com IDs `1000xx` que **não existem no `ItemCfg`** (o `ItemCfg` só tem 100001–100004). O bridge então tenta ler o ID como linha de `Reward`: [tabela] + [código]

| Regiões (Capítulo) | `first_win_reward` | Linha `Reward` | Situação hoje |
|---|---|---|---|
| 11, 12 (Cap. 10, 11) | 100010, 100011 | existe, **vazia** (nenhum campo preenchido) | fica "devida" para sempre |
| 21, 31, 41, 51 (Cap. 20, 30, 40, 50) | 100020…100050 | sorteio: `0_8700_1`, seis livros `2000x_45_1` (Cap. 20; 48/51/54 nos seguintes), `300101_30_1` | fica "devida" (formato de 3 partes recusado) |
| 22, 32, 42 (Cap. 21, 31, 41) | 100021…100041 | sorteio: seis livros `2000x_100_1` | fica "devida" |
| 6–10, 13–20, 23–30, 33–40, 43–50, 56, 66, 76 | 100005…100076 | **não existe** | fica "devida" para sempre |

Observações para o comitê:

- São 9 linhas `Reward` reais (as do dossiê), mas **cerca de 40 outras regiões** apontam para IDs que não existem nem como item nem como `Reward`. A Build 2 precisa decidir o que fazer com elas. O mais provável é fechar como `missing_row`, do mesmo jeito que `empty_table`.
- O formato de 3 partes parece ser `ItemId_Peso_Quantidade`. É o que diz o comentário de `chapter_rewards.h`, e os pesos fecham em 9.000 (8.700 + 6×45 + 30). Se for isso, o sorteio paga **1 livro** (ou nada), e não "×45–100 livros":
  - Cap. 20/30/40/50: cerca de **97% de chance de nada** (8.700/9.000); senão 1 livro ou 1 item 300101.
  - Cap. 21/31/41: 1 livro aleatório.
  - O formato ainda precisa ser confirmado no código do cliente (`RandomRewardPack`) antes da Build 2.
- Os marcos de progresso (`progress_reward`) de todas as regiões auditadas são fixos (`ItemId_Count`) e já são pagos.

### 1.3 Capítulo ↔ região nos hooks [código]

| Ponto | Espaço usado |
|---|---|
| `enter_fight_hook` → `active_region` | região (Cap. 1 = 2) |
| Assistência do Cap. 2 (`deduct_*_hp_hook`) | `active_region == 3` (Cap. 2) |
| `chapter_rewards.h`, `persist_local_clear`, ledger | região (`região*100 + slot`) |
| `seed_regions.json` `MaxRegion`/`RegionId` | região |
| `get_hangup_rates` | `SceneDataManager.CurSelectRegion` (região) → tenta `TimeGainCfg.GetCfg(região − 1)`; se não existir, `GetCfg(região)` |

### 1.4 Achado: a inatividade paga um capítulo atrás

`TimeGainCfg.chapter` é chave **de região**, não de capítulo: [tabela]

- As chaves vão de 2 a 154, e não existe a chave 1.
- As linhas `Reward` da própria inatividade dizem isso. A chave 2 usa `reward_id 1001001`, descrita como "挂机第1章奖励1" (inatividade, capítulo 1). A chave 12 usa `1011xxx`, "capítulo 11".

Como o bridge usa `região − 1`, cada capítulo N ≥ 2 recebe a taxa do capítulo N−1. No Cap. 1 a chave 1 não existe e o código cai na chave 2, que é a certa por acaso. [código]

| Capítulo | Taxa paga hoje (chave região−1) | Taxa da linha do capítulo (chave região) |
|---|---|---|
| 1 | 150 | 150 |
| 11 | 420 | **450** |
| 20 | 660 | **690** |
| 50 | 1.530 | **1.560** |
| 150 | 4.470 | **4.500** |

- **Isto afeta o oráculo da Build 3 (P4).** Os valores do handoff (420/660/1.530/4.470) seguem a convenção atual do bridge. Pela tabela, os fatores seriam 450/690/1.560/4.500 ÷ 150.
- **Nada foi corrigido nesta build.** A decisão é do usuário: corrigir o HangUp (aumenta um pouco o rendimento parado) e/ou o P4.
- A telemetria registra as duas chaves para confirmar em jogo. Não foi lido o argumento que o cliente original passa a `TimeGainCfg.GetCfg` em `UITimeGainPanel`.

### 1.5 Derrota × abandono [código + dump]

- O bridge infere a vitória em `fight_won`: `FightDataManager.CurrentRegion > RegionCount`. Qualquer outro fim é "não passou". Não há hoje sinal que separe morte de desistência.
- O dump 1.9.1 mostra dois caminhos distintos:
  - `UIFightPause.OnClickFinish` (botão de encerrar na pausa);
  - `GameSceneManager.OnHeroDie` → `UIFightFail.UpdatePage(G2C_EndGame…)`, a tela de derrota.
- Não se sabe se o abandono chama `FightHelper.EndGame`. **Nenhum hook de UI foi adicionado**: hooks de UI já causaram crash na v141.
- Em vez disso, a telemetria registra sinais brutos dos managers no `EndGame` e marca a partida que nunca chegou ao `EndGame`. A distinção sai do teste em jogo, não de suposição.

## 2. O que a build faz

### Arquivos

- `offline/native/combat_telemetry.h` (novo, puro): `kEnableCombatTelemetry` (constante de compilação), acumuladores por partida, classificação comum/elite/chefe e formatação das linhas.
- `offline/native/offline_bridge.cpp`:
  - `enter_fight_hook` zera os acumuladores e emite as linhas pendentes da partida anterior;
  - `kill_enemy_hook`, `resurgence_hook` e `deduct_player_hp_hook` só incrementam contadores, **sem log no laço**;
  - `end_game_hook` lê os sinais e emite uma linha em **todo** caminho de retorno;
  - `plan_victory_hero_fragments` marca quantos fragmentos entraram.
- `tests/combat_telemetry_test.cpp` (novo).

### Contrato

- Os acumuladores recebem os mesmos valores que o hook já calculou. Nenhum valor de retorno, `set_*`, save ou ledger depende deles.
- As leituras usam getters e campos pelo nome, por IL2CPP, sem offsets:
  - `FightDataManager`: `CurrentRegion`, `RegionCount`, `KillEnemyCount`, `GetCurPlayerHp()`, `CoinCount`;
  - `GameSceneManager`: `FightOver`, `DropDie`, `KillBoss`, `FightingBoss`, `_resurgence`;
  - `SceneDataManager.CurSelectRegion` e `TimeGainCfg.GetCfg`.
- `last_error` é restaurado depois das leituras, para que uma falha de telemetria não mude o `status` do fluxo real.
- `kill_gold_sum` conta só abates. Marco de capítulo e moedas do chão saem em campos próprios (diferença de `run_gold_payout` antes e depois de cada etapa).

### Linhas (tag `KinjaOffline`)

- `KINJA_TELEMETRY v=1 event=run_end end_reason=victory|not_passed …`: uma por `EndGame`.
- `KINJA_TELEMETRY v=1 event=run_unterminated end_reason=unterminated …`: emitida no `EnterFight` seguinte, se a partida anterior nunca chegou ao `EndGame`.
- `KINJA_TELEMETRY v=1 event=run_late_kills …`: emitida no `EnterFight` seguinte, se houve `KillEnemy` depois do `EndGame` (já creditados pelo fluxo existente).

Campos de `run_end`:

- **Partida:** `region`, `chapter`, `enemy_count`, `run_duration_sec`, `revives`, `player_hits`, `force_kills`, `stage`, `passed`, `settled`.
- **Abates:** `kills_common`, `kills_elite`, `kills_boss`, `kills_total`, `kill_gold_sum`, `kill_exp_sum`, `kill_gem_sum`.
- **Sinais brutos dos managers:** `fdm_current_region`, `fdm_region_count`, `fdm_kill_enemy_count`, `player_hp`, `gsm_fight_over`, `gsm_drop_die`, `gsm_kill_boss`, `gsm_fighting_boss`, `gsm_resurgence`.
- **Progresso e inatividade:** `max_region_before`/`max_region_after`, `cur_select_region`, `hangup_key`, `hangup_rate_resolved`, `timegain_exp_key_region`, `timegain_exp_key_region_minus_1`.
- **Ouro e recompensas:** `coin_count_start`/`coin_count_end`, `floor_coin_delta`, `floor_gold_credited`, `chapter_milestone_gold`/`gems`/`exp`, `total_gold_awarded`, `gems_awarded`, `exp_awarded`, `fragments_awarded`, `drops=`, `items=`.
- `-1` significa "não lido".
- **Peças de equipamento:** `drops=`/`items=` só trazem itens. O bridge nunca concede equipamento em combate: `equipment_rewards` fica vazio, e é ele o aviso habitual de parâmetro não usado. Por isso não há campo de peças.
- **A telemetria continua ligada** em qualquer build futura, inclusive a próxima normal do `audit1` (Build 1), enquanto `kEnableCombatTelemetry` for `true`. Ela não muda pagamentos; desligar é trocar a constante.

As regras de Loja e de marco já tinham log de runtime e **não foram alteradas**:

| Regra | Texto a procurar |
|---|---|
| Resgate diário 30.000 | `Local Shop daily claim granted gold=30000` |
| Baú bronze 1.000 | `Local chest purchase committed route=currency chest=101 currency=` (saldo antes→depois) |
| Marcos de capítulo | `Chapter clear rewards region=` e `Chapter rewards settled at bootstrap` |
| 5 fragmentos/vitória | `Victory hero fragments hero=` |
| Moedas do chão | `Ground coins counter start=` (atenção: o `killGold=` dessa linha inclui o ouro de marco na primeira vitória; usar os campos do `run_end`) |

## 3. Validação

- `./tests/run-host-tests.ps1`: `BackupStoreTest` **PASSOU** (2136/82/41). Os 6 testes C++, incluindo o novo `combat_telemetry_test`, ficaram só **COMPILADOS**: não há compilador de host nem emulador conectado.
- `combat_telemetry_test` cobre:
  - classificação de abate;
  - composição do Cap. 1 (104/2/1 → 620 ouro, 620 EXP, 257 gemas);
  - a soma observada igual ao pagamento calculado;
  - zeragem de todos os acumuladores no início da partida seguinte;
  - abate tardio;
  - partida sem `EndGame`;
  - `floor_coin_delta` com contador reiniciado.
- "Não altera valores de retorno" **não é testável no host**: o bridge não tem teste de host. Na revisão do diff, todas as chamadas de telemetria são `void`, rodam depois do valor calculado e não escrevem em `run_*_payout`, save ou resposta.
- Compilação ARM64: só o aviso habitual (`equipment_rewards`).
- APK de teste: `build/kinja-run-offline-lab-v156-telemetry-qa.apk`, package **`com.habby.kinjarun.offline.qa.telemetry`** (perfil isolado; não toca o `audit1`).
  - SHA-256 do APK: `142DB68F8B61B260F906249E56571686B45438CD4FF588A6203835D8303DB970`.
  - `libkinjaoffline.so`: `60019F3D9FE40BA6B667C97A201A63877115A19980B5A882307063FF1238CBFB`, igual à do APK.
  - Não registrada como build normal; `clean-builds` não rodou.
- **Sem instalação e sem jogo.**

## 4. Roteiro em jogo (perfil de teste)

1. No `audit1` atual, exportar um backup `.kinjabak` (menu Backup). Isto só lê o save.
2. Instalar o APK `v156-telemetry-qa` (package `qa.telemetry`, separado) e importar esse backup nele. A importação entre packages diferentes foi validada na v141 (`qa.backup.source` → `qa.backup.destination`).
   - O backup leva `shop_daily_claim.json`. Se o resgate diário já foi feito hoje no `audit1`, o clone o recusa até o dia seguinte; isso não é defeito.
3. Com o aparelho ou emulador no ADB, capturar o log:
   ```powershell
   adb logcat -c; adb logcat -s KinjaOffline | Select-String 'KINJA_TELEMETRY|daily claim granted|chest purchase committed|Chapter clear rewards|Chapter rewards settled|Victory hero fragments|Ground coins counter'
   ```
4. Em cada um destes capítulos: **Cap. 1, Cap. 2 e o capítulo mais alto do save** (Cap. 11+; também Cap. 20/50 se houver):
   - a. **Vitória** normal.
   - b. **Derrota real:** morrer e **recusar o revive** (o revive offline é sempre concedido, então é preciso fechar a oferta).
   - c. **Abandono:** matar alguns inimigos, pausar e tocar em encerrar.
   - d. Depois de (b) e de (c), **começar outra partida**: se o jogo não chamar `EndGame`, a linha `run_unterminated` só sai no `EnterFight` seguinte.
5. Resgatar o ouro diário, comprar 1 baú bronze e fazer uma vitória de primeira vez num capítulo ainda não vencido (marco).
6. Enviar as linhas capturadas.

O Cap. 2 ainda tem a assistência (dano mínimo 9.999 e dano recebido a 10%) até a Build 1. Os números do Cap. 2 nesta build valem só como referência.

## 5. Pontos de parada (aguardam os logs)

1. **Moedas do chão:** se `floor_coin_delta ≈ kill_gold_sum` em vitória (e `total_gold_awarded ≈ 2 × kill_gold_sum` sem marco), a duplicação está confirmada → **Build 0B** antes de seguir.
2. **Composição:** se os capítulos avançados tiverem `≥ 2×` os inimigos do Cap. 1 (104c/2e/1b; ver `kills_*` e `fdm_kill_enemy_count`) → avisar antes da Build 3.
3. **Derrota × abandono:** a Build 6 só é liberada se (b) e (c) produzirem sinais diferentes e estáveis. Exemplos: (c) sem `run_end` e com `run_unterminated`, ou `player_hp`/`gsm_drop_die`/`gsm_fight_over` distintos. Se forem idênticos, a **Build 6 fica bloqueada**.
4. **Inatividade:** confirmar em jogo `hangup_key` × `timegain_exp_key_region` (seção 1.4) e decidir a convenção antes do oráculo da Build 3.
