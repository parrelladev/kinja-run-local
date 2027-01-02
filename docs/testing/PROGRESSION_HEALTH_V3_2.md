# Saúde da progressão na v3.2.0

Pedido do usuário (31/12/2026): avaliar economia, curva de evolução e tempo investido em todos os modos, com o jogo **100% F2P** como premissa, testar no BlueStacks, deliberar entre três perspectivas e propor ajustes. **Nenhuma regra do jogo mudou neste trabalho.**

> Análise feita com apoio de IA. Os números trazem a origem; as recomendações precisam de decisão humana antes de virar código.

Origem dos números: **[tabela]** tabelas originais 1.9.1; **[regra]** código do bridge; **[jogo]** medido no BlueStacks; **[cálculo]** conta feita a partir dos anteriores.

## 1. Parâmetros de uma progressão saudável

Definidos **antes** dos testes (commit próprio), para o resultado não escolher a régua. São critérios de projeto, não padrões de mercado: a referência é um jogador que joga cerca de 30 minutos por dia e não paga nada, porque não há o que pagar.

| # | Parâmetro | Saudável | Atenção | Problema |
|---|---|---|---|---|
| S1 | **Primeiros desbloqueios.** Tempo de jogo até abrir equipamento, loja e talentos | até 10 min | 10 a 20 min | mais de 20 min |
| S2 | **Recompensa por sessão.** Melhorias relevantes compráveis com o que uma sessão de 15 min rendeu (nível de peça, talento, nível de herói) | 1 ou mais | 1 a cada 2 sessões | menos que isso |
| S3 | **Jogar vale mais que esperar.** Parte dos ganhos do dia (ouro e XP) que vem de 30 min jogando, contra ganhos parados | 50% ou mais | 30 a 50% | menos de 30% |
| S4 | **Recursos no mesmo passo.** Dias para cobrir o mesmo marco com cada recurso: o mais lento dividido pela mediana | até 2× | 2 a 4× | mais de 4× |
| S5 | **Sem muros.** Maior espera por um único passo (um nível de conta, herói ou peça) a 30 min por dia | até 3 dias | 3 a 7 dias | mais de 7 dias |
| S6 | **Heróis.** Dias até liberar o segundo herói | até 5 | 5 a 10 | mais de 10 |
| S7 | **Derrota não é tempo perdido.** Parte do que a partida rendeu que fica com quem perde antes do chefe | 50% ou mais | 1 a 49% | zero |
| S8 | **Rotina leve.** Tempo para cumprir a rotina diária inteira | até 30 min | 30 a 45 min | mais de 45 min |
| S9 | **Toda moeda tem uso.** Saldo que sobra sem destino, em relação ao ganho | até 25% | 25 a 60% | mais de 60% |
| S10 | **Modos com valor próprio.** Rendimento por minuto contra a campanha no mesmo ponto | 0,5 a 2× | 2 a 4× ou 0,25 a 0,5× | fora disso |
| S11 | **Pouco tempo morto.** Tempo entre tocar em Jogar e agir, mais o do resultado até a Home | até 20 s | 20 a 40 s | mais de 40 s |
| S12 | **Horizonte honesto.** Tempo para levar **um** herói e **um** conjunto ao máximo | até 1 ano | 1 a 2 anos | mais de 2 anos |

S7 trata do que é creditado no fim da partida; o que for só mostrado na tela não conta.

## 2. Mapa da economia (Etapa 1)

### Fontes

`s` = `hour_exp` do capítulo ÷ 150 (`TimeGainCfg`): 1,0 no Cap. 1; 2,8 no 10; 4,6 no 20; 10,4 no 50; 20 no 100.

| Fonte | Quanto | Quando paga | Onde muda |
|---|---|---|---|
| Abate na campanha | Ouro 15/75/150 × s (comum/elite/chefe); XP 5/25/50 × s; gemas = metade do ouro | Vitória, ou derrota **depois** de chegar ao chefe | `offline/native/combat_exp.h` (`kKillGoldCommon`, `combat_exp_for_kill`, `kill_gems_from_gold`) |
| Pergaminhos na campanha | Sorteio + 1 garantido a cada 10 rolagens vazias + piso de 1 a 6 de cada tipo | Igual | `combat_scrolls.h` (`victory_scroll_floor`) |
| Manual do Herói | 50% de chance por abate comum: 6 do Cap. 6 ao 19, 8 no 20, 12 no 30, 20 no 50, 39 no 99. **Nenhum antes do Cap. 6** | Só vitória | tabela original `Reward` 100060 a 101500 |
| Fragmentos de herói | 5, mais 2 com o Pacto Hardcore | Só vitória | `hero_fragments.h` (`kVictoryHeroFragments`) |
| Cristal azul | 1 a cada 3 vitórias, até 5 capítulos abaixo do máximo | Só vitória | `reward_ledger.h` (`kCrystalEveryNVictories`) |
| Marcos de capítulo | 1 a 3 cristais por capítulo e pergaminhos em alguns | Uma vez | tabela `GameRegion` |
| Ganhos parados | Por hora: ouro 6 × e XP 2 × `hour_gold`/`hour_exp`; pergaminhos. Teto de 12 h. **Sem manuais** | Ao receber | `combat_exp.h` (`kHangUpSpeed`, `kHangUpMaxHours`), `combat_scrolls.h` |
| Desafios do dia | 5 + bônus: ouro, pergaminhos, XP; cristais nos difíceis e no bônus; 300 manuais em 3 dos 52 | Resgate | `challenges.h` (`training_pack`, `daily_bonus_rewards`) |
| Desafios da semana | 3, cada um 4 vezes um diário | Resgate | `challenges.h` (`weekly_rewards_for`) |
| Conquistas | 259 níveis; no total, 1.098 cristais e 11.200 manuais | Uma vez | `challenges.h` (`achievement_rewards`) |
| Nível da conta | 2.000 a 8.000 de ouro (níveis 1 a 5); **nada do 6 ao 30**; 100 gemas do 31 em diante | Ao completar | tabela `AccountLevelCfg` |
| Loja | 60.000 de ouro por dia; 100 gemas → 20.000 de ouro; 500 → 118.888 | Diário / livre | `offline_bridge.cpp` (`kShopDailyGold`, trocas) |
| Baiacu | Ouro 60 + 4 × capítulo por abate; 5 pergaminhos a cada 25 abates | 2 por dia, sempre paga | `activity_modes.h` (`fugu_kill_reward`) |
| Boss Infinito | Ouro 1.500 + 250 × cap. + 300 × ordem; XP 80 + 20 × cap.; pergaminhos | 2 por dia (ter, qui, sáb, dom), sempre paga | `activity_modes.h` (`endless_boss_kill_reward`) |
| Desafio Diário | Ouro (60 + 18 × cap.) e XP (15 + 6 × cap.) × dificuldade; gemas; baús | 2 por dia + 1 por 100 gemas, Cap. 15+, sempre paga | `activity_modes.h` (`daily_challenge_kill_reward`) |
| Reino Secreto | Ouro 70 + 20 × fase, XP 18 + 6 × fase; 90 baús de estrela | Sem limite de entradas | `secret_modes.h` |
| Grande Reino | Ouro 90 + 30 × nível, XP 22 + 8 × nível; gemas do chefe | Sem limite de entradas, sempre paga | `secret_modes.h` |

