# Kinja Run 1.9.1: inimigos, chefes e pistas

> Material de estudo gerado com apoio de IA. Precisa de revisão humana antes de qualquer uso ou publicação.

Classificação: **C** = lido no binário original (faixas em texto claro) ou nas tabelas · **P** = provável · **D** = desconhecido.

## Resumo
- **Ações de inimigo (C):** cada linha da tabela `MonsterAction` tem um `type`. `EntityBehaviour.Create` (`0xfb86a4`) transforma esse tipo numa classe, por três tabelas de salto e testes diretos, decodificados por `tools/study/switch_map.py`. São **63 tipos** ligados a 62 classes (`SwingBehaviour` atende 10014 e 10015). Desses tipos, **16 não aparecem em nenhuma das 120 linhas** da `MonsterAction` (ver [UNUSED_CONTENT.md](UNUSED_CONTENT.md)).
- **Chefes, nível 1 — sequência (C):**
  - `Monster.behaviour_group` lista grupos da tabela `ActionGroupCfg`;
  - `BossItem.ResetBossBehaviour` (`0x2a4d830`) monta a sequência: grupo de tipo novo → todas as `pre_action_ids` + 1 sorteada das `action_ids`; mesmo tipo do anterior → só a sorteada;
  - `BossItem.ExcuteBehaviour` (`0x2a4e38c`) roda em ordem; ao terminar a lista, sorteia de novo e recomeça.
- **Chefes, nível 2 — passos (C):**
  - alguns comportamentos (tipos 10002 e 10018, e `FollowSkillManager.TriggerOnceBehavior`) carregam `<modelo>_bd` (`BossBODRoot`) por `MonsterManager.FetchMonsterBehaviour`;
  - cada roteiro `BossBOD` tem nome, **faixa de HP em %** (`HpLimitMin`–`HpLimitMax`), repetições e uma lista de passos `BossBD` com `TypeIndex` = `BossBehaviourType` (24 tipos);
  - `HandleBehaviour` (`0x1108618`) calcula `HP% = Hp/MaxHp × 100`, filtra os roteiros da faixa, sorteia um (`Random.Range`) e executa cada passo pelo Act registrado (`BossBehaviourManager.GetAction`);
  - **`ThrowBullet` (23) não tem executor** (C, `Register` `0x2a4b2d4`).
- **Pista (C):**
  1. `GameSceneManager.InitRegionBrickData` conta as fases da região;
  2. `SceneWidgetCreator.PrepareBrickData` lê `BrickRandomGroupCfg`, embaralha se `not_random = 0`, troca matrizes por blocos com `PopMatrixBrickId` (um "saco" por matriz) e monta os pacotes de cada bloco;
  3. o conteúdo de cada bloco (inimigos e armadilhas) vem de `GetBrickDataById` → `SceneWidgetRTData`.

## 1. Ações de inimigo (tipo da `MonsterAction` → classe)
A ligação tipo → classe está confirmada (C); a função resumida vem do nome e da pasta original (P). A coluna "linhas" conta quantas linhas da `MonsterAction` usam cada tipo.

