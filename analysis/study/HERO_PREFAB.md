# Kinja Run 1.9.1: anatomia de `Player.prefab`, `hero_cat01.prefab` e controlador `Cat01`

> Material de estudo gerado com apoio de IA. Precisa de revisão humana antes de qualquer uso ou publicação.

Classificação: **C** = lido dos bundles do APK 1.9.1 (UnityPy, só leitura) · **P** = provável.

## Resumo

- **`Player.prefab`** (bundle `clientgameobjects9.ht`): controle, física e efeitos. 17 objetos, com `PlayerCtrl`, `Rigidbody` e `SphereCollider`.
- **Modelo do herói 1001 (`hero_cat01.prefab`):** 55 objetos, esqueleto `Bip001`, malha `kinjia` com 2.718 vértices e 49 ossos, `Animator` com o controlador `Cat01`.
- **Valores do prefab vs partida:** os parâmetros de movimento salvos no `Player.prefab` são sobrescritos na partida pela tabela `HeroOperationCfg` (id 10000) via `PlayerCtrl.InitOperation` (`0x27165e4`).
- **Momento do golpe:** nenhum dos 22 clipes de animação tem eventos (`AnimationEvent`). O dano vem da colisão do projétil (`ShooterBase`/`BaseBulletController` → `CreateBulletWeaponAction.DeductEnemyHP`).

## 1. Hierarquia de `Player.prefab` (C)

```text
Player            [camada 11 Player]  SphereCollider, Rigidbody, PlayerCtrl
├─ Effect
├─ Anchor         rot Y 90°, escala 15   ← PlayerCtrl.Body/Top/Center/Bottom apontam aqui
├─ Body           rot Y −90°
│  ├─ zhujueTrail02 (inativo)  TrailRenderer, Animator   pos (0; 2,99; 0,05), escala 13
│  ├─ zhujueTrail01 (inativo)  TrailRenderer, Animator
│  ├─ FX_fire_eff              pos (0; 2,12; 3,21), escala 1,3
│  ├─ Cat                      pos (0; −1,26; 0), escala 12   ← o modelo do herói é encaixado aqui (P)
│  ├─ smoke                    ParticleSystem, escala 5
│  ├─ hero_power_up            ParticleSystem (+4 filhos: VerticalSpike/Embers/Glow/GlowExpand)
│  ├─ Top          [camada 15] pos (0; 7,6; 0)
│  └─ PlayerCloneMaterial      MaterialContainer (Material "AboutVFXGhostTrailBlue")
└─ point
```

O encaixe em `Body/Cat` é **P** (variável local `catAnchor` em `PlayerCtrl.Init`, que fica em listra protegida).

## 2. Valores gravados nos componentes do herói (C)

