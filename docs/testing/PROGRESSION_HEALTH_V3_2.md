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
