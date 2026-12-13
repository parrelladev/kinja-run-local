# Progressão e economia offline — diagnóstico sobre a v155

Análise pedida pelo usuário em 13/12/2026: como a progressão funciona hoje e o que a deixaria mais saudável. **Nenhum código mudou.** Este relatório cruza as regras do bridge (v155) com as tabelas originais 1.9.1 do acervo (`analysis/bundles/tables/clientdata.ht/*.json`).

Cada número leva a sua origem:

- **[tabela]**: lido das tabelas originais.
- **[regra]**: regra local do bridge, lida no código.
- **[jogo]**: observado em partida.

Regras marcadas "sem jogo" no guia (recompensas de capítulo, moedas do chão, diário de 30.000, bronze a 1.000, fragmentos) ainda não foram vistas pagando no aparelho.

## 0. O jogo em resumo

Kinja Run (Habby, Android 1.9.1, Unity IL2CPP) é um jogo de ação em que o herói corre e salta (há salto duplo) por fases com inimigos, armadilhas e chefe. A progressão do original combina: 150 capítulos principais (regiões 2–151), nível da conta (200 níveis), talentos comuns (210 nós, ouro) e azuis (26 nós, cristais 40001), equipamento em 6 partes com melhoria e fusão (15 qualidades), três heróis com nível e estrela, inatividade (`TimeGainCfg`) e Loja de baús. No original, o servidor calculava as recompensas e havia fontes que não existem offline (compras, anúncios, eventos, correio, guilda). Este projeto substitui o servidor por regras locais; onde a fórmula do servidor não foi recuperada, a regra é escolha local.

O dossiê para o comitê, com este diagnóstico, um diagrama do ciclo, o gráfico inatividade × vitória e as decisões pedidas, foi publicado como documento Claude ("Dossiê: progressão do Kinja Run offline").

## 1. Fluxo atual de recursos

### Entradas

| Fonte | Valor | Origem |
|---|---|---|
| Abate | 5/25/50 ouro, 5/25/50 EXP e `floor(ouro/2)` gemas (2/12/25) por comum/elite/boss. **Não escala com o capítulo.** Pago só em vitória. | [regra] v57/v150 |
| Vitória observada | Cap. 1: 620 ouro, 257 gemas, 620 EXP. Cap. 2: 500 ouro, 211 gemas. | [jogo] QA v150, v69 |
| Moedas do chão | `CoinCount` fim − início, em vitória. Pode estar duplicando o ouro de abate (hipótese em aberto). | [regra] v151, sem jogo |
| Marcos de capítulo | Até o Cap. 11 (região 12): 32.000 ouro, 180 gemas, 13 cristais. Até o Cap. 20: 223.000, 430, 23. Até o Cap. 50: 1,13 M, 1.280, 53. Primeira vitória: chave ou baú. | [tabela] `GameRegion` + `Reward`; pagamento [regra] v151 |
| Inatividade (HangUp) | `TimeGainCfg`: 150 ouro e 150 EXP/h no Cap. 1, 420 no 11, 660 no 20, 1.530 no 50 (o bridge usa a linha do capítulo atual: região selecionada − 1). Teto de 6 h por coleta, mais 3 Voltas Rápidas grátis de 6 h por dia. No máximo cerca de 42 h de rendimento por dia. | [tabela] + [regra] |
| Loja | 30.000 ouro grátis por dia; troca de 100 gemas por 20.000 ouro e de 500 por 118.888. | [regra] v151/v77 |
| Fragmentos de herói | 5 por vitória. | [regra] v151, sem jogo |
| Drops | Pools originais (livros 20001–20006, manuais 6001, peças); a cada 10 rolagens vazias, 1 livro garantido. | [regra] + [jogo] |
| Perks offline | Energia infinita, revive por anúncio sempre concedido, ressurreição adicional. | [regra] |

### Saídas e portões

