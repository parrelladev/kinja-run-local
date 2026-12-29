# Kinja Run 1.9.1: controle do herói e ciclo da partida

> Material de estudo gerado com apoio de IA. Precisa de revisão humana antes de qualquer uso ou publicação.

Classificação: **C** = lido no binário original ou nas tabelas · **C\*** = herdado de [OFFLINE_FIGHT_GATES.md](../metadata/OFFLINE_FIGHT_GATES.md) (mesma versão/SHA-256) · **P** = provável · **D** = desconhecido.

## Resumo
- **Corrida:** quem anda é o mundo — o herói fica em X = 0 e o X do passo de física vai para o cenário (`DispatchChangePlayerX`) (C). Velocidade-alvo = `LevelSpeedRate × _speedAdd × RunSpeed (100) + AdditionVelocityX` (C).
- **Pulo:** força `(50, 600)` num passo de 0,02 s com massa 0,1 → 120 u/s para cima; depois, força para baixo de 30 mais gravidade −29,81 → ~21,8 unidades em 0,36 s (P). O pulo comum vem do Fever Time (`TriggerFeverTime`); pulos duplo, triplo e grande vêm de objetos da pista (`OnPlayerTrigger`). `OnUseJump` tem corpo vazio na 1.9.1 (C).
- **Faixas:** a posição do dedo na tela vira `z = 75 − 150·x/largura`, com trava de ±25 (ou ±45 com chefe) quando `LockRangeZ` está ligado. O herói segue com `Lerp(…, 12 × dt)` (C).
- **Invencibilidade:** `HeroInvincible` anula todo dano não forçado; a esquiva é um sorteio por mil sobre a propriedade 6 (C).
- **Cancelamento de ataque:** não há ataque manual. O ataque é automático (`AutoAttacker`, `ShooterBase`). As animações de ataque saem por tempo ou troca de estado por nome (C).
- **Ciclo:** `C2G_EnterGame` → `GameSceneManager.Enter` → abates (`C2G_KillEnemy`) → HP ≤ 0 (`OnDead`/reviver) ou fim (`C2G_EndGame` → `UINewFightResult` ou `UIFightFail`).

## 1. Controle do herói
Pseudocódigo completo em [MECHANICS.md](MECHANICS.md) (seção 2). Valores (C, `HeroOperationCfg` 10000, copiados por `InitOperation` `0x27165e4`):

| Parâmetro | Valor | Onde atua |
|---|---|---|
| `RunSpeed` | 100 | alvo no chão, em habilidade e no ar suspenso; 1,5× ao planar |
| `CoastAccelerate` | 60 /s | aceleração ao planar |
| `JumpPower` / Double / Triple | 600 | força Y dos pulos |
| `JumpForwardPower` | 50 | força X dos pulos |
| `BigJumpPower` / Forward | 150 / 40 | pulo grande |
| `JumpOverFallSpeed` | 30 | força para baixo depois de pular |
| Gravidade / passo / massa | −29,81 / 0,02 s / 0,1 | física |
| Faixa lateral | ±75 (sem trava), ±25 (com trava), ±45 (chefe) | `DragHandle` |
| Suavização lateral | `t = 12 × dt` | `FixedUpdate` |
| Janela de dois toques (Fever Time) | 0,3 s (P) | `ProcessRequest` |

## 2. Ciclo da partida

