# Disponibilidade de armas, equipamentos e itens no Kinja Run offline (1.9.1)

Relatório V159 de auditoria somente leitura. Nenhum arquivo do repositório foi alterado além deste.

- Base de código: commit `9ad6aac` (HEAD no momento da auditoria; a leitura começou em `52b09d4`). Todas as linhas citadas valem para `9ad6aac`. Havia alteração não commitada de outra sessão em `offline/native/offline_bridge.cpp` que deslocava as linhas do arquivo de trabalho; ela não foi considerada.
- Tabelas: `analysis/bundles/tables/clientdata.ht` (1.9.1 decodificado). Nomes: `LanguageCfgData`, colunas `en` (índice 6) e `pt` (índice 12).
- Bridge: `offline/native/offline_bridge.cpp` e headers `offline/native/*.h`.

Legenda de "obtenível offline":
- **sim**: existe, no código do bridge, um caminho implementado que concede o item ou equipamento. Evidência estática (tabela + código). Não validado em aparelho, salvo onde o guia cita gameplay. Não mede frequência de drop.
- **não**: não há caminho offline. Pode haver linha na tabela, mas nenhuma rota implementada a alcança.

## 1. Resumo

- **Equipamentos (EquipCfg)**: 38 ids base, 570 linhas (15 qualidades por id). 32 de 38 equipamentos obtíveis offline (7 de 8 armas).
- **Armas**: 8 (1001-1008). 7 são obteníveis (1001-1007). **1008 Cinder Slay** existe na tabela de equipamento, mas nenhuma tabela de baú ou recompensa a referencia.
- **Demais peças**: 30. 25 são obteníveis pelos baús. As 5 peças **Sanguis** (2008, 3008, 4008, 5008, 6008) só aparecem em caixas de oferta online (OfferCfg), sem rota offline.
- **Itens (ItemCfg)**: 119 linhas. **18 obteníveis** offline: moedas (101), gemas (102), EXP (104), 6 livros de forja (20001-20006), talento azul (40001), 4 itens de primeira vitória (100001-100004), 3 fragmentos de herói (701001, 704002, 704003) e 3001. Os **101 restantes não têm rota offline**.
- **Fontes que o bridge realmente concede**:
  - baús da Loja 101 (1.000 ouro, `kBronzeChestGold`, `offline_bridge.cpp:2009`), 115 e 108 (gemas) e Cartão de Armas 102/116 (gemas);
  - drop de monstro via `RandomRewardPack`, só em vitória persistida;
  - primeira vitória e marcos de capítulo (`GameRegion`), pagos uma vez via ledger;
  - fragmentos de herói, 5 por vitória;
  - moeda: combate, inatividade (HangUp) e resgate diário de 30.000 ouro.
- **Equipamento não vem de combate nem de capítulo.** A lista `equipment_rewards` (declarada em `offline_bridge.cpp:4799`) nunca recebe itens: não há `push_back`, e só é lida em `persist_local_clear` (`offline_bridge.cpp:1386`). Nenhum `MonsterCfg.reward_id` aponta para uma linha de recompensa com `equip_ids`. A única linha de marco com equipamento (região 3, linha 10023) fica devida para sempre (ver seção 4.4).
- **Referências quebradas**: das 54 regiões com `first_win_reward`, 40 apontam para ids que não existem em nenhuma tabela e 10 apontam para linhas de RewardCfg vazias. Em ambos os casos o bridge fecha o marco sem pagamento. Confirma o "~40" informado.

