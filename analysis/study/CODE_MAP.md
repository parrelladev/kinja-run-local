# Kinja Run 1.9.1 (Android): mapa do código e cruzamento PDB × metadata

> Material de estudo, gerado com apoio de IA. Precisa de revisão humana antes de ser usado ou publicado.

## Resumo

- **APK conferido.** O SHA-256 é `7953eb36…c20595e`, igual ao informado. Unity com IL2CPP, ARM64.
- **Proteção e recuperação:** os hashes da recuperação em [RECOVERY.md](../metadata/RECOVERY.md) conferem (`global-metadata.recovered.dat` `9f4d1900…`, `libil2cpp.stripes.so` `a2a4510a…`). Três janelas de 16 KiB continuam cifradas com AES; **nenhum método gerenciado de nenhuma das 119 assemblies começa dentro delas** (verificado: os 28.309 métodos do jogo com código, IFix incluído, e todas as linhas `RVA` do `dump.cs`). Os endereços do `game-method-map.json` e do `dump.cs` **coincidem nos 3.674 tipos do jogo que têm código**.
- **O PDB está legível e foi cruzado com a metadata** (confirmado):
  - `assets/bin/Data/Managed/Assembly-CSharp.pdb` é um Portable PDB (`BSJB`) com 1.625 arquivos-fonte, 25.161 métodos e nomes de variáveis locais, sem código-fonte embutido.
  - Resolvidas duas diferenças (métodos IFix e ordem BFS vs DFS dos tipos aninhados), **1.428 de 1.431 classes caem no arquivo `.cs` de mesmo nome**. As 3 que sobram são classes parciais divididas em mais de um arquivo.
- **Código do jogo.** Está em `Assembly-CSharp.dll` (4.302 tipos, 29.335 métodos), na pasta `Assets/Code/` do projeto original. Dentro do mesmo assembly há SDKs de terceiros (NGUI, Google Play Games, Facebook, AdMob, Habby, ThinkingAnalytics, UniWebView, Unity Standard Assets), separados pelas pastas do PDB.
- **Framework ET** (confirmado):
  - 697 tipos no namespace `ET`.
  - 394 opcodes em `ET.OuterOpcode`: 318 mensagens `C2G_`/`G2C_` e 76 estruturas de dados.
  - 77 handlers `AMHandler<T>`.
  - ProtoBuf, `ETTask`, `Entity`/`EventSystem`, e transporte KCP (`NetKcpComponent` e `libkcp.so`).
  - Existe também uma camada mais antiga, `C2S_`/`S2C_` (163 classes), com `ProtocolManager` e `ProtocolHandleForLocal`.

> **Atualização (decompilação):** em [MECHANICS.md](MECHANICS.md), foram confirmados `FightCalc.CalcDeductedHp`, `CreateBulletWeaponAction.DeductEnemyHP`, `FightDataManager.DeductEnemyHp`, `CheckCrit`, `PlayerCtrl.FixedUpdate`, `SwitchState`, `ProcessRequest` e `DragHandle`. `PlayerCtrl.OnUseJump` não executa nada em 1.9.1 (corpo vazio, só o desvio do IFix).

## 1. Verificação de legibilidade

| Arquivo | O que foi verificado | Classificação |
|---|---|---|
| `global-metadata.dat` (13.953.100 bytes) | Cabeçalho `94437212 184b9eec` (protegido; padrão IL2CPP é `af1bb1fa`) | confirmado |
| `libil2cpp.so` cru, `0xb01000` | Entropia 7,96 (bloco AES) | confirmado |
| `libil2cpp.so` cru, `0xb11000`, `0xb21000` | Listras XOR com `0x66` + permutação `(0,4,5,3,1,7,6,2)` conforme [RECOVERY.md](../metadata/RECOVERY.md) | confirmado |
| Janelas AES fechadas | `.text [0xb01000,0xb05000)`, `il2cpp [0xe92000,0xe96000)`, `.rodata [0x3702000,0x3706000)`. Métodos do jogo ficam entre `0xf053f4` e `0x341b07c`; nenhum método gerenciado começa nelas | confirmado |
| `Assembly-CSharp.pdb` (1.677.120 bytes) | Portable PDB legível | confirmado |

## 2. Cruzamento metadata × PDB