### 2.1 Começo e carregamento
```text
Menu (UIMainPanel) → FightRecordManager.ReqEnterFight                      (C*: wrapper 0x29ce8a8 / MoveNext 0xf4dd70)
    calcula localmente as propriedades do herói e dos equipamentos       (C*)
    → ET.FightHelper.EnterFight(regionId, enemyCount)  0x29c3728        (C: nome/RVA; C*: corpo)
         Session.Call(C2G_EnterGame{RegionId, EnemyCount}) → G2C_EnterGame
         Error != 0 → falha; senão aplica CalcBaseAtk/EquipAtk/EquipBaseAtk (se ≥ 1)
    → OnEnterFightSucceedResp(regionId) 0x29c7844
         região diferente da selecionada → PreEnter 0x2697e8c (carrega cenário/estágio) → Enter
         mangá não visto → UIManager.ShowManga → Enter
→ GameSceneManager.Enter(regionUid, heroIds) 0x2698c10                     (C: chamadas lidas)
    GetRegionCfgById; SceneDataManager.EnterFight; HalidomManager.EnterFight(region)
    FightBuffManager.ClearBuff; EquipManager.ClearFightingEquipPropertyInfo; ActivityManager.EnterFight
    ParticleSynchronizer.EnterFight; EquipManager.EnterFight
    SceneEntityManager.ClearSceneEntityBlock; SceneWidgetCreator.LeaveInfiniteLoop(true)  (se o tutorial acabou)
    CameraFollow.TweenToFight
    AddBuff: buffs dos equipamentos vestidos, dos talentos, do herói, mais buffs guardados em ObscuredPrefs
    FightDataManager.ResetProperty(); FightBuffManager.TriggerFullHp()
    EventManager.TriggerEvent(…); FightDataManager.ResetData()
    FightDataManager.SetCurStage(1, regionId, stageId, GetCurTargetMileage())
    AchievementManager.StartRecordAchievement(); ComboCoin = 0; CheckEnableDownSprint()
    AudioManager.PlayMusic(ResourceCfg[…]); InitRegionBrickData(regionId) 0x2699ddc
```

### 2.2 Durante a partida
- **Abate:** `FightRecordManager.RecordKillMonster` (`0xf4c4a0`) → `FightHelper.KillEnemy` (`0x29c4abc`, `C2G_KillEnemy`) → a resposta traz ouro, diamante, EXP, itens e equipamentos; os drops são criados e o resultado pode ser pedido em seguida (C\*).
- **Pausa e continuação:** `FightHelper.PauseGame` (`0x29c47f4`) e `ContinueGame` (`0x29c470c`) (C: nomes).
- **Progresso:** `FightDataManager.CurMileage`, `CurStage`, `CrossStageMileage` e `SceneWidgetCreator.CrossMileage` (C: campos).

### 2.3 Derrota
```text
FightDataManager.DeductPlayerHp → HP muda → PlayerCtrl.OnPlayerHpChange 0x271f790     (C)
    se GetCurPlayerHp() <= 0: SwitchState(OnDead=10); desliga o PlayerCtrl; agenda callback (DelayCallManager)
→ tela de reviver (UIResurgenceTips) → FightHelper.Resurgence(bool) 0x29c54c0 (C2G/G2C_Resurgence)
    ou desistência → UIFightFail                                                             (C*)
```
Cair num precipício (`DropDie`, `ActivityFightScript.WhenPlayerDropDownCliff`) e o HP chegar a zero são os dois caminhos de derrota vistos pelos nomes (P).

### 2.4 Vitória e fim
```text
FightRecordManager.ReqFightResult(forceQuit) (MoveNext 0x26a629c)                                      (C*)
    → FightHelper.EndGame(stage, score, budCount, perfectSkillCount, skillCount) 0x29c3f44
         C2G_EndGame{Score(long), Stage, BudCount, PerfectSkillCount, SkillCount} → G2C_EndGame
    Error == 0 → guarda o resultado; erro 0x30d44 → tenta de novo após 1 s; outros → ForceDisconnect
→ TryFightEnd 0x29cf7e8 → OnFightResultSucceedResp(G2C_EndGame) 0x29ca650
    IsNewChapter → GameSceneManager+0x1c; IsPass → FightDataManager+0x33c
    → GameSceneManager.OnGetFightResult 0x269604c → UIFightFail ou UINewFightResult.ShowResult
```
- **Quem decide a vitória no original:** o cliente envia estágio e pontuação; o servidor devolvia `IsPass`, recompensas e progresso (C\*).
- **Sinal local do cliente:** chegar ao fim dos blocos da região (`FightDataManager.CurrentRegion > RegionCount` + `GetCurPlayerHp() > 0` + `!DropDie`, usado no `kinja-run-local`).

## 3. Calculado no cliente × dependia do servidor
| No cliente (C/C\*) | Do servidor (C\*) |
|---|---|
| movimento, física, colisões, dano causado e recebido, crítico, buffs, morte | ataque "oficial" (`CalcBaseAtkWithoutBuff`…) quando ≥ 1 |
| montagem da pista ([ENEMIES_BOSSES_TRACKS.md](ENEMIES_BOSSES_TRACKS.md)), contagem de inimigos, pontuação enviada | recompensas por abate (ouro, diamante, EXP, itens) |
| propriedades do herói e dos equipamentos antes de entrar | `IsPass`, `IsNewChapter`, recompensas finais, reviver |
