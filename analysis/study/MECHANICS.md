# Kinja Run 1.9.1: ficha de mecânicas (decompilação)

> Material de estudo gerado com apoio de IA. Precisa de revisão humana antes de qualquer uso ou publicação.

## Como foi lido (método e limites)

- **Binário:** o `libil2cpp.so` **original** do APK (SHA-256 `18fa330e…639d7`), aberto sem modificar nenhum byte. **Nenhuma proteção foi revertida neste estudo.**
- **Onde dá para ler:** só nas faixas que já estão em texto claro no original. No código, a partir de `0xea2000`, os primeiros 16 KiB de cada bloco de 64 KiB são listras protegidas e os outros 48 KiB são claros; no `.rodata`, as listras começam em `0x3712000`. O `tools/study/readable.py` classifica cada função. Para funções em listras, use `analysis/il2cpp/libil2cpp.stripes.so` com `tools/native/disasm_stripes.py` ([RECOVERY.md](../metadata/RECOVERY.md)).
- **Ferramentas:** pseudocódigo e assembly anotado com capstone. Nomes e endereços vêm do `dump.cs` e do `game-method-map.json` da 1.9.1 (ver [CODE_MAP.md](CODE_MAP.md)). As constantes float foram lidas do `.rodata` original. As strings vêm de `.rela.dyn` + `stringliteral.json` (`tools/study/got_string.py`).
- **Tabelas:** valores de `analysis/bundles/tables/clientdata.ht/*.json`, extraídas da 1.9.1.
- **IFix:** toda função lida começa com `IFix.WrappersManagerImpl.IsPatched(id)`. Se o servidor tivesse enviado um patch para esse id, a lógica abaixo seria substituída. O APK não traz patches, então vale o código abaixo (**confirmado para o APK**; desconhecido para o que o servidor enviava).
- **Fora do alcance neste estudo:** funções em listras ficaram **sem leitura**, por exemplo `PlayerCtrl.Init`, `PlayerCtrl.DoUpdate`, `PlayerCtrl..ctor`, `Util.RandomThousand` e `FightBuffManager.CalcFarRangeBonusRate`.

Classificação: **C** = confirmado (lido no código ou na tabela) · **P** = provável · **D** = desconhecido.

---

## 1. Dano

### 1.1 Fórmula base: `FightCalc.CalcDeductedHp(int atk, float damageRate, int defense)` — RVA `0x27c9cc0`, IFix id 1844 (C)

```text
dano = Mathf.RoundToInt( Mathf.Max(1.0, (atk - defense) * damageRate) )
```

Evidência: assembly em `0x27c9d1c..0x27c9d44` (`sub` → `scvtf` → `fmul` com o argumento float → `Mathf.Max(1.0, x)` `0x19ad398` → `Mathf.RoundToInt` `0x19bcc30`). A subtração é feita em inteiro, antes da conversão. O dano mínimo é 1. É chamada por 66 pontos do código: armas, habilidades, inimigos, elementos.

### 1.2 Golpe da arma: `CreateBulletWeaponAction.DeductEnemyHP` — RVA `0x2d195ac`, IFix id 0x2076 (C)

```text
// parâmetros: instanceId, damage (float = taxa do golpe), beHitEffect, attackElement,
//             buffIds, forceCrit, isMainWeapon, triggerAttackSkill, isBat
atk  = isMainWeapon ? FightDataManager.RunningHeroAtk (ObscuredInt, +0x348)
                    : FightDataManager.RunningHeroRealAtk (ObscuredInt, +0x35C)
inimigo = GameSceneManager.GetInstanceDataByInstanceId(instanceId)     // SWInstanceDataBase
d = CalcDeductedHp(atk, damage, inimigo.Defense)                       // Defense = +0x2C
se (!isBat && isMainWeapon):
    perto = FightBuffManager.GetCurBuffValue(80120 CloseRangeAttackDamageBonus)
    longe = FightBuffManager.GetCurBuffValue(80121 FarRangeAttackDamageBonus)
    se perto > 0 ou longe > 0:
        dist = Vector3.Distance(GameSceneManager.GetPlayerBodyPos(), EntitysManager.GetEnemyDamagePoint(id))
        m = 1
        se perto >= 1 e dist < 130:  m = 1 + ((130 - dist) / 130 * perto) / 10000
        se longe >= 1:               m += Min(dist / 130, 1) * longe / 10000
        d = (int)(m * d)             // truncado (fcvtzs)
FightDataManager.DeductEnemyHp(id, d, …, attackElement, buffIds, forceCrit, mainAttack = isMainWeapon)
```

