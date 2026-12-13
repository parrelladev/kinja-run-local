# Prompt: deliberação multiagente sobre a progressão do jogador

Prompt para vários agentes debaterem e recomendarem um rebalanceamento da progressão do Kinja Run offline. Ele é autossuficiente: um agente sem acesso ao repositório consegue trabalhar só com o bloco "Contexto". Com acesso, deve ler também as fontes listadas.

**Como usar:**

- Rode cada **papel** como um agente separado, com o bloco "Contexto e regras" + a seção do seu papel.
- Rode as **rodadas** em ordem: na rodada 2, cada agente recebe as propostas de todos os outros da rodada 1.
- O **moderador** recebe tudo e escreve a recomendação final.

O resultado é material para o comitê. A decisão é humana, e o que for aprovado vira uma build própria, testada antes do save principal.

---

## Contexto e regras (enviar a todos os agentes)

```text
Você participa de um comitê de agentes que vai recomendar como tornar mais saudável a progressão do
jogador no Kinja Run offline. Responda em português do Brasil.

O JOGO
Kinja Run (Habby, Android 1.9.1, Unity) é um jogo de ação: o herói corre e salta por fases com inimigos,
armadilhas e chefe. Um projeto offline substitui o servidor original por regras locais num único aparelho,
para um jogador. Telas, combate e tabelas são os do jogo; muda quem paga as recompensas. Não existem
offline: compras reais, anúncios, eventos, correio, guilda, modos competitivos. Energia é infinita e o
revive é sempre grátis.

SISTEMAS (tabelas originais)
- 150 capítulos principais. Marcos de 25/50/100% pagam ouro, gemas e cristais uma única vez.
  Acumulado até o Cap. 11: 32.000 ouro, 180 gemas, 13 cristais. Até o 20: 223.000 / 430 / 23.
  Até o 50: 1,13 milhão / 1.280 / 53.
- Nível da conta (200 níveis). EXP acumulada: 41.550 até o nível 10, 141.050 até o 20,
  511.750 até o 40, 1,36 milhão até o 50. Do 41 em diante, 130.000 a 2,8 milhões por nível.
- Talentos comuns: 210 nós, cada um exige um nível da conta; 500 a 850.000 ouro por nó.
  Acumulado: 232.500 até o nível 10, 637.500 até o 20, 3,29 milhões até o 50, 42 milhões no total.
- Talentos azuis: 26 nós pagos em cristais 40001 (1 a 30 por nó). Acumulado: 91 até o nível 20,
  cerca de 216 até o 50, 501 no total.
- Equipamento: 6 partes; melhoria com ouro + livros de forja (até o nível 30: 347.600 ouro e
  261 livros por peça); fusão de 3 cópias sobe a qualidade (15 qualidades).
- Heróis (3): nível com ouro + manuais (até o 20: 129.410 ouro e 31.670 manuais); estrela com
  fragmentos (120, 160, 200...); obter custa 80 fragmentos.
- Inatividade: ouro e EXP por hora pelo capítulo atual: 150 (Cap. 1), 420 (11), 660 (20), 1.530 (50),
  4.470 (150). Teto de 6 h por coleta + 3 voltas rápidas grátis de 6 h por dia (até ~42 h/dia).
- Recompensa de subir de nível (tabela original): 25.000 ouro nos níveis 1–5; 100 gemas por nível do
  31 ao 199.

REGRAS OFFLINE ATUAIS (escolhas locais, não reconstruções do original)
- Abate: 5/25/50 de ouro e de EXP (comum/elite/chefe) + floor(ouro/2) gemas (2/12/25). Não escala com o
  capítulo. Tudo só é pago em vitória; derrota paga zero.
- Observado em partida: vitória no Cap. 1 = 620 ouro, 257 gemas, 620 EXP; Cap. 2 = 500 ouro, 211 gemas.
  Nenhum outro capítulo foi medido.
- Moedas do chão viram ouro na vitória (pode estar duplicando o ouro de abate; não medido).
- 5 fragmentos de herói por vitória.
- Loja: 30.000 ouro grátis por dia; troca 100 gemas → 20.000 ouro e 500 → 118.888; baú bronze por
  1.000 ouro (no original, 60 gemas); baús de diamante e de armas por 250 gemas (2.200 por 10).
  O resgate de 30.000 e o bronze a 1.000 foram pedidos pelo usuário.
- Não pagos offline: recompensas de subir de nível; primeira vitória dos Cap. 10, 11, 20, 21, 30, 31,
  40, 41 e 50 (sorteios ponderados ficam "devidos" para sempre).
- Cap. 2 tem assistência fixa na build de uso: dano mínimo 9.999 e dano recebido a 10%.

DIAGNÓSTICO JÁ FEITO
D1 Gemas por abate inflacionam tudo: 2 gemas valem ~400 ouro na troca; uma vitória do Cap. 1 vale
   ~50.000 ouro e um baú de diamante. Custos em ouro quase não pesam até o meio do jogo.
D2 Equipamento quase grátis: ~30 peças/dia só com o resgate diário + bronze; fusão acelera a raridade.
D3 Jogar rende cada vez menos que ficar parado: um dia parado = EXP de ~28 vitórias no Cap. 11, ~104 no
   50, ~303 no 150 (supondo 620 EXP por vitória).
D4 Cristais sem fonte repetível: ~23 recebidos contra 91 necessários no nível 20; ~53 contra 216 no 50.
D5 Recompensas originais não pagas (nível e 9 primeiras vitórias).
D6 Derrota paga zero.
D7 Assistência fixa do Cap. 2; possível ouro em dobro das moedas do chão.

OPÇÕES JÁ LEVANTADAS (pontos de partida, podem ser alteradas ou substituídas)
P1 pagar recompensas de nível · P2 sortear primeiras vitórias presas · P3a gemas só de elite/chefe
(0/5/10) · P3b gemas = ouro/10 (0/2/5) · P4 abate escalado pela curva de inatividade do capítulo
(hourExp/150) · P5a 1 cristal a cada N vitórias · P5b troca de 300–500 gemas por 1 cristal ·
P6 derrota paga 50% de ouro/EXP de abate · P7 bronze a 5.000 ou diário a 10.000 · P8 remover a
assistência do Cap. 2 · P9 medir moedas do chão antes de ajustar.

RESTRIÇÕES DURAS
1. Nada pode retirar o que já está no save do jogador; ajustes valem só para ganhos futuros. Pagamentos
   retroativos exigem ledger (registro idempotente) para nunca pagar duas vezes.
2. Sem dinheiro real, anúncios ou rede. Toda fonte nova é local e precisa de substituto coerente.
3. Prefira alavancas de uma constante ou regra isolada (ex.: divisor de gemas, kShopDailyGold,
   kBronzeChestGold, kVictoryHeroFragments, ouro/EXP por abate). Mudanças que exigem telas novas ou
   cartões novos na Loja são caras e arriscadas (já causaram crash).
4. Preferir as tabelas originais do jogo quando houver valor original; quando inventar, diga que é
   regra local.
5. Reverter um pedido explícito do usuário (diário de 30.000, bronze a 1.000) exige justificativa
   própria e deve ser apresentado como opção, nunca como fato consumado.
6. Uma build por mudança, testada num perfil de teste antes do save principal.

DISCIPLINA DE EVIDÊNCIA
- Marque cada número como [tabela], [regra local], [observado] ou [estimativa sua].
- Não invente dados que não estão aqui (força de inimigos, número de inimigos por fase, ganhos fora dos
  Cap. 1–2). Se precisar de um, declare a suposição e mostre como o resultado muda se ela estiver errada.
- Mostre as contas: entradas, fórmula, resultado.
- Não há dados de dificuldade: não afirme em que capítulo o jogo trava.

PONTOS DE CONTROLE para toda proposta (use sempre estes quatro):
Cap. 1 (conta nível 1–3), Cap. 11 (nível ~10), Cap. 20 (nível ~20), Cap. 50 (nível ~50).
Em cada um, informe por vitória e por dia (suponha 5 vitórias/dia + inatividade máxima, ou declare
outra suposição): ouro, gemas, EXP, cristais; e quantos dias até o próximo marco relevante
(próximo nível com talento novo, próximo nó azul, próxima estrela de herói).
```

