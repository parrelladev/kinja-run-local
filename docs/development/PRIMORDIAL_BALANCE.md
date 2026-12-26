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

No Boss Infinito, que tem 20 chefes no máximo e nenhum inimigo comum, a carga é outra: um golpe direto vale um abate, as armas de abate pedem metade, as de combo um oitavo, e o combo não quebra. Medido no BlueStacks com um save forte: a 1008 acertou 1,3 e 2,1 golpes por chefe em duas partidas. Com um quarto do combo (37) ela só ficaria pronta perto do 19º chefe; com um oitavo (18) ficou perto do 14º, um especial por partida, como na campanha. As outras sete não foram medidas com a regra final; pela conta, carregam antes. Um herói mais fraco acerta mais golpes por chefe e carrega em menos chefes.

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
