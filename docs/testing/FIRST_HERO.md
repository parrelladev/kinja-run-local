# Escolha do primeiro herói

Pedido do usuário (27/12/2026): um jogador novo escolhe com qual herói começar; os outros são liberados depois.

![A tela, no navegador](images/first-hero.jpg)

**Estado:** ligada ao jogo, na branch `feature/primeiro-heroi`. O usuário testou a primeira versão no celular, do zero ao nível 3 (27/12/2026), e pediu heróis parados em 3D no lugar dos vídeos e revisão da habilidade no começo. As duas mudanças esperam a aprovação dele: [decisão 0002](../decisions/0002-first-hero-night.md).

| Parte | Arquivo |
|---|---|
| Página e textos (16 línguas, sem revisão de falantes) | `offline/assets/ui/first_hero.html`, `first_hero_i18n.js` |
| Desenho em 3D (WebGL 2, sem biblioteca): contorno, sombra de desenho animado, giro com o dedo | `offline/assets/ui/hero3d.js` |
| Heróis em 3D: `hero3d_<id>.js`, cerca de 1,6 MB no total (os vídeos somavam 3,4 MB) | `tools/assets/make_hero_3d.py` |
| Figura parada, para aparelho sem WebGL 2: `stand_<id>.webp` | `tools/assets/make_hero_stills.py` |
| Cartões: `hero_card_<id>.webp` | `tools/assets/make_first_hero_art.py` |