Constantes do `.rodata`: 130.0 em `0x37bc6a8` e 10000.0 em `0x3758d80`.

### 1.3 Aplicação ao inimigo: `FightDataManager.DeductEnemyHp` — RVA `0x27c9d4c` (C, trecho `0x27ca0c0..0x27ca9e0`)

Ordem exata. Os "buffs" vêm de `FightBuffManager`, e "taxa" = `1 + valor/10000`, só quando valor ≥ 1 (`GetCurBuffValueRate` `0x27d7c0c` e `GetCurBuffValueRateWithRelateVal` `0x27d7f08`; caso contrário, 1.0).

```text
dados = SWInstanceDataBase do inimigo  (HP +0x38, MaxHp +0x30, AntiCrit +0x44, IsBoss +0x47,
                                         IsElite +0x49, Ignore +0x4B, Die +0x4C, Weak +0x4D)
// argumentos confirmados em 0x27c9d84..0x27c9fd0: w20 = forceCrit, w21 = withoutAnything,
// [sp+0xcc] = attackElement, w28 = attenType
se dados.Ignore ou dados.Die: não causa dano
0  se withoutAnything: pula os passos 1–13 e grava o dano recebido como está (sem crítico)
taxaCrit = 1.0
1  seckill = CheckSeckill(HP, MaxHp, dados) (0x27df4e8) ou dados.Weak
   se seckill e !IsBoss: dano = MaxHp  → pula para a gravação (morte instantânea)
2  se !(AntiCrit ou seckill):  crit = CheckCrit(ref taxaCrit, attackElement, attenType)   (0x27def54)
   se crit ou forceCrit ou (seckill em chefe):   dano = CeilToInt(taxaCrit * dano + dano)
3  BerserkAttack (80328): se valor >= 1 e RandomThousand(valor): dano = dano * 10
4  LowerBloodMoreDamage (80127), se MaxHp >= 1: perdido = 1 - HP/MaxHp
   para cada buff com valor >= 1:  dano += CeilToInt( (perdido / (arg0/10000)) * valor/10000 * dano )
5  dano += IsBoss ? _cacheDTBoss (+0x3E8) : _cacheDTMonster (+0x3EC)   // soma fixa
   dano  = FightBuffManager.CalcPropertyValueWithBuff(12, dano)
6  ExtraBloodDamage (80129): se taxa > 1: dano += (int)((taxa - 1) * GetCurPlayerHp())
7  ElementAttackAddition (80132, relacionado a attackElement): se taxa > 1: dano = (int)(dano * taxa)
8  dano = (int)(dano * CheckWhenHpHigherBuff())                       (0x27df2c4)
9  v = EnemyBuffManager.GetEnemyBuffValueSumByType(inimigo, tipo 4); se v > 0: dano = (int)(dano * (1 + v/10000))
10 WhenEnemyInStateAttackAddition (80133): para cada buff cujo arg0 o inimigo tem (EnemyContainsBuff):
       dano = (int)(dano * (1 + valor/10000))                         // multiplica, buff a buff
11 dano = CalcOnParkourDamage(dano)                                   (0x27df9e4, ver 1.5)
12 HeroWeaponAtkRelate (80146, relacionado à arma equipada): x = dano * taxa
   FightAtkRelate (80148):  dano = (int)(taxa * (int)x)
13 dano = (int)(dano * GetCurDamageAttenuation(attenType))            (0x27d7cb8; dicionário, padrão 1.0)
14 FightRecordManager.UpdateDamage(dano); HP novo = HP - dano
```

- Todos os `(int)` são truncamento em direção a zero (`fcvtzs`, com teste de infinito). O crítico e o passo 4 usam `CeilToInt`.
- **Soma × multiplicação:** somam-se a parte fixa `_cacheDT*`, o bônus contra inimigo ferido (passo 4) e o bônus por HP do herói (passo 6). Todos os outros passos multiplicam, cada um truncando o resultado.
- **Defesa:** subtraída uma única vez, na fórmula base (1.1), antes de qualquer bônus.

### 1.4 Crítico: `FightDataManager.CheckCrit` — RVA `0x27def54`, IFix id 0x757 (C)

