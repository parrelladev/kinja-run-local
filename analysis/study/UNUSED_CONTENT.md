# Kinja Run 1.9.1: conteúdo não usado ou desligado no APK

> Material de estudo gerado com apoio de IA. Precisa de revisão humana antes de qualquer uso ou publicação.

Classificação: **C** = a evidência mostra o não uso · **P** = indício forte, com ressalva · **D/inconclusivo** = a análise estática não decide.

**Limite geral:** ~25% do código fica em listras protegidas não lidas neste estudo (`tools/study/call_scan.py` varreu 38.076 alvos de chamada direta nas faixas em texto claro), e o IFix permitia ao servidor trocar funções.

## Resumo
| Item | Evidência | Classe |
|---|---|---|
| Passo de chefe **`ThrowBullet` (23)** | `BossBehaviourManager.Register` (`0x2a4b2d4`) registra 1–22 e 24; o 23 nunca | **C** |
| **16 tipos de ação de inimigo** com código e sem dados: `3 Dash`, `4 AdhereGround`, `7 RollingAttack`, `10 SelfExplosion`, `12 BezierFlyForward`, `13 ToAndFro`, `100 BornOnGround`, `101 JumpFromGround`, `102 FlyToPoint`, `104 LightenOut`, `105 BezierFlyToGround`, `106 RollingToPoint`, `107 SprintIntoView`, `2002 SectorDanmakuAttack`, `3000 OffsiteWeakBoss`, `3001 SplitTwoAttackBoss` | ligados a classes em `EntityBehaviour.Create` (`0xfb86a4`), mas nenhuma das 120 linhas da `MonsterAction` usa esses tipos | **C** (para os dados do APK) |
| **912 roteiros de chefe desligados** (`Disable = true`) em 165 arquivos `*_bd` | campo `BossBOD.Disable` (lista completa em `analysis/study/data/unused_evidence.json`) | **C** (dados) / **P** (filtro em `HandleBehaviour`) |
| **12 estados de animação do herói sem clipe** | controlador `Cat01`: `attack_swing`, `swing`, `swing_end`, `swing_loop`, `birth`, `birth_idle`, `skill1a/b/c`, `jumpL`, `jumpR`, `settle_accounts` têm motion vazio | **C** (dados) |
| **Comando de teste: tecla B** | `BossItem.ExcuteBehaviour` (`0x2a4e414`): `Input.GetKeyDown(KeyCode.B)` reinicia o comportamento de nascimento do chefe | **C** |
| **Painel de GM** (`UIGmPanel`: `Test1/2/3`, `EnterFight`, `AddCoin`/`Diamond`/`Level`/`Item`/`Equip`) e `ET.GMHelper` (`AddItem`, `AddRegion`, `AddEquips`) | prefab existe (`Prefabs/UI/MainPanel/UIGmPanel.prefab`); **nenhuma chamada direta** nas faixas legíveis | **P** (UI pode ser aberta por tipo genérico) |
| **Classes de teste** `TestRequest`, `TestResponse`, `TestDataRequest`, `TestResponseData`, `LittleLevelTestIniter`, `Dus`, `Test` | 0 chamadas diretas; pasta `Assets/Code/Scene/Test` e `Model/Protocol` | **P** |
| `WeaponTest`, `BulletShooterTest`, `MovableWidgetTest`, `CameraPreview`, `Cast` | chamadas só entre os próprios métodos | **P** (uso interno de teste) |
| `ShowFps`, `ChinarViewConsole` | sem prefab com esse nome; `ShowFps` sem chamadas | **P** |
| **Funções desligadas na tabela** (`FunctionCfg.enable = 0`): `105` Buff global, `106` Exploração, `108` Modo infinito, `109` Recompensa (bounty), `111` Conquistas, `112` Modo difícil, `113` Ranking, `201` Baú de artefato | dado da tabela; outras 20 têm `show = 0` (detalhes em `analysis/study/data/unused_evidence.json`) | **P** (servidor podia ligar via `G2C_FunctionData`/`G2C_FunctionUpdate`) |
| **Mensagens do servidor sem tratador:** `G2C_VerifyPurchase`, `G2C_FightGlobefishInfo`, `G2C_PlayerWorldCupUpdate`, `G2C_SideQuestDataUpdate`, `G2C_SideBossKillDataUpdate`, `G2C_SideEnemyKillDataUpdate` | nenhuma classe `AMHandler<T>` correspondente ([NETWORK_PROTOCOL.md](NETWORK_PROTOCOL.md)) | **C** (sem tratador) / **P** (ignoradas) |
| `UINewHeroPageCopy`, `ParkourActivity`, `WorldFootBallActivity`, `LittleLevelBuffSelect` | 0 chamadas diretas; `UINewHeroPageCopy` tem prefab `"Copy"` | **P** / inconclusivo |

## Tabelas sem chamadas estáticas diretas (inconclusivo)
- **63 classes de tabela** não têm chamada direta aos acessores estáticos (`GetCfg`…) nas faixas legíveis (lista em `analysis/study/data/unused.json`).
- **Isso não prova não uso:** `MonsterAction` aparece nessa lista mas **é** lida via `ConfigDataManager.GetConfigs<T>()` (chamada genérica por ponteiro em IL2CPP).

## Como reproduzir
```powershell
python tools/study/switch_map.py <capstone_libdir> <so> analysis/study/data/rva-index.json 0xfb86a4 0xfb958c
python tools/study/call_scan.py <so> analysis/study/data/joined.json analysis/study/data/rva-index.json analysis/study/data/callscan.json
python tools/study/unused_report.py analysis/study/data/joined.json analysis/study/data/callscan.json analysis/il2cpp/dump.cs analysis/study/data/unused.json UIGmPanel
python tools/study/unused_evidence.py analysis/bundles/asset_database.json analysis/bundles/tables analysis/study/data/unused_evidence.json UIGmPanel
```
