# Robin, o Arqueiro do Bosque (herói 4004)

Quarto herói do jogo. Não é arte nova: é um personagem que os desenvolvedores terminaram e cortaram. O APK 1.9.1 ainda traz a malha e as texturas `cat_robin`, a linha 1003 de `HeroShow` (林克), câmeras de tela próprias (`HeroLinKe…`, `LinKe…`) e o ícone ilustrado `linke`. Faltavam os prefabs, a linha de `HeroCfg`, as habilidades, os textos e o cartão.

![Robin no jogo](images/hero-robin.jpg)

## O que ele faz

| Estrela | Talento | Efeito |
|---|---|---|
| 1 | Rajada de Flechas | 3 flechas a cada 5 s, 120% do ataque cada |
| 2 | Aprimoramento de ataque | ATQ do herói +20% (buff original 20300101) |
| 3 | Aljava Cheia | 5 flechas |
| 4 | Olho de Gavião | Quanto mais longe do inimigo, maior o dano (cópia do buff 44) |
| 5 | Pontas de Aço | Dano da rajada +100% (240% por flecha) |
| 6 | Na Mosca | Dano crítico +30% |
| 7 | Aljava Cheia II | 7 flechas |
| 8 | Mestre Arqueiro | Rajada a cada 3 s |

Níveis 20/40/60/80/100: velocidade de ataque +20%, ATQ +20%, taxa crítica +10%, HP +20% e, para **todos** os heróis, velocidade de ataque +10%.

- Atributos, custos de nível, de estrela e de liberação (80 fragmentos) são os do herói 4003.
- Fragmento: item 704004. Vem das vitórias, pela regra que já existia: quem já tem os três heróis originais passa a juntar os dele (5 por vitória, 16 vitórias para liberar); depois, vão para o herói selecionado.
- O equilíbrio foi calculado no papel, comparando com 1001 e 4003. **Não foi medido em partidas normais.**

## Como funciona

| Parte | Arquivo |
|---|---|
| Linhas de tabela e textos nas 16 línguas | `tools/assets/make_robin_data.py` → `offline/native/robin_data.h` |
| Malha e texturas | `tools/assets/make_robin_model.py` → `robin_model.bundle`, `robin_color.png`, `robin_light.png` |
| Cartão, fragmento e ícones | `tools/assets/make_robin_art.py` → `robin_card.png`, `robin_icons.png`, `offline/native/robin_icons.h` |
| Execução | `offline/native/extra_heroes_runtime.h` (até a `lab-hero3`, `robin_runtime.h`) |

1. **Dados.** Antes de o login ler heróis, cada linha vira um objeto original (`JsonConvert`) e entra nas tabelas em memória: o array de `ConfigDataManager._allCfgDic`, o dicionário estático da classe, `BuffCfgDto.Init`, `LanguageManager` e `HeroManager.InitCfgData`. Depois confere: 4 heróis, 8 talentos por grupo, nível máximo 100.
2. **Rajada.** O grupo de disparo `Weapon_1003_1` (arco) é clonado como `hero_star_skill_4004_1` a `_5`, só com outro ID e outra linha de `SkillEditorCfg`.
3. **Modelo.** O jogo não tem mais `set_bones` nem `set_boneWeights`. Por isso a malha é refeita fora do jogo para os 49 ossos do herói 1001 e, em execução, basta trocar `sharedMesh` e as texturas. Cauda e orelhas seguem os ossos equivalentes; chapéu e pena seguem a cabeça.
4. **Cartão.** O `heroItem4` da barra era um "???" decorativo, sem o componente `UIHeroItem`. Ele recebe o componente antes de a tela se montar.
5. **Ícones.** Saem de um atlas NGUI criado em execução. Um sprite reaproveitado recebe o atlas original de volta.

`effect_target` fica 0 nos talentos dele. Os heróis 4002 e 4003 usam 1 nas estrelas 5 e 8; pelo nome e pelo código parece valer para todos os heróis, o que faria outros dispararem as flechas. Isso não foi provado.

## Save de teste

`.local/saves/save-robin.kinjabak` (importar pela tela de Backup; **substitui o progresso atual**): Robin bloqueado com 1800 fragmentos, o bastante para liberar e chegar a 8 estrelas, moedas e item de nível, equipamentos no máximo com o Arco de Chamas equipado, e os 150 capítulos abertos. Só para builds com o Robin. Aceito pelo `BackupStore.decode` de produção; importado pelo usuário na `v3.1.0-lab-hero3` (o perfil "Save Robin" foi visto no jogo dele). Com esse equipamento, não serve para julgar o equilíbrio. O comando está no topo de `tools/saves/make_god_save.py`.

## Se algo falhar

O login nunca é bloqueado. Se os dados não entrarem, a sessão abre sem o Robin e com o 1001 selecionado; o save no disco não muda, e as ações de herói se recusam a gravar enquanto os dois diferem. Se só o modelo falhar, ele aparece com o visual do 1001. Para testar: `build-native.ps1 -ExtraHeroesOff`. Esse teste cobre só a recusa antes de qualquer mudança; uma falha no meio da entrada nas tabelas foi vista depois, com o Mago ([HERO_MAGE](HERO_MAGE.md)): o login seguiu.