**As marcas de 1 a 3** comparam os heróis, não são números do jogo. "Grupos" e "Um inimigo" vêm da [arena](../development/QA_CHANNEL.md#arena-de-teste-medir-a-força-de-um-herói), no nível máximo; no começo, os cinco são quase iguais. "Defesa" vem do que os talentos fazem, sem medição.

**Cuidados:** um herói por vez, sem lista que rola e sem `transform` nos cartões, por causa da queda do driver descrita nas armadilhas do guia.

## Os heróis em 3D

São os modelos do próprio jogo, não vídeo. O programa junta a malha e a pintura (as do APK; as nossas para o Robin e o Mago), o esqueleto da tela de heróis e uma animação parada do jogo, em 40 quadros que o desenho emenda.

- **As poses já existiam no APK**, sem uso na tela de heróis: `settle_accounts_idle` e `UIidle`. Servem em qualquer um dos cinco, porque os ossos têm os mesmos nomes.
- **Ler a pose com o jogo aberto não funciona.** O controlador da tela de heróis volta sozinho para a corrida, e os dados saem com a corrida dentro. Por isso a animação é decodificada direto do arquivo.
- **Trocar a pose de um herói:** `POSE` e `TURN` em `make_hero_3d.py`, e depois `make_hero_stills.py`. `burst_settle` está disponível e não foi usada.

| Herói | Pose |
|---|---|
| Lâmina, Mago | `cat01_settle`: braço estendido, uma perna no ar |
| Cavaleiro | `a_settle`: punhos fechados à frente |
| Espadalma | `b_settle`: compacta; nas outras, o cachecol passa do chão |
| Arqueiro | `robin_ui`: guarda firme |

O processo inteiro, com receitas para trocar pose, acrescentar herói ou usar em outra página: [HERO_3D_PAGES](../development/HERO_3D_PAGES.md).

## A habilidade no começo

O menu Heróis abre no Capítulo 5 (função 107), e o jogo só conta a habilidade do herói com essa função aberta. Um jogador novo escolhia pela habilidade e ficava sem ela até lá. `first_hero::func_is_open_hook` responde "aberta" só às quatro contas de habilidade do `HeroManager`; o menu continua no Capítulo 5.

Dano por segundo da habilidade na arena, Capítulo 1, nível 1: Lâmina 0 → 3,4; Mago 0 → 4,4; Espadalma 6,9; Arqueiro 5,3; Cavaleiro 0, porque a dele só freia tiros (não conferida a olho no Capítulo 1).

## Como funciona no jogo

O jogo espera o nosso login local terminar. Em `offline/native/first_hero.h`:

1. `account_init_hook` chama `hold_login`. Perfil novo é o que não tem nenhum `seed_*.json` em `offline_save/`. Quem já joga ou importou um Backup não vê nada disso.
2. A página abre e o login fica esperando. Voltar não a fecha. Fechar o jogo sem escolher não grava nada: ela volta na próxima vez.
3. `KinjaBridge.firstHero(id)` (ação 901) grava `seed_heroes.json` só com o escolhido e termina o login. O primeiro talento é preenchido pelo reparo que já existia.
4. Se a gravação falhar, a página volta e o jogador tenta de novo.

Os outros heróis se liberam com 80 fragmentos. A regra não mudou: a partir do Capítulo 5, as vitórias dão os do primeiro herói que falta, agora podendo ser a Lâmina (701001). Se os dados do Robin e do Mago não carregarem, a página oferece os três originais, e quem só tem um dos novos corre com a Lâmina naquela sessão, sem mudar o save.

![A Lâmina bloqueada e liberada](images/first-hero-locked.jpg)

## Validação (27/12/2026, BlueStacks, cópia de teste)

Versão com os heróis em 3D e a habilidade desde o início:

- `test_first_hero.py` com os cinco heróis: tudo certo em 208 s. `test_heroes.py`: tudo certo em 188 s (rodado antes da correção do congelamento, que só mexe no fechamento desta página). 20 testes de host passaram.
- Os cinco heróis, o giro com o dedo e a figura parada vistos dentro do jogo. As 16 línguas foram vistas no navegador, e medidas em três tamanhos de tela com os cinco heróis (480 combinações): nenhum texto cortado ou fora da tela. As letras com acento, que saíam menores em todas as telas HTML, foram refeitas ([fonte](../development/DESIGN_SYSTEM.md#5-tipografia-e-hierarquia)).
- Build `v3.2.0-lab-first2` gerada e conferida (biblioteca, páginas e correção dentro do APK), em teste no celular do usuário. `v3.2.0-lab-first5` soma os acentos, Atividades em 16 línguas e o botão "Fechar"; **não foi instalada**. Com esse código, na cópia de teste, `test_heroes.py` passou em 194 s; `test_first_hero.py`, com o Cavaleiro, passou em 74 s antes da correção do botão.
- Fonte nova comparada com a antiga nas dez telas HTML, nas oito línguas de letras latinas, em 360×780 e 360×640, no navegador e só com os textos visíveis ao abrir e nas abas: nada cortado; alguns textos passaram a ocupar uma linha a mais. Atividades só tinha português e inglês; foi traduzida depois ([relatório](ACTIVITIES_SUMMARY_V3_0.md#16-línguas-27122026)).

### O congelamento encontrado e corrigido

A primeira versão com 3D congelava o emulador inteiro ao abrir Desafios depois da escolha. A página ficava viva e escondida, e a cena 3D era desmontada junto com a abertura da página seguinte. Agora `retireOverlayUi` (`OfflineActivity.java`) destrói a página logo após a escolha.

| Versão (`tools/qa/stress_first_hero.py`) | Voltas | Congelou | Jogo fechou |
|---|---:|---:|---:|
| 3D, antes da correção | 7 e 3 | 2 | 0 |
| 3D, corrigida | 13 e 24 | 0 | 2 |
| Sem 3D (figura parada) | 25 | 0 | 0 |

**Em aberto: o jogo fechou 2 vezes em 37.** O navegador interno se encerra ao nascer, antes de a nossa página existir, porque o emulador devolve um nome de versão do OpenGL corrompido (`gl_version_info.cc:73 … VERSION = c`). Nada foi gravado, e a página volta ao abrir o jogo de novo. Parece defeito do BlueStacks, mas 25 voltas limpas sem 3D não bastam para provar que o 3D não influencia. Cada volta apaga os dados; um jogador passa por aqui uma vez.

Da primeira versão, com os vídeos:

- `tools/qa/test_first_hero.py`, com os cinco heróis: escolha, save, segunda abertura sem a página, começo de partida, Voltar, fechar sem escolher, 25 s de demora e toque duplo. Tudo certo em 209 s.
- Lâmina bloqueada, liberada com 80 de 85 fragmentos.
- Sem os heróis novos: página com três heróis; save só com o Mago abre, joga e não muda.
- Página e depois Desafios: 8 voltas inteiras, sem queda do driver de vídeo.
- `test_heroes.py` em 190 s e os 20 testes de host, com um caso novo para a ordem dos fragmentos.

**Uma falha não explicada:** em cerca de 40 aberturas, uma não mostrou a página em 60 s. Não se repetiu em 20 seguidas. Suspeitas, sem prova: o mesmo fechamento do navegador interno descrito acima, ou o roteiro ter apertado Voltar duas vezes.

**Não testado:** os heróis em 3D em celular (desempenho, calor, WebView antigo); a figura parada num aparelho que não desenha 3D, vista só no navegador; Backup de um save sem a Lâmina pela tela (a regra de validação aceita); ganhar os fragmentos dela numa vitória de verdade; falha de gravação.
