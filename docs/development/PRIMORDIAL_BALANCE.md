# Dano dos especiais Primordiais

Decisões e medições de 25/12/2026. Valores em `kPrimordialBlow`, `kPrimordialChain` e `kPrimordial` (`offline/native/primordial.h`). Efeitos e testes gerais: [PRIMORDIAL](../testing/PRIMORDIAL.md).

## O problema

O ataque para no conjunto vermelho (perto de 55.500), mas a vida dos inimigos continua crescendo. Vida do inimigo comum mais forte do capítulo (tabela `Monster`) e quanto a Colheita antiga, de 800% do ataque (cerca de 444 mil), tirava dele:

| Capítulo | Comum | Chefe | Colheita antiga |
|---|---|---|---|
| 10 | 81 mil | 932 mil | mata |
| 30 | 2,03 mi | 22,9 mi | 22% |
| 60 | 12,5 mi | 140 mi | 3,5% |
| 100 | 54 mi | 601 mi | 0,8% |

Só Cinzas, que mata sem olhar a vida, continuava útil.

## A regra

Cada golpe causa **o maior** entre uma parte do ataque e uma parte da vida máxima do alvo. No começo vale o ataque; no fim, a vida. O especial fica igualmente forte em qualquer capítulo.

O chefe tem parte própria, bem menor. Cada especial que já o acertou na partida reduz a do próximo à metade, então a soma nunca chega ao dobro do primeiro. O piso pelo ataque não diminui.

## Força de cada arma

Medida na arena com o conjunto vermelho +4, capítulo 10, sem especial: melhor janela de 5 s, em múltiplos do ataque por segundo, somando os alvos (dois; até quatro no Bumerangue).

| Arma | Dano por segundo |
|---|---|
| 1003 Arco de Chamas | 9,0 |
| 1001 Bumerangue | 10,2 |
| 1002 Varinha Gelada | 10,4 |
| 1005 Foice | 10,4 |
| 1008 Abate Cinzento | 13,4 |
| 1004 Lança de Thor | 20,8 |
| 1006 Varinha Chamorcego | 23,7 |
| 1007 Inverno Rigoroso | 31,8 |

**É uma medida grosseira:** uma partida por arma, com cartas de habilidade sorteadas e poucos alvos. Serve para separar fracas de fortes, não para ordenar vizinhas.

## Os oito especiais

| Especial | Carga | Em inimigos comuns | No chefe (1º uso) | Por quê |
|---|---|---|---|---|
| Chuva de Fogo | 30 abates | 100% da vida de **todos** (8 × 12,5%) | 28% | arma mais fraca: melhor área |
| Ciclone de Ferro | 25 abates | 200% nos **5 mais próximos** (16 × 12,5%); passa para outros quando morrem | 32% | fraca: carga mais rápida e limpa de perto |
| Era do Gelo | combo de 100 | 80% de **todos** no estouro, após 5 s de dano dobrado | 25%, mais dano ×1,5 | fraca: prepara e finaliza |
| Colheita de Almas | 40 abates | 85% de **todos**, mais cura | 25% | fraca: dano na hora e cura |
| Julgamento de Thor | combo de 80 | 200% no de mais vida; 60% nos **outros** | 35% | forte: caça elite e chefe |
| Noite Eterna | 50 abates | 24 mergulhos de 12% em até **3** por vez | 22% | forte: vale também pela defesa |
| Nevasca sem Fim | combo de 120 | 45 flechas de 8%, espalhadas, e golpes ×3 | 18%, mais dano ×3 | mais forte: a área é menor, o triplo já rende muito |
| Cinzas | combo de 150 | mata **todos** | 35% | a maior limpeza, com a carga mais lenta; o dano no chefe foi pedido depois |

Era do Gelo, Julgamento, Nevasca e Cinzas pediam combos de 60, 90, 90 e 120. A primeira conta, pelos golpes por segundo da arena, deu 200, 200, 150 e 150. Em partida real no capítulo 30 os inimigos morrem e o total de golpes é parecido entre as armas (166 com a Varinha Gelada e 129 com Thor ao entrar na fase 8), então as três primeiras caíram para 100, 100 e 120. Com 100, Thor soltou só um especial na partida inteira, perto do fim, e ficou em 80. A Colheita caiu de 50 para 40 abates.

A condição de carga é a mesma em todos os modos, por decisão do usuário (26/12/2026). No Boss Infinito, que tem 20 chefes no máximo, um herói forte dificilmente a alcança, e isso é esperado: a 1008 acertou 1,3 e 2,1 golpes por chefe em duas partidas.

## Conferido no jogo

