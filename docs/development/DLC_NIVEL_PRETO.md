# DLC Nível Primordial (antes "Nível Preto"): estudo de viabilidade e plano

Estudo de 24/12/2026 sobre a proposta "DLC Nível Preto: poderes das armas", de Ângelo. **A implementação está em [PRIMORDIAL](../testing/PRIMORDIAL.md) e vale sobre este plano**: ela usa um estado por arma, mantém a qualidade 15 (a alternativa que este estudo tinha descartado, sem as mudanças em telas, cores e fusão que a 16 exigiria), traz condições de carga menores e juntou as fases. A sonda foi removida. Toda evidência aqui é estática: tabelas e disassembly do cliente 1.9.1 (`libil2cpp.stripes.so`). Cinco agentes estudaram uma frente cada, um sexto tentou refutar o rascunho, e os pontos decisivos foram conferidos de novo no código.

Rótulos: **[código]** = lido no disassembly, na tabela ou no bridge. **[hipótese]** = precisa de prova no aparelho.

## Resultado

Dá para fazer. O nível preto, a moldura, o botão e a carga têm caminho claro. Dos oito poderes, seis saem com rotinas de dano e de estado que o jogo já tem. O Ciclone de Ferro e a Nevasca Sem Fim precisam de investigação ou de uma versão simplificada.

| Parte | Viabilidade | Maior dúvida |
|---|---|---|
| Nível preto só para armas | Alta | Clonar a linha de atributos sem falhar em alguma tela |
| Fusão em tela HTML própria | Alta, mas maior que o previsto | Cobrir todas as entradas e receitas da tela original |
| Backup | Alta | Versões antigas não abrem o save novo |
| Moldura preta e dourada | Média | São três métodos de desenho, não um |
| Botão na partida | Média | Arraste que começa no botão pode mover o herói |
| Carga por abates e por golpes | Alta | Valores precisam de medição |
| Efeito mecânico dos poderes | Alta em 6, incerta em 2 | Cadência da Nevasca e projéteis do Ciclone |
| Efeito visual dos poderes | Não estudado a fundo | Quais efeitos prontos podem ser instanciados |

## Decisões já tomadas

- Cinzas mata todos os inimigos vivos já carregados, na tela ou não, **menos o chefe** (revoga a decisão anterior).
- Era do Gelo reduz a velocidade em **99%**, não em 50%.
- **Toda** a fusão ganha uma tela HTML própria, não só a do preto.
- No preto, as oito armas têm o **mesmo ataque**: 11.416.
- O nível se chama **Primordial** (24/12). Neste estudo, "preto" é o nome de trabalho do mesmo nível.
- O poder é o **especial da arma** e precisa ser merecido: nas quatro armas de combo, a carga exige **combo sem quebrar**. Somar golpes na partida foi descartado.
- A receita do preto usa a arma vermelha +4 e **três** cópias vermelhas da mesma arma (eram cinco até 25/12/2026).

## 1. Nível preto

### Desenho recomendado: qualidade 16 real, só para as oito armas

