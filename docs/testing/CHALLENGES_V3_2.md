# Desafios da v3.2.0

Pedido do usuário (27/12/2026): *"Mais desafios. Ajustar e pensar em novos. Focar sempre em entregar dinheiro e pergaminhos para upar arma e equipamento e xp."*

## O que mudou

| | Antes | Agora |
|---|---|---|
| Por dia | 3 | 5: combate, habilidade, forja, eventos e mais um de combate ou habilidade |
| Bônus do dia | os 3 | 4 dos 5, para um desafio ruim não estragar o dia |
| Por semana | não havia | 3, trocam na segunda-feira |
| Lista de diários | 42 | 57 (52 em rodízio) |
| Lista de semanais | — | 12 |
| Conquistas | 54 famílias, 237 níveis | 59 famílias, 259 níveis (4º e 5º herói, Eventos, Reinos Secretos, semanais) |
| Pagamento | ouro, gemas, cristal ou manual, conforme o desafio; nunca XP | sempre ouro, pergaminhos dos 6 tipos e XP da conta |

- **Gemas saíram** dos desafios e das conquistas: cada abate já paga metade do ouro em gemas. Cristais, chaves e manuais que existiam nas conquistas continuam.
- **Saíram do rodízio** (`kRetired`), por não pedirem nada: 100 inimigos, 1 vitória, 1 melhoria, moedas do chão; e "vencer depois de renascer", que premiava morrer.
- O sorteio acontece na virada do dia, entre o que o perfil **pode** fazer, sem dois do mesmo tipo e sem repetir a véspera (do capítulo 2 em diante). Fica gravado: abrir um capítulo no meio do dia não troca os desafios.

## Três abas: Diários, Semanais e Conquistas

Pedido do usuário (27/12/2026): os desafios da semana ficavam no fim da aba diária e agora têm a deles, com o contador próprio.

- "Resgatar Tudo" paga só o que a aba mostra: a ação 4 deixou de incluir os semanais, e a 7 (`claim_all_weekly`) é a da semana.
- O contador vermelho foi para o canto da aba, para as três caberem em 360 px sem diminuir a letra. "Semanais" foi traduzido nas 16 línguas; em português, "Diárias" virou "Diários".

![As abas Diários e Semanais, no jogo](images/challenges-tabs.jpg)

## Defeitos corrigidos

- **"Evolução de Herói" era impossível:** nada avisava os desafios quando um herói subia (`record_hero_growth` não tinha chamador). No dia em que ele caía, o bônus também ficava impossível.
- **"Reforço de um clique" contava 1**, quaisquer que fossem os níveis. Agora conta os níveis.
- O ponto vermelho da aba não acendia ao cumprir desafio de melhoria, fusão, reciclagem, talento ou ganhos parados.
- A página de Atividades mostrava o ícone do Manual do Herói no lugar do XP (`it_104.webp` é o do XP).

## Quanto paga

Régua: **os cinco de um dia pagam perto de um nível em cada uma das seis peças.** O pergaminho era o gargalo: no nível 40, um nível custa 100.000 de ouro e 31 pergaminhos do tipo da peça, e um diário pagava 1 ou 2 de cada.

`training_pack` (`challenges.h`), com o capítulo mais avançado (até 150):

| | Rápido | Médio | Difícil |
|---|---|---|---|
| Ouro | 15.000 + 3.000 por capítulo | ×1,25 | ×1,5 |
| Pergaminhos de cada tipo | 2 + capítulo/10 | ×1,5 | ×2 |
| XP | 620 + 124 por capítulo (perto de uma vitória) | ×1,5 | ×2 |

Difícil dá mais 1 cristal; o bônus do dia paga um "médio", 2 cristais e 1 chave divina; cada semanal paga 4 vezes, de 2 a 3 cristais e 1 chave. Ganhos parados, ouro diário e herói mantêm os 300 manuais. Exemplo no capítulo 13: diário rápido 51.000 de ouro, 18 pergaminhos, 2.108 de XP.