- **Arena, capítulo 1, dois inimigos (vida tirada de cada):** Ciclone 200%, Chuva 80 e 100%, Thor 68 e 166%, Colheita 85%, Noite 288%, Nevasca 168 e 184%. A arena soma o dano além de 100% porque ninguém morre.
- **Arena, capítulo 30, grupo:** Era do Gelo 80%; Thor de 54 a 124% em cinco alvos; Nevasca de 48 a 128% em quatro.
- **Arena, chefe do capítulo 30:** Chuva 28% no primeiro uso. Thor (11%) e Colheita (10%) vieram depois, já reduzidos; o valor da Colheita foi o piso pelo ataque, porque a arena dá vida menor ao chefe.
- **Build normal, capítulo 30:** Chuva pronta na fase 5 e de novo na 7; o primeiro uso encerrou a onda. Cinzas em 143 de 150 ao fim da fase 7.
- **Arena, chefe do capítulo 10:** Cinzas tirou 35% no primeiro uso e 17% no segundo; no terceiro, 10%, o piso pelo ataque com a vida da arena.

- **Oito partidas completas na build normal, capítulo 30, conjunto vermelho +4 (toque automático):** oito vitórias, sem erro novo no log. Vezes que o especial saiu:

| Ciclone | Chuva | Era do Gelo | Colheita | Noite | Thor | Nevasca | Cinzas |
|---|---|---|---|---|---|---|---|
| 4 | 3 | 2 | 2 | 2 | 1 (carga 100, antes de cair para 80) | 1, e pronta no chefe | 1 |

- **Capítulo 60, build normal:** Chuva 3 vezes e Thor, já com carga 80, 2 vezes; as duas partidas chegaram ao chefe com a vida quase cheia. O fim não foi registrado.
- **Capítulo 100, Cinzas:** saiu 1 vez até a fase 8; inimigos resistem bem mais e o herói quase morreu na fase 7. O tempo de captura acabou antes do fim.

## Não conferido

- O chefe nos capítulos 60 e 100, e capítulos acima do 100.
- A sensação de equilíbrio jogando à mão.
- O equilíbrio fora da campanha: os números daqui foram feitos para ela. No Baiacu, com o save de teste, a carga de 25 abates enche em menos de 5 s.

## Carga desigual (02/01/2027)

Partidas reais automáticas, capítulo 43, mesma pista e mesmo conjunto. O usuário encerrou os testes e concordou com a conclusão: o desequilíbrio principal é como o especial carrega.

| Arma | Carga | Especiais | Luta por especial | Resultado |
|---|---|---:|---:|---|
| 1002 Varinha Gelada | combo | 16 e 17 | 20 s | venceu as duas |
| 1004 Lança de Thor | combo | 16 | 27 s | fase 10 |
| 1007 Inverno Rigoroso | combo | 11 | 32 s | venceu |
| 1001 Bumerangue | abates | 1 e 2 | 337 e 182 s | fases 7 e 8 |
| 1003 Arco de Chamas | abates | 1 | 286 s | fase 6 |
| 1005 Foice | abates | 1 | 324 s | fase 7 |
| 1006 Chamorcego | abates | 1 | 417 s | fase 9 |

Uma partida por arma, duas em 1001 e 1002. Nas primeiras de cada arma o piloto de teste levava o herói à beirada na luta. Falta o Abate Cinzento, e não há dado do capítulo 65 com o piloto corrigido.

### Barra única (aprovada e feita em 02/01/2027)

| Armas | Só com o tempo de luta | Estimado com abates |
|---|---:|---:|
| 1001, 1003, 1005 | 35 s | 28 s |
| 1002, 1004 | 40 s | 32 s |
| 1006, 1007, 1008 | 50 s | 38 s |

A arma de golpe comum mais fraco enche antes. Estimativa: 9 a 12 especiais por partida longa em todas. As quatro armas de abate ficam bem mais fortes, e a 1002 e a 1004 perdem cerca de um terço dos especiais; no total o jogo fica mais fácil com as de abate. No Boss Infinito o especial passa a carregar sempre, o que antes quase não acontecia.

**Visto no BlueStacks:** 1001 no capítulo 43, 3 especiais em 98 s de luta (antes, 1 ou 2 na partida inteira); anel nas quatro situações. Página do especial aberta no navegador em 8 dos 16 idiomas. Na v3.3.0, também 1002, 1003, 1004 e 1005 em partidas curtas do mesmo capítulo: um ou dois especiais cada, sem erro. O usuário deu as Celestiais como validadas (02/01/2027). **Sem teste registrado:** 1006, 1007 e 1008 com a barra nova, partida completa, outros modos e vibração no celular.

**APK de teste:** `v3.2.1-lab-anel2`, com as regras de progressão, o anel desenhado pelo usuário e o perfil do jogador, já com a [correção do travamento](../testing/STARTUP_HANG_STACK_WALK.md). Testes de host aprovados; abriu em 4 de 4 instalações limpas (9 a 21 s). Substitui a `v3.2.1-lab-anel1`.

A tabela de carga e as contas de combo mais acima neste documento são o histórico da regra anterior.