```text
se (flag global de configuração) : sem crítico          // classe em 0x477e8c8, static+0xb8, byte 5 (D: qual opção)
chance = _cacheCritical (+0x3D4)
       + GetCurBuffValueWithRelateVal(80506, attackElement)
       + GetCurBuffValueWithRelateVal(80507, damageAttenType)
       + Σ (buff 80520): valor * EnemyBuffManager.GetInElementEnemyCount(elemento do buff)
chance = CeilToInt(GetCurCriticalAttenuation() * chance)      // por mil
se Util.RandomThousand(chance): taxaCrit = _cacheCritDamageRate (+0x3D8); crit = verdadeiro
```

Dano crítico = `ceil(dano × (1 + _cacheCritDamageRate))`. Com `forceCrit` e sem `CheckCrit`, a taxa fica em 1,0, ou seja, dano × 2 (C).

`Util.RandomThousand` (`0x2e148c8`) está numa listra protegida: que ele sorteia 0..999 contra o valor é **P**, pelo nome.

### 1.5 Bônus na corrida: `FightDataManager.CalcOnParkourDamage` — RVA `0x27df9e4` (C)

```text
se SceneWidgetCreator.InFightLevel: sem mudança
cfg  = Variable["halidom_addition_rate"]   // int_array = ids de relíquias; float_array[0] = 0.3
n    = quantas relíquias do jogador estão em cfg.int_array
taxa = GetCurBuffValueRate(80126)
dano = (int)(taxa * (cfg.float[0] * n + 1) * dano)
```

String obtida pela realocação `0x479c4f0` → `"halidom_addition_rate"` (C).

### 1.6 Dano ao herói: `EntityItem.DeductPlayerHp(int damage)` — RVA `0x2c28074` (C, parcial)

```text
se damage <= 0: damage = CalcDeductedHp(ataque do inimigo (método virtual, slot +0x218), 1.0,
                                        FightDataManager.GetCurPlayerDefense())
FightDataManager.DeductPlayerHp(damage, …, entityId = this.InstanceId); FightRecordManager.UpdateHp()
```

#### `FightDataManager.DeductPlayerHp(damage, forceKill, damagePos, isTrap, showHpPopup, entityId)` — RVA `0x27e027c` (C, trecho `0x27e04c4..0x27e0d90`)

Argumentos confirmados em `0x27e02b4..0x27e02d4`.

```text
se !GameSceneManager.InFight (ObscuredBool +0xF0): sai
se !forceKill:                                            // 0x27e0b30
    se FightDataManager.HeroInvincible: sai               // invencível = sem dano
    se Util.RandomThousand(HeroProp(6 "闪避率" esquiva)): mostra texto e sai   (esquiva; P: o texto mostrado não foi lido)
d = damage
se (flag estático da classe em 0x4751798, campo +0x38): d = d * 0.1        // (D: qual modo)
se EnterBoss e GetKillBossRemainTime() <= 0: d *= GetBossRageDamageRate() // fúria do chefe após o tempo
d = d * SceneDataManager.GetProtectDefendRate() * taxa(80135 MonsterAtk, aceita negativo)
r = GetCurBuffValue(80123 DamageReduction)
se r >= 1: d = d * (1 - HeroProp(25 "怪物免伤")/10000) - r   // a propriedade 25 só entra se houver o buff 80123
k = GetCurBuffValue(81102 DefRate)
se k >= 1:
    se entityId != 0: k -= GetCurBuffValueWithRelateVal(81102, (inimigo.IsBoss ou IsElite) ? 1 : 2)
    d = Max(1, d * (1 - k/10000))     // linha 0x27e07d0
dano = CeilToInt(Max(1, d))
se TalentAct 105 ativo e fora do trecho de luta: dano só vale se (ObscuredInt +0x228) > 0, senão 0
escudo = GetCurPlayerShield(); resto = escudo - dano
se resto >= 0: escudo = resto (propriedade 17); o HP não muda
     se entityId: buffs 80330 FightBackWhenWounded aplicam buffs no inimigo;
                  80347 ReverseInjury devolve (int)(valor/10000 * dano) ao inimigo via DeductEnemyHp(withoutAnything)
senão: quebra o escudo e o restante vai para o HP; 80326 Undead (TriggerUndead) evita a morte   (P: lido só pelas chamadas)
```

**Herói × comum × elite × chefe:** no dano recebido, chefe e elite contam como o mesmo grupo (valor relacionado 1) e os comuns como outro (2) no buff 81102. A fúria do chefe só vale depois que o tempo do chefe acaba (C).

