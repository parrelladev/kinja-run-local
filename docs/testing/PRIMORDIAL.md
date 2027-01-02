# Nível Celestial (antes Primordial) e especiais das armas

**Nome.** Desde 26/12/2026 o jogador vê "Celestial" (天界, Himmlisch, Céleste, Surgawi, Göksel... nas 16 línguas, em `primordial_i18n.js`) e tons perolados no lugar do dourado. As janelas de fusão e de níveis usam o azul e o cinza-azulado da tela de equipamentos do jogo, com painéis perolados só no que é do Celestial. No código, nos arquivos, no save (`primordial_state.json`) e no resto deste relatório o nível continua "Primordial"; saves antigos valem sem mudança. As traduções não foram revisadas por falantes. Nome e cores novos vistos só no navegador (janela de fusão e níveis); no jogo, ainda não.

**Validação: fusão, moldura, botão, carga e os oito especiais vistos no jogo, no BlueStacks (Android 13, ARM64 traduzido), em 24 e 25/12/2026.** Também testado pelo usuário em celular físico (relato de 25/12/2026, sem detalhes por item). Build de laboratório: `v2.6.1-lab-primordial9`. Estudo e números de origem: [DLC_NIVEL_PRETO](../development/DLC_NIVEL_PRETO.md). Dano: [PRIMORDIAL_BALANCE](../development/PRIMORDIAL_BALANCE.md). Como as animações são feitas: [PRIMORDIAL_ANIMATIONS](../development/PRIMORDIAL_ANIMATIONS.md).

Código: `offline/native/primordial.h` (regras puras), `offline/native/primordial_runtime.h` (jogo), `offline/assets/ui/primordial.html` (fusão, níveis e especial: campo `view` = `fuse`, `guide` ou `special`). Arte: `tools/assets/make_primordial_art.py`, com as fontes do jogo em `tools/assets/fusion_sources/`.

## Como funciona