1. **Atributos.** Hook em `EquipManager.GetEquipCfgByIdAndLvAndQuality` (`0x2c2ba7c`), usado por mais de 40 pontos do jogo. Para qualidade 16 e id 1001–1008, devolver um clone da linha 15 do mesmo nível (`EquipCfg.Clone`, `0x2c2a79c`), com os valores do preto e **`quality` gravada como 16**, guardado em cache por GC handle. `Clone` é uma cópia simples: sem essa gravação, a arma aparece como vermelha +4 em todas as telas. Os campos são escritos pela API de campos do IL2CPP, não por offset. Para os outros ids, seguir o original, que devolve nulo. **[código]** O prólogo é `ff4301d1 f70b00f9 f65702a9 f44f03a9`, sem instrução relativa ao PC.
2. **Tabela geral.** Acrescentar em memória a linha 16 de `EquipQualityCfg` (limite 300). Ela é necessária: `UpdateEquipRedPoint` (`0x2c33508`) e `GetBreakEquipReturn` (`0x2c37ee8`) lançam exceção se a linha faltar. **[código]**
3. **Armaduras e anéis.** Com a linha 16, `CheckCompound` (`0x2c36858`) passaria a tratar qualquer peça 15 como fundível, porque a receita é por qualidade, não por peça. A solução é trocar, em memória, o tipo da receita da linha 15 de `[1,11,1]` para `[0,11,1]`. `CheckCompound` e os três filtros da tela de fusão (`0x12f7a9c`, `0x12f9800`, `0x12fa3b0`) respondem "não" quando o tipo não é 1 nem 2. **[código]** O bridge também recusa esse tipo em `local_compound_equip`. Hoje ninguém usa a receita da linha 15, porque não existe nível seguinte.
4. **Entradas da tela de fusão.** Toda a fusão passa para uma tela HTML própria (decisão de 24/12), então a tela original deixa de abrir. As duas entradas precisam ser desviadas: `UIEquipTips.OnClickCompound` (`0x15b0a58`) e `UICompoundEquipTips.OnClickCompoundEquipItem` (`0x12f9c18`), além da aba de fusão, cuja entrada falta mapear. Se alguma ficar de fora, `UpdateCompoundList` (`0x12f8530`) lança exceção ao pedir os atributos 16 de uma armadura. **[código]**
5. **Limite 15 fixo.** `GetQualityMaxLevel` (`0x2c354bc`) limita a qualidade a 15. Não atrapalha: o teto continua 300.

O formato de `cost` é `[tipo, qualidade do material, quantidade]`: tipo 1 pede a mesma arma, tipo 2 pede a mesma parte ([FUSION_1_9_1_V102](../../analysis/native/FUSION_1_9_1_V102.md)).

**Reserva:** não criar a linha 16. As entradas da fusão ficariam seguras sozinhas, mas seria preciso proteger cada ponto que lê a linha da arma preta (`UpdateEquipRedPoint`, `GetBreakEquipReturn`, `GetEquipLevelLimit` e talvez outros).

**Alternativa descartada:** manter a qualidade 15 e marcar o preto num arquivo por UID. O save abriria em versões antigas, mas várias telas recebem só id, nível e qualidade, sem UID, e não saberiam que a arma é preta.

### Fusão

A tela original e `ET.EquipHelper.CompoundEquip` aceitam no máximo dois materiais. A **tela HTML própria** cobre todas as fusões, no `WebView` que já existe: receitas normais, "Unir tudo" e o preto. A transação reaproveita snapshot, journal e rollback de `local_compound_equip`, estendidos para cinco UIDs. Bloquear cópias equipadas e mostrar a lista antes de confirmar.

### Outros pontos do código

- `fusion_batch_plan.h:21` recusa o plano inteiro se houver uma peça acima de 15. Sem correção, uma arma preta na bolsa quebra o "Unir tudo".
- `SceneDataManager.GetQualityColor` (`0x277dc78`) lança exceção se a qualidade passar do tamanho da lista de cores, e `UIEquipTips.UpdateTips` passa a qualidade real da arma. **[código]** O tamanho da lista não foi lido. Tratar como obrigatório um hook que devolva a cor da 15, ou uma cor própria, quando receber 16.
- `GetOwnEquipsSortByQuality` (`0x2c38464`) aceita a 16: cria a lista que faltar. **[código]** Conferir o efeito no "Unir tudo" original.
- Reciclagem do preto: devolução ainda não definida. Até decidir, bloquear.

### Backup

- `BackupCatalog.QUALITY` termina em `{15,300}`; o validador recusa a 16. Acrescentar `{16,300}` só para as oito armas, no gerador `build_backup_catalog.py`.
- `make_god_save.py` usa a maior qualidade do catálogo em todas as 38 peças. Fixar 15 nas armaduras e anéis.
- A v2.6.1 recusa um backup com arma preta. Instalar a v2.6.1 por cima de um save com arma preta é pior: a consulta de atributos devolve nulo e pode travar a tela. Avisar nas notas da versão.

## 2. Números