### Consumos e travas

| Consumo | Até o meio do jogo | Até o fim |
|---|---|---|
| Nível da conta (XP) | 35.050 (nível 10); 127.550 (20); 486.750 (40) | 1,23 M (50); 36,6 M (100) |
| Talentos comuns (ouro) | 232.500 (10); 637.500 (20); 2,1 M (40) | 42 M (210 talentos, nível 100) |
| Talentos azuis (cristais) | 26 (10); 91 (20); 171 (40) | 501 |
| Peça de equipamento, cada uma | 77.600 de ouro e 96 pergaminhos (20); 857.600 e 526 (40) | 9,96 M e 5.715 (100) |
| Nível de herói, cada um | 6.040 de ouro e 1.540 manuais (10); 129.410 e **31.670** (20) | 3,1 M e **755.490** (50); 16,3 M e **3.967.230** (100) |
| Estrelas de herói, cada um | 80 fragmentos para liberar; 480 da 1ª à 4ª estrela | 1.720 até a 8ª |
| Baús | 1.000 de ouro; 250 gemas (2.200 por dez) | sem fim |

Travas: Talentos depois da vitória no Cap. 1; **Equipamento e Loja no nível 2 da conta**; ganhos parados depois do Cap. 2; Heróis, Pactos e Grande Reino depois do 5; Atividades no 7; Desafio Diário no 15 (`set_local_opening_functions`).

## 3. Testes no BlueStacks (Etapa 2)

**Ambiente:** BlueStacks 5.22.297, Android 13, 900×1600, 31/12/2026. Cópia isolada `com.habby.kinjarun.offline.qa.heroes`, compilada do código da v3.2.0 com o canal de testes. Uma partida por cenário.

**Quem jogou:** um piloto automático que fica no centro, desvia pouco e pega sempre a carta do meio. Joga pior que uma pessoa. Por isso as derrotas dele medem **o que a derrota paga**, não se o capítulo é difícil demais.

**Perfis:** as sessões 1 a 3 são de um jogador novo de verdade. As outras usam perfis montados (nível, equipamento, talentos e herói plausíveis para o capítulo), porque chegar lá jogando levaria dias.

| # | Sessão | Tempo | Resultado | Creditado | O que travou ou irritou |
|---|---|---:|---|---|---|
| 1 | Jogador novo, Cap. 1 | 296 s | Derrota, fase 8/10, 66 abates | **0** (contador: 1.110 de ouro) | "Não colheu nenhum loot"; manda ir à Loja trancada |
| 2 | Jogador novo, 2ª tentativa | 242 s | Derrota, fase 7, 49 abates | **0** (795) | Recomeça igual, sem nada para melhorar |
| 3 | Jogador novo, 3ª tentativa | 216 s | Derrota, fase 7, 48 abates | **0** (780) | 12,6 min somados sem avanço |
| 4 | Primeira vitória, Cap. 1 (equipamento artificial) | 235 s | Vitória, 108 abates | 1.875 ouro, 884 gemas, 625 XP, 6 pergaminhos, 2 cristais, 5 fragmentos | Continua no nível 1: Loja e Equipamento trancados. Item sem ícone |
| 5 | Cap. 2, perfil iniciante | 284 s | Vitória sem renascer, 79 abates | 1.800 ouro, 900 gemas, 600 XP, 16 pergaminhos, 1 cristal, 5 fragmentos | Paga menos que o Cap. 1: tem menos inimigos |
| 6 | Cap. 10 | 431 s | Vitória, 2 renascimentos, 142 abates | 6.846 ouro, 3.423 gemas, 2.282 XP, 426 manuais, 56 pergaminhos, 3 cristais, 5 fragmentos | Os 426 manuais são 1,9% do trecho 10→20 do herói. Peça 300101 sem uso |
| 7 | Cap. 10 com Hardcore e Canhão de Vidro | 116 s | Derrota, fase 4, 19 abates | **0** (798) | Risco maior, e nada em troca ao perder |
| 8 | Cap. 20 | 211 s | Derrota, fase 5, 3 renascimentos | **0** (2.070) | Três renascimentos usados para nada |
| 9 | Cap. 50 | 190 s | Derrota, fase 4, 3 renascimentos | **0** (3.120) | Igual |
| 10 | Baiacu (perfil do Cap. 20) | cerca de 40 s de jogo | 269 abates | 37.660 ouro, 50 pergaminhos | Atualizar habilidades custa 80 gemas por toque, sem confirmar |
| 11 | Reino Secreto 101 (perfil do Cap. 20) | 287 s | Vitória, 2 estrelas | 5.670 ouro, 1.512 XP, 9 pergaminhos | Sem gemas, manuais nem fragmentos |
| 12 | Grande Reino 204 (perfil do Cap. 20) | 6 min | **Derrota**, fase 12/20 | 12.810 ouro, 3.294 XP, 6 pergaminhos | Perder aqui paga; na campanha, não |
| 13 | Boss Infinito (perfil do Cap. 50) | 185 s | 9 chefes | 136.800 ouro, 9.720 XP, 22 pergaminhos | Nada de manuais |
| 14 | Desafio Diário Normal (perfil do Cap. 50) | 250 s | Fase 11/11, 111 abates | 119.040 ouro, 39.060 XP, 7 gemas; +59.520 ouro pelo botão "de anúncio" | Botão de anúncio num jogo sem anúncios |

As sessões 6, 8 e 9 rodaram com o relógio do jogo até 1,24 vez mais rápido (medido na 9); o tempo é o real.

Descartadas por erro do roteiro, não do jogo: a segunda entrada do Baiacu, uma primeira tentativa do Boss, uma do Desafio Diário e uma do Cap. 2.

Rotina fora das partidas, no perfil da primeira vitória: conquistas pagaram 15.000 de ouro, 650 de XP, 900 manuais, 1 cristal e 11 pergaminhos de cada; os diários já cumpridos, 4.500 de ouro e 408 de XP; a Loja, 60.000 de ouro; um baú simples ×10 custou 9.000 e deu 10 peças comuns. O equipamento artificial pode ter cumprido alguma conquista a mais.

O modelo de cálculo previu 414 manuais para os abates do Cap. 10, e o jogo pagou 426. Tempo entre Jogar e a partida: 1 a 5 s.

![Derrota no Cap. 1, primeira vitória e Desafio Diário](images/progression-results.jpg)

Da esquerda para a direita: a derrota mostra 1.110 de ouro no contador, diz que não houve loot e indica a Loja trancada; a vitória traz um item sem ícone e não mostra o XP; o Desafio Diário oferece dobrar o prêmio com anúncio.

## 4. Notas em cada régua