| tipo | classe | linhas |
|---|---|---|
| 1 | `MoveBehaviour` (anda) | 1 |
| 2 | `ConjureBehaviour` (conjura) | 1 |
| 3 | `DashBehaviour` (investida) | 0 |
| 4 | `AdhereGroundBehaviour` (gruda no chão) | 0 |
| 5 | `ParabolaAttackBehaviour` (ataque em parábola) | 4 |
| 6 | `GroundExplosionBehaviour` (explosão no chão) | 1 |
| 7 | `RollingAttackBehaviour` (rola atacando) | 0 |
| 8 | `ViolentCollisionBehaviour` (colisão violenta) | 1 |
| 9 | `HitGroundBehaviour` (golpe no chão) | 2 |
| 10 | `SelfExplosionBehaviour` (autoexplosão) | 0 |
| 11 | `GoForthBehaviour` (avança) | 3 |
| 12 | `BezierFlyForwardBehaviour` (voa em curva) | 0 |
| 13 | `ToAndFroBehaviour` (vai e volta) | 0 |
| 100–110 | **nascimento:** `BornOnGround`, `JumpFromGround`, `FlyToPoint`, `HangToGround`, `LightenOut`, `BezierFlyToGround`, `RollingToPoint`, `SprintIntoView`, `HangToTarget`, `BounceBorn`, `MagicCircleBorn` | 0,0,0,1,0,0,0,0,4,1,1 |
| 201 / 202 | **morte:** `PopupDieBehaviour` / `ExplosionDieBehaviour` | 1 / 1 |
| 1000 | `KeepDistanceBehaviour` (mantém distância) | 3 |
| 2000–2008 | **chefe:** `RegularShoot`, `SummonMonster`, `SectorDanmakuAttack`, `CircleShoot`, `PointShoot`, `LockShoot`, `Ejector`, `RangeAttack`, `FullScreenCut` | 1,4,0,1,4,1,1,6,6 |
| 3000 / 3001 | `OffsiteWeakBossBehaviour` / `SplitTwoAttackBossBehaviour` | 0 / 0 |
| 4000–4005 | **com animação:** `ShootWithAnim`, `ContinueShootWithAnim`, `CircleShootWithAnim`, `GenerateObstacleWihthAnim`, `PlayAnim`, `LockShootWithAnim` | 3,5,2,4,1,6 |
| 5000 | `TimelineTriggerBehaviour` (dispara uma Timeline) | 9 |
| 10000–10018 | **movimento e gatilho:** `UpAndDown`, `BounceForward`, `AccordingDirectionMove` (roteiro BD), `MoveToTarget`, `BezierMove`, `BezierMoveDynamicTarget`, `MoveToCurrent`, `LeftAndRight`, `LockAndShoot`, `LockAndParallelShoot`, `LockAndDash`, `DropAndRolling`, `TriggerByDistance`, `TriggerByShock`, `Swing` (×2), `NewMoveToTarget`, `IntervalShow`, `AccordingRelativePos` (roteiro BD) | 2,1,3,12,1,1,5,2,1,4,1,1,1,1,1,1,1,1,1 |

Os parâmetros de cada ação ficam na própria linha da `MonsterAction`: `range`, `height`, `depth`, `time`, `count`, `cooling`, `speed`, `rotation`, `scale`, `ani_name`, `res_ids` e `skill_id` (C).

## 2. Os 24 passos de chefe (`BossBehaviourType` → Act registrado) (C quanto ao registro)
| # | passo | Act | o que faz (pelo nome/assinatura, P) |
|---|---|---|---|
| 1 | `Idle` | `IdleBBAct` | espera |
| 2 | `PlayAnim` | `PlayAnimBBAct` | toca uma animação (`Strs[0]`, ex. `"attack1"`) |
| 3 | `MoveToTarget` | `MoveToTargetBBAct` | move-se até um ponto (`F2V` = posições) |
| 4 / 5 | `RandomMoveZ` / `X` | `RandomMoveZBBAct` / `RandomMoveXBBAct` | move-se ao acaso no eixo |
| 6 | `ShootBullet` | `ShootBulletBBAct` | atira um projétil |
| 7 | `SectorShootBullet` | `SectorShootBulletBBAct` | leque de projéteis (efeito e som em `Strs`) |
| 8 | `LoadPrefab` | `LoadPrefabBBAct` | cria um objeto |
| 9 / 13 | `LoadEarlyWarning` / `LoadRectangleEarlyWarning` | idem | aviso circular / retangular antes do golpe |
| 10 | `Surround` | `SurroundBBAct` | cerca o herói |
| 11 | `ShakeCamera` | `ShakeCameraBBAct` | treme a câmera |
| 12 | `AttackArea` | `AttackAreaBBAct` | dano em área |
| 14 | `IgnoreDamage` | `IgnoreDamageBBAct` | fica imune |
| 15 | `PlayAudio` | `PlayAudioBBAct` | toca som |
| 16 | `LockPlayerPos` | `LockPlayerPosBBAct` | mira a posição do herói |
| 17 | `Kill` | `SelfKillBBAct` | o próprio chefe morre (fim de roteiro) |
| 18 | `AddDefense` | `AddDefenseBBAct` | ganha defesa |
| 19 / 20 | `Split` / `CopySplit` | `SplitBBAct` / `CopySplitBBAct` | divide-se / cria cópias |
| 21 | `AddBuff` | `AddBuffBBAct` | aplica buff |
| 22 | `Patrol` | `PatrolBBAct` | patrulha |
| 23 | `ThrowBullet` | **nenhum** | **sem executor em 1.9.1** (C) |
| 24 | `BounceBullet` | `BounceBulletBBAct` | projétil que quica; pode encadear outro passo (chama `GetAction`) |