```text
// 1. Leitura via tools/study/PdbMap (System.Reflection.Metadata):
//    para cada MethodDebugInformation (RID n), extrai arquivo-fonte, linhas e variáveis locais.
pdb = ler_pdb(APK/assets/bin/Data/Managed/Assembly-CSharp.pdb)    // 25.161 linhas

// 2. Filtrar métodos injetados pelo IFix (Tencent InjectFix) depois da compilação:
meta -= métodos com "iFix" no nome           // 1.833 <>iFixBaseProxy_*
meta -= tipos IFix.*                         // ILFixDynamicMethodWrapper (2.279), ILFixInterfaceBridge (55), WrappersManagerImpl (7)
// sobram 25.161, exatamente o número de linhas do PDB

// 3. Reordenar tipos em largura (BFS), como o Roslyn emite no PDB:
ordem = BFS(tipos de nível superior, filhos = tipos aninhados)
seq = [métodos de cada tipo em ordem de token, para cada tipo em ordem]
para i em 1..25161: seq[i] <-> pdb.RID i
```

### Validação

| Teste | Resultado |
|---|---|
| Contagem depois de retirar o IFix | 25.161 = 25.161 |
| Classes de nível superior com arquivo `.cs` de mesmo nome | **1.428 / 1.431** concordam (exceções: `UIFightResult`, `UIActivityPanel`, `UIUnionPanel`, divididas em `*Part.cs`) |
| Por método | **19.986 / 20.217** (98,9%) caem no arquivo majoritário da classe; os 231 restantes são classes parciais |
| Conferência por amostra | `PlayerCtrl.IsOnGround` (linhas 1279–1280), `PlayerDataManager.get_Uid` (linha 93), `SceneWidgetCreator.PopMatrixBrickId` (668–694, locais `brickIds, lastIndex, bricks`), `FightHelper.<EndGame>d__8.MoveNext` (143–158, local `resp`), `BossItem.ExcuteBehaviour` (190–261, local `i`), `FightCalc.CalcDeductedHp` (14–15) |

**Arquivos locais gerados (em `analysis/study/data/`, fora do Git):**
- `metodos_pdb_metadata.csv`: 25.161 linhas com arquivo, linha, classe, método, token, RVA e variáveis locais.
- `inventario_pastas_codigo.txt`: arquivos e número de métodos por pasta.
- `assemblies.csv`: as 119 assemblies.
- `joined.json` e `pdb-map.json`: base JSON completa para scripts.

## 3. Separação: jogo × Unity × bibliotecas × SDKs

### Por assembly (119 imagens IL2CPP)

| Grupo | Assemblies (exemplos) |
|---|---|
| **Jogo** | `Assembly-CSharp.dll` (4.302 tipos; parte é SDK), `Unity.Mono.dll` (base ET, 68 tipos), `Unity.ThirdParty.dll` (ProtoBuf, `ETTask`/`ETVoid`, ILRuntime.Mono.Cecil) |
| Plugins do projeto | `Assembly-CSharp-firstpass.dll` (DOTween, `GameFramework`/zstring, SleekRender, ThinkingSDK.PC) |
| Bibliotecas | DOTween/DOTweenPro, Newtonsoft.Json, BestHTTP, SharpZipLib, NaughtyAttributes, **IFix.Core** (hotfix), **ACTk.Runtime** (Anti-Cheat Toolkit) |
| SDKs | Habby (`HabbyToolLib`, `HabbyAccountLib`, `GuildLib`, `HabbyMailLib`, `MetaGameLib`, `SQLiteLib`, `HabbyIAPInterface`, `AccountInterface`), Firebase, Facebook, GoogleMobileAds, Google.Play.*, AppsFlyer, TIMLib, UWA |

### Dentro do `Assembly-CSharp`, pela pasta do PDB

| Pasta | Arquivos | Métodos | Natureza |
|---|---:|---:|---|
| `Assets/Code/**` | ≈1.300 | ≈20.000 | **código do jogo** |
| `Assets/Code/Effects/ImageEffects` | 41 | 209 | Standard Assets da Unity |
| `Assets/NGUI/**` | ≈150 | ≈2.100 | NGUI (UI) |
| `Assets/GooglePlayGames/**` | ≈60 | ≈770 | SDK |
| `Assets/FacebookSDK/Examples` | 24 | 134 | exemplos do SDK |
| `Assets/GoogleMobileAds/**` | ≈40 | ≈95 | SDK |
| `Assets/Habby*/**` | ≈60 | ≈640 | SDK da Habby |
| `Assets/ThinkingAnalytics/**` | 9 | 221 | analytics |
| `Assets/UniWebView/**` | 12 | 193 | webview |
| `Assets/AppLink/**` | 9 | 43 | deep links |
| `Assets/Res/Effects/{EpicToonFX,Polygon Arsenal}` | 14 | 75 | pacotes de efeitos |

Mais 4.174 métodos injetados pelo IFix, sem arquivo-fonte no PDB.

## 4. Sistemas do jogo e classes principais

