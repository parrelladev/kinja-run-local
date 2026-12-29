# Kinja Run 1.9.1: fórmula de dano (resumo executivo)

> Material de estudo gerado com apoio de IA. Precisa de revisão humana antes de qualquer uso ou publicação.

Detalhamento completo com pseudocódigo, endereços e constantes do `.rodata` em [MECHANICS.md](MECHANICS.md) (seção 1).

## Resumo
- **Fórmula base (C):** `RoundToInt(Max(1, (ataque − defesa) × taxa))`, em `FightCalc.CalcDeductedHp` (`0x27c9cc0`). A defesa é subtraída uma única vez, antes de qualquer bônus. O dano mínimo é 1.
- **Golpe da arma principal (C):** ataque do herói (ofuscado com ACTk) − defesa do inimigo, × taxa do golpe; depois, os bônus de perto e de longe pela distância (raio 130, buffs 80120/80121). Esse caminho fica em `CreateBulletWeaponAction.DeductEnemyHP` (`0x2d195ac`). A aplicação acontece em `FightDataManager.DeductEnemyHp` (`0x27c9d4c`).
- **Crítico (C):** a chance é por mil e soma `_cacheCritical` + buffs por elemento e por tipo + Σ(valor × inimigos no elemento); é escalada pela atenuação de crítico e arredondada para cima. Dano = `ceil(d × (1 + _cacheCritDamageRate))`. O crítico forçado dobra o dano.
- **Elemento (C):** o buff `ElementAttackAddition` (80132, ligado ao elemento do golpe) multiplica por `1 + valor/10000` e trunca. O passo vem **depois** do crítico.
- **Dano ao herói (C):** `FightDataManager.DeductPlayerHp` (`0x27e027c`):
  1. invencibilidade e esquiva por mil (propriedade 6), puladas no dano forçado (`forceKill`);
  2. fúria do chefe (após o tempo do chefe acabar);
  3. proteção da fase × `MonsterAtk`;
  4. `DamageReduction` (80123 + propriedade 25) e `DefRate` (81102), separando chefe/elite (valor relacionado 1) de comum (2);
  5. `CeilToInt(Max(1, d))`;
  6. escudo, contra-ataque (`80330`) e reflexo de dano (`80347` via `DeductEnemyHp(withoutAnything)`).

## 1. Do acerto até a redução da vida (C)
```text
Projétil colide (ShooterBase/BaseBulletController, P)
  → CreateBulletWeaponAction.DeductEnemyHP(id, taxaDoGolpe, efeito, elemento, buffs, forceCrit, isMainWeapon, …)   0x2d195ac
      atk = isMainWeapon ? RunningHeroAtk : RunningHeroRealAtk          (FightDataManager +0x348 / +0x35C, ObscuredInt)
      d   = FightCalc.CalcDeductedHp(atk, taxaDoGolpe, inimigo.Defense)  0x27c9cc0
      d   = (int)(d × multiplicadorDistância)                            buffs 80120/80121, raio 130, ÷10000
  → FightDataManager.DeductEnemyHp(id, d, …)                             0x27c9d4c
      [14 passos; MECHANICS.md 1.3]
      FightRecordManager.UpdateDamage(d); HP = HP − d
```

## 2. Ordem exata e operações
| # | Passo | Operação | Fonte do valor | Arredondamento |
|---|---|---|---|---|
| 1 | Base | (atk − def) × taxa, mínimo 1 | `FightDataManager` +0x348/+0x35C; `SWInstanceDataBase.Defense` (+0x2C); argumento `damage` | `RoundToInt` |
| 2 | Distância | × (1 + …/10000) | `FightBuffManager` 80120 / 80121 | trunc |
| 3 | Morte instantânea | dano = MaxHp (não chefe) | `CheckSeckill` (`_seckillPacks`) ou `Weak` | — |
| 4 | Crítico | ceil(d × taxa + d) | `_cacheCritical` +0x3D4, `_cacheCritDamageRate` +0x3D8, buffs 80506/80507/80520 | `CeilToInt` |
| 5 | Fúria | × 10 (chance por mil) | buff 80328 `BerserkAttack` | — |
| 6 | Contra ferido | **+** ceil(perdido ÷ (arg0/10000) × valor/10000 × d) | buff 80127 | `CeilToInt` |
| 7 | Soma fixa | **+** `_cacheDTBoss` / `_cacheDTMonster` | `FightDataManager` +0x3E8/+0x3EC (P: propriedades 24/23) | — |
| 8 | Propriedade 12 | `CalcPropertyValueWithBuff(12, d)` | `PropertyCfg` 12 | (não lido por dentro) |
| 9 | HP do herói | **+** (taxa − 1) × HP atual | buff 80129 | trunc |
| 10 | Elemento | × taxa | buff 80132 (com o elemento) | trunc |
| 11 | HP alto | × `CheckWhenHpHigherBuff()` | (não lido por dentro) | trunc |
| 12 | Vulnerável | × (1 + v/10000) | `EnemyBuffManager` tipo 4 | trunc |
| 13 | Inimigo em estado | × (1 + valor/10000), por buff | buff 80133 + `EnemyContainsBuff` | trunc a cada buff |
| 14 | Corrida | × taxa(80126) × (1 + 0,3 × relíquias) | `Variable.halidom_addition_rate` | trunc |
| 15 | Arma / luta | × taxa(80146) e depois × taxa(80148) | buffs com a arma / campo do `GameSceneManager` | trunc |
| 16 | Atenuação | × atenuação(tipo) | `FightBuffManager._attenId2DamageAttenDic` | trunc |

**Soma × multiplicação:**
- **somam:** passos 6, 7 e 9;
- **multiplicam (cada um truncando):** 2, 10, 11, 12, 13, 14, 15 e 16;
- **o crítico** soma `d × taxa` ao próprio dano (= `× (1 + taxa)`).

## 3. Taxas de buff
- Toda "taxa" = `1 + valor/10000`, só quando `valor ≥ 1`. O `MonsterAtk` do dano recebido aceita valor negativo (`GetCurBuffValueRate` `0x27d7c0c` e `GetCurBuffValueRateWithRelateVal` `0x27d7f08`).
- Os nomes dos buffs vêm do enum `FightBuffSubType` (181 valores, salvo localmente em `analysis/study/data/fightbuffsubtype.json`).

## 4. Herói × comum × elite × chefe (C)
| | Dano causado | Dano recebido |
|---|---|---|
| Comum | soma `_cacheDTMonster`; pode morrer na hora (seckill) | `DefRate` com valor relacionado 2 |
| Elite | igual ao comum (sem ramo próprio no código lido) | `DefRate` com valor relacionado 1 (igual ao chefe) |
| Chefe | soma `_cacheDTBoss`; o seckill vira crítico forçado | idem; × fúria do chefe quando o tempo do chefe acaba |
| `AntiCrit` | bloqueia o sorteio de crítico | — |

## 5. Pontos não lidos neste estudo
- Corpos internos de `CalcPropertyValueWithBuff`, `CheckWhenHpHigherBuff` e `CheckSeckill` (estão em texto claro).
- `Util.RandomThousand` (em listra; ler via `libil2cpp.stripes.so` se necessário).
- Taxa do golpe por arma/habilidade na tabela `BasicSkill`.