## Validação (26/12/2026)

**Visto no BlueStacks**, pacote isolado `com.habby.kinjarun.offline.qa.heroes`:

- cartão, tela, tom cinza de bloqueado, fragmento, oito ícones, textos em português e níveis;
- obter (1800→1720 fragmentos), selecionar, um nível, estrelas de 1 a 8 com os gastos gravados, e tudo mantido após reinstalar e reiniciar;
- Home e partida: corrida, pulo, queda, dano, rajada de 3 flechas (estrela 1–2) e de 7 (estrela 8);
- login sem os dados dele, com ele equipado no save: abriu com o 1001 e, na versão seguinte, o Robin voltou selecionado.
- capítulo 1 inteiro com ele, em piloto automático e na variante de teste que aumenta o dano: uma derrota no chefe (onda 2/4) e uma vitória (chefe morto, tela de resultado com ele); as duas pagaram e voltaram à Home;
- com o Arco de Chamas equipado: arma na mão dele na tela e na corrida, tiro do arco e rajada de 7 saindo juntos, sem se misturar;
- ATQ na tela igual à conta com o talento 2: (10 + 15×33) × 1,2 = 606 no nível 34.
- vitória com ele ainda bloqueado e os outros três liberados: `Victory hero fragments hero=4004 … count=5`, ícone do fragmento na tela de resultado e saldo 1800→1805 mantido após reiniciar.

**Testes de host:** os 18 passaram, com os C++ executados no emulador. Novos: backup com o 4004, destino dos fragmentos e linhas geradas (`robin_data`).

## Crash ao mexer no herói (corrigido na `v3.1.0-lab-hero2`)

Relato do usuário com a `v3.1.0-lab-hero1`: o jogo fecha enquanto ele mexe no personagem. Não houve registro do aparelho dele.

**Defeito encontrado.** Para devolver o atlas original a um sprite, o gancho chamava `UISprite.set_atlas` (`0x16ed320`). Esse método limpa o nome e chama `set_spriteName` de novo com o nome antigo (`0x16ed5d4`), ou seja, entra outra vez no mesmo gancho. A chamada interna apagava do `std::map` o registro que a externa ainda usava: liberação dupla de memória. Também devolvia o nosso atlas ao sprite, e os ícones do herói seguinte sumiam.

**Correção.** A chamada interna vai direto para o jogo (`switching_atlas`), e o registro sai do mapa antes de chamar o jogo.

| No BlueStacks, com o mesmo roteiro (estrelas do Robin ↔ do 4002, 7 vezes) | Código antigo | Corrigido |
|---|---|---|
| Ícones de estrela e fragmento do 4002 | somem na primeira troca | aparecem sempre |
| Jogo | não fechou | não fechou |

Também visto na versão corrigida: fragmento do 4003 após 6 trocas, níveis, estrelas até a 6ª, seleção, Equipamento e entrada na partida.

**Limite:** o fechamento em si não foi reproduzido. A liberação dupla explica o relato, mas não foi provada. Na `v3.1.0-lab-hero3` o usuário não relatou novo fechamento.

## Aprovação do usuário (26/12/2026, `v3.1.0-lab-hero3`)

O usuário fez "quase todos os testes" e considerou o Robin pronto, sem detalhar item por item. No registro do BlueStacks dele, a parte que ainda existia mostra: tela de heróis aberta várias vezes, uma vitória no capítulo 4 (92 de 92 inimigos, chefe morto; o registro não diz qual herói) e nenhum fechamento do jogo. Nessa vitória nenhum herói podia mais receber fragmentos, ou seja, os quatro já estavam no máximo, inclusive o Robin.

**Não confirmado item por item** (o agente não testou, e o relato do usuário é geral):

- celular físico;
- outras línguas na tela (as traduções não foram revisadas por falantes);
- efeito medido dos talentos 4, 5 e 6 e dos bônus de nível em combate, e o equilíbrio;
- as outras sete armas na mão dele, especial Celestial, Pactos, eventos e Reinos;
- exportar e importar backup pela tela.

## Limites conhecidos

- **Backup:** versões até a v3.1.0 recusam um backup que tenha o Robin ou os fragmentos dele. Instalar uma versão antiga por cima de um save com ele também não é seguro.
- "Caminho do Herói" (Conquistas) continua com três heróis; vitórias com o Robin não contam ali.
- **Vitória contada como derrota** (traçado de 79 inimigos) e **corrida presa** no começo: não eram do Robin nem da variante de dano. A partida entrava com a pista de outro capítulo quando se trocava de capítulo depressa na Home. Causa e correção em [CHAPTER_TRACK_V3_1](CHAPTER_TRACK_V3_1.md); a correção entrou na `v3.1.0-lab-hero2`.