Os valores da proposta conferem com as tabelas: 6.333 e 7.529 no vermelho +4; bônus de 25%, 35% e 45%. Os valores 6.677 e 7.873 supõem uma linha 16 com base 398 e ganho por nível 21 (comum) ou 25 (divina).

### Custo com cinco cópias

A proposta calculou o preto com uma cópia. Refeito por simulação do Baú de Armas com a receita oficial (uma vermelha básica consome 20 armas roxas, 4 delas da própria arma):

| Sorteios médios | Vermelho +4 | Preto com 1 cópia | Preto com 5 cópias | Gemas no x10, com 5 cópias |
|---|---:|---:|---:|---:|
| Arma comum | 460 | 550 | **910** | 200 mil |
| Arma divina | 4.800 | 5.900 | **10.300** | 2,3 milhões |

Cinco cópias dobram o custo do vermelho +4. A arma comum custa mais do que a proposta previa (~300) porque as fusões também gastam roxas de qualquer arma. A simulação só conta esse baú, desde uma bolsa vazia.

**Em 25/12 o usuário mudou a receita para três cópias.** Por interpolação da tabela, não simulado: cerca de 730 sorteios na arma comum e 8.100 na divina.

### Ataque igual no preto

| Arma no preto | Base | Bônus total | Ataque | Diferença para a divina |
|---|---:|---:|---:|---:|
| Divinas | 7.873 | +45% | 11.416 | — |
| Varinha Gelada e Arco de Chamas | 6.919 | +35% e mais +30% | 11.416 | 0 |
| Bumerangue de Ferro | 7.365 | +25% e mais +30% | 11.416 | 0 |

O +30% já existe como buff `2000105` e nenhuma peça o usa. Cada linha de atributos aceita um só buff, então o que falta para igualar entra na base. O arredondamento pode deixar 1 ponto de diferença. O ataque não mede dano por segundo: a ordem real só sai em partida.

## 3. Carga

- **O combo conta golpes, não abates.** `DeductEnemyHp` chama `MultiKillManager.Kill` sempre que o golpe vem com `mainAttack` ligado, mesmo sem matar. **[código]**
- **O combo zera depois de 2 segundos sem acertar** (a partir de 20 golpes; antes, de 3 a 5 s). Levar dano não zera. **[código]**
- O combo não sobe em atividades de alguns tipos, e um buff pode fazê-lo subir mais de um por golpe. **[código]**