- **Inicialização:** `Init` (`Awake` `0x2803fbc`, `StartLoading` `0x2804c34`, `OnPlayerDataInit` `0x2805174`), `Main` (`OpenMainPanel` `0x29e1c44`), `ET.ETInit`, `LoadingSceneHandle`, `AssetChecker<T>`, `SingletonTemplate<T>`.
- **Recursos e cenas:** `ResourceManager` (`FetchPrefabAsync` `0x289b8f8`, `FetchCfgDataSync` `0x289bcc4`), `ResourceLoader`, `PoolManager`, `GOPool`, `SceneMerger` (`LoadMergeScene` `0x2781198`).
- **Configuração (`.ht`):** `ConfigDataManager` (`GetConstantCfgByKey` `0x2d08658`), `ConfigTool`, 146 classes em `Assets/Code/Config/TableData/` (cada uma com 5 métodos gerados).
- **Herói, controle e ataque:** `PlayerCtrl` (`Init` `0x271587c`, `InitOperation` `0x27165e4`, `OnUseJump` `0x271d3a0` vazio, `IsOnGround` `0x271e370`), `CameraFollow`, `InputManager`, `AutoAttacker` (`SortTarget` `0x1429c90`, `CheckCanAttack` `0x142a574`), `PlayerSkillBase` + 15 habilidades, `SkillManager`.
- **Entidades, dano e buffs:** `EntityItem`, `FightCalc.CalcDeductedHp` (`0x27c9cc0`), `FightDataManager` (143 métodos), `FightBuffManager`, `FightElementProcessManager`, `AttackSkillManager`, `HarmSkillManager`, `FollowSkillManager`, `EnemyBuffManager`, `HeroManager`.
- **Inimigos e chefes:** `EnemyItem`, `EntityBehaviour.Create` (`0xfb86a4`), 40 comportamentos em `EnemyBehaviour/`, `MonsterManager`, `BossItem` (`ResetBossBehaviour` `0x2a4d830`, `ExcuteBehaviour` `0x2a4e38c`), `BossBehaviourManager`, 23 classes `*BBAct` (`ThrowBullet` 23 sem executor), 26 comportamentos em `Enemy/Boss/`.
- **Pista e blocos:** `SceneWidgetCreator` (`Init` `0x2783614`, `PrepareBrickData` `0x2786550`, `PopMatrixBrickId` `0x2788ee8`), `SceneBlockController`, `SceneEntityManager`, `TrapItem`.
- **Projéteis e armas:** `ShooterBase`, `BulletShooter`, `LockShooter`, `SectorShooter`, `PunchShooter`, `BulletThrower`, `BaseBulletController`, `WeaponBehaviourManager`, `CreateBulletWeaponAction`.
- **Partida e modos:** `GameSceneManager` (144 métodos), `FightRecordManager`, `ActivityFightScript` (`EndlessActivity`, `EndlessBossActivity`, `SecretActivity`, `BigSecretActivity`, `BountyActivity`, `CatchMonsterActivity`, `DailyChallengeActivity`, `DifficultChapterActivity`, `ParkourActivity`, `WorldFootBallActivity`).
- **Interface (NGUI):** `UIManager`, `UIBase`, `UIFightPanel`, `UIBossHP`, `UINewFightResult`, `UIFightPause`, `UIMainPanel` (226 métodos).
- **Meta-progressão:** `HeroManager`, `EquipManager`, `TalentManager`, `TalentTreeManager`, `ArtifactManager`, `HalidomManager`, `ItemManager`, `ShopManager`, `MissionManager`, `AchievementManager`, `ActivityManager` (234 métodos), `RankingManager`, `UnionManager`, `MailManager`, `PlayerDataManager`.
- **Rede:** `ET.Session` (`Call` `0x26c9a90`, `Send` `0x26c9e80`, `OnRead` `0x26c973c`), `NetKcpComponent`, `OpcodeTypeComponent`, `MessageDispatcherComponent`, `OuterMessage.cs` (2.843 métodos), 23 helpers `ET.*Helper`, 77 handlers `AMHandler<T>`, e camada antiga `ProtocolManager`/`ProtocolHandleForLocal`.
- **Teste e depuração:** `Assets/Code/Scene/Test/`, `UIGmPanel`, `ET.GMHelper`, `ChinarViewConsole`, `Debugger`, `ShowFps`.

## 5. Como reproduzir

```powershell
dotnet run --project tools/study/PdbMap -- <apk> analysis/study/data/pdb-map.json
python tools/study/join_pdb.py analysis/native/game-method-map.json <game-types.json> analysis/study/data/pdb-map.json analysis/study/data/joined.json
python tools/study/validate_join.py analysis/study/data/joined.json analysis/study/data/pdb-map.json PlayerDataManager
python tools/study/code_inventory.py analysis/study/data/joined.json analysis/study/data/inventario_pastas_codigo.txt analysis/study/data/metodos_pdb_metadata.csv
```
