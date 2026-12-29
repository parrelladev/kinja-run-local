# Kinja Run 1.9.1: protocolo de rede e comunicação com o servidor

> Material de estudo gerado com apoio de IA. Precisa de revisão humana antes de qualquer uso ou publicação. Nada foi conectado: tudo vem do APK.

Classificação: **C** = lido (binário original, metadata ou PDB) · **C\*** = [OFFLINE_FIGHT_GATES.md](../metadata/OFFLINE_FIGHT_GATES.md) · **P** = provável · **D** = desconhecido.

## Resumo
- **Protocolo principal: framework ET** (C, [CODE_MAP.md](CODE_MAP.md)):
  - transporte KCP (`NetKcpComponent`, `libkcp.so`);
  - mensagens ProtoBuf;
  - `Session.Call` (pedido/resposta por `RpcId`) e `Session.Send` (mão única);
  - envios do servidor tratados por `AMHandler<T>`.
- **Catálogo completo** em [NETWORK_MESSAGES.md](NETWORK_MESSAGES.md) (gerado por `tools/study/msg_table.py`), com **394 opcodes** (`ET.OuterOpcode`, 10002–10395):
  - **115 pedidos** `C2G_*`, todos com a resposta `G2C_*` de mesmo nome (ligação real por `[ResponseType]` em `OpcodeTypeComponent.Awake` `0x29a375c`);
  - **88 mensagens de mão única:**
    - **5 do cliente para o servidor:** `C2G_PlayerVariable`, `C2G_NextRecoverPowerTime`, `C2G_ChangeUserLanguage`, `C2G_ChangeSelectRegion`, `C2G_RefreshData`;
    - **83 do servidor para o cliente:** 77 têm tratador `G2C_*Handler`; **6 não têm nenhum** ([UNUSED_CONTENT.md](UNUSED_CONTENT.md));
  - **76 estruturas de dados** (`PlayerHero`, `PlayerEquip`, `PlayerRegion`…).
- **Camada antiga `C2S_`/`S2C_`** (163 classes, sem namespace, listadas em [NETWORK_MESSAGES.md](NETWORK_MESSAGES.md)) e `ProtocolManager`/`ProtocolId`/`ProtocolHandleForLocal`.

## 1. Fluxo de uma mensagem ET (P, padrão ET; nomes e assinaturas C)
```text
Pedido:    helper (ex.: FightHelper.EnterFight) monta C2G_X → Session.Call(msg) 0x26c9bd4 → await ETTask<G2C_X>
              G2C_X.Error != 0 → falha (log / retentativa / ForceDisconnect, conforme o caso)
Envio:     Session.Send 0x26c9e80 (mensagens de mão única C2G_*)
Empurrado: Session.OnRead 0x26c973c → opcode → tipo (OpcodeTypeComponent.GetType 0x29a4054)
              → ProtoBuf → resposta pendente (RpcId) OU MessageDispatcherComponent → G2C_XHandler.Run
```

## 2. Mensagens da partida (C\* + conferências C)
| Mensagem | Quando | Campos | Uso da resposta |
|---|---|---|---|
| `C2G_Login` / `G2C_Login` | login (`LoginHelper.Login` `0x29d8c58`) | `Token`, `Version` / `AccountId`, `ServerTime`, `UnsealTime` | hora do servidor e conta (P) |
| `C2G_EnterGame` / `G2C_EnterGame` | início (`FightHelper.EnterFight`) | `EnemyCount`, `RegionId` / `CalcBaseAtkWithoutBuff`, `CalcEquipAtkWithoutBuff`, `CalcEquipBaseAtkWithoutBuff`, `regionMonsterInfos` | ataques ≥ 1 substituem os locais; chama `OnEnterFightSucceedResp` → `GameSceneManager.Enter` |
| `C2G_KillEnemy` / `G2C_KillEnemy` | cada abate (`FightHelper.KillEnemy`) | `EnemyId`, `IsBoss`, `InstanceId` / `Gold`, `Diamond`, `Exp`, `Items`, `EquipsUid`, `Calc…Atk` | soma ganhos, cria drops, registra o abate |
| `C2G_EndGame` / `G2C_EndGame` | fim (`FightHelper.EndGame`) | `Score`, `Stage`, `BudCount`, `PerfectSkillCount`, `SkillCount` / `RegionId`, `IsNewStage`, `IsNewScore`, `IsNewChapter`, `IsPass`, `IsReplay`, `LostCount`, `Gold`, `Diamond`, `Exp`, `Items`, `EquipsUid`, `PiggyDiamond`, `BpExp` | erro `0x30d44` tenta de novo após 1 s; sucesso → `TryFightEnd` → `OnGetFightResult` |
| `C2G_Resurgence` / `G2C_Resurgence` | reviver (`FightHelper.Resurgence`) | `Ad` / `Type`, `Cost`, `ResurgenceHp` | `GameSceneManager.OnResurgenceSucceed` |
| Modos especiais | `EnterActivity`/`EndActivity`, `EnterSecret`/`EndSecret`, `EnterBigSecret`, `EnterGlobeFish`, `EnterWorldCup`, `EnterDifficultGame`, `EnterBountyOrder` | ver [NETWORK_MESSAGES.md](NETWORK_MESSAGES.md) | um retorno próprio por modo |
| Dados iniciais (empurrados) | depois do login | `G2C_PlayerData`, `G2C_HeroInfo`, `G2C_ItemInfo`, `G2C_EquipData`, `G2C_RegionData`, `G2C_TalentData`… | cada `*Handler.Run` preenche o Manager correspondente |

## 3. Calculado no cliente × dependia do servidor
| Cliente (C) | Servidor (C\*/P) |
|---|---|
| movimento, física, dano causado e recebido, crítico, elementos, buffs, morte, roteiros de chefe, pista | ataque oficial na entrada e nos abates (se ≥ 1) |
| propriedades de herói e equipamento antes de entrar | recompensas por abate e no fim (ouro, diamante, EXP, itens, equipamentos) |
| pontuação e estágio enviados no fim | vitória (`IsPass`), novo capítulo, recordes |
| tabelas `.ht` (todas no APK) | progresso salvo, loja, compras, guilda, ranking, correio |

## 4. Mensagens sem tratador
- **Empurradas pelo servidor sem `AMHandler<T>`:** `G2C_VerifyPurchase`, `G2C_FightGlobefishInfo`, `G2C_PlayerWorldCupUpdate`, `G2C_SideQuestDataUpdate`, `G2C_SideBossKillDataUpdate`, `G2C_SideEnemyKillDataUpdate` (C).