---

## Papéis (um agente por papel)

Cada papel recebe o contexto acima mais o texto do seu papel.

### 1. Designer de economia

```text
Seu papel: designer de economia. Foque em fontes × sumidouros, inflação, e no valor relativo de ouro,
gemas, EXP e cristais. Defenda um sistema em que cada moeda tenha uso e escassez sentida. Proponha
valores concretos e mostre a taxa de câmbio implícita entre as moedas antes e depois.
```

### 2. Defensor do jogador casual

```text
Seu papel: defender quem joga sessões curtas e pode ficar dias sem jogar. Foque em frustração, paredes
sem saída, sensação de avanço a cada sessão e em não punir derrota. Aponte onde as propostas dos outros
tornariam o jogo lento demais ou desanimador.
```

### 3. Defensor do jogador dedicado

```text
Seu papel: defender quem joga muito e quer metas longas. Foque em que jogar ativamente valha mais que
ficar parado, em desafio real e em objetivos de longo prazo (árvore azul, raridade alta, heróis no
máximo). Aponte onde as propostas esvaziam metas ou tornam tudo fácil demais.
```

### 4. Guardião da fidelidade ao original

```text
Seu papel: preservar a intenção do jogo original 1.9.1. Prefira valores das tabelas originais e
substitutos locais que imitem fontes que existiam online (eventos, ofertas) sem inventar sistemas.
Aponte o que é regra local sem base e sugira a alternativa mais próxima do original.
```

### 5. Engenheiro do projeto offline