**Atualização v160 (pedido do usuário):** a arma 1008 passou a sair do baú de armas (linha `TBContentCfg` 991008 em memória) e as 5 peças Sanguis passaram a sair dos baús de diamante 115/108 (3% dos sorteios, linhas originais 5111–5130). Com isso, os 38 equipamentos têm fonte offline, sem validação em jogo. **v161:** 14 itens passaram a sair dos baús de diamante (5% dos sorteios). Os excluídos, com o motivo de cada um, estão em [PROGRESSION_V159](PROGRESSION_V159.md#itens-que-continuam-sem-sair-de-baú-v161). As tabelas abaixo continuam descrevendo o estado da v159.

## Pontos de atenção

- **H1, pesos de sorteio (hipótese)**: `TBContentCfg.weight` vem 0 no JSON decodificado; o peso efetivo é de runtime. O Cartão de Armas usa pesos fixos (491/149/34, `weapon_chest.h:39-50`), diferentes de `base_weight` (por exemplo, 1002 tem `base_weight` 0 na pool 1021). As chances reais do cartão não foram conferidas contra a tabela.
- **H2, frequência de drop (hipótese)**: "sim" em monstros significa que o caminho existe. A taxa depende de `RandomRewardPack` e não foi medida.
- **H3, nome da chave 100001-100004**: o código chama 100001 de "chave bronze" e 100002 de "chave prata" (`offline_bridge.cpp:1143-1146`, `chapter_rewards.h:113-115`). Em `ItemCfg`, 100001-100004 são `type 201` com `param` 1001-1004, sem nome na LanguageCfg. Os itens são concedidos, mas a função deles no jogo não foi confirmada.
- **Divergência de nomes, `docs/testing/WEAPON_CHEST_V153.md:43`**: o doc cita 1001 "Dardo de Ferro", 1002 "Cajado de Gelo", 1003 "Arco de Fogo". A LanguageCfg diz "Bumerangue de Ferro", "Varinha Gelada", "Arco de Chamas". Este relatório usa a LanguageCfg. Não corrigi o doc.
- **Guia desatualizado, `MAINTENANCE_GUIDE.md:152`**: diz que as gemas de combate são `floor(ouro/2)`. O commit `9ad6aac` trocou para 0/10/20 gemas fixas por abate (`combat_exp.h:16`). Não editei o guia.

## 2. Armas e equipamentos

Chances e quantidades vêm de `TBContentCfg` (pools) e `TreasureBoxCfg` (`normal_reward`). Qualidade de baú (1-4) é o campo `quality` do TBContent. A qualidade de `EquipCfg` (1-15) é o grau de melhoria da peça. Não verifiquei o mapeamento entre as duas escalas.

Baús visíveis offline: 101 (ouro), 115 (gemas, x1), 108 (gemas, x10) e Cartão de Armas 102 (x1) / 116 (x10). Os boxes 31703, 315 e 316 e a pool 12032 existem, mas o bridge não os oferece.

## 2. Armas e equipamentos (EquipCfg, 38 ids x 15 linhas = 570)

| id | en | pt | parte | qualidades | obtenível offline | fonte(s) e evidência |
|---|---|---|---|---|---|---|
| 1001 | Iron Boomerang | Bumerangue de Ferro | Arma | 1-15 (EquipCfg); chest q 1-4 | sim | Idem comuns + Cartão Baú de Armas (102/116, q2-4) — TBContentCfg (8213406475580570317) pools; TreasureBoxCfg 101/102/108/115/116 normal_reward; offline_bridge.cpp:2937-3150 (local_chest_purchase, HEAD); weapon_chest.h:39-50 |
| 1002 | Frost Wand | Varinha Gelada | Arma | 1-15 (EquipCfg); chest q 1-4 | sim | Idem comuns + Cartão Baú de Armas (102/116, q2-4) — TBContentCfg (8213406475580570317) pools; TreasureBoxCfg 101/102/108/115/116 normal_reward; offline_bridge.cpp:2937-3150 (local_chest_purchase, HEAD); weapon_chest.h:39-50 |
| 1003 | Flame Longbow | Arco de Chamas | Arma | 1-15 (EquipCfg); chest q 1-4 | sim | Idem comuns + Cartão Baú de Armas (102/116, q2-4) — TBContentCfg (8213406475580570317) pools; TreasureBoxCfg 101/102/108/115/116 normal_reward; offline_bridge.cpp:2937-3150 (local_chest_purchase, HEAD); weapon_chest.h:39-50 |
| 1004 | Thor's Eternal Spear | Lança Eterna de Thor | Arma | 1-15 (EquipCfg); chest q 4 | sim | Baús 102/108/115/116 (q4) + Cartão Baú de Armas (divina 2%, TBContent 1229) — TBContentCfg (8213406475580570317) pools; TreasureBoxCfg 101/102/108/115/116 normal_reward; offline_bridge.cpp:2937-3150 (local_chest_purchase, HEAD); weapon_chest.h:39-50 |
| 1005 | Hades' Stygian Scythe | Foice Estígia de Hades | Arma | 1-15 (EquipCfg); chest q 4 | sim | Baús 102/108/115/116 (q4) + Cartão Baú de Armas (divina 2%, TBContent 1235) — TBContentCfg (8213406475580570317) pools; TreasureBoxCfg 101/102/108/115/116 normal_reward; offline_bridge.cpp:2937-3150 (local_chest_purchase, HEAD); weapon_chest.h:39-50 |
| 1006 | Batcaller Wand | Varinha Chamorcego | Arma | 1-15 (EquipCfg); chest q 4 | sim | Só Cartão Baú de Armas (divina 2%, TBContent 3803, box 31703) — TBContentCfg (8213406475580570317) pools; TreasureBoxCfg 101/102/108/115/116 normal_reward; offline_bridge.cpp:2937-3150 (local_chest_purchase, HEAD); weapon_chest.h:39-50 |
| 1007 | Harsh Winter | Inverno Rigoroso | Arma | 1-15 (EquipCfg); chest q 4 | sim | Só Cartão Baú de Armas (divina 2%, TBContent 3804, box 31703) — TBContentCfg (8213406475580570317) pools; TreasureBoxCfg 101/102/108/115/116 normal_reward; offline_bridge.cpp:2937-3150 (local_chest_purchase, HEAD); weapon_chest.h:39-50 |
| 1008 | Cinder Slay | Abate Cinzento | Arma | 1-15 (EquipCfg); sem chest | não | Nenhuma fonte: 1008 não tem linha em TBContentCfg nem em RewardCfg. O Cartão de Armas a exclui (weapon_chest.h:9-14; docs/testing/WEAPON_CHEST_V153.md:44) |
| 2001 | Leather Armor | Armadura de Couro | Armadura | 1-15 (EquipCfg); chest q 1-4 | sim | Baú 101 (ouro, pools 10000/1011-1013: q1-2); baús 102/108/115/116 (gemas, pools 10001/1021-1023: q2-4) — TBContentCfg (8213406475580570317) pools; TreasureBoxCfg 101/102/108/115/116 normal_reward; offline_bridge.cpp:2937-3150 (local_chest_purchase, HEAD); weapon_chest.h:39-50 |
| 2002 | Healing Robe | Manto de Cura | Armadura | 1-15 (EquipCfg); chest q 1-4 | sim | Baú 101 (ouro, pools 10000/1011-1013: q1-2); baús 102/108/115/116 (gemas, pools 10001/1021-1023: q2-4) — TBContentCfg (8213406475580570317) pools; TreasureBoxCfg 101/102/108/115/116 normal_reward; offline_bridge.cpp:2937-3150 (local_chest_purchase, HEAD); weapon_chest.h:39-50 |
| 2003 | Fireshield Armor | Armadura contra Fogo | Armadura | 1-15 (EquipCfg); chest q 1-4 | sim | Baú 101 (ouro, pools 10000/1011-1013: q1-2); baús 102/108/115/116 (gemas, pools 10001/1021-1023: q2-4) — TBContentCfg (8213406475580570317) pools; TreasureBoxCfg 101/102/108/115/116 normal_reward; offline_bridge.cpp:2937-3150 (local_chest_purchase, HEAD); weapon_chest.h:39-50 |
| 2004 | Boltshield Mail | Colete Protetor de Raio | Armadura | 1-15 (EquipCfg); chest q 4 | sim | Baús 102/108/115/116 (gemas, pools 1021-1023: q4) — TBContentCfg (8213406475580570317) pools; TreasureBoxCfg 101/102/108/115/116 normal_reward; offline_bridge.cpp:2937-3150 (local_chest_purchase, HEAD); weapon_chest.h:39-50 |
| 2005 | Undying Plate | Prato Imortal | Armadura | 1-15 (EquipCfg); chest q 4 | sim | Baús 102/108/115/116 (gemas, pools 1021-1023: q4) — TBContentCfg (8213406475580570317) pools; TreasureBoxCfg 101/102/108/115/116 normal_reward; offline_bridge.cpp:2937-3150 (local_chest_purchase, HEAD); weapon_chest.h:39-50 |
| 2008 | Sanguis Armor | Armadura Sanguinária | Armadura | 1-4 (boxes 50101-50103, não ofertadas offline) | não | Só em boxes 50101-50103 (RewardCfg 24000xxx), referenciadas por OfferCfg (sponsor/participant/mvp_reward): sistema online, sem rota offline |
| 3001 | Silver Necklace | Colar de Prata | Colar | 1-15 (EquipCfg); chest q 1-4 | sim | Baú 101 (ouro, pools 10000/1011-1013: q1-2); baús 102/108/115/116 (gemas, pools 10001/1021-1023: q2-4) — TBContentCfg (8213406475580570317) pools; TreasureBoxCfg 101/102/108/115/116 normal_reward; offline_bridge.cpp:2937-3150 (local_chest_purchase, HEAD); weapon_chest.h:39-50 |
| 3002 | Holyheal Necklace | Colar de Cura Santa | Colar | 1-15 (EquipCfg); chest q 1-4 | sim | Baú 101 (ouro, pools 10000/1011-1013: q1-2); baús 102/108/115/116 (gemas, pools 10001/1021-1023: q2-4) — TBContentCfg (8213406475580570317) pools; TreasureBoxCfg 101/102/108/115/116 normal_reward; offline_bridge.cpp:2937-3150 (local_chest_purchase, HEAD); weapon_chest.h:39-50 |
| 3003 | Multishot Necklace | Colar Multitiro | Colar | 1-15 (EquipCfg); chest q 1-4 | sim | Baú 101 (ouro, pools 10000/1011-1013: q1-2); baús 102/108/115/116 (gemas, pools 10001/1021-1023: q2-4) — TBContentCfg (8213406475580570317) pools; TreasureBoxCfg 101/102/108/115/116 normal_reward; offline_bridge.cpp:2937-3150 (local_chest_purchase, HEAD); weapon_chest.h:39-50 |
| 3004 | Stormhowl Pendant | Pingente Stormhowl | Colar | 1-15 (EquipCfg); chest q 4 | sim | Baús 102/108/115/116 (gemas, pools 1021-1023: q4) — TBContentCfg (8213406475580570317) pools; TreasureBoxCfg 101/102/108/115/116 normal_reward; offline_bridge.cpp:2937-3150 (local_chest_purchase, HEAD); weapon_chest.h:39-50 |
| 3005 | Soulmaw Pendant | Pingente Soulmaw | Colar | 1-15 (EquipCfg); chest q 4 | sim | Baús 102/108/115/116 (gemas, pools 1021-1023: q4) — TBContentCfg (8213406475580570317) pools; TreasureBoxCfg 101/102/108/115/116 normal_reward; offline_bridge.cpp:2937-3150 (local_chest_purchase, HEAD); weapon_chest.h:39-50 |
| 3008 | Sanguis Chain | Corrente Sanguinária | Colar | 1-4 (boxes 50101-50103, não ofertadas offline) | não | Só em boxes 50101-50103 (RewardCfg 24000xxx), referenciadas por OfferCfg (sponsor/participant/mvp_reward): sistema online, sem rota offline |
| 4001 | Silver Ring | Anel de Prata | Anel | 1-15 (EquipCfg); chest q 1-4 | sim | Baú 101 (ouro, pools 10000/1011-1013: q1-2); baús 102/108/115/116 (gemas, pools 10001/1021-1023: q2-4) — TBContentCfg (8213406475580570317) pools; TreasureBoxCfg 101/102/108/115/116 normal_reward; offline_bridge.cpp:2937-3150 (local_chest_purchase, HEAD); weapon_chest.h:39-50 |
| 4002 | Oracle Ring | Anel do Oráculo | Anel | 1-15 (EquipCfg); chest q 1-4 | sim | Baú 101 (ouro, pools 10000/1011-1013: q1-2); baús 102/108/115/116 (gemas, pools 10001/1021-1023: q2-4) — TBContentCfg (8213406475580570317) pools; TreasureBoxCfg 101/102/108/115/116 normal_reward; offline_bridge.cpp:2937-3150 (local_chest_purchase, HEAD); weapon_chest.h:39-50 |
| 4003 | Hunting Ring | Anel de Caça | Anel | 1-15 (EquipCfg); chest q 1-4 | sim | Baú 101 (ouro, pools 10000/1011-1013: q1-2); baús 102/108/115/116 (gemas, pools 10001/1021-1023: q2-4) — TBContentCfg (8213406475580570317) pools; TreasureBoxCfg 101/102/108/115/116 normal_reward; offline_bridge.cpp:2937-3150 (local_chest_purchase, HEAD); weapon_chest.h:39-50 |
| 4004 | Flashbolt Band | Faixa Flashbolt | Anel | 1-15 (EquipCfg); chest q 4 | sim | Baús 102/108/115/116 (gemas, pools 1021-1023: q4) — TBContentCfg (8213406475580570317) pools; TreasureBoxCfg 101/102/108/115/116 normal_reward; offline_bridge.cpp:2937-3150 (local_chest_purchase, HEAD); weapon_chest.h:39-50 |
| 4005 | Batcall Loop | Loop de Batchamada | Anel | 1-15 (EquipCfg); chest q 4 | sim | Baús 102/108/115/116 (gemas, pools 1021-1023: q4) — TBContentCfg (8213406475580570317) pools; TreasureBoxCfg 101/102/108/115/116 normal_reward; offline_bridge.cpp:2937-3150 (local_chest_purchase, HEAD); weapon_chest.h:39-50 |
| 4008 | Sanguis Ring | Anel Sanguinário | Anel | 1-4 (boxes 50101-50103, não ofertadas offline) | não | Só em boxes 50101-50103 (RewardCfg 24000xxx), referenciadas por OfferCfg (sponsor/participant/mvp_reward): sistema online, sem rota offline |
| 5001 | Leather Boots | Botas de Couro | Bota | 1-15 (EquipCfg); chest q 1-4 | sim | Baú 101 (ouro, pools 10000/1011-1013: q1-2); baús 102/108/115/116 (gemas, pools 10001/1021-1023: q2-4) — TBContentCfg (8213406475580570317) pools; TreasureBoxCfg 101/102/108/115/116 normal_reward; offline_bridge.cpp:2937-3150 (local_chest_purchase, HEAD); weapon_chest.h:39-50 |
| 5002 | Icelance Highboots | Botas de Gelo | Bota | 1-15 (EquipCfg); chest q 1-4 | sim | Baú 101 (ouro, pools 10000/1011-1013: q1-2); baús 102/108/115/116 (gemas, pools 10001/1021-1023: q2-4) — TBContentCfg (8213406475580570317) pools; TreasureBoxCfg 101/102/108/115/116 normal_reward; offline_bridge.cpp:2937-3150 (local_chest_purchase, HEAD); weapon_chest.h:39-50 |
| 5003 | Sniper Highboots | Botas de Atirador | Bota | 1-15 (EquipCfg); chest q 1-4 | sim | Baú 101 (ouro, pools 10000/1011-1013: q1-2); baús 102/108/115/116 (gemas, pools 10001/1021-1023: q2-4) — TBContentCfg (8213406475580570317) pools; TreasureBoxCfg 101/102/108/115/116 normal_reward; offline_bridge.cpp:2937-3150 (local_chest_purchase, HEAD); weapon_chest.h:39-50 |
| 5004 | Elemental Warboots | Botas Elementais | Bota | 1-15 (EquipCfg); chest q 4 | sim | Baús 102/108/115/116 (gemas, pools 1021-1023: q4) — TBContentCfg (8213406475580570317) pools; TreasureBoxCfg 101/102/108/115/116 normal_reward; offline_bridge.cpp:2937-3150 (local_chest_purchase, HEAD); weapon_chest.h:39-50 |
| 5005 | Reaper Warboots | Botas do Ceifador | Bota | 1-15 (EquipCfg); chest q 4 | sim | Baús 102/108/115/116 (gemas, pools 1021-1023: q4) — TBContentCfg (8213406475580570317) pools; TreasureBoxCfg 101/102/108/115/116 normal_reward; offline_bridge.cpp:2937-3150 (local_chest_purchase, HEAD); weapon_chest.h:39-50 |
| 5008 | Sanguis Boots | Botas Sanguinárias | Bota | 1-4 (boxes 50101-50103, não ofertadas offline) | não | Só em boxes 50101-50103 (RewardCfg 24000xxx), referenciadas por OfferCfg (sponsor/participant/mvp_reward): sistema online, sem rota offline |
| 6001 | Leather Pants | Calças de Couro | Perneira | 1-15 (EquipCfg); chest q 1-4 | sim | Baú 101 (ouro, pools 10000/1011-1013: q1-2); baús 102/108/115/116 (gemas, pools 10001/1021-1023: q2-4) — TBContentCfg (8213406475580570317) pools; TreasureBoxCfg 101/102/108/115/116 normal_reward; offline_bridge.cpp:2937-3150 (local_chest_purchase, HEAD); weapon_chest.h:39-50 |
| 6002 | Frozen Leggings | Perneiras Congeladas | Perneira | 1-15 (EquipCfg); chest q 1-4 | sim | Baú 101 (ouro, pools 10000/1011-1013: q1-2); baús 102/108/115/116 (gemas, pools 10001/1021-1023: q2-4) — TBContentCfg (8213406475580570317) pools; TreasureBoxCfg 101/102/108/115/116 normal_reward; offline_bridge.cpp:2937-3150 (local_chest_purchase, HEAD); weapon_chest.h:39-50 |
| 6003 | Burning Leggings | Perneiras em Chamas | Perneira | 1-15 (EquipCfg); chest q 1-4 | sim | Baú 101 (ouro, pools 10000/1011-1013: q1-2); baús 102/108/115/116 (gemas, pools 10001/1021-1023: q2-4) — TBContentCfg (8213406475580570317) pools; TreasureBoxCfg 101/102/108/115/116 normal_reward; offline_bridge.cpp:2937-3150 (local_chest_purchase, HEAD); weapon_chest.h:39-50 |
| 6004 | Raging Greaves | Grevas Furiosas | Perneira | 1-15 (EquipCfg); chest q 4 | sim | Baús 102/108/115/116 (gemas, pools 1021-1023: q4) — TBContentCfg (8213406475580570317) pools; TreasureBoxCfg 101/102/108/115/116 normal_reward; offline_bridge.cpp:2937-3150 (local_chest_purchase, HEAD); weapon_chest.h:39-50 |
| 6005 | Bloody Greaves | Grevas Sangrentas | Perneira | 1-15 (EquipCfg); chest q 4 | sim | Baús 102/108/115/116 (gemas, pools 1021-1023: q4) — TBContentCfg (8213406475580570317) pools; TreasureBoxCfg 101/102/108/115/116 normal_reward; offline_bridge.cpp:2937-3150 (local_chest_purchase, HEAD); weapon_chest.h:39-50 |
| 6008 | Sanguis Leggings | Perneiras Sanguinárias | Perneira | 1-4 (boxes 50101-50103, não ofertadas offline) | não | Só em boxes 50101-50103 (RewardCfg 24000xxx), referenciadas por OfferCfg (sponsor/participant/mvp_reward): sistema online, sem rota offline |

## 3. Itens (ItemCfg, 119 linhas)

| id | en | pt | type | type_desc (zh) | obtenível offline | fonte e evidência |
|---|---|---|---|---|---|---|
| 101 | Coins | Moedas | 0 | - | sim | Sim: moeda. Ouro por abate 5/25/50 x hour_exp/150 da linha do capítulo jogado (commit 9ad6aac, combat_exp.h), só vitória liquida; HangUp; Resgate diário 30.000 (kShopDailyGold, offline_bridge.cpp:2014); capítulos (progresso/primeira vitória) |
| 102 | Gems | Gemas | 0 | - | sim | Sim: gemas. Combate: 0/10/20 gemas por abate comum/elite/chefe, fixas (commit 9ad6aac; combat_exp.h:16 kill_gems; offline_bridge.cpp:4725). Divergência: guia ainda diz floor(ouro/2) |
| 103 | Energy | Energia | 0 | - | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 104 | (sem nome na LanguageCfg) | (sem nome na LanguageCfg) | 0 | - | sim | Sim: EXP. Combate (5/25/50 por abate, escalado como o ouro, commit 9ad6aac) e capítulo (grant 104 -> exp, offline_bridge.cpp:1362) |
| 1001 | Common Key | Chave Comum | 3 | 宝箱钥匙 | não | Chave: referenciada só por RegionTurntable/ChapterGifts (sistemas sem rota offline) |
| 1002 | Divine Key | Chave Divina | 3 | 宝箱钥匙 | não | Chave: referenciada por AchievementTask, SignIn, ChapterGifts (sem rota offline) |
| 1004 | Uncommon Key | Chave Incomum | 3 | 宝箱钥匙 | não | Chave: referenciada por ActivityChallenge, SignIn, ChapterGifts (sem rota offline) |
| 3001 | (sem nome na LanguageCfg) | (sem nome na LanguageCfg) | 1 | 英雄升级水晶 | sim | Sim: drop de monstro (MonsterCfg.reward_id 47 -> RewardCfg 401/403/405/110001); só vitória persiste (drop de combate, offline_bridge.cpp:2862-2930) |
| 3002 | Hero Upgrade Crystal | Cristal de Melhoria de Herói | 6 | 英雄升星水晶 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 4001 | Soulstone | Pedra da Alma | 0 | 魂石 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 5001 | Hero Talent Stone | Pedra de Talento do Herói | 2 | 英雄天赋石 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 6001 | Hero Manual | Manual do Herói | 2 | 英雄手册 | não | Manual de herói: só HeroGifts (sem rota offline) |
| 7001 | Revive coin | Moeda de reviver | 2 | 复活币 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 10001 | (sem nome na LanguageCfg) | (sem nome na LanguageCfg) | 1 | 第一期嘉年华兑换道具 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 10002 | (sem nome na LanguageCfg) | (sem nome na LanguageCfg) | 1 | 第二期嘉年华兑换道具 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 10003 | fries | fritas | 1 | 第二期嘉年华兑换道具 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 20001 | Weapon Forging Book | Livro de Forja de Arma | 2 | 装备强化书 | sim | Sim: drop de monstro (RewardCfg 10062.. via MonsterCfg 47) e progresso de capítulo (GameRegion.progress_reward, 23 entradas); pity após 10 rolagens vazias (offline_bridge.cpp:2919-2924) |
| 20002 | Armor Training Book | Livro de Treino de Armadura | 2 | 装备强化书 | sim | Sim: progresso de capítulo (2 entradas) e drop de monstro (RewardCfg 10082..) |
| 20003 | Necklace Forging Book | Livro de Forja de Colar | 2 | 装备强化书 | sim | Sim: progresso de capítulo (2) e drop de monstro (RewardCfg 10102..) |
| 20004 | Ring Forging Book | Livro de Forja de Anel | 2 | 装备强化书 | sim | Sim: progresso de capítulo (2) e drop de monstro (RewardCfg 10122..) |
| 20005 | Boot Forging Book | Livro de Forja de Bota | 2 | 装备强化书 | sim | Sim: progresso de capítulo (2) e drop de monstro (RewardCfg 10142..) |
| 20006 | Leggings Forging Book | Livro de Forja de Perneiras | 2 | 装备强化书 | sim | Sim: progresso de capítulo (2) e drop de monstro (RewardCfg 10162..) |
| 21001 | (sem nome na LanguageCfg) | (sem nome na LanguageCfg) | 0 | - | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 21002 | (sem nome na LanguageCfg) | (sem nome na LanguageCfg) | 0 | - | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 22001 | (sem nome na LanguageCfg) | (sem nome na LanguageCfg) | 0 | - | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 22002 | (sem nome na LanguageCfg) | (sem nome na LanguageCfg) | 0 | - | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 23001 | (sem nome na LanguageCfg) | (sem nome na LanguageCfg) | 0 | - | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 23002 | (sem nome na LanguageCfg) | (sem nome na LanguageCfg) | 0 | - | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 24001 | (sem nome na LanguageCfg) | (sem nome na LanguageCfg) | 0 | - | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 24002 | (sem nome na LanguageCfg) | (sem nome na LanguageCfg) | 0 | - | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 30001 | (sem nome na LanguageCfg) | (sem nome na LanguageCfg) | 0 | Boss入场券 | não | Ingresso de Boss: monstros apontam para reward ausente (30001 não existe em RewardCfg) |
| 40001 | Talent Stone | pedra do talento | 0 | 强化大天赋 | sim | Sim: progresso de capítulo (150 entradas de GameRegion.progress_reward via RewardCfg 10013 '40001_2') e drop de monstro (MonsterCfg 47) |
| 50001 | (sem nome na LanguageCfg) | (sem nome na LanguageCfg) | 5 | 无尽徽章 | não | Distintivo infinito: sem referência em tabela de recompensa |
| 60001 | (sem nome na LanguageCfg) | (sem nome na LanguageCfg) | 6 | 火元素石 | não | Pedra elemental: monstros apontam para reward ausente (60001 não existe em RewardCfg) |
| 60002 | (sem nome na LanguageCfg) | (sem nome na LanguageCfg) | 6 | 冰元素石 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 60003 | (sem nome na LanguageCfg) | (sem nome na LanguageCfg) | 6 | 毒元素石 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 60004 | (sem nome na LanguageCfg) | (sem nome na LanguageCfg) | 6 | 雷元素石 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 100001 | (sem nome na LanguageCfg) | (sem nome na LanguageCfg) | 201 | - | sim | Sim: primeira vitória da região 2 (GameRegion 2 first_win_reward=100001 é item; bridge offline_bridge.cpp:1143-1146); também em RewardCfg 20000151.. (chests_random 100001_100_30) via monstro 420 (hipótese: depende de RandomRewardPack) |
| 100002 | (sem nome na LanguageCfg) | (sem nome na LanguageCfg) | 201 | - | sim | Sim: primeira vitória da região 3 (GameRegion 3 first_win_reward=100002; offline_bridge.cpp:1342) |
| 100003 | (sem nome na LanguageCfg) | (sem nome na LanguageCfg) | 201 | - | sim | Sim: primeira vitória da região 4 (GameRegion 4 first_win_reward=100003; offline_bridge.cpp:1143-1146) |
| 100004 | (sem nome na LanguageCfg) | (sem nome na LanguageCfg) | 201 | - | sim | Sim: primeira vitória da região 5 (GameRegion 5 first_win_reward=100004; offline_bridge.cpp:1143-1146) |
| 200001 | (sem nome na LanguageCfg) | (sem nome na LanguageCfg) | 10 | - | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 200002 | (sem nome na LanguageCfg) | (sem nome na LanguageCfg) | 10 | - | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 200003 | (sem nome na LanguageCfg) | (sem nome na LanguageCfg) | 10 | - | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 200004 | (sem nome na LanguageCfg) | (sem nome na LanguageCfg) | 10 | - | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 300101 | Random equipment | Equipamento aleatório | 10 | 白装产出 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 300102 | Random equipment | Equipamento aleatório | 10 | 绿装产出 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 300103 | Random equipment | Equipamento aleatório | 10 | 蓝装产出 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 300104 | (sem nome na LanguageCfg) | (sem nome na LanguageCfg) | 10 | 紫装产出 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 300201 | Random equipment | Equipamento aleatório | 10 | 白装产出 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 300202 | Random equipment | Equipamento aleatório | 10 | 绿装产出 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 300203 | Random equipment | Equipamento aleatório | 10 | 蓝装产出 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 300204 | (sem nome na LanguageCfg) | (sem nome na LanguageCfg) | 10 | 紫装产出 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 300301 | Random equipment | Equipamento aleatório | 10 | 白装产出 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 300302 | Random equipment | Equipamento aleatório | 10 | 绿装产出 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 300303 | Random equipment | Equipamento aleatório | 10 | 蓝装产出 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 300304 | (sem nome na LanguageCfg) | (sem nome na LanguageCfg) | 10 | 紫装产出 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 300401 | (sem nome na LanguageCfg) | (sem nome na LanguageCfg) | 10 | 白装产出 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 300402 | (sem nome na LanguageCfg) | (sem nome na LanguageCfg) | 10 | 绿装产出 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 300403 | (sem nome na LanguageCfg) | (sem nome na LanguageCfg) | 10 | 蓝装产出 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 300404 | (sem nome na LanguageCfg) | (sem nome na LanguageCfg) | 10 | 紫装产出 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 300501 | (sem nome na LanguageCfg) | (sem nome na LanguageCfg) | 10 | 白装产出 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 300502 | (sem nome na LanguageCfg) | (sem nome na LanguageCfg) | 10 | 绿装产出 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 300503 | (sem nome na LanguageCfg) | (sem nome na LanguageCfg) | 10 | 蓝装产出 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 300504 | (sem nome na LanguageCfg) | (sem nome na LanguageCfg) | 10 | 紫装产出 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 500100 | Default Avatar | Avatar padrão | 8 | 默认头像 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 500101 | Blade of Vengeance - Avatar | Lâmina da Vingança - Avatar | 8 | 复仇之刃-头像 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 500102 | Starforge Knight - Avatar | Cavaleiro Estelar - Avatar | 8 | 铸星骑士-头像 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 500103 | Chillmoon Bladesoul-Avatar | Avatar de Espadalma Luafria | 8 | 凛月刀魂-头像 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 500151 | Fools Meow-Avatar | Tolas meow-Avatar | 8 | 愚人喵-头像 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 500200 | Unequip Avatar Frame | Desequipar Moldura do Avatar | 8 | 卸下头像框 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 500201 | Blade of Vengeance - Avatar Frame | Lâmina da Vingança - Moldura do Avatar | 8 | 复仇之刃-头像框 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 500202 | Starforge Knight - Avatar Frame | Cavaleiro Estelar - Moldura do Avatar | 8 | 铸星骑士-头像框 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 500203 | Chillmoon Bladesoul-Frame | Moldura de Espadalma Luafria | 8 | 凛月刀魂-头像框 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 500301 | Challenge King - Frame | Rei do Desafio - Moldura | 8 | 挑战之王-头像框 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 500302 | Challenger - Frame | Desafiante - Moldura | 8 | 挑战者-头像框 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 500311 | King of Challenge-Avatar Frame | King of Challenge-Avatar Frame | 8 | 挑战之王-头像框 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 500312 | Challenger - Avatar Frame | Desafiador - Moldura de Avatar | 8 | 挑战者-头像框 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 500251 | Fool Meow-Avatar Frame | TOOD MEOW-AVATAR Frame | 8 | 愚人喵-头像框 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 601001 | Blade of Vengeance | Lâmina da Vingança | 9 | 英雄道具-复仇之刃 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 604002 | Forgestar Knight | Cavaleiro Estelar | 9 | 英雄道具-铸星骑士 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 604003 | Chillmoon Bladesoul | Alma de lâmina Luafria | 9 | 英雄道具-凛月刀魂 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 701001 | Blade of Vengeance Shard | Fragmento de Lâmina da Vingança | 2 | 英雄碎片-复仇之刃 | sim | Sim: fragmento de herói 1001 por vitória (5 por vitória; hero_fragments.h:1-8) |
| 704002 | Starforge Knight Shard | Fragmento de Cavaleiro Estelar | 2 | 英雄碎片-铸星骑士 | sim | Sim: fragmento de herói 4002 por vitória (hero_fragments.h); só se 4002 estiver em BackupCatalog HEROES |
| 704003 | Chillmoon Bladesoul Shard | Fragmento de Espadalma Luafria | 2 | 英雄碎片-凛月刀魂 | sim | Sim: fragmento de herói 4003 por vitória (hero_fragments.h); só se 4003 estiver em BackupCatalog HEROES |
| 8010101 | N Grade Bounty - 1-Star | Recompensa Grau N - 1 Estrela | 11 | N级悬赏-1星 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 8010102 | N Grade Bounty - 2-Star | Recompensa Grau N - 2 Estrela | 11 | N级悬赏-2星 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 8010103 | N Grade Bounty - 3-Star | Recompensa Grau N - 3 Estrela | 11 | N级悬赏-3星 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 8020101 | A Grade Bounty - 1-Star | Recompensa Grau A - 1 Estrela | 11 | A级悬赏-1星 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 8020102 | A Grade Bounty - 2-Star | Recompensa Grau A - 2 Estrela | 11 | A级悬赏-2星 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 8020103 | A Grade Bounty - 3-Star | Recompensa Grau A - 3 Estrela | 11 | A级悬赏-3星 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 8020104 | A Grade Bounty - 4-Star | Recompensa Grau A - 4 Estrela | 11 | A级悬赏-4星 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 8020105 | A Grade Bounty - 5-Star | Recompensa Grau A - 5 Estrela | 11 | A级悬赏-5星 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 8020106 | A Grade Bounty - 6-Star | Recompensa Grau A - 6 Estrela | 11 | A级悬赏-6星 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 8020107 | A Grade Bounty - 7-Star | Recompensa Grau A - 7 Estrela | 11 | A级悬赏-7星 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 8030101 | S Grade Bounty - 1-Star | Recompensa Grau S - 1 Estrela | 11 | S级悬赏-1星 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 8030102 | S Grade Bounty - 2-Star | Recompensa Grau S - 2 Estrela | 11 | S级悬赏-2星 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 8030103 | S Grade Bounty - 3-Star | Recompensa Grau S - 3 Estrela | 11 | S级悬赏-3星 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 8030104 | S Grade Bounty - 4-Star | Recompensa Grau S - 4 Estrela | 11 | S级悬赏-4星 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 8030105 | S Grade Bounty - 5-Star | Recompensa Grau S - 5 Estrela | 11 | S级悬赏-5星 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 8030106 | S Grade Bounty - 6-Star | Recompensa Grau S - 6 Estrela | 11 | S级悬赏-6星 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 8030107 | S Grade Bounty - 7-Star | Recompensa Grau S - 7 Estrela | 11 | S级悬赏-7星 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 9010101 | N Grade Bounty - 1-Star Shard | Fragmento de Recompensa Grau N - 1 Estrela | 12 | N级悬赏-1星碎片 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 9010102 | N Grade Bounty - 2-Star Shard | Fragmento de Recompensa Grau N - 2 Estrela | 12 | N级悬赏-2星碎片 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 9010103 | N Grade Bounty - 3-Star Shard | Fragmento de Recompensa Grau N - 3 Estrela | 12 | N级悬赏-3星碎片 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 9020101 | A Grade Bounty - 1-Star Shard | Fragmento de Recompensa Grau A - 1 Estrela | 12 | A级悬赏-1星碎片 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 9020102 | A Grade Bounty - 2-Star Shard | Fragmento de Recompensa Grau A - 2 Estrela | 12 | A级悬赏-2星碎片 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 9020103 | A Grade Bounty - 3-Star Shard | Fragmento de Recompensa Grau A - 3 Estrela | 12 | A级悬赏-3星碎片 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 9020104 | A Grade Bounty - 4-Star Shard | Fragmento de Recompensa Grau A - 4 Estrela | 12 | A级悬赏-4星碎片 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 9020105 | A Grade Bounty - 5-Star Shard | Fragmento de Recompensa Grau A - 5 Estrela | 12 | A级悬赏-5星碎片 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 9020106 | A Grade Bounty - 6-Star Shard | Fragmento de Recompensa Grau A - 6 Estrela | 12 | A级悬赏-6星碎片 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 9020107 | A Grade Bounty - 7-Star Shard | Fragmento de Recompensa Grau A - 7 Estrela | 12 | A级悬赏-7星碎片 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 9030101 | S Grade Bounty - 1-Star Shard | Fragmento de Recompensa Grau S - 1 Estrela | 12 | S级悬赏-1星碎片 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 9030102 | S Grade Bounty - 2-Star Shard | Fragmento de Recompensa Grau S - 2 Estrela | 12 | S级悬赏-2星碎片 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 9030103 | S Grade Bounty - 3-Star Shard | Fragmento de Recompensa Grau S - 3 Estrela | 12 | S级悬赏-3星碎片 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 9030104 | S Grade Bounty - 4-Star Shard | Fragmento de Recompensa Grau S - 4 Estrela | 12 | S级悬赏-4星碎片 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 9030105 | S Grade Bounty - 5-Star Shard | Fragmento de Recompensa Grau S - 5 Estrela | 12 | S级悬赏-5星碎片 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 9030106 | S Grade Bounty - 6-Star Shard | Fragmento de Recompensa Grau S - 6 Estrela | 12 | S级悬赏-6星碎片 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |
| 9030107 | S Grade Bounty - 7-Star Shard | Fragmento de Recompensa Grau S - 7 Estrela | 12 | S级悬赏-7星碎片 | não | Sem fonte implementada no bridge (sem referência em RewardCfg/Monster/GameRegion/TBContent) |

## 4. Existem mas não são obteníveis, e ids referenciados que não existem

### 4.1 Equipamentos

- **1008 Cinder Slay**: nenhuma linha em TBContentCfg nem em RewardCfg. O Cartão de Armas a exclui de propósito (`weapon_chest.h:9`).
- **2008, 3008, 4008, 5008, 6008 (Sanguis)**: só nas caixas 50101-50103 (RewardCfg 24000101-24000307 etc.). Essas linhas são referenciadas por `OfferCfg` (`sponsor_reward`, `participant_reward`, `mvp_reward`), que é sistema online. Sem rota offline.
- **81 linhas de RewardCfg com `equip_ids`** (12 ids base: 1001, 1002, 2001, 2002, 3001, 3002, 4001, 4002, 5001, 5002, 6001, 6002): só `RegionTurntableCfg.first_reward` as referencia (150 referências). O bridge não tem código de turntable (busca por "turntable" sem resultado). Sem rota.
- **Equipamento em marco de capítulo**: RewardCfg 10023 (`equip_ids` = `1001_2_1`) é o marco 1 da região 3. O bridge recusa `equip_ids` e mantém o marco devido, sem pagar e sem fechar (`offline_bridge.cpp:1077-1095`). Como o marco nunca é concedido, a linha fica devida em todo boot.
- **Drop de monstro com equipamento**: nenhum `MonsterCfg.reward_id` aponta para linha com `equip_ids` (0 casos).
- **1006 e 1007**: não entram em nenhum pool dos baús 101/102/108/115/116. Aparecem só no Cartão de Armas (divina 2%, `weapon_chest.h:44-45`).

### 4.2 Itens que existem e não têm rota offline

- **Chaves 1001 (Comum), 1002 (Divina), 1004 (Incomum)**: abrem os baús pelo `open_item_id` (o bridge tem o código de pagamento por chave em `local_chest_purchase`, `offline_bridge.cpp:2937`), mas nenhuma chave entra no inventário offline. Referenciadas só por RegionTurntable, ChapterGifts, AchievementTask, SignIn e ActivityChallenge (sem rota).
- **Sem nenhuma referência em tabela de recompensa**: 3002, 4001, 5001, 7001, 10001, 10002, 10003, 50001, 200001-200004 (caixas de equipamento, type 10), 300101-300504 (caixas de equipamento aleatório, só referenciadas por RegionTurntable), 500100-500312 (molduras de avatar), 601001, 604002, 604003, 21001-24002 (unlocks internos), 8010101-9030107 (ofertas/bounties, OfferCfg online).
- **Outros sem rota**: 103 Energia (sem fonte identificada); 6001 Manual de Herói (só HeroGifts); 30001 Ingresso de Boss (monstros apontam para reward ausente); 60001-60004 (pedras elementais; 60001 é reward ausente).

### 4.3 Ids referenciados que não existem

- **GameRegion.first_win_reward**: 40 regiões apontam para id ausente de RewardCfg e de ItemCfg. Regiões 6-10, 13-20, 23-30, 33-40, 43-50, 56, 66 e 76 (ids 100005-100009, 100012-100019, 100022-100029, 100032-100039, 100042-100049, 100055, 100065, 100075). O bridge fecha o marco sem pagamento (`offline_bridge.cpp:1152-1157`).
- **GameRegion.first_win_reward com linha vazia**: 10 regiões (11, 12, 21, 22, 31, 32, 41, 42, 51, 301) apontam para RewardCfg 100010, 100011, 100020, 100021, 100030, 100031, 100040, 100041, 100050, 100051. Essas linhas não têm `item_ids`, `chests`, `chests_random`, `equip_ids` nem moeda. Também fechadas sem pagamento.
- **first_win_reward com item real**: regiões 2, 3, 4 e 5 apontam para 100001-100004, que existem em ItemCfg e na lista de itens do bridge (`BackupCatalog.java` ITEMS). Pagos.
- **MonsterCfg.reward_id**: 36 monstros apontam para 4 ids ausentes de RewardCfg: 30001, 30101, 60001 e 100001. O bridge registra erro e não concede (`offline_bridge.cpp:2893`; hipótese: `RandomRewardPack` devolve nulo).
- **ActivityChallengeCfg.reward_id**: 15 referências a ids ausentes. Sistema não implementado.
- **first_win_reward_type**: é 1 (item) nas 54 regiões que têm valor, inclusive as que apontam para linhas inexistentes. O tipo, sozinho, não indica se há item.

### 4.4 Marcos e primeira vitória

- GameRegion: 700 linhas. 54 com `first_win_reward`, 153 com `progress_reward` (463 entradas; todas existem em RewardCfg).
- Itens que os marcos concedem de fato: 40001 (150 entradas), 20001 (23), 20002-20006 (2 cada). Mais o equipamento 10023, que fica devido (4.1).

## 5. Método e limites

- Tabelas lidas com Python (`-I`) a partir de `analysis/bundles/tables/clientdata.ht`. Chaves com `$` ignoradas. Nomes pela LanguageCfg (`en` índice 6, `pt` índice 12). Quando a LanguageCfg não tem nome, a linha diz "(sem nome na LanguageCfg)" e o campo `type_desc` (zh) é mantido.
- Referências entre tabelas: varredura de todas as tabelas por valores iguais aos ids de RewardCfg e de equipamento, em campos como `reward`, `reward_id`, `first_win_reward`, `progress_reward`, `goods_id`, `first_reward`, `gift_id` e `item_id`. É heurística; um campo não listado pode ter referência que eu não vi.
- "Sim" não é taxa de drop nem validação em aparelho. Guia: validação de gameplay só para parte dos sistemas.
- Não compilei nem executei o bridge. Não editei nenhum arquivo do repositório além deste relatório. Não fiz commit.
- Scripts de apoio ficaram no scratchpad (`C:/Users/parrella/AppData/Local/Temp/claude/s/051336350504/scratchpad`), fora do repositório.