| # | Resultado | Nota |
|---|---|---|
| S1 desbloqueios | A primeira vitória leva 4 min e dá 625 XP; o nível 2 pede 1.250. Loja e Equipamento só abrem com outra vitória ou resgatando conquistas. Quem perde não avança: 12,6 min sem nada | Atenção; problema para quem perde |
| S2 recompensa por sessão | Uma vitória no Cap. 10 paga vários níveis de peça | Saudável |
| S3 jogar × esperar | Parado rende 7 a 10% do ouro direto e cerca de 30% do XP [cálculo] | Saudável |
| S4 mesmo passo | No Cap. 20, manuais levam 52,9 dias e a mediana é 4,9 [cálculo] | **Problema (10,8×)** |
| S5 muros | Um nível de herói entre 40 e 50 leva 7 dias; nível de conta acima de 100, de 6 a 7,5 | **Problema** no herói; atenção na conta |
| S6 segundo herói | 16 vitórias depois do Cap. 5, cerca de 3 dias [cálculo] | Saudável |
| S7 derrota | Zero em todas as derrotas da campanha antes do chefe | **Problema** |
| S8 rotina | 3 vitórias, 2 Baiacu, 2 Boss e 2 Desafios Diários: cerca de 35 a 40 min [estimativa] | Atenção |
| S9 uso das moedas | As gemas do dia, trocadas, valem 7 a 9 vezes todo o ouro do dia [cálculo]. O destino delas é o Baú de Armas e as Celestiais ([seção 9](#9-armas-celestiais)) | Saudável |
| S10 modos | Desafio Diário Normal: 6 vezes o XP de uma vitória no Cap. 50. Limitado a 3 por dia | Problema pela régua; aceitável pelo limite |
| S11 tempo morto | Menos de 10 s | Saudável |
| S12 horizonte | Herói ao 100: cerca de 450 dias; seis peças ao 300: 594 dias pelos pergaminhos [cálculo] | Atenção |

**O que está bom e deve ficar:** XP da conta até o nível 50 (menos de um dia por nível), pergaminhos até o meio do jogo, cristais (as conquistas dão 1.098, e a árvore inteira custa 501), ganhos parados e entrada rápida na partida.

## 5. Gargalos, cruzando código e jogo

1. **Derrota na campanha apaga tudo.** `end_game_hook` só credita com `passed` ou `boss_partial_payout`. Com o mesmo perfil, perder no Grande Reino rendeu 12.810 de ouro e 3.294 de XP; perder no Cap. 20 rendeu zero.
2. **Manuais do Herói são o único muro.** Do nível 1 ao 100 são 3.967.230. Só vitórias na campanha pagam uma quantia relevante; eventos, Reinos e ganhos parados não dão nenhum.
3. **Gemas valem muito mais que ouro.** (Revisto: é isso que torna as Celestiais alcançáveis; [seção 9](#9-armas-celestiais).) 884 gemas da primeira vitória viram 176.800 de ouro, 94 vezes o ouro da mesma partida. O ouro de qualquer modo perde importância.
4. **Loja e Equipamento trancados depois de vencer.** A trava é o nível 2 (`set_local_opening_functions`), e a tela de derrota manda o jogador justamente para a Loja.
5. **Prêmios mortos.** As primeiras vitórias dos Caps. 1 a 4 pagam 100001 a 100004: baús que nada abre (o comentário em `offline_bridge.cpp:1229` os chama de chaves). O 300101, sorteado em abates, tem o mesmo destino.
6. **Botão de anúncio num jogo sem anúncios.** "Reivindicação Dupla", no Desafio Diário, promete dobrar ouro e XP e credita 50% do ouro (`activity_runtime.h:472`). Medido: +59.520 sobre 119.040, e nenhum XP. Quem toca no botão amarelo perde esse valor.
7. **Rotina concentrada nos desafios.** Do Cap. 10 em diante, eles são 70 a 83% do ouro direto do dia; o combate, 7%. Faltar um dia custa caro.

## 6. Deliberação (Etapa 3)

Três agentes de IA leram o dossiê e o código sem ver as respostas uns dos outros, e depois responderam aos conflitos com a tabela de alternativas na mão. A decisão final abaixo é a síntese; onde houve voto vencido, ele aparece.

**Consenso:** derrota zerada e manuais são os dois problemas principais. Ninguém quis cortar gemas, mexer nos 100% depois do chefe nem inflar o começo.

| Conflito | Economia | QoL e UX | Jogador | Síntese |
|---|---|---|---|---|
| Derrota antes do chefe | 30% de ouro, XP e gemas; 100% dos pergaminhos sorteados | 50%, gemas junto, 1 pergaminho de cada | 50% de ouro e XP; gemas só com limite na troca; 1 pergaminho de cada | **50% de ouro e XP, 100% dos pergaminhos sorteados, sem gemas** |
| Manuais | troca 100 → 100 mais ganhos parados, com teto | troca 100 → 100 agora; ganhos parados depois de medir | troca 100 → 100; contra ganhos parados | **100 gemas → 100 manuais, sem limite.** Ganhos parados só se faltar |
| Primeira vitória | abrir só Equipamento | abrir Equipamento e Loja | abrir Equipamento e Loja | **Abrir os dois ao vencer o Cap. 1**, sem dar recurso |
| Teto diário na troca por ouro | sim, 2.000 gemas | não | não | **Não**: tiraria algo que o jogador já tem |

**Cessões:** o Jogador subiu de 30% para 50% e abriu mão do limite de duas trocas por dia, que quase não mudava nada (de 43 para 37 dias). QoL aceitou abrir a Loja antes do nível 2. A Economia desceu de 50% para 30%, por medo de acelerar o começo; a síntese atende a esse medo deixando as gemas de fora.

Dias para subir um trecho do herói, a 30 min por dia, gastando metade das gemas [cálculo]:

| Trecho (capítulo) | Hoje | 100 gemas → 100 manuais | Com manuais nos ganhos parados também |
|---|---:|---:|---:|
| 10→20 (10) | 12,4 | 2,5 | 1,9 |
| 20→30 (20) | 43,0 | 7,3 | 5,7 |
| 30→40 (30) | 52,3 | 9,0 | 7,0 |
| 40→50 (50) | 70,5 | 12,7 | 9,7 |
| 60→80 (100) | 106,7 | 19,6 | 15,0 |
| 80→100 (120) | 119,2 | 21,8 | 16,7 |

## 7. Plano de ação (Etapa 4)

Nada abaixo foi implementado. Cada item pede build, teste e decisão próprios.

### Impacto alto

| # | Mudança | Onde e valor | Efeito esperado | Cuidado |
|---|---|---|---|---|
| A1 | Derrota antes do chefe paga metade | `combat_exp.h`: `early_defeat_payout(total) = total / 2`. `offline_bridge.cpp`, `end_game_hook`: novo caso `!passed && !boss_partial_payout && !pause_rt::quit_requested` nas linhas 5623, 5664, 5688 e 5700; pergaminhos por `collect_boss_defeat_scrolls` sem o piso | S7 de 0 a 50%. As três derrotas do jogador novo renderiam 1.342 de ouro e 447 de XP | Desistir continua pagando zero. Não contar como chegada ao chefe em `record_combat` |
| A2 | Gemas compram manuais. **Revisto na [seção 9](#9-armas-celestiais): vira opção; a base vem da campanha** | Nova ação ao lado da 103 em `challenges_runtime.h:1080`: 100 gemas → item 6001 ×100, e 1.000 → ×1.000. Cartão em `shop.html`, 16 idiomas. Reusar o diário de transação de `perform_shop_coin_exchange` (`offline_bridge.cpp:2517`), que hoje só credita ouro | S4 no Cap. 20: manuais de 52,9 para cerca de 9,5 dias. Dá uma escolha às gemas | Mostrar só depois de o menu Heróis abrir (Cap. 5) |
| A3 | Vencer o Cap. 1 abre Loja e Equipamento | `offline_bridge.cpp:5988`: `if (level >= 2)` → `if (level >= 2 || chapter1_passed)` | S1 em cerca de 4 min para quem vence | Quem já passou do Cap. 1 no nível 1 também ganha o acesso |
| A4 | Botão de anúncio do Desafio Diário | Preferível: esconder "Reivindicação Dupla" e somar os 50% ao prêmio normal. `activity_runtime.h`, `daily_challenge_kill_reward` ou o crédito de `end_activity_hook`; a linha 472 sai | Ninguém perde ouro por escolher o botão errado; some a palavra "anúncios" | A tela `UIFightFailDaily` precisa de um hook novo |

### Impacto médio

| # | Mudança | Onde e valor | Efeito |
|---|---|---|---|
| B1 | Prêmios mortos viram chaves | `offline_bridge.cpp:1228` e `:1427`: 100001 → 1001 ×1; 100002 → 1004 ×1; 100003 → 1004 ×2; 100004 → 1002 ×1. No sorteio de abates, 300101 → 1001 ×1. Migrar uma vez o que já está no save | As quatro primeiras vitórias passam a dar algo utilizável. Valores a confirmar com o usuário |
| B2 | Derrota no chefe mantém os manuais | `combat_scrolls.h`, `collect_boss_defeat_scrolls`: aceitar também `kHeroManualItemId` | Quem trava num chefe continua evoluindo |
| B3 | Textos da derrota | `game_text_fixes.h`: `c_fight_fail_guide` ("Você pode obter equipamento na Loja...") e `c_no_loot` | A tela deixa de indicar um lugar trancado |
| B4 | Mostrar o XP na vitória | `result_refresh_page_hook`, no mesmo desenho das pílulas dos Pactos | O jogador vê o que falta para o próximo nível |
| B5 | Avisar o que se perde ao desistir | `death_runtime.h` e `pause_runtime.h` mandam `hero_reached_boss`; `death.html` e `pause.html` mostram o que fica: metade ao morrer antes do chefe, nada ao desistir pela pausa, tudo depois do chefe | Decisão informada antes de "Desistir" |

### Impacto baixo ou para depois

| # | Mudança | Onde |
|---|---|---|
| C1 | "7/11" na derrota contra "8/10" na partida: achar a causa antes de mexer | tela original `UIFightFail` |
| C2 | Manuais nos ganhos parados, só se A2 não bastar | `combat_scrolls.h`, `hangup_scrolls` |
| C3 | Níveis 6 a 30 da conta não dão prêmio: por exemplo, 1 chave comum por nível. Ideia minha, fora da deliberação | `reward_ledger.h`, `plan_level_rewards` |
| C4 | Um diário perdido poder ser recuperado, já que eles concentram o ouro do dia. Também fora da deliberação | `challenges.h` |

**Não mudar:** gemas iguais à metade do ouro; 100% depois do chefe; limites de Baiacu, Boss e Desafio Diário; XP da conta; ganhos parados de 12 h.

**Ordem sugerida (revista na [seção 10](#10-quanto-dura-o-jogo)):** A3 e B3 (uma linha e dois textos); A1 com B2 e B5; A2; A4 e B1; o resto.

## 8. Limites

- Uma partida por cenário, com um piloto que joga mal: serve para medir pagamentos, não dificuldade. Taxa de vitória e diversão continuam sem medida; só gente jogando responde.
- Perfis de capítulos avançados foram montados. O equilíbrio de força entre eles e um jogador real não foi conferido.
- Os prazos em dias vêm de um modelo com 5,5 vitórias por dia. As seções 4 a 7 deixaram de fora eventos, Reinos, semanais e conquistas; a [seção 10](#10-quanto-dura-o-jogo) inclui tudo, menos os Reinos.
- Boss Infinito, Baiacu e Desafio Diário têm uma medida cada. Não foram testados: celular, virada de dia e de semana, resgate de 12 h parado e os níveis Difícil e Pesadelo.

## 9. Armas Celestiais

Acrescentado depois que o usuário apontou a falta: a primeira versão deste estudo ignorou o principal objetivo de longo prazo. Custos e prazos são **[regra] + [cálculo]**.

### O que custa

| Passo | Armas roxas no total | Da própria arma |
|---|---:|---:|
| Dourada | 4 | 2 |
| Vermelha | 20 | 4 |
| Vermelha +4 | 100 | 20 |
| **Celestial** (vermelha +4 e três cópias vermelhas) | **160** | **32** |

As outras 128 podem ser de qualquer arma. A receita não pede nível. No Baú de Armas, cada divina sai em 0,4% dos sorteios, e as três comuns somam 98%.

### Quanto demora

Simulação de 1.200 jogadores abrindo só o Baú de Armas ×10 (220 gemas por sorteio), com **todas** as gemas, 5,5 vitórias por dia e 1,4 chave divina por dia. "Do zero" supõe um capítulo novo por dia.

| Marco | Sorteios (mediana; 80% dos casos) | Gemas | Parado no Cap. 20 | Do zero |
|---|---:|---:|---:|---:|
| Comum vermelha +4 | 457 (429 a 487) | 101 mil | 4 dias | 11 dias |
| **Primeira Celestial, comum** | 730 (693 a 765) | 161 mil | 7 dias | **14 dias** |
| As três comuns | 2.175 (2.117 a 2.235) | 478 mil | 20 dias | 27 dias |
| Primeira Celestial divina, qualquer uma | 6.417 (5.374 a 7.452) | 1,4 milhão | 60 dias | 50 dias |
| **Celestial divina, a escolhida** | 7.913 (6.267 a 9.882) | 1,7 milhão | 74 dias | **55 dias** |
| As oito | 9.556 (8.394 a 11.096) | 2,1 milhões | 89 dias | 61 dias |

Avançando três capítulos por dia, a primeira comum chega em cerca de **10 dias**. O estudo original da receita dava números parecidos ([DLC_NIVEL_PRETO](../development/DLC_NIVEL_PRETO.md)).

### O que atrapalha o caminho

1. **157 fusões à mão por arma.** "Unir tudo" para na roxa (`fusion_batch_plan.h`).
2. **Sorte sem garantia na divina:** entre sorte e azar há 3.600 sorteios, cerca de 800 mil gemas.
3. **Nenhum desafio ou conquista** fala em Celestial, e a tela só conta as três cópias finais.

### Celestial com equipamento fraco, no jogo

Perfil do dia 14: conta 44, cinco peças roxas no nível 40, herói no 15, arma Celestial no nível 45. Mesmo piloto, até 9 minutos, três renascimentos.

| Arma | Capítulo | Até onde foi | Abates | Especiais |
|---|---:|---|---:|---:|
| Varinha Gelada roxa, **sem** Celestial (controle) | 30 | Derrota, fase 4, 369 s | 22 | — |
| **Varinha Gelada Celestial** | 30 | **Fase 9 de 10**, ainda viva aos 9 min; depois perdeu | 95 | 8 ou mais |
| Bumerangue Celestial | 30 | Derrota, fase 4, 279 s | 20 | 0 |
| Varinha Gelada Celestial | 60 | Derrota, fase 4, 269 s | 26 | 5 |
| Bumerangue Celestial | 60 | Derrota, fase 2, 103 s | 2 | 0 |

- **O especial tira uma fração da vida do alvo, então não envelhece.** Isso confirma o receio do usuário de um salto grande.
- **As armas não dão o mesmo salto.** O Ciclone precisa de 25 abates, e com ataque baixo eles não vêm. A Varinha Gelada carrega com 100 golpes seguidos, que o ataque baixo não impede: é comum, barata e dá o maior salto cedo.
- Uma partida por linha: a direção é clara, o tamanho exato do salto não.
- **O freio é a vida.** Com esse equipamento (9.785 de vida), o herói aguenta 6 golpes comuns no Cap. 30, 2 no 60 e nenhum no 100. No Cap. 60 nem a Varinha passou da fase 4.

Focar primeiro na Celestial é **um** dos caminhos (ideia do usuário), não o jeito certo de jogar: o jogo não ensina nenhum, e este estudo não comparou estratégias. O equipamento define até onde se chega em qualquer uma.

**Regra para o plano (usuário, 31/12/2026):** nenhum ajuste pode depender de o jogador seguir uma estratégia. Quem divide as gemas entre armas, equipamento e herói também precisa evoluir bem. Os prazos de Celestial acima valem só para quem gasta todas as gemas nela; com metade das gemas, demoram cerca do dobro.

### O que muda no plano

- **A2 deixa de ser a solução única, mas continua válida como escolha.** Levar o herói do 20 ao 30 só com a troca custaria 101.700 gemas, 63% de uma Celestial comum; quem não souber disso não pode ficar preso. A base deve vir de jogar, como o ouro de combate multiplicado por 3 na v163, e a troca fica para quem prefere investir no herói:

| Trecho do herói (capítulo) | Dias hoje | Manuais da campanha ×3 | Manuais nos ganhos parados | Os dois |
|---|---:|---:|---:|---:|
| 10→20 (10) | 12,4 | 4,3 | 4,8 | 2,8 |
| 20→30 (20) | 43,0 | 14,7 | 16,4 | 9,5 |
| 30→40 (30) | 52,3 | 17,8 | 19,8 | 11,4 |
| 40→50 (50) | 70,5 | 23,8 | 26,5 | 15,2 |
| 60→80 (100) | 106,7 | 35,8 | 39,8 | 22,9 |
| 80→100 (120) | 119,2 | 39,9 | 44,4 | 25,5 |

- **D1, "Unir tudo" até a vermelha**, protegendo uma arma escolhida e com prévia. É a melhoria de QoL de maior efeito aqui.
- **D2, Celestial que cresce com a arma:** hoje o especial vale 100% com a arma no nível 1. Proposta: 60% no nível 1 subindo até 100% no 200, na conta da fração de vida (`kPrimordialBlow`, `primordial.h`). Tira parte do salto cedo e dá motivo para melhorar a arma. Não testado; decisão do usuário.
- **D3, progresso visível** ("12/32 da arma, 90/160 no total") em `primordial.html`, e conquistas de 1, 3, 5 e 8 Celestiais em `challenges.h`.

## 10. Quanto dura o jogo

Pergunta do usuário: quanto se leva até o último nível, e se um ano é realista. O jogo tem **150 capítulos** e **200 níveis de conta**.

**Correção:** o modelo das seções anteriores tinha só os cinco diários e o bônus. Faltavam os semanais, as conquistas e os eventos. Aqui entra tudo isso.

### O que pesa na renda

| Parte do ganho em 150 dias | Ouro | XP |
|---|---:|---:|
| **Desafios do dia e da semana** | **64%** | 30% |
| Eventos (Baiacu, Boss, Desafio Diário) | 21% | 37% |
| Conquistas | 5% (16% nos primeiros 30 dias) | 3% |
| Ganhos parados | 5% | 15% |
| Campanha | 4% | 15% |
| Loja | 2% | 0 |

As 259 conquistas somam 24,5 milhões de ouro e 1,85 milhão de XP.

### Prazos

Cálculo dia a dia: 30 min por dia, todos os desafios e eventos, no máximo três capítulos novos por dia. O jogador só avança se a vida do equipamento aguentar alguns golpes do inimigo comum do capítulo. **Quantos golpes ele precisa aguentar mede a habilidade.**

| Perfil | Cap. 50 | Cap. 100 | **Cap. 150** | Conta 140 |
|---|---:|---:|---:|---:|
| Excelente (aguentar 2 golpes basta) | dia 17 | 33 | **99** | 199 |
| Muito bom (3) | 17 | 38 | **221** | 224 |
| **Médio (4)** | 17 | 91 | **344** | 252 |
| Cuidadoso (5) | 17 | 172 | não chega só com o equipamento no 300 | 277 |

- **Um ano é realista para o jogador médio.** O risco está em quem joga muito bem: termina em 3 a 7 meses.
- **O ritmo é torto.** O jogador médio está no Cap. 78 no dia 30 e no 93 no dia 60: metade do jogo em um mês, a outra metade em dez.
- **Sem desafios e conquistas**, o muito bom levaria 624 dias em vez de 221. Eles são a alavanca mais forte da duração.
- **O nível de conta não trava nada** além de talentos, e segue depois do Cap. 150: o 200 chega perto do dia 450.

### Como proteger o fim sem estragar o começo

| Alavanca | Muito bom | Médio | Comentário |
|---|---:|---:|---|
| Hoje | 221 dias | 344 | |
| **E1.** Depois do Cap. 50, os prêmios dos desafios crescem metade do que crescem hoje | 258 | 400 | os **pergaminhos** de `training_pack` (`challenges.h`): depois do 50, `2 + 5 + (cap − 50)/20` no lugar de `2 + cap/10`. **Corrigido:** a primeira versão apontava o ouro e o XP, e reduzir só eles não muda o prazo ([seção 11](#11-os-quatro-eixos-juntos)). Ninguém perde o que já ganha; só deixa de crescer tão rápido. **Recomendada** |
| E1 forte: param de crescer no Cap. 30 | 361 | 556 | Passa do ponto para o jogador médio |

- **E2, modo difícil.** Os arquivos do jogo trazem **441 fases** prontas (Caps. 4 a 150, três níveis cada: `DifficultChapterCfg`), sem rota offline. É a melhor resposta ao "acabou": quem fecha o 150 volta mais forte por um motivo. Exige projeto próprio.
- **Nada de bônus novo de ouro ou XP.** A1 (metade na derrota) mexe pouco, porque a campanha é 4% do ouro: com 15% mais partidas valendo, o prazo vai de 221 para 215 dias.

**Ordem revista:** A3 e B3; A1 sem gemas; E1; manuais ×3; D1 e D3; A4 e B1; depois D2 e E2, que pedem decisão.

**Limites desta conta:** a vida além do dia 14 foi estimada pela do equipamento, com o bônus de talentos e herói fixo em 2,5 vezes (medido no jogo); talentos e herói melhores aceleram. Supõe que a qualidade das peças acompanha o nível. "Golpes que aguenta" é uma simplificação da habilidade. Os prazos servem para comparar alternativas, não como previsão exata.

## 11. Os quatro eixos juntos

Enquadramento do usuário (31/12/2026): a progressão é justa quando **cristais azuis, nível da conta, herói e arma** andam no mesmo passo. Tudo aqui é **[cálculo]**, com 30 min por dia e um jogador médio (precisa aguentar 4 golpes).

Três jeitos de jogar: foca as gemas na arma; divide entre arma e equipamento; **sem plano** (faz 60% dos desafios, troca um terço das gemas por ouro e divide os manuais e fragmentos entre dois heróis).

### Como está hoje

| Dia | Conta | Talentos comuns | Talentos azuis (de quantos o nível já abriu) | Cristais sobrando | Herói | Arma |
|---|---:|---:|---:|---:|---:|---|
| 7 | 37 | 84 de 84 | 11 de 13 | 12 | 15 | vermelha, nível 43 |
| 14 | 52 | 114 de 114 | 16 de 16 | 30 | 21 | Celestial, 65 |
| 30 | 74 | 158 de 158 | 20 de 20 | 188 | 31 | Celestial, 95 |
| 60 | 88 | 186 de 186 | 23 de 23 | 526 | 43 | Celestial, 123 |
| 120 | 105 | 210 de 210 | 26 de 26 | 1.270 | 60 | Celestial, 155 |
| 365 | 171 | todos | todos | **3.089** | 100 | Celestial, 277 |

(Jogador que divide as gemas. O que foca na arma chega à Celestial no dia 9 em vez do 13 e fica igual no resto. O sem plano chega no 17, está na conta 70 e no herói 25 no dia 30, e no Cap. 135 em um ano.)

- **Arma: rápida demais no começo.** Vermelha em uma semana, seja qual for o plano.
- **Herói: o mais lento.** Fica na metade do nível da conta e só chega ao 100 perto do dia 320; sem plano, passa de um ano.
- **Cristais: faltam na primeira semana e sobram para sempre depois.** A árvore azul inteira custa 501. Do dia 14 em diante quem segura os talentos é o nível, não o cristal.
- **Nível da conta: vazio do 101 ao 200.** Todos os talentos, comuns e azuis, terminam no nível 100, perto do dia 100. Depois disso o nível só dá 100 gemas.
- **Equipamento e Cap. 150:** seguem os pergaminhos. No Cap. 100, os desafios dão 135 de cada tipo por dia; combate, 41; eventos, 21; ganhos parados, 20.

### Pacote proposto

| # | Mudança | Valor | Onde |
|---|---|---|---|
| F1 | Manuais na campanha | ×2 | `collect_local_combat_drop` (`offline_bridge.cpp:3208`) |
| F2 | Cristal que sobra vira manual | 1 cristal → 300 manuais, só do que passa do necessário para os próximos talentos | ação nova na Loja, ao lado da 103 (`challenges_runtime.h`) |
| F3 | Níveis 101 a 200 dão algo | 5.000 manuais por nível, além das 100 gemas | `reward_ledger.h`, `plan_level_rewards` |
| F4 | Pergaminhos dos desafios crescem metade depois do Cap. 50 | `2 + 5 + (cap − 50)/20` | `challenges.h`, `training_pack` |

| Resultado | Hoje | Com o pacote |
|---|---:|---:|
| Herói no dia 30 / 60 / 120 | 31 / 43 / 60 | 40 / 57 / 83 |
| Primeiro herói no 100 | dia 322 | dia 168 |
| O mesmo, jogando sem plano | mais de 400 | dia 322 |
| Cristais sem uso em um ano | 3.089 | perto de zero |
| Cap. 150, jogador médio | dia 336 | dia 391 |
| Cap. 150, muito bom | dia 216 | dia 252 |

O pacote substitui o ×3 e a troca por gemas da seção 9: resolve o herói com o que já sobra, sem disputar com armas e equipamento. F3 quase não muda o prazo; serve para o nível voltar a valer alguma coisa.

**O que a conta não vê:** a força que um herói melhor acrescenta. Ele deve encurtar o Cap. 150, e F4 existe em parte para compensar isso; é preciso medir no jogo depois de implementar. Também supõe conquistas distribuídas por igual em 150 dias e nenhum gasto de cristal fora dos talentos.

## 12. Implementação e segunda rodada

Branch `feature/progressao-justa`, 31/12/2026. O usuário aprovou o plano e pediu uma nova rodada de testes.

### O que entrou

| Regra | Valor | Onde |
|---|---|---|
| Morrer antes do chefe | metade do ouro e do XP, todos os pergaminhos sorteados, sem gemas; desistir pela pausa não paga, salvo na sala do chefe, onde paga tudo (seção 14) | `early_defeat_payout`, `collect_early_defeat_scrolls`, `end_game_hook` |
| Cair no chefe | como antes, e agora mantém os manuais | `collect_boss_defeat_scrolls` |
| Loja e Equipamento | abrem na vitória do Cap. 1 ou no nível 2 | `set_local_opening_functions` |
| Manuais dos inimigos | em dobro | `kHeroManualDropMultiplier` |
| Cristais que sobram | 1 → 300 manuais, na Loja; guarda os dos talentos até 10 níveis à frente | `crystal_exchange.h`, ação 104, `shop.html` |
| Níveis 101 a 200 | 5.000 manuais cada, além das gemas | `level_manuals` |
| Pergaminhos dos desafios | crescem metade depois do Cap. 50 | `training_pack` |
| Especial Celestial | parte da vida de 60% (arma no nível 1) a 100% (nível 200); o texto nas 16 línguas avisa | `primordial_life_permille` |
| Prêmios sem uso | 100001 a 100004 e 300101 viram chaves; os do save são convertidos uma vez | `usable_prize`, `convert_dead_prizes` |
| Desafio Diário | o bônus de 50% do ouro vem no prêmio, e a oferta de anúncio some | `end_activity_hook`, `hide_daily_ad_hook` |
| Tela de derrota | não manda mais à Loja | `game_text_fixes.h` |

**Por que não freei mais o primeiro mês pelos prêmios.** Simulei cortar os pergaminhos desde o Cap. 20, e até pela metade desde o começo: o dia 30 cai só do Cap. 79 para o 74 ou 75, porque os inimigos iniciais são fracos, e o Cap. 150 passa de 14 meses. O freio que entrou é o do especial. Se o começo ainda parecer fácil, a próxima alavanca é a força dos inimigos entre os Caps. 10 e 70, não o prêmio.

### O que se viu no jogo

BlueStacks, cópia isolada, mesmo piloto. Os 21 testes automáticos passaram, com os C++ executados no emulador.

| Sessão | Antes | Agora |
|---|---|---|
| Jogador novo, Cap. 1, derrotas nas fases 9 e 9 | 0 | 697 de ouro e 232 de XP; 705 e 235 |
| Primeira vitória | conta 1, Loja trancada, item sem ícone | conta 1, **Loja, Talentos e Equipamento abertos**, uma chave |
| Cap. 10, derrota no chefe | manuais perdidos | 6.510 de ouro, 3.255 gemas e **780 manuais** |
| Cap. 30, Varinha Celestial no nível 45 | fase 9, 95 abates | fase 8, 68 abates; 3.762 de ouro e 9 pergaminhos na derrota |
| Desafio Diário, perfil do Cap. 20 | 49.140 de ouro, mais o botão de anúncio | 74.340 de ouro num botão só |
| Desistir na campanha | 0 | 0 |
| Troca de cristais | não havia | 10 → 3.000 manuais; "Todos" parou nos 180 dos próximos talentos |
| Completar o nível 101 | 100 gemas | 100 gemas e 5.000 manuais |
| Save com prêmios sem uso | ficavam parados | viraram chaves, uma vez só |

![Derrota paga, menus abertos no nível 1 e Desafio Diário sem anúncio](images/progression-new-rules.jpg)

O cartão da troca foi visto no navegador, nas 16 línguas a 360 px, sem corte. Visto também dentro do jogo na v3.3.0 (BlueStacks, 02/01/2027): os dois botões, o limite dos talentos e o cartão que some. **Não visto:** celular, traduções revisadas por falantes e o ritmo real ao longo de dias.

### Defeito antigo: o Desafio Diário trava

No meio da partida, a posição do herói vira inválida ("Infinity or NaN", em `PlayerCtrl.DoUpdate`): ele some e a corrida não anda. **Não vem destas mudanças:** aconteceu também na `main`.

| Versão | Travou | Terminou |
|---|---:|---:|
| Esta branch | 4 | 2 |
| `main` (código da v3.2.0) | 1 | 3 |

A diferença entre as versões não é significativa, e nada do que mudou aqui roda durante a partida. Travou nas fases 1, 2, 6, 6 e 10, segundos depois do último abate, sem chamada do bridge por perto. Todas no mesmo dia (mesmos modificadores e mesma região), com o piloto arrastando de um lado para o outro. **Atualização:** causa achada e corrigida depois, e pode acontecer em qualquer modo: [HERO_VANISHES](HERO_VANISHES.md). O botão de pausa não responde nessa hora, mas o Voltar do Android abre a pausa, e Encerrar paga o acumulado. Falta ver no celular.

## 13. Terceira rodada: jogar a jornada

01/01/2027. O usuário pediu que o equilíbrio fosse testado jogando, sem depender do tempo dele. Nenhuma regra mudou nesta rodada.

**Como foi medido.** BlueStacks, cópia isolada desta branch já com a v3.2.1, e um piloto automático que joga pior que uma pessoa (arrasta, escolhe sempre a mesma posição de carta, usa até 3 ou 4 renascimentos). Um jogador novo fez 10 partidas seguidas, com prêmios e baús reais; equipamento, herói e talentos foram comprados gravando o save pelos preços das tabelas. Depois, perfis **artificiais** dos dias 7, 14, 30, 60 e 120, tirados do simulador. Quase todos os pontos têm **uma partida só**.

"Golpes" é a vida do herói dividida pelo ataque do inimigo comum do capítulo, sem contar as cartas.

### O começo é fácil demais

| Partida | Golpes | Resultado |
|---|---:|---|
| Cap. 1, sem nada | 15 | perdeu uma, venceu a segunda |
| Caps. 2 a 7, jogador novo | 41 a 92 | venceu todas de primeira, sem renascer |
| Cap. 8, jogador novo | 38 | perdeu no chefe, venceu na segunda |
| Cap. 10, dia 7 | 68 | venceu |

O jogador novo foi do Cap. 1 ao 8 em menos de uma hora. A vida passa de 90 para 1.052 depois da primeira vitória: 5 baús pagos com as 856 gemas e 21 níveis de equipamento.

### Do Cap. 15 em diante o jogo resiste

| Perfil | Venceu | Golpes | Perdeu | Golpes |
|---|---|---:|---|---:|
| Dia 7 | Cap. 15 | 27 | Cap. 22 | 11 |
| Dia 14 | Caps. 30 e 36 | 17 e 12 | Cap. 43 | 9 |
| Dia 30 | Caps. 37 e 54 | 24 e 12 | Caps. 65 e 78 | 9 e 6 |
| Dia 30, sem plano | | | Cap. 50 | 12 |
| Dia 60 | | | Cap. 70, no chefe | 10 |
| Dia 120 | Cap. 85 | 9 | | |

### Prazos corrigidos

O simulador supunha 5,5 minutos por partida. As vitórias medidas do Cap. 10 em diante levaram de 7 a 10, e o Cap. 70 levou 15 (230 inimigos). Com 9 minutos, 30 minutos por dia e no máximo 3 capítulos novos por dia ("aguenta N" é o parâmetro de habilidade do simulador: 2 é muito bom, 4 é médio):

| Jogador | Celestial | Cap. 100 | Cap. 150 | Herói 100 |
|---|---:|---:|---:|---:|
| Muito bom, divide os recursos | dia 17 | 33 | 118 | 188 |
| Médio, divide os recursos | dia 17 | 102 | 420 | 240 |
| Médio, sem plano | dia 22 | 143 | 605 | 479 |

### O que foi testado para o começo

- **Prêmios** (simulador): ouro diário da Loja crescendo com o capítulo, metade dos pergaminhos dos eventos e 25% menos pergaminhos nos desafios quase não mudam o primeiro mês.
- **Trocar gemas por ouro sem limite** não é atalho: quem troca tudo não abre baús, e a qualidade das peças para o jogador médio perto do Cap. 32. Não há motivo de equilíbrio para limitar.
- **Inimigos mais fortes** (no jogo). Em vez de mexer no ataque, as peças de vida foram rebaixadas; cortar a vida equivale a aumentar o ataque. O aumento real saiu diferente do planejado, e a tabela mostra o real:

| Partida | Ataque equivalente | Golpes | Resultado |
|---|---:|---:|---|
| Cap. 3 | ×1,15 | 80 | venceu, sem renascer |
| Cap. 5 | ×1,55 | 33 | venceu, 2 renascimentos (antes, 0) |
| Cap. 8 | ×2,3 | 17 | **perdeu** na fase 7 |
| Cap. 10 | ×1,5 | 44 | venceu, 2 renascimentos (antes, 1) |
| Cap. 15 | ×2,0 | 13 | venceu, 3 renascimentos (antes, 4) |

Nos Caps. 3, 5 e 8 a comparação é com o jogador novo, cujo equipamento não era idêntico ao do perfil.

### Proposta inicial (revista na seção 14)

Ataque dos inimigos da campanha **×1,5 do Cap. 2 ao 10, caindo aos poucos até o normal no Cap. 30**. O Cap. 1 fica como está, porque ali o novato já perde. O teste de ×2,3 no Cap. 8 perdeu, mas o jogador novo também já tinha perdido ali uma vez com o ataque normal, então isso não prova que ×2 é demais. O prazo longo não muda, porque do Cap. 30 em diante nada muda. A curva ainda não foi jogada com a regra no código.

### Achados menores, sem mudança

- Sair pela pausa no chefe paga tudo: é a regra antiga da v164.
- Derrota antes do chefe não dá manuais.
- O prêmio do nível 200 nunca é pago, porque a tabela pede XP inalcançável: são 495.000 manuais no total, não 500.000.
- Leitura de código, não verificado: se `apply_local_reward_items` falhar depois de a moeda ser creditada e o jogo repetir o `EndGame`, ela pode ser paga duas vezes.

**Não visto:** celular, pessoa jogando e o ritmo real ao longo de dias.

## 14. Deliberação com 10 agentes

01/01/2027. O usuário pediu que 10 agentes deliberassem sobre as propostas: novato, veterano, casual, cético dos dados, combate, economista, abusos, engenharia, lançamento e advogado do diabo. Houve duas rodadas: pareceres independentes e, depois de conferidos os fatos em disputa, réplica e voto. São papéis de um mesmo tipo de modelo: o valor está nos argumentos e nas conferências, não na contagem. **Nenhuma regra mudou.**

### Votos finais

| Decisão | Votos | Abstenções |
|---|---|---:|
| Ataque ×1,5 nos Caps. 2 a 10, normal no 30, só na campanha | 5 com chefes, 3 sem chefes nem armadilhas, 1 não mexer | 1 |
| Quando | **9 testar antes**, com 16 partidas pareadas | 1 |
| Troca de gemas por ouro | **6 manter**, 1 limitar a 100 gemas por dia | 3 |
| Manuais na derrota antes do chefe | 4 pagar metade (um deles só até o Cap. 10), 2 manter zero | 4 |
| +50% de ouro no Desafio Diário | **7 manter** | 3 |
| Desistir na sala do chefe | 5 manter, 1 pagar como derrota comum, 1 não pagar | 3 |
| Ritmo longo | 4 manter, 2 dar mais manuais a quem joga pouco | 4 |
| Modo difícil contra o fim precoce | 1 já, 6 depois | 3 |
| Lançamento | 5 lançar as regras aprovadas sem o ajuste de ataque, 4 teste com pessoas antes | 1 |

### Fatos conferidos

- **O ×1,5 não está provado.** Nos pares, os renascimentos mudaram +2, +1 e -1, com uma partida de cada lado, e nos Caps. 3, 5 e 8 o controle era outro save. Mesmo com ×1,5, os Caps. 2 a 7 ficariam em 27 a 61 golpes.
- **O Cap. 8 já aperta.** O chefe tem ataque 114, contra 82 do comum: 27 golpes hoje, 18 com ×1,5.
- **Onde aplicar.** `FightDataManager.DeductPlayerHp` já tem hook e é o ponto mais simples, mas também serve ao Desafio Diário, aos eventos e ao Reino Secreto. A trava para valer só na campanha não foi escrita nem testada.
- **Gemas por ouro.** Trocar de 0 a 50% das gemas não muda Cap. 100, Cap. 150 nem herói 100 no simulador, e atrasa a Celestial do dia 17 para o 24. Só ajudaria se todo o ouro real fosse cerca de 30% do simulado; a diferença medida no Cap. 10 foi de 21%.
- **Desafio Diário.** O +50% já era creditado antes a quem tocasse no botão de anúncio. Não é renda nova.
- **Desistir na sala do chefe** paga o mesmo que morrer ali (v164) e só poupa segundos. O comentário em `end_game_hook` diz que desistir nunca paga: corrigir quando a regra for decidida.
- **10 minutos por dia**, no simulador, jogador médio: Cap. 150 no dia 480 com plano e 712 sem. Herói 100 no dia 506 com plano; sem plano, não chega em 900 dias.
- **Cap. 70.** A partida foi levada até o fim depois do limite do script. Telemetria: `enemy_count=230 run_duration_sec=912 revives=3 stage=11 passed=0 gsm_fighting_boss=1`.
- **Limites do simulador.** Não conta derrotas, então os prazos são otimistas, sobretudo para quem joga pouco.

### Próximo teste

Caps. 3 e 8, o mesmo save em cada capítulo, 4 partidas em ×1,0 e 4 em ×1,5, comparando golpes levados, renascimentos e vitórias. Cerca de 2h30 de BlueStacks, sem tempo do usuário. É pouco para medir taxa de vitória; serve para ver se o efeito é perceptível e se o Cap. 8 vira parede.

## 15. Teste pareado do ataque ×1,5

**Ressalva de 02/01/2027.** As partidas automáticas das seções 13 e 15 foram jogadas por um piloto que não mirava as flores de pulo. Ele caía e perdia vida nas quedas, mais do que um jogador atento. As derrotas e os renascimentos dessas seções estão, portanto, provavelmente exagerados: o jogo pode ser mais fácil do que elas mostram. O piloto foi corrigido (`steer on`, [canal de testes](../development/QA_CHANNEL.md)); a comparação do ×1,5 precisa ser refeita com ele antes de valer como decisão.

01/01/2027, BlueStacks, cópia isolada, o mesmo piloto. Dezesseis partidas: Caps. 3 e 8, o mesmo save em cada capítulo, a mesma pista em cada par, ordem alternada, 4 com os inimigos em ×1,0 e 4 em ×1,5. Chefes dentro, armadilhas fora. **Nenhuma regra mudou:** o multiplicador existe só no canal de testes (`arena attack`). Medido: o golpe médio subiu 1,6 vez no Cap. 3 e 1,4 no Cap. 8 (o sorteio de inimigos e golpes varia).

| | Cap. 3, ×1,0 | Cap. 3, ×1,5 | Cap. 8, ×1,0 | Cap. 8, ×1,5 |
|---|---:|---:|---:|---:|
| Vitórias | 4 de 4 | 4 de 4 | 1 de 4 | 1 de 4 |
| Renascimentos por partida | 0 | 0 | 2 | 1,75 |
| Fase em que parou (11 = venceu), por pista | 11, 11, 11, 11 | 11, 11, 11, 11 | 10, 11, 9, 8 | 10, 11, 8, 7 |
| Abates, média | 117 | 117 | 163 | 154 |
| Vida perdida para inimigos, média | 104 de 1.288 (8%) | 159 (12%) | 8.652 | 8.653 |

- **No Cap. 3 o ajuste não se nota.** O herói leva de 3 a 14 golpes por partida e termina com folga nos dois casos. O que deixa o começo fácil é quase não ser atingido, e não o golpe ser fraco.
- **No Cap. 8 só piora um lugar já difícil:** duas das quatro pistas acabaram uma fase antes, e nenhuma melhorou.
- **Limite:** quatro partidas por lado mostram só efeitos grandes, e o piloto joga pior que uma pessoa. O Cap. 8 pode ser mais fácil à mão.

**Recomendação: não aplicar o ×1,5.** Ele não resolve a facilidade do Cap. 3 e aperta o Cap. 8. Decisão do usuário.