**Antes do capítulo 11 paga menos** (`v3.2.0-lab-first11`): o ouro começa em um sexto e o XP na metade, e sobem até o valor cheio. Capítulo 1: 2.500 de ouro e 310 de XP; 5: 13.500 e 780; 11: 45.000 e 1.860.

Nas conquistas, os cristais e chaves de cada nível dizem a dificuldade (0 a 4): ouro 1, 3, 20, 150 e 400 mil; pergaminhos 1, 1, 4, 15 e 30 de cada; XP 50, 150, 1.000, 12.000 e 30.000. Níveis já resgatados não pagam de novo.

### O começo rápido demais

Na `first10`, o usuário começou do zero, venceu um capítulo, juntou quase 500 mil de ouro e chegou ao nível 8 (27/12/2026). Uma vitória cumpre umas dez conquistas fáceis de uma vez, e elas pagavam 5 a 20 mil cada. Simulação dos desafios e conquistas (uma vitória no capítulo 1; depois 50 baús simples, 12 fusões, 30 melhorias): de 221 mil de ouro e 11,6 mil de XP para **41 mil e 2,4 mil**. O resto dos 500 mil não foi identificado; as conquistas sem levar golpe (60 mil, agora 20 mil) e a troca de gemas por ouro na Loja são suspeitas.

## A partir de que capítulo

Um desafio só entra se o botão dele existe (`set_local_opening_functions`): Loja e equipamento no 2, ganhos parados no 3, Pactos no 5, herói no 6, Atividades no 7. "3 vezes em Eventos" só no 15: antes disso, em dia sem Boss Infinito, só há 2 entradas.

## Save

`challenges_state.json` passa para a versão 2: `DailyIds`, `WeekDay`, `WeeklyIds`, `WeeklyProgress`, `WeeklyClaimed`; 5 diários, 46 contadores, 5 heróis, 59 conquistas. A versão 1 é lida: o dia segue com os três desafios que tinha, com o progresso, e ganha dois. `BackupStore.java` valida as duas. **Voltar para um APK anterior** com o save novo pausa os desafios, e backups novos são recusados por APKs antigos.

## Validação

- `challenges_test` **executado** no emulador: cada desafio diário chega ao fim pelo evento que ele nomeia; um ano de sorteios em 10 pontos do jogo; pagamentos; semana; save 1 e 2. `BackupStoreTest` passou.
- **No jogo (BlueStacks, cópia de teste, 27/12/2026):** migração de um save da versão 1; melhorar (1 nível) e reforço de um clique (15 níveis) contaram 16; herói subiu e contou; Baiacu contou como Evento; resgate de um diário e de um semanal com ouro, pergaminhos, XP, cristal e chave iguais aos da tela; a conta subiu do nível 20 para o 21 com o XP; bônus com 4 de 5, "Resgatar Tudo" (4 diários, bônus e 2 semanais; os 4 diários contaram no semanal "Resgate 18") e 12 níveis de conquistas de uma vez.
- `test_first_hero.py` (Mago) e `test_heroes.py` (os cinco) passaram na cópia final. Uma rodada antes do `test_heroes.py`, só com três heróis e com o aviso de versão nova por cima, falhou ao obter o herói; dispensado o aviso e com os cinco, passou. Qual dos dois causou não foi separado.
- O equilíbrio da `first11` só foi visto no teste automático e na simulação, não no jogo.
- Página nos 16 idiomas no navegador, sem texto cortado. Só português e inglês foram revisados por quem lê a língua.
- Vitória de verdade no Capítulo 1: contou 104 abates, 1 vitória e 1 sem renascer, no dia e na semana.
- **Três abas, no jogo (BlueStacks, cópia de teste):** o resgate da aba diária pagou os 5 e o bônus e não tocou nos semanais; o da semanal pagou os 2 prontos. As 16 línguas medidas no navegador a 360 px, sem sobra.
- **Não visto no jogo:** Boss Infinito, Desafio Diário e Reino Secreto contando; virada de dia e de semana; celular de verdade.