**Exemplo (hipotético):** dano 500 de um comum; proteção da fase 1,0; sem MonsterAtk; DamageReduction 50 com propriedade 25 = 2000 → `500 × 0,8 − 50 = 350`; DefRate 1000 sem ajuste → `350 × 0,9 = 315` → `ceil` = **315**.

### 1.7 Herói × comum × elite × chefe (C, quanto ao que foi lido)
- **Chefe:** o passo 5 soma `_cacheDTBoss`. A morte instantânea vira crítico forçado.
- **Comum e elite:** o passo 5 soma `_cacheDTMonster`. Neste caminho **não há ramo próprio para `IsElite`** (o campo é lido, mas não decide nada no trecho analisado).
- **`AntiCrit`:** bloqueia o sorteio de crítico.

### 1.8 Exemplo numérico (valores hipotéticos)
| Passo | Conta | Resultado |
|---|---|---|
| Base | atk 1000, defesa 200, taxa do golpe 1,2 → RoundToInt(max(1, 800 × 1,2)) | 960 |
| Bônus de perto 2000, distância 65 | m = 1 + (65/130 × 2000)/10000 = 1,1 → (int)(1,1 × 960) | 1056 |
| Crítico com `_cacheCritDamageRate` = 0,5 | ceil(0,5 × 1056 + 1056) | 1584 |
| ElementAttackAddition 2000 | (int)(1584 × 1,2) | 1900 |

---

## 2. Movimento do herói (`PlayerCtrl`)

### 2.1 Valores (tabela `HeroOperationCfg`, id 10000, a única linha) (C)
| Campo | Valor | Uso visto no código |
|---|---|---|
| RunSpeed | 100 | `_velocityX` no chão, em execução de habilidade e no ar suspenso (`SwitchState`) |
| CoastAccelerate | 60 | estado OnCoast: `_velocityX += dt × 60` (`FixedUpdate`, lido via `OperationCfg+0x18`) |
| JumpPower | 600 | pulo: força Y na fila |
| DoubleJumpPower | 600 | pulo duplo |
| TripleJumpPower | 600 | pulo triplo |
| JumpForwardPower | 50 | força X dos pulos 1 a 3 |
| BigJumpPower / BigJumpForwardPower | 150 / 40 | pulo grande |
| JumpOverFallSpeed | 30 | `_downForce = Vector3.down × 30` em todos os pulos e no ar suspenso |
| HowLongPressToBigJump | 0,13 | (uso não lido, D) |
| ProstrateSpeed | 2000 | (uso não lido; o mergulho usa um tween, D) |
| Drag | 0,2 | (uso não lido, D) |
| MaxForwardSpeed | 110 | (uso não lido; provável teto em `DoUpdate`, que está em listra, D) |
| PlayerAccelerateMax / Curve | 100 / curva de 3 chaves | (uso não lido, D) |
| SwingOverFallSpeed, SwingNextDistance, SwingShrink, BasePushPower, PreJumpY, CutLinkPower | 9, 24, 30, 2, 10, 20 | (uso não lido, D) |

**A tabela vale na partida (C):** `PlayerCtrl.InitOperation(operationId)` (`0x27165e4`) faz `OperationCfg = HeroOperationCfg.GetCfg(id)` e copia campo a campo para o `PlayerCtrl`: RunSpeed (+0x140) … PlayerAccelerateMax (+0x17C), `PlayerAccelerateCurve = Util.ParseCurve(texto)`, PreJumpY, CutLinkPower, MaxForwardSpeed. Os valores gravados no prefab `Player` são só o padrão:

| Campo | prefab `Player` | tabela (partida) |
|---|---|---|
| RunSpeed | 50 | 100 |
| JumpForwardPower | 100 | 50 |
| BigJumpPower / BigJumpForwardPower | 200 / 50 | 150 / 40 |
| JumpOverFallSpeed / SwingOverFallSpeed | 20 / 20 | 30 / 9 |
| SwingNextDistance / SwingShrink | 3 / 10 | 24 / 30 |
| PlayerAccelerateMax | 4 | 100 |
| MaxForwardSpeed | 80 | 110 |
| JumpPower, Double, Triple, ProstrateSpeed, Drag, HowLongPressToBigJump, BasePushPower, PreJumpY, CutLinkPower | iguais | iguais |

O herói 1001 usa `operation_id` 10000 (`HeroCfg`). Quem chama `InitOperation` não aparece em referências estáticas (provavelmente `Init`, numa listra): **P**.