## 3. Como os roteiros dos chefes são lidos e como as fases mudam
```text
// Nível 1 — sequência do chefe (BossItem, C)
lista = []; ultimoTipo = -1
para g em Monster.behaviour_group:
    grupo = ActionGroupCfg[g]
    se grupo.type != ultimoTipo:
        para a em grupo.pre_action_ids: lista += EntityBehaviour.Create(a)
        ultimoTipo = grupo.type
    lista += EntityBehaviour.Create(sorteio(grupo.action_ids))
// ExcuteBehaviour: nascimento (born_behaviour) até terminar → DoBossStart → executa lista[i];
//   quando lista[i].OneSetOver: Reset, i++ ; no fim: ResetBossBehaviour() (novo sorteio) e i = 0
//   (tecla B reinicia o nascimento — comando de teste)

// Nível 2 — roteiro BD (AccordingDirectionMoveBehaviour/AccordingRelativePosBehaviour, HandleBehaviour, C/P)
pct = Hp / MaxHp * 100
candidatos = [b em BossBODRoot.Data se !b.Disable e b.HpLimitMin <= pct <= b.HpLimitMax]   // fase por HP
b = candidatos[Random.Range(0, n)]        // roteiros "Generation" têm prioridade (local hasGenerationBehaviour, P)
para passo em b.BD: StartCoroutine(BossBehaviourManager.GetAction(passo.TypeIndex)(chefe, passo, transfer))
```

Para inspecionar qualquer roteiro `*_bd.json` em `analysis/bundles/tables/clientleveldata*.ht/`, use `python tools/study/boss_script.py <arquivo_bd.json>`.

## 4. Pista: escolha, montagem e povoamento
```text
GameSceneManager.Enter → InitRegionBrickData(regionId) 0x2699ddc
    para cada bloco de SceneDataManager.GetRegionBricks(regionId): conta as fases → FightDataManager+0x3a8 (nº de fases)
SceneWidgetCreator.PrepareBrickData 0x2786550
    grupo = BrickRandomGroupCfg[...]
    lista = copia(grupo.bricks)
    se grupo.not_random == 0: lista = Util.GetRandomNum(lista)      // embaralha
    se grupo.use_matrix >= 1: cada id vira PopMatrixBrickId(id)      // matriz → bloco real
         PopMatrixBrickId(m): se o saco de m está vazio: recarrega com BlockMatrixCfg[m].bricks e
                              passa por uma função genérica (provavelmente embaralha, P); devolve e remove o último
    para cada bloco: GetBrickDataById(bloco) → NewBrickDataPack(região, bloco, cenário) → fila (_brickQueue)
    boss_brick (> 0) entra no fim (P)
    relíquias (HalidomManager.IsOpenHalidom) podem inserir blocos próprios (P)
```
- **Povoamento:** cada bloco tem dados próprios (`SceneWidgetRTData` → `SWInstanceDataBase` por objeto: `Type`, `SubType`, `CfgId`, `Attack`, `Defense`, `MaxHp`, `IsBoss`, `IsElite`, `TriggerDistance`, `MoveSpeed`…) (C).
- **Fases e reaparecimento:** `RegionSpawnCfg` (`stage`, `remain_count`, `countdown`).