| Destino | Custo | Origem |
|---|---|---|
| Talentos comuns (210 nós) | 500 → 850.000 ouro por nó. Cada nó exige um nível da conta: 232.500 acumulados até o nível 10, 637.500 até o 20, 3,29 M até o 50, 42 M no total. | [tabela] `TalentCfg` |
| Talentos azuis (26 nós) | 1 → 30 cristais 40001 por nó, nos níveis 1–100. São 91 cristais até o nível 20, cerca de 216 até o 50 e 501 no total. | [tabela] |
| Nível da conta | EXP acumulada: 41.550 até o nível 10, 141.050 até o 20, 511.750 até o 40, 1,36 M até o 50. Do 41 em diante cada nível custa de 130.000 a 2,8 M. | [tabela] `AccountLevelCfg` |
| Melhoria de equipamento (por peça) | Até o nível 30: 347.600 ouro e 261 livros. Até o 50: 1,86 M e 891 livros. | [tabela] `EquipUpgradeCfg` |
| Nível de herói | Até o nível 20: 129.410 ouro e 31.670 manuais. Até o 30: 579.440 e 141.500. O teto vem da estrela (20/30/40…). | [tabela] `HeroExpCfg`, `HeroStarCfg` |
| Estrela / obter herói | 120, 160, 200… fragmentos; obter custa 80. | [tabela] |
| Baús | Bronze por 1.000 ouro (o original custava 60 gemas). Diamante por 250 gemas, x10 por 2.200. Armas por 250 e 2.200. | [regra] v152/v153; [tabela] |

## 2. Diagnóstico

### D1. Gema por abate é a maior fonte de inflação

A regra de gemas por abate é local, criada na v57 e ausente do original.

- Um abate comum paga 5 ouro e 2 gemas. Pela troca da Loja, essas 2 gemas valem cerca de 400 ouro, 80 vezes o ouro pago direto.
- Uma vitória do Cap. 1, com 257 gemas, vale cerca de **50.000 ouro**, 80 vezes o ouro da partida e mais que o resgate diário inteiro.
- Também paga **um baú de diamante por vitória**. O original pagava 10 a 50 gemas por marco de capítulo, só uma vez.

Na prática, o custo em ouro de talentos, melhorias e heróis deixa de importar até o meio do jogo. O que segura o jogador são os portões que gemas não compram: nível da conta, cristais, livros e manuais.

### D2. Equipamento sai quase de graça

Com o bronze a 1.000 ouro e 30.000 ouro grátis por dia, o jogador ganha 30 peças aleatórias por dia sem jogar, e ainda mais trocando gemas. Com a fusão (3 cópias por qualidade), a raridade do equipamento sobe muito rápido. Isso foi pedido pelo usuário, mas, somado ao D1, a peça deixa de ser recompensa.

### D3. Jogar rende cada vez menos; ficar parado rende cada vez mais

- O abate paga sempre 5/25/50, enquanto os custos crescem quase exponencialmente.
- O HangUp escala com o capítulo: 420 EXP/h no Cap. 11 dão até cerca de 17.600 EXP por dia, contra cerca de 600 EXP por vitória.
- No Cap. 50 a diferença é ainda maior: cerca de 64.000 EXP por dia parado, o equivalente a cerca de 104 vitórias.
- Resultado: a EXP da conta, que libera os talentos, vem quase toda da inatividade. Uma partida pesa pouco no avanço.

### D4. Cristais 40001: a única parede que nada contorna

Os cristais só saem uma vez, nos marcos de capítulo, cerca de 1 por capítulo.

| Ponto | Cristais recebidos | Custo dos nós azuis liberados |
|---|---|---|
| Nível 20 da conta | cerca de 23 | 91 |
| Nível 50 da conta | cerca de 53 | cerca de 216 |

Gemas, ouro e repetir fases não geram cristais. A árvore azul fica para trás para sempre. No original, cristais vinham também de eventos e ofertas, que não existem offline.

### D5. Recompensas originais que o offline não paga

Lido no código: o nível sobe só por `set_PlayerLevel`, e o planejador de capítulo deixa pools como "devidos".

- `AccountLevelCfg.reward`: os níveis 1–5 dão 2.000, 3.500, 5.000, 6.500 e 8.000 ouro (25.000 no total). Dos níveis 31 a 199, 100 gemas por nível (2.000 até o 50). Energia é irrelevante, porque é infinita.
- Primeira vitória das regiões **11, 12, 21, 22, 31, 32, 41, 42 e 51** (Capítulos 10, 11, 20, 21…). São pools ponderados (por exemplo, livros ×45–100) ou registros vazios. Ficam "devidos" a cada boot e nunca são pagos.