### 2.1b Física do projeto e do corpo (C, `globalgamemanagers` e prefab `Player`)
- **Gravidade:** (0, −29,81, 0). **Passo fixo:** 0,02 s. **Passo máximo:** 0,1 s.
- **Rigidbody do herói:** massa 0,1, drag 0, angularDrag 0, `useGravity` ligado, sem interpolação.
- **SphereCollider:** gatilho (trigger), raio 2,7, centro (0; 0,36; 0), camada 11 "Player".

**Pulo calculado (P, supondo que a força da fila vai em `ForceMode.Force` com o passo de 0,02 s):**
- Δv vertical = `600 × 0,02 ÷ 0,1` = **120 u/s**; Δv para frente = `50 × 0,02 ÷ 0,1` = **10 u/s** a mais;
- depois disso a força para baixo de 30 (aceleração 300 u/s²) soma-se à gravidade, dando **329,8 u/s²**;
- subida de cerca de **0,36 s** até cerca de **21,8 unidades** de altura (`120² ÷ (2 × 329,8)`);
- pulo grande: Δv = 30 u/s, altura de cerca de **1,4 unidade** (o pulo grande tem impulso menor que o normal).

### 2.2 Passo de física: `PlayerCtrl.FixedUpdate` — RVA `0x272040c` (C)
```text
Time.fixedDeltaTime = 0.02 * Time.timeScale               // 0.02 em 0x37bc258
alvo = FightDataManager.LevelSpeedRate (ObscuredFloat +0xD0)
se estado == OnCoast: _velocityX += fixedDeltaTime * CoastAccelerate
se fila de forças não vazia:  zera a componente Y da velocidade; AddForce(fila.Dequeue() / timeScale)
senão se _downForce != 0:     AddForce(_downForce)
senão se _velocityX != 0:
     max = alvo * _speedAdd * _velocityX
     v = rigidbody.velocity
     vx = (v.x > max) ? v.x - fixedDeltaTime * _velocityDecreasingRate : max
     velocity = (vx + AdditionVelocityX, …)
se _addRollUpForce: velocity = (0, 40, 0)                 // 40.0 em 0x37cbd10
// O mundo anda, não o herói:
GameSceneManager.DispatchChangePlayerX(posição.x)
posição = (0, y, Lerp(z, _rigZ, 12 * fixedUnscaledDeltaTime))
GroundCheck(pos)
```
- `AddForce(Vector3)` usa o modo Force: a mudança de velocidade por passo é `F × 0,02 / massa`.
- A origem de `_speedAdd` e de `LevelSpeedRate` está em aberto. A hipótese para `LevelSpeedRate` é `Variable.mileage_corresponding_speed` = int [1800, 5500] → float [1,6; 1,6] (**P**).

### 2.3 Estados: `PlayerCtrl.SwitchState` — RVA `0x2717e4c`, tabela de saltos em `0x38cdc2c` (C)
| Estado (enum `PlayerState`) | `_velocityX` | Força na fila (X, Y) | `_downForce` | Travas do Rigidbody |
|---|---|---|---|---|
| 1 OnGround | RunSpeed | — | 0 | rotação Z + posição Y (0x44) |
| 2 OnProstrate | 0 | — | 0 | rotação Z |
| 3 OnJump | 0 | (JumpForwardPower, JumpPower) | baixo × 30 | rotação Z (0x40) |
| 4 OnDoubleJump | 0 | (JumpForwardPower, DoubleJumpPower) | baixo × 30 | rotação Z |
| 5 OnTripleJump | 0 | (JumpForwardPower, TripleJumpPower) | baixo × 30 | rotação Z |
| 6 OnBigJump | 0 | (BigJumpForwardPower, BigJumpPower) | baixo × 30 | rotação Z |
| 7 OnHangTime | RunSpeed (`_velocityY` = 1) | — | baixo × 30 | rotação Z |
| 8 OnRollUp | 0 | velocidade (0, 40, 0) | 0 | rotação Z |
| 9 / 12 OnExcuteSkill(…CanBreak) | RunSpeed | — | 0 | rotação Z + posição Y |
| 10 OnDead / 11 OnStatic | 0 | — | 0 | tudo travado (0x7E) |
| 13 OnCoast | 1,5 × RunSpeed, depois +60/s | — | 0 | rotação Z + posição Y |

Outras regras do mesmo código:
- Não troca de estado se o estado já é o pedido ou se o herói está morto.
- Ao pousar de mais de 50 unidades acima do pouso (`RecordMaxHeight − y > 50`), toca a animação de queda e cria um efeito em x + 20.
- O pulo duplo cria um efeito em (x + 5, y + 5).