**Regra decidida:** quebrar o combo zera a carga; um poder já pronto continua pronto. Quatro armas seguem carregando por abates, como na proposta. **Revista em 02/01/2027:** barra única para as oito ([PRIMORDIAL_BALANCE](PRIMORDIAL_BALANCE.md#carga-desigual-02012027)).

**A resolver com a sonda:** o relógio do combo corre também quando não há inimigo por perto. **[código]** Um trecho vazio de 2 segundos quebraria o combo sem erro do jogador. Proposta: o bridge mantém o próprio contador de combo, com os mesmos tempos do jogo, e para o relógio enquanto não houver inimigo vivo na tela. Os limites (300, 600 e 1.000) serão ajustados pelo maior combo medido em partidas reais. O contador usa `deduct_enemy_hp_hook`, já instalado, com `mainAttack` ligado. Os abates usam `kill_enemy_hook`, também já instalado.

Os limites da proposta (35 a 80 abates, 300 a 1.000 golpes) ficam como ponto de partida. Não foi possível confirmar os ~107 inimigos do Capítulo 1: a quantidade é sorteada na partida. A telemetria existente (`KINJA_TELEMETRY`) registra os abates; falta acrescentar os golpes.

**O poder não se recarrega sozinho** se o dano for aplicado pelo bridge: ele chama `DeductEnemyHp` com `mainAttack` desligado, e os golpes não contam. Para os abates, guardar a identificação de cada inimigo morto pelo poder e ignorá-la em `kill_enemy_hook`, que já recebe `enemyInstanceId`. Uma marca de tempo não serve: `RecordKillMonster` é assíncrono e tem um caminho que espera 500 ms antes de avisar o abate. **[código]**

Na tabela `SkillEditorCfg`, os ataques principais das oito armas são do tipo que liga `mainAttack`. A sonda deve confirmar arma por arma.

## 4. Os oito poderes

Quase todos usam uma mesma peça, feita uma vez:

- listar inimigos atacáveis: `GetWidgetGosByWidgetSubType(25, true, lista, false)` (`0x26a08f8`). O tipo 25 se chama `BeAtkTrap`, mas inclui monstros e chefes nas 60 fases amostradas;
- ler o ATQ: `HeroManager.GetCurrentHeroProperty`, propriedade 1 (`0x296f30c`);
- aplicar o dano: `FightCalc.CalcDeductedHp` (`0x27c9cc0`) e `FightDataManager.DeductEnemyHp` (`0x27c9d4c`);
- mudar o dano causado ou recebido por alguns segundos: os dois hooks de dano dos Pactos já fazem isso.

É melhor aplicar o dano pelo bridge do que ligar habilidades nativas (`FollowSkillManager`, finalizadores 5101–5105): elas soltam projéteis que acertam depois e não dizem de qual poder vieram.

| Poder | Como fazer | Custo | Falta provar |
|---|---|---|---|
| **Cinzas** | Laço próprio na lista de inimigos, pulando `IsBoss`: `DeductEnemyHp` com 2× a vida restante, como faz `KillAllEnemy` (`0x26a34a4`), que não serve porque inclui o chefe | Baixo | Quantos inimigos carregados estão fora da tela |
| **Julgamento de Thor** | Dez golpes de 250% no inimigo com mais vida; atordoamento por buff de inimigo | Baixo | Buffs prontos duram 0,8 ou 1 s; 2 s pede reaplicar |
| **Chuva de Fogo** | Dano em pulsos por 4 s nos inimigos da lista; queimadura pelo buff 1000 | Baixo | Efeito visual |
| **Colheita de Almas** | Um golpe de 800%, cura por `RecoverPlayerHp` (`0x27cba10`) e limpeza de projéteis | Médio | Como apagar projéteis com segurança |
| **Era do Gelo** | Buff de inimigo tipo 3 por 5 s; dobro de dano pelo hook existente | Médio | O buff 1200 reduz a velocidade em 50% (valor 5000); clonar a linha com 9900 para 99%. Se o ataque do inimigo também para |
| **Noite Eterna** | Doze ataques por pulso em alvos variados; metade do dano recebido pelo hook existente | Médio | Morcegos visíveis; a habilidade nativa 7001 chama no máximo 3 |
| **Ciclone de Ferro** | Dano por segundo em inimigos próximos e limpeza de projéteis em volta | Médio a alto | Bumerangues girando e projéteis |
| **Nevasca Sem Fim** | Não há buff de cadência pronto. Versão simples: por 6 s, golpes da arma valem 3× | Alto; versão simples, baixo | Onde a arma lê o intervalo de tiro |

Pontos a ajustar na proposta:

- **Noite Eterna** não diz quantas vezes cada morcego ataca. Com um ataque por segundo daria 14.400% do ATQ, muito acima dos outros. Sugestão: total de 3.600% (12 morcegos, dois ataques cada).
- **Chuva de Fogo** não diz se os 3.000% são por inimigo ou divididos. **Ciclone** não diz quantos bumerangues são.
- **Era do Gelo:** no caminho lido não há imunidade de chefe. O bridge precisa pular o chefe.
- **Pactos:** o dano dos poderes passa pelos multiplicadores dos Pactos. Blindados não salva ninguém do Cinzas (2 × 0,70 = 1,4× a vida). Os abates do poder podem encher a Fúria de uma vez; sugestão: não contar.

## 5. Botão

- O jogo ignora toques que comecem sobre um collider na camada "UI" (`InputManager.InputProcess`, `0x2805dfc`). O botão precisa de `BoxCollider` e dessa camada. **[código]**
- **Arraste a partir do botão:** `InputManager` deixa passar o arraste, mas `PlayerCtrl.ProcessRequest` (`0x2721534`) só move o herói se tiver recebido o toque inicial (`_onButtonDown`), e o tratamento de soltar o dedo é vazio. O herói não deve se mover. **[código]** A sonda confirma no aparelho e traz uma trava como plano B.
- Criação em `UIFightPanel.DoOpen` (hook existente), só com arma preta. A arma vem de `GetWearEquipInfoByPart` (`0x2c370e0`).
- Clique pelo `OnClickPauseFight`, já com hook, separado pelo nome do objeto. Assim não há hook novo para o toque.
- Anel com sprite preenchido (`set_fillAmount`, `0x141fdac`), atualizado quando a carga muda. Poderes com duração precisam de um pulso por quadro: `UIFightPanel.DoUpdate` (`0x27b74dc`), por trampoline.
- A carga zera em `EnterFight`. Em pausa, morte ou escolha de habilidade, o botão não responde.
- As telas de luta das Atividades não herdam de `UIFightPanel`; cada uma exigiria um botão próprio.

**Modos:** primeira versão só na campanha; desde 26/12/2026, a pedido do usuário, em todos ([PRIMORDIAL](../testing/PRIMORDIAL.md#modos)). O motivo da restrição era a recompensa. No Sushi de Baiacu, o ouro por abate não tem teto. No Boss Infinito e nos Reinos, os outros poderes ainda facilitariam baús e estrelas.

## 6. Moldura e nome

- O fundo é escolhido como `S_quality_<1 a 6>` em três versões de `EquipItem.UpdateItem` (`0x2c312b0`, `0x2c306a0`, `0x2c2f124`). As três aceitam trampoline. Depois do original, se a arma for preta, esconder `imgIconBg` e mostrar um `UITexture` no mesmo lugar. As células são reaproveitadas, então a moldura precisa ser desligada nas outras peças.
- A arte de 2048 × 2048 deve virar 256 × 256 com cantos transparentes (~256 KB de memória, contra ~16 MB). **O arquivo não está no repositório nem em Downloads.**
- O nome vem da chave `e_quality_16` nos 16 idiomas (`GetEquipQualityDesc`, `0x2c36f18`), com a cor no próprio texto. O vermelho se chama "Mítico" no jogo; "Preto" seria o primeiro nível com nome de cor.

## 7. Plano por fases

Cada fase termina numa build de laboratório testada por Ângelo. A seguinte só começa depois disso.

1. **Sonda** (código pronto, removida depois da primeira captura). Sem mudar o jogo: registrar golpes e abates por partida, inimigos na lista e distância até o herói, golpes por arma e avisos de abate. Incluir um botão provisório, sem poder, para testar toque e arraste. *Decide: limites de carga, alcance do Cinzas e plano B do toque.*
2. **Nível preto.** Linha 16, cor da qualidade, trava das armaduras, "Unir tudo", Backup e god save. A arma preta entra por save de teste. A tela HTML de fusão só chega na fase 3; até lá, as duas entradas da tela original ficam com uma trava provisória para peças 15 e 16, senão uma armadura vermelha +4 causa a exceção. *Pronto quando: ataque certo; detalhe, fusão, "Unir tudo" e reciclagem abrem com armadura, anel e arma no vermelho +4 e com a arma preta; e o save sobrevive a reinício e a exportar/importar.*
3. **Fusão, moldura e nome.** Tela HTML para toda a fusão, com cinco cópias no preto, fundo novo e 16 idiomas.
4. **Botão, carga e Cinzas.** O primeiro poder completo, por ser o de menor custo.
5. **Poderes de dano:** Julgamento, Chuva, Colheita e Era do Gelo.
6. **Poderes difíceis:** Noite Eterna, Ciclone e Nevasca, com a versão simples como reserva.
7. **Equilíbrio.** Medir dano por segundo das oito armas e ajustar ataque, dano e carga.

## 8. Decisões

Em 24/12 o usuário delegou as decisões. Cinco cópias; relógio do combo parado sem inimigo na tela; só campanha (revisto em 26/12: todos os modos); reciclagem sem mudança. Falta a arte da moldura em 2048 × 2048.