### D6. Derrota paga zero

Ouro, gemas, EXP, drops e fragmentos só entram em vitória (decisão local; não se sabe se o original pagava algo na derrota). Numa parede de dificuldade, tentar de novo não rende nada. Isso é atenuado pelos revives grátis, mas o padrão é "passa ou nada".

### D7. Ajustes locais que distorcem a curva

- **Assistência fixa no Cap. 2 (região 3), também na build normal:** dano mínimo de 9.999 e dano recebido a 10%. Esse capítulo não ensina nada sobre a dificuldade real.
- **Moedas do chão:** podem estar contando duas vezes o ouro de abate. Ainda não foi medido.

### O que esta análise não cobre

Não há dados de poder do jogador contra a escala dos inimigos, então não dá para dizer em que capítulo a dificuldade trava. Os valores por vitória acima do Cap. 2 também não foram medidos. Um backup atual (`.kinjabak`) e o relato de onde o jogo trava, ou do que sobra sem uso, permitiriam calibrar as propostas.

## 3. Propostas, por prioridade

Cada proposta mexe em uma constante ou regra isolada e precisa de build e teste próprios. Nenhuma foi implementada; os valores são sugestões a decidir.

| # | Alavanca | Proposta | Efeito esperado | Como validar |
|---|---|---|---|---|
| P1 | Pagar `AccountLevelCfg.reward` ao subir de nível | Fidelidade ao original; migração idempotente para os níveis já alcançados, com ledger como no capítulo | +25.000 ouro no começo; gemas a partir do nível 31 | Host: planejador. QA: subir de nível, conferir saldo e reinício sem pagar em dobro |
| P2 | Sortear os pools de primeira vitória (regiões 11/12/21/22…) | Rolar uma vez com os pesos originais e registrar no ledger | Fecha os "devidos" eternos; livros ×45–100 em marcos | Host: sorteio determinístico. QA: save no Cap. 10+ |
| P3 | Gemas por abate (D1) | Opção A: só elite e boss (0/5/10). Opção B: `ouro/10` (0/2/5) | Cerca de 25–60 gemas por vitória: um baú de diamante a cada 4–10 vitórias. Gemas voltam a ser escolha | QA: vitória e saldo; comparar com 257 |
| P4 | Abate escala com o capítulo (D3) | Multiplicar ouro e EXP do abate por `TimeGainCfg.hour_gold / 150` do capítulo (1× no Cap. 1, 2,8× no 11, 10,2× no 50) | Jogar volta a valer tanto quanto ficar parado; usa a curva do próprio jogo | Host: fórmula. QA: vitória no Cap. 1 igual a hoje; Cap. 11 com cerca de 3× |
| P5 | Fonte repetível de cristais (D4) | Opção A: 1 cristal a cada N vitórias (por exemplo, 5). Opção B: troca de 300–500 gemas por 1 cristal na Loja | A árvore azul acompanha o nível da conta | QA: contador persistente, backup |
| P6 | Derrota parcial (D6) | 50% do ouro e EXP de abate na derrota; sem gemas, drops ou fragmentos | Tentar de novo numa parede rende algo, sem virar farm | QA: perder de propósito e conferir saldo |
| P7 | Equipamento (D2) | Depois de P3: bronze de volta a 5.000 ouro ou diário a 10.000. Decisão do usuário | Peça volta a ser recompensa; a fusão vira meta | QA: preço e débito |
| P8 | Assistência do Cap. 2 (D7) | Remover da build normal ou deixar só em QA | Curva real desde o início | QA: jogar o Cap. 2 sem a assistência |
| P9 | Moedas do chão (D7) | Medir `credited` contra HUD e `killGold` antes de qualquer ajuste | Evita ouro em dobro | QA: um log de fase |

**Ordem sugerida:**

1. P1 e P2: fidelidade, baixo risco, só concedem.
2. P9: só medição.
3. P3 com P4: rebalanceiam juntas. Cortar gemas sem escalar o abate deixa o meio do jogo pobre.
4. P5 e P6.
5. P7 e P8 por último, com saves de teste.

Saves existentes não são reduzidos: as propostas mudam ganhos futuros, sem tirar nada do que já foi creditado.