### 2.4 Entrada: `PlayerCtrl.ProcessRequest` — RVA `0x2721534`; `DragHandle` — RVA `0x2720d14` (C)
- **`OnUseJump` (`0x271d3a0`) e `MouseUpHandle` (`0x2721e04`) só têm o desvio do IFix, sem lógica (C).**
- **Quem troca o estado** (as 14 chamadas diretas a `SwitchState`, com o 1º argumento lido em cada uma, via `tools/study/callsite_args.py`) (C):

  | Chamador | Estado |
  |---|---|
  | `OnUseSprint` | 2 OnProstrate |
  | `OnAcquiredSkill` | 9 OnExcuteSkill |
  | `OnBigSkillExcuteOver`, `Resurgence` | 7 OnHangTime |
  | `GroundCheck` | 1 OnGround ou 7 OnHangTime |
  | `OnPlayerHpChange`, `TriggerFakeDie` | 10 OnDead |
  | `TriggerFakeResurgence` | 1 OnGround |
  | **`TriggerFeverTime`** | **3 OnJump** |
  | `OnPlayerTrigger` | 7, ou um estado vindo de variável (`0x271f3dc`) |
  | `OnPlayerTriggerStay` | não resolvido |

  Ou seja, os pulos 4–6 (duplo, triplo, grande) só entram pelo `OnPlayerTrigger`, ao tocar objetos da pista (P), ou por ponteiro calculado em tempo de execução (D).
- **Toque (tipo 1):**
  - com ≥ 1 habilidade liberável: se `_feverTimeDoubleClick > 0`, dispara `TriggerFeverTime` (que leva a OnJump); senão grava `_feverTimeDoubleClick = 0,3`. Que esse valor decresce com o tempo (janela de dois toques de 0,3 s) é **P**;
  - grava a referência do toque (`ResetOperation`);
  - se `GameSceneManager.EnableDownSprint`, arma a investida para baixo.
- **Arrasto (tipo 2):** `DragHandle(x − _clickOffsetX, y)`.
  - **Faixa lateral (C, `0x27211e8..0x2721318`):**
    ```text
    se _setMouseX == 0: _setMouseX = Screen.width * 0.5
    x = Mathf.MoveTowards(_setMouseX, dedo.x - _clickOffsetX, unscaledDeltaTime * OperationSensitivity)
    se x != _setMouseX: _clickOffsetX = MoveTowards(_clickOffsetX, 0, unscaledDeltaTime * OperationSensitivityX)
    _rigZ = -(x / _screenWidth * 150 - 75)          // = 75 - 150·x/largura: de +75 a -75
    _setMouseX = x
    se GameSceneManager.LockRangeZ (+0x99):
        lim = FightDataManager.EnterBoss (+0x269) ? 45 : 25
        _rigZ = Clamp(_rigZ, -lim, lim)
    ```
    Sem `LockRangeZ`, a faixa vai de −75 a +75. O `FixedUpdate` leva o herói até `_rigZ` com `Lerp(…, 12 × dt)`.
  - **Investida para baixo:** no chão, fora do trecho de luta, quando `(_downSprintClickY − y) / altura > _downSprintRate` → `OnAcquiredSkill(30001, …)` com 0,35 s.
  - **No trecho de luta (`InFightLevel`) (P):** o corpo vai até o ponto do chão sob o dedo + 10 em X, com `MoveTowards` (constantes 100 e 120) e retorno local a 50 × dt.
- **Soltar (tipo 3):** restaura a rotação e encerra o arrasto.

---

## 3. O que ficou em aberto (D) e por quê
| Item | Motivo |
|---|---|
| `_speedAdd`, `LevelSpeedRate` | quem escreve ainda não foi achado; `PlayerAttackCallBack` está em listra |
| Uso de MaxForwardSpeed, Drag, HowLongPressToBigJump, ProstrateSpeed, curva de aceleração | prováveis em `PlayerCtrl.DoUpdate` / `Init`, que estão em listras |
| Invencibilidade ao levar dano | `OnTriggerHeroDamageInvincible` (claro, `0x2720354`) ainda não lido |
| Momento em que o golpe acerta | os 22 clipes do herói **não têm eventos** (C); o dano é aplicado quando o projétil colide (`ShooterBase`/`BaseBulletController` → `DeductEnemyHP`), não por quadro de animação (P) |
| `RandomThousand` | em listra; a semântica é provável pelo nome |