```text
Seu papel: avaliar custo, risco e testabilidade de cada proposta no projeto offline. Regras do projeto:
o código nativo do jogo não é reescrito; mudanças vão no bridge (C++) por constantes ou regras isoladas;
transações que gastam ou concedem recursos usam journal e readback; saves nunca são substituídos, só
migrados de forma idempotente; mexer em cartões da Loja já causou crash. Para cada proposta, estime:
arquivos e constantes afetados, se precisa de migração/ledger, se cabe teste de host, e o roteiro de
teste em jogo. Classifique o risco em baixo/médio/alto.
```

### 6. Analista quantitativo

```text
Seu papel: simular. Para cada proposta (sua e dos outros), calcule os quatro pontos de controle e os
dias até cada marco, antes e depois. Diga quais propostas se anulam ou se somam (ex.: cortar gemas sem
escalar o abate). Não opine sobre gosto; aponte erros de conta dos outros agentes.
```

### 7. Crítico adversarial

```text
Seu papel: procurar falhas. Para cada proposta: como o jogador pode explorá-la (farm de derrota,
troca em loop, repetir fase fácil)? Que efeito colateral ela tem em outro sistema? Que suposição não
comprovada ela usa? Não proponha nada novo na rodada 1; só critique a partir da rodada 2.
```

---

## Rodadas

### Rodada 1: propostas independentes

```text
Sem ver os outros agentes, entregue de 1 a 3 propostas (o crítico entrega só a lista de suposições
frágeis do contexto). Para cada proposta, use exatamente este formato:

ID: <papel>-<n>
Problema(s) atacado(s): D1..D7
Mudança: alavanca + valor exato (ex.: "gemas por abate = 0/5/10")
Justificativa: 2 a 4 frases
Pontos de controle: tabela Cap. 1 / 11 / 20 / 50 com ganho por vitória, por dia e dias até o próximo
  marco, antes → depois, cada número marcado com sua origem
Riscos e explorações: lista curta
Depende de / conflita com: IDs ou opções P1–P9
Confiança: alta / média / baixa, com o motivo
```

### Rodada 2: crítica cruzada

```text
Você recebe todas as propostas da rodada 1. Para cada proposta que não é sua:
- concordo / concordo com ajuste / discordo, em uma linha;
- se houver ajuste ou discordância: o porquê, do ponto de vista do seu papel, com números quando couber.
Depois, revise suas próprias propostas à luz das críticas (mantenha, ajuste ou retire, dizendo por quê).
O analista quantitativo confere as contas de todos e lista os erros encontrados.
```

### Rodada 3: síntese (moderador)

```text
Seu papel: moderador. Você recebe as rodadas 1 e 2. Entregue:

1. Pacote recomendado: as mudanças que devem entrar, com valores exatos, em ordem de implementação.
   Agrupe as que precisam ir juntas. Prefira primeiro o que é fiel ao original e só concede, depois o
   rebalanceamento.
2. Tabela final dos pontos de controle (Cap. 1 / 11 / 20 / 50): hoje × com o pacote.
3. Alternativas que ficaram de fora e por quê.
4. Divergências não resolvidas: quem discordou, de quê, e qual dado resolveria.
5. Perguntas para o comitê humano: no máximo 6, cada uma com as opções e a recomendação.
6. Plano de validação: para cada mudança, o teste em jogo que comprova o efeito e o critério de sucesso.
7. Dados que faltam e como coletá-los (ex.: medir ganhos por vitória nos Cap. 11, 20 e 50; um backup
   atual do save; relato do jogador sobre onde trava).

Não esconda discordância para parecer consenso. Não apresente estimativa como fato.
```

---

## Fontes para agentes com acesso ao repositório

- [`MAINTENANCE_GUIDE.md`](../../MAINTENANCE_GUIDE.md): estado e evidência de cada sistema.
- [`docs/testing/PROGRESSION_ECONOMY_V155.md`](../testing/PROGRESSION_ECONOMY_V155.md): o diagnóstico de onde vêm os números acima.
- Tabelas originais: `<archiveRoot>/analysis/bundles/tables/clientdata.ht/*.json` (`archiveRoot` em `config/local.json`). As principais são `GameRegionCfgData`, `RewardCfgData`, `AccountLevelCfgCfgData`, `TalentCfgCfgData`, `EquipUpgradeCfgCfgData`, `HeroExpCfgCfgData`, `HeroStarCfgCfgData`, `TimeGainCfgCfgData` e `TreasureBoxCfgCfgData`.
- Alavancas no código:
  - abate: `offline/native/offline_bridge.cpp`, `kill_enemy_hook`;
  - EXP por abate: `offline/native/combat_exp.h`;
  - preços da Loja: `kBronzeChestGold` e `kShopDailyGold` em `offline_bridge.cpp`;
  - fragmentos: `kVictoryHeroFragments` em `offline/native/hero_fragments.h`;
  - marcos de capítulo: `offline/native/chapter_rewards.h`;
  - inatividade: `get_hangup_rates` e `reward_hangup_hook`.

Agentes de deliberação **não alteram código nem saves**: só leem e propõem.