| Objeto | Componente.campo | Valor | Origem | Muda na partida? |
|---|---|---|---|---|
| Player | SphereCollider: isTrigger, radius, center | sim, 2,7, (0; 0,36; 0) | `Player.prefab` | não visto |
| Player | Rigidbody: mass, drag, angularDrag, useGravity, constraints | 0,1, 0, 0, sim, 0 | `Player.prefab` | **sim:** travas mudam por estado (`SwitchState`) |
| Player | `PlayerCtrl.RunSpeed` | 50 | `Player.prefab` | **sim:** vira 100 (`HeroOperationCfg` 10000) |
| Player | `PlayerCtrl.JumpPower` / Double / Triple | 600 / 600 / 600 | `Player.prefab` | recopiado (mesmo valor) |
| Player | `PlayerCtrl.JumpForwardPower` | 100 | `Player.prefab` | **sim:** vira 50 |
| Player | `PlayerCtrl.BigJumpPower` / `BigJumpForwardPower` | 200 / 50 | `Player.prefab` | **sim:** viram 150 / 40 |
| Player | `PlayerCtrl.JumpOverFallSpeed` / `SwingOverFallSpeed` | 20 / 20 | `Player.prefab` | **sim:** viram 30 / 9 |
| Player | `PlayerCtrl.SwingNextDistance` / `SwingShrink` | 3 / 10 | `Player.prefab` | **sim:** viram 24 / 30 |
| Player | `PlayerCtrl.PlayerAccelerateMax` / Curve | 4 / curva de 3 chaves | `Player.prefab` | **sim:** 100 e curva da tabela |
| Player | `PlayerCtrl.MaxForwardSpeed` | 80 | `Player.prefab` | **sim:** vira 110 |
| Player | `ProstrateSpeed`, `Drag`, `HowLongPressToBigJump`, `BasePushPower`, `PreJumpY`, `CutLinkPower` | 2000; 0,2; 0,13; 2; 10; 20 | `Player.prefab` | recopiados (mesmos valores) |
| Player | `PlayerCtrl.OperationSensitivity` / X | 0 / 0 | `Player.prefab` | sim (`OnSensitivityUpdate`, P) |
| Player | `PlayerCtrl.BulletHitRes` | `"shoujieffect001"` | `Player.prefab` | não visto |
| Player | `EntityItem.ScaleBase` / `BiggerRate` / `ShrinkRate` | 1 / 1 / 1 | `Player.prefab` | não visto |
| `hero_cat01` | Animator: controller, avatar, cullingMode, rootMotion | `Cat01`, `cat01@skinAvatar`, 1, não | `hero_cat01.prefab` | — |
| `hero_cat01/kinjia` | SkinnedMeshRenderer: material, osso raiz, ossos | `cat_01_mat`, `root/Bip001/Bip001 Pelvis`, 49 | `hero_cat01.prefab` | — |
| `cat_01_mat` | `_MainTex` / `_LiMTex` | `cat_nijia_color` (1024²) / `cat_nijia_lim` (512²) | `clienttexturesa.ht` | — |
| `cat_01_mat` | `_OutlineCol`, `_BloomFactor`, `_Emission`, `_DarkenInnerLine` | (0,028; 0,022; 0,022), 1,36, 1,45, 0,067 | material | shader próprio (contorno + bloom) |
| Projeto | Gravidade / passo fixo / passo máximo | −29,81 / 0,02 s / 0,1 s | `globalgamemanagers` | `fixedDeltaTime` acompanha `timeScale` |
| Projeto | Camadas 8–20 | `PostProcessing`, `Pillar`, `RewardObj`, `Player`, `RecycleWall`, `Background`, `Foreground`, `AlwaysShow`, `Model`, `Loading`, `Platform`, `Guide`, `UILoading` | `globalgamemanagers` | — |

## 3. Animações do herói (`Cat01`) (C)

- **22 clipes, todos a 30 fps:** `run` 0,8 s (laço), `jump` 0,667 s, `jump2` 0,667 s, `fall_loop` 0,8 s (laço), `fall_end` 0,567 s e 0,427 s, `spurt` 0,167 s, `spurt2` 0,667 s, `attack` 0,667 s (laço), `attack_jump_L/R` 0,333 s, `attackjump` 0,333 s, `attackW 1` 0,227 s, `coast` 1,0 s (laço), `dead` 1,667 s, `idle` 2,0 s, `settle_accounts_idle` 4,0 s, `ride` 0,8 s.
- **34 estados**; o padrão é `run`. **Não há parâmetros nem transições de "Any State":** o código troca de estado por nome (`PlayerCtrl.PlayAnim`, com fade de 0,2 s nas chamadas de `SwitchState`).
- **Transições com tempo de saída** (duração 0,25 em todas):

  | De | Para | Tempo de saída |
  |---|---|---|
  | `jump`, `jump2` | `fall_loop` / `fall_end` | 0,625 |
  | `attack_run` (velocidade 1,5) | `run` | 0,659 |
  | `fall_end` | `run` | 0,559 |
  | `spurt` | `run` | 0,625 |
  | `attack_jump_L/R`, `attack_jump` | `fall_loop` | 0,25 |
  | `attack_L` | `run` | 0,051 |
  | `attack_R` | `run` | 0,0 |
  | `sprint` (usa o clipe `jump`) | `run` | 0,625 |

- **12 estados sem clipe nesse controlador:** `attack_swing`, `swing`, `swing_end`, `swing_loop`, `birth`, `birth_idle`, `skill1a/b/c`, `jumpL`, `jumpR`, `settle_accounts` (ver [UNUSED_CONTENT.md](UNUSED_CONTENT.md)).
- **Momento do golpe:** **nenhum dos 22 clipes tem eventos** (C).
