# Boss Infinito: baús da tela de resultado (após v2.6.0)

## Relato

"Boss infinito não está dando prêmio." Build do relato: não informada; o código analisado é o da v2.6.0.

## Causa (leitura estática do binário 1.9.1 e do bridge; não reproduzida em aparelho)

1. Quando o boss morre, `GameSceneManager.SetInstanceData` (`0x26a3018`) chama `FightRecordManager.RecordKillMonster` (`0x29cde70`) na mesma hora, que chama `FightHelper.KillActivityEnemy`.
2. O hook offline devolve uma tarefa já concluída, então o evento com `G2C_KillActivityEnemy` dispara ali mesmo e chega a `EndlessBossActivity.KillEnemyResp` (`0xfa9444`). Esse método só grava a resposta num boss que já esteja em `KillBossList`, pelo `InstanceId`.
3. O boss só entra em `KillBossList`, com `Resp = null`, no `EndlessBossActivity.Update` (`0xfa9a94`) seguinte. A resposta já passou e `Resp` fica nulo. Online, a latência da rede escondia essa ordem.
4. `UIEndlessBossFightResult.ShowResult` (`0x1250e80`) descarta todo boss com `Resp == null`: 0 abates e nenhum baú.

Pelo código, `end_activity_hook` credita ouro, EXP e pergaminhos no save independentemente da tela. Isso não foi conferido em execução.

## Correção

- `kill_activity_enemy_hook` guarda o JSON de cada resposta da partida `2001` em `current_run` (zerado em `EnterActivity`).
- Hook novo com trampoline em `UIEndlessBossFightResult.ShowResult`: antes do original, lê o campo `_activity` pelo nome e chama o `KillEnemyResp` original para cada resposta guardada. Só então o original monta a tela. O método só grava `Resp`, então repetir não duplica nada, e nenhum crédito mudou.
- Se algo faltar, registra o erro e segue para o original (comportamento anterior).

O `InstanceId` da resposta é o mesmo do boss na lista: `SetInstanceData(instanceId)` o passa como `monsterInsId` a `RecordKillMonster`, que o passa como `enemyInstanceId` a `KillActivityEnemy`; `Update` grava no boss o ID que usa em `GetInstanceDataByInstanceId` (conferido no binário).

Limite a respeitar: `OnClickChest` só conhece os IDs `20001` a `20000 + filhos do rewardGrid`. O prefab (`clientgameobjectsuia.ht`) tem 6 filhos, e o bridge sorteia `20001`–`20006`. Ouro, gemas ou EXP em `Items` quebrariam o clique no baú. O ouro e a EXP da partida não aparecem nos baús.

## Validação

- Bridge ARM64 compilado; `BackupStoreTest` passou; os 14 testes C++ só foram compilados. Nenhum cobre este hook.
- APK de teste `build/kinja-run-offline-v2.6.0-lab-boss1.apk` compilado e assinado com a chave de laboratório (commit `bf5c7d6`), SHA-256 `0D3AAAA500898FA40374C5C0013B294AC2B7363373537A1C5295288880D38980`; `.so` `932AE63997D084EEC303DF2A49CBA030332EB202242BC73F9CB09E7DB88C4E37`. Não instalado pelo agente.
- 24/12/2026: o usuário testou essa build e relatou "Bug resolvido!". O relato não detalha cada passo do roteiro.

## Não validado

- Valores exatos creditados: o relato confirma a correção, mas não traz saldos antes e depois.
- Boss que morre no mesmo quadro em que a partida é encerrada: pode não ter entrado em `KillBossList`; o prêmio é creditado, mas o baú não aparece.
- Se houver lacaios na partida, `kill_activity_enemy_hook` também os conta no crédito, sem baú correspondente.

## Como testar

1. Num dia aberto (ter/qui/sáb/dom), anotar ouro e pergaminhos e entrar no Boss Infinito.
2. Derrotar 2 ou mais bosses e morrer ou encerrar pela pausa.
3. Esperado: um baú por boss derrotado; abrir todos mostra pergaminhos.
4. Na Home, conferir que ouro e pergaminhos subiram. No log: `EndActivity(2001)` e `EndlessBoss result: replayed N/N kill responses`.

A prova é ver os baús. `replayed N/N` só indica que o hook rodou e reentregou as respostas; não conta quantas casaram com um boss. N/N sem baús aponta para `InstanceId` divergente ou boss ausente de `KillBossList`.