- **Evoluir.** Na tela de fusão original ("Criar", na aba Equipamento). As armas vermelhas +4 com três cópias prontas vão para o topo da lista, sem cadeado; o toque nelas abre a janela "Fusão Primordial", com o antes, o depois, o especial e as cópias. As vermelhas +4 sem cópias suficientes seguem com cadeado no lugar de sempre, mas o toque também abre a janela e mostra quantas faltam. Ela consome três cópias vermelhas (qualidade 11), fora de uso, da mesma arma, começando pelas de menor nível. O estado é por arma (id), não por peça: qualquer vermelha +4 daquela arma passa a valer como Primordial. "Unir tudo" usa as mesmas cópias vermelhas para fazer +1: quem quer o Primordial precisa guardá-las.
- **Animação da fusão.** Depois de gravar o save, `play_fusion` entrega a `EquipManager.OnGetCompoundEquip` uma `G2C_CompoundEquip` com a arma e as três cópias (a tela tem três lugares). O jogo abre `UICompoundEquipResult` com a animação, os sons e o resgate originais. Se isso falhar, a janela "Fusão Primordial" continua aberta e mostra o resultado.
- **Fundo.** `prim_frame.png` é a arte cristal colorida do usuário (`fusion_sources/prim_piece_art.png`, desde 26/12/2026; antes, a `quality_6` do jogo em preto e dourado), reduzida por `make_primordial_art.py` para 240×240 com as margens do atlas da `quality_6` em dobro. A arte em tamanho original (1854×2120, sem margens) não pode ir direto para `assets/ui`: sairia maior que as outras peças e deformada; foi assim nas builds `v3.0.0-lab-summary1` e `summary2`. No tamanho do widget original, cai nos mesmos pixels do fundo vermelho. Entra no lugar do fundo na bolsa, na arma vestida, nos detalhes e na fusão, sem o "4"; o losango do canto usa o `quality_part4` (roxo; até 26/12/2026, o dourado `quality_part5`) do jogo, e as asas douradas das armas divinas continuam. O jogo desenha peças com duas classes gêmeas, `EquipItem` (vestidas e fusão) e `EquipCollectItem` (bolsa e detalhes); cada `UpdateItem` termina em `PrepareEffect`, onde o fundo é trocado. O original só perde a imagem (`SetItemBg`): desligar o widget mata o toque da peça. A primeira versão usava uma moldura quadrada própria, trocada em 25/12/2026 por ficar maior que as outras peças.
- **Visual de divina nas comuns (26/12/2026).** Bumerangue de Ferro, Varinha Gelada e Arco de Chamas (`special` 0) ganham, ao virar Celestiais, o que as divinas têm sempre. As asas douradas do ícone e o brilho que passa são um efeito só do jogo, `UI_special1` (`UI_special_clip1` nas listas), que `PrepareEffect` cria quando `EquipCfg.special == 1`. `DivineLook` põe 1 só durante a chamada original e devolve 0: a linha é de todas as cópias da arma e a compra de baú a confere, então a categoria não muda. Na janela de detalhes, `draw_header` liga `specialToken`, com os enfeites e a etiqueta "Divino" (a etiqueta a pedido do usuário, depois da `lab-celestial1`). Ataque, baús, fusão e save iguais. As janelas em HTML não têm o efeito.
- **Cristal da placa (26/12/2026).** Atrás do nome do nível, toda arma Celestial mostrava o cristal vermelho do Mítico (`quality6`, sprite `equip_cheng`). `prim_plaque.png`, desenho próprio com a geometria das placas do jogo em tons perolados, entra no lugar dele. Se a imagem falhar, fica o vermelho. O nome da arma, que o jogo pinta na cor do nível, sai em lilás (`#d9c8ff`, `paint_name`) nos detalhes e no resultado da fusão Celestial; antes era o vermelho do Mítico.
- **Validação dos dois itens acima:** código conferido na desmontagem e nos prefabs da 1.9.1; compilado. Na `v3.0.0-lab-celestial1`, o usuário viu no jogo o cristal novo e os enfeites dourados na Varinha Gelada (capturas de 26/12/2026). A etiqueta "Divino" nas comuns e o nome em lilás ainda não foram vistos. Estão na `v3.0.0-lab-celestial3`, SHA-256 `1DB285387D8996CC9138DDDB13602D4062668FE9CD43FD6DD7734DD80471CF18`, conferida e não instalada. APK de teste `v3.0.0-lab-celestial1`, SHA-256 `32082C755BAEC1F8485FF34E5073A353EC36074782984BBAFBB62C8D3B2BFD9C`; certificado, `.so`, seeds e `assets/ui` conferidos; não instalado.
- **Janela da fusão.** O "Mítico +4" e as cópias usam a `quality_6` vermelha e o círculo `quality_add6` originais (`prim_mythic.png`, `prim_mythic_badge.png`), na mesma escala do Primordial, que aparece com a arte cristal aqui e na lista de níveis (`prim_tiles.png`). O cristal foi visto só no navegador. Na `v3.0.0-lab-summary3` o Mítico saiu por engano com a arte cristal.
- **Detalhes.** "Celestial" no lugar de "Mítico +4", com um "i" (`tips_1` do jogo) no canto da peça, que abre o especial e como carregá-lo. A habilidade é a última linha dos Atributos Mágicos em toda arma, de qualquer qualidade: cinza com o cadeado do jogo até ela virar Primordial, acesa com o check depois. É uma cópia de uma linha da lista, preenchida pelo próprio `EquipPropertyItem.UpdateItem` com qualidade 6, que o jogo não usa ali; o quadrado perolado e azul são os sprites `imgIcon6` e `imgIcon5` tingidos. A lista rola quando o texto passa do quadro (Julgamento, Era do Gelo, Noite Eterna e Colheita). Os textos existem em `kSkillText` e em `primordial.html`: mudar nos dois.
- **Níveis de fusão.** O "i" da tela "Criar" abre a lista de todos os níveis, do Primordial ao Superior, com material e nível máximo, e as oito armas, que mostram o especial ao toque. As receitas são as de `EquipQualityCfg` da 1.9.1, copiadas na tabela `LEVELS` da página. Desde a `v3.1.0-lab-hero3`, as oito aparecem sempre com a moldura Celestial, a pedido do usuário; antes, só as já fundidas, o que parecia erro. Visto no navegador, não no jogo.
- **Fechar janela HTML.** Um segundo toque durante os 0,23 s de saída contava como sair da Loja e levava à aba Batalha. `closeOverlayBack` agora ignora o fechamento repetido, em todas as janelas.
- **Save.** `offline_save/primordial_state.json` = `{"Version":1,"WeaponMask":0..255}` (bit = id − 1001). A arma continua com qualidade 15 em `seed_equipment.json`. Por isso não há linha 16, e as telas originais, "Unir tudo" e a reciclagem não mudaram. O arquivo entra no Backup; versões até a v2.6.1 recusam um backup que o tenha.
- **Ordem da gravação.** O estado é salvo antes de remover as cópias. Uma queda entre as duas gravações deixa a arma desperta sem consumir as cópias, nunca o contrário.
- **Ataque igual.** O dano dos golpes e do especial é multiplicado para as oito armas empatarem com o conjunto vermelho +4 no nível 300. Ataques totais lidos no jogo: 47.070 (1001), 49.161 (1002 e 1003), 54.331 (divinas). Fatores: ×1,180, ×1,130 e ×1,022, todos perto de 55.500. Com outras peças mais fracas, o empate é aproximado. O número de ataque mostrado nas telas do jogo não muda.
- **Botão.** Só existe com a arma Primordial equipada, em todos os modos (ver [Modos](#modos)); no capítulo 1, o tutorial, não aparece. Ícone da arma escurecido enquanto carrega, com o contador embaixo; cor normal e pulsando quando disponível. Tocado sem inimigo na tela, fica armado (mostra "...") e dispara no primeiro que aparecer. O contador zera a cada partida e a cada uso.
- **Combo.** Conta golpes diretos da arma. Quebra após 5 s sem acertar (3 s a partir de 10 golpes, 2 s a partir de 20). O relógio para sem inimigo na tela. Quebrar zera a carga, mas não tira um especial já disponível. Os números supõem cerca de 100 inimigos por partida (94, 107 e 121 nos registros antigos).
- Golpes e abates do próprio especial não carregam o próximo.
- **Barra única (decisão do usuário, 02/01/2027).** As oito armas carregam do mesmo jeito: a barra enche com o tempo de luta (inimigo na tela), cada abate vale mais 1,5 s (`kPrimordialKillSeconds`), e a partida começa com metade (`kPrimordialStart`). Ela nunca volta para trás e não enche durante o especial. Substitui a carga por abates, o combo que zerava e a recarga de 15 s. Motivo e medidas: [PRIMORDIAL_BALANCE](../development/PRIMORDIAL_BALANCE.md#carga-desigual-02012027).
- **Botão (desenho do usuário, 02/01/2027).** Anel de cristal que se enche com um arco prismático, com uma estrela na ponta. Durante o efeito ele esvazia, com os segundos embaixo; pronto, o ícone acende, o anel pulsa, a estrela corre em volta e o celular vibra uma vez, pela biblioteca do próprio jogo. O anel inteiro aceita o toque. Três imagens geradas por `tools/assets/make_primordial_ring.py`, com a geometria e as cores do protótipo dele. Visto no BlueStacks com a 1001 nas quatro situações; a vibração não.

| Arma | Especial | Condição | Efeito |
|---|---|---|---|
| 1001 Bumerangue de Ferro | Ciclone de Ferro | 35 s de luta | 8 s; 16 cortes de 12,5% da vida nos 5 inimigos mais próximos; apaga tiros |
| 1002 Varinha Gelada | Era do Gelo | 40 s de luta | 5 s; 99% mais lentos, dano ×2 (chefe ×1,5); no fim, 80% da vida de todos |
| 1003 Arco de Chamas | Chuva de Fogo | 35 s de luta | 4 s; 8 ondas de 12,5% da vida em todos na tela |
| 1004 Lança de Thor | Julgamento de Thor | 40 s de luta | atordoa por 2 s; 10 raios de 20% da vida no inimigo com mais vida e 6% em cada um dos outros |
| 1005 Foice de Hades | Colheita de Almas | 35 s de luta | 85% da vida de todos na tela; apaga tiros; cura 3% por inimigo, até 30% |
| 1006 Varinha Chamorcego | Noite Eterna | 50 s de luta | 8 s; 24 mergulhos de 12% da vida em até 3 inimigos; metade do dano recebido |
| 1007 Inverno Rigoroso | Nevasca sem Fim | 50 s de luta | 6 s; golpes diretos ×3 e 45 flechas de 8% da vida |
| 1008 Abate Cinzento | Cinzas | 50 s de luta | mata todos os inimigos vivos e tira 35% da vida do chefe |

Cada golpe tem também um mínimo pelo ataque, que manda nos capítulos iniciais. O chefe perde uma parte menor, que cai à metade a cada especial.

Condições, durações e multiplicadores de ataque ficam na tabela `kPrimordial`.

## Modos

Até a `v3.0.0-lab-celestial3` o especial era só da campanha, por decisão de 24/12/2026 ([DLC_NIVEL_PRETO](../development/DLC_NIVEL_PRETO.md)). A carga só era preparada em `EnterFight`, só contava os abates da campanha, e o botão só vivia em `UIFightPanel`. No Desafio Diário e no Grande Reino, que usam esse mesmo painel, sobrava o estado da última partida da campanha. Desde 26/12/2026 vale em todos:

| Modo | Painel | O que liga o especial |
|---|---|---|
| Campanha, Desafio Diário (3001), Grande Reino (201 a 220) | `UIFightPanel` | `DoUpdate`, como antes |
| Reino Secreto (101 a 130) | `UIActivityFightPanel` | `UIBase.Update` |
| Baiacu (1002) | `UIActivity1FightPanel` | `UIBase.Update`; o botão espera a escolha dos buffs |
| Boss Infinito (2001) | `UIActivityBossFightPanel` | `UIBase.Update`; o toque copia o callback do botão de pausa |

- Toda entrada aceita, "Tentar de novo" inclusive, chama `on_enter_fight` ou `on_enter_mode` e começa com a carga zerada. Os abates chegam pelos hooks de abate de cada modo. O ponto de apoio, a fonte e o toque de cada painel estão na tabela `kPanels`.
- **Mesma condição em todos os modos (decisão do usuário, 26/12/2026).** A carga da tabela é fixa e não se adapta ao modo: se a partida não dá para alcançá-la, o especial não sai. No Boss Infinito, com 20 chefes no máximo, isso é esperado: um herói forte dificilmente carrega. Uma carga reduzida só para esse modo esteve na `v3.0.0-lab-celestial4` e foi retirada. A parte do chefe volta ao valor cheio a cada chefe novo.
- **`UIBase.Update` sem frame.** Esse método roda em todas as telas, e algumas lançam exceção nele (`UIResourceBar.UpdatePowerCountdown`, sem servidor), que a Unity trata. A primeira versão do hook chamava o original e voltava; a exceção passava pelo nosso frame e o app fechava na Home (SIGSEGV em `unw_get_proc_info`, dentro do `libkinjaoffline.so`). O hook agora faz o trabalho antes e salta para o original (`musttail`). Não trocar por uma chamada comum.
- **Efeito nas recompensas.** O ouro por abate do Baiacu não tem teto, e os baús do Boss Infinito e dos Reinos e as estrelas do Reino Secreto ficam mais fáceis. Nenhuma recompensa foi reduzida.

**Validação (26/12/2026, BlueStacks, pacote de teste, arma 1001):** nos cinco modos o botão apareceu no lugar, a carga subiu e o Ciclone de Ferro saiu no toque e acertou os inimigos. Baiacu com a carga normal; Boss Infinito com as cargas reduzidas que foram retiradas (1001 e 1008): botão, toque e disparo são os mesmos, mas a carga fixa não foi jogada nesse modo; Desafio Diário, Grande Reino, Reino Secreto e campanha com a carga 8 vezes menor (no Desafio, a carga normal foi vista subindo até 3/25). Pausa vista em todos; "Tentar de novo" com a carga zerada, no Boss Infinito; reviver, no Baiacu. O save que fechava o app passou a abrir. A carga fixa entrou na `v3.0.0-lab-celestial5`. Na `v3.0.0-lab-celestial6`, o usuário testou e relatou tudo certo (26/12/2026, relato sem detalhes por item). Não vistos pelo agente nos modos novos: as outras seis armas, a 1008 fora do Boss Infinito, celular físico e tela de outra proporção.

## Animações

Motor em `offline/native/primordial_fx.h`. Três tipos de efeito:

- **Desenhos** (`Part`): 64 `UITexture` reaproveitadas, com uma só imagem (`prim_fx.png`, feita por `tools/assets/make_primordial_fx.py`). Fazem o começo, o clima da tela e o final.
- **Efeitos do jogo** (`Vfx`): prefabs criados por `SceneWidgetCreator.FetchPrefab` e devolvidos por `ResourceManager.Destroy`, reposicionados a cada quadro em `EntitysManager.GetEnemyDamagePoint`. Fazem os impactos.
- **Chão** (`ground_*`): placa 3D deitada aos pés do herói, com `prim_rune.png`. É a aura da Nevasca; o herói fica em cima dela.

O dano entra em uma fila com atraso (`Blow`) e cai junto com o impacto. O tremor usa os métodos da própria `CameraFollow`. O caminho corre no eixo X, a lateral é Z e uma unidade vale de 6 a 8 pixels da interface.

![Efeitos do jogo usados](images/primordial-game-effects.jpg)

| Especial | Do jogo (em `Prefabs/Effects/`) | Desenhos próprios |
|---|---|---|
| Ciclone | nenhum; o buff 10001 (tornado vermelho) saiu | cinco lâminas em órbita que mergulham no inimigo, vento, cortes, faíscas, onda final |
| Era do Gelo | `boss_skill/bingqiu_skill` no estouro | bloco de gelo em cada inimigo, cristais nos cantos, flocos, estilhaços |
| Chuva de Fogo | `explosion_effect/huo_bao_2`, `boss_skill/zjj_yunshi_behit`; `boss_skill/zjj_Huolongjuan` no fim | um cometa mirando cada inimigo, brasas |
| Thor | `equip/qiang_luolei`, `skill/shandian_atk`, `attack_effect/skill/BodyDian` no último raio | tela escura, clarões, raios ao fundo, arco de cada raio até os outros inimigos |
| Colheita | `skill/liandao_daoguang_effect`, `equip/liandao_hit` | foice varrendo a tela, almas até o herói; a cura cai na chegada |
| Noite Eterna | sete morcegos (`Prefabs/Character/guaiwu/bianfu/skill_bianfu`), `skill/blood_behit_boom`, `equip/huanfu_hit2` | lua, garras, revoada final |
| Nevasca | `equip/Sanshegong_hit` | flechas, espinhos a cada golpe principal, neve, aura no chão |
| Cinzas | `equip/Taidao_dazhao2`, `skill/blood_behit_boom` | tela preta, corte atravessando, cinzas; as mortes acontecem 0,68 s depois do toque |

Nenhum desses prefabs tem `AudioSource`.

**Som (31/12/2026).** O toque no botão com o especial pronto toca `offline/assets/ui/energy.wav` (0,9 s, enviado pelo usuário), o mesmo nas oito armas e em todos os modos. Sai na hora do toque, mesmo que o especial espere um inimigo aparecer; tocar de novo durante a espera ou antes da carga não faz som. O runtime da 1.9.1 não tem `AudioClip.Create`, então quem toca é o Android: `primordial::on_click` → `play_special_sound` → `SpecialSound.java` (`SoundPool`, carregado na abertura), no volume de Efeitos Sonoros das Configurações. Log: `Special sound volume=… played`. **Ouvido pelo usuário no BlueStacks (31/12/2026), na arma 1001, no capítulo 4;** o log confirmou o toque, o som e o especial no mesmo instante, e nenhum som com a carga em 8/25. Não testado: outras armas e modos, volume zero e celular. Está na `v3.2.0-lab-energy3`.

 O colisor dos morcegos é desligado enquanto eles voam e religado antes de voltar ao jogo.

## Laboratório

`build-native.ps1 -PrimordialFast` gera `libkinjaoffline-primordial-fast.so`, só para teste local: carga 30 vezes menor, especial que dispara sozinho, inimigos que resistem e log por pulso. Não distribuir. Na build normal, a carga é a da tabela e o especial só sai no toque. A antiga variante que despertava sem gastar cópias foi removida.

**Arena Primordial** (`build-native.ps1 -PrimordialArena`, `libkinjaoffline-primordial-arena.so`): para avaliar animação e efeito nos inimigos. App separado "Arena Primordial"; `build.ps1` recusa essa biblioteca em qualquer pacote que não seja `com.habby.kinjarun.offline.primordial`. Não distribuir.

- O log `Primordial meter` traz o dano por segundo da arma e a parte da vida que cada inimigo perdeu no especial.
- Os inimigos ficam com 150 vezes o ataque do herói de vida, que volta ao cheio abaixo da metade. `SWInstanceDataBase` é uma estrutura: o valor é devolvido ao jogo por `GameSceneManager.SetInstanceData`; alterar só o retorno do getter não faz nada. Cada golpe é limitado a 1/20 dessa vida.
- O herói não perde vida em combate (quedas ainda contam). O especial está sempre pronto e sai no toque, sem precisar de arma Primordial.
- **TROCAR** passa para o próximo dos oito especiais. A arma na mão não muda. **FASE** mata os inimigos da tela e segue para a próxima onda ou fase. Cinzas também mata de verdade e encerra a onda.
- Com save novo, o capítulo 1 chega à onda parada em uns 20 s e fica nela sem limite; a tela mostra só o especial, sem relíquias. As ondas são sorteadas, com um a três inimigos.
- Visto no BlueStacks em 25/12/2026: os oito especiais seguidos no mesmo inimigo (186 golpes) e a passagem até a fase 3. Seguindo com FASE até a fase 10, o chefe do capítulo 1 aparece depois da última onda.

## Verificado

No BlueStacks, em cópia isolada com o save God Mod mais cópias vermelhas:

- Fusão de duas armas pela tela "Criar", ainda com a receita de cinco cópias. No backup exportado depois da primeira: 83 → 78 peças, só as cinco cópias vermelhas de menor nível saíram, a sexta ficou, nada mais mudou, `WeaponMask` 128. A fusão comum continuou abrindo, com os materiais certos.
- Armas prontas no topo e sem cadeado; as despertas saem do topo na hora.
- Fundo cristal na bolsa, na arma vestida e nos detalhes, do mesmo tamanho das outras peças; toque nas peças trocadas; fundo normal de volta quando a posição passa a mostrar outra peça.
- Build normal (em cópia isolada, 25/12/2026): Save Primordial importado, quatro fusões, e no capítulo 10 a carga real contou 8 de 25 abates em um minuto, sem disparar sozinha.
- Ícone apagado e aceso, contador, espera por inimigo, nome e contagem regressiva; os oito especiais disparam; partida completa com vitória.
- Danos novos medidos em um grupo e no chefe do capítulo 30: ver [PRIMORDIAL_BALANCE](../development/PRIMORDIAL_BALANCE.md).
- Build normal, capítulo 30: Chuva de Fogo carregada por abates reais na fase 5, usada (encerrou a onda) e pronta de novo na 7. Cinzas em 143 de 150 ao fim da fase 7.
- Uma partida completa com cada arma na build normal, capítulo 30: oito vitórias, de um a quatro especiais por partida.
- Atualização por cima da v2.6.1 em um pacote de teste: save, ouro e arma vestida mantidos.
- Aura da Nevasca no chão, com o herói em cima.
- Ciclone no chefe do capítulo 1: três cortes registrados, vida de 4.838 a zero, vitória. Com o save God Mod o chefe morre antes, em um golpe comum; a variante de teste limita também os golpes normais.
- Animações novas na arena, gravadas e vistas quadro a quadro: os oito em um inimigo, três deles contra 16 inimigos e os oito no chefe do capítulo 1. Cinzas matou as duas aranhas e o chefe ficou vivo. Gravações com média de 49 a 51 quadros por segundo.
- Inimigos mortos no meio do Ciclone, Chuva de Fogo, Thor, Colheita e Noite Eterna: o especial seguiu na onda seguinte, sem erro no log.

- Animação original da fusão em seis armas; na mesma sessão, Primordial, comum (Mítico para +1, com Nível Máx. e ATK certos) e Primordial de novo.
- Habilidade com cadeado em armas azuis (Abate Cinzento, Bumerangue) e Mítico +4 (Abate Cinzento, Inverno Rigoroso, Varinha Gelada); acesa com check depois de fundir a Abate Cinzento; ausente numa armadura.
- Tela de níveis (rolagem e especial por arma), janela da fusão com a arte original do Mítico, bolsa redesenhada logo após a fusão, "i" e habilidade acesa nas oito armas, toque duplo ao fechar.
- Receita de três cópias: com duas, a janela mostra 2/3 e não funde; com três, funde (`copies=3` no log).
- Dezesseis línguas: detalhes de uma arma acesa e de uma com cadeado em todas; as três janelas em todas, no navegador; fusão completa em árabe; faixa do especial em alemão, russo, vietnamita, tailandês e árabe.
- Árabe: o NGUI desenhava as letras soltas e ao contrário. `Ui::display_string` passa o texto por `ArabicSupport.ArabicFixer.Fix`, como o jogo faz. Corrige também os rótulos Pactos e Backup, que já saíam errados. O texto vai com as linhas já quebradas, porque o rótulo não pode quebrar um texto invertido.

No PC: bridge compilado nas duas variantes; os 15 testes C++ executados no BlueStacks e aprovados; `BackupStoreTest` passou; APK com certificado `7508ca8d…`, `.so` e os arquivos `prim*` iguais aos do projeto e 13 seeds iguais às da v2.6.1.

## Não verificado

- No celular físico, medição do desempenho das animações e conferência item a item: o usuário relatou o teste, sem detalhes.
- Equilíbrio em partidas completas.
- Remoção de tiros e metade do dano na Noite Eterna.

## Limites conhecidos

- As traduções não foram revisadas por falantes nativos. Nomes de qualidade, "fundir", "nível máximo" e "chefe" vêm da `LanguageCfg` do jogo; o nome do nível e dos especiais são nossos.
- Em textos longos, a habilidade passa do fim da caixa dos Atributos Mágicos; a lista rola até o fim.
- Trazer as armas prontas para o topo lê o save a cada montagem da lista de fusão.
