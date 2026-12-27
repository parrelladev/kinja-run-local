# Personagens em 3D numa página HTML

Como os cinco heróis da [escolha do primeiro herói](../testing/FIRST_HERO.md) foram feitos, e como repetir isso em outra tela. O que foi testado e o que falta testar está naquele relatório.

![Os cinco heróis na página](../testing/images/first-hero.jpg)

## A ideia

Não é vídeo nem desenho novo. É o modelo do próprio jogo, tirado do APK, convertido para um arquivo que a página lê e desenhado na hora pelo celular (WebGL 2). Por isso gira com o dedo, fica nítido em qualquer tela e ocupa menos que vídeo: 2,1 MB os cinco, contra 3,4 MB dos vídeos.

```
APK 1.9.1 ─┬─ malha (o corpo) e pintura ──┐
           ├─ esqueleto da tela de heróis ┼─ make_hero_3d.py ── hero3d_<id>.js ──┐
           └─ animação parada do jogo ────┘                                      ├─ página
robin_model.bundle, mage_model.bundle ─── (malha e pintura dos nossos)           │
                                            hero3d.js (desenha) ─────────────────┤
                                            stand_<id>.webp (sem WebGL 2) ───────┘
```

| Peça | Arquivo | Quando mexer |
|---|---|---|
| Conversor | `tools/assets/make_hero_3d.py` | Herói novo, pose nova, tamanho da pintura |
| Desenho | `offline/assets/ui/hero3d.js` | Luz, contorno, giro, enquadramento |
| Dados | `offline/assets/ui/hero3d_<id>.js` | Nunca à mão: são gerados |
| Figura parada | `tools/assets/make_hero_stills.py` → `stand_<id>.webp` | Sempre depois do conversor |
| Exemplo de uso | `offline/assets/ui/first_hero.html` | Modelo para copiar |

## Receitas

### Trocar a pose de um herói

1. Ver as animações do jogo (cerca de 3 s): `python tools/assets/make_hero_3d.py --list idle`. Outras palavras servem: `run`, `win`, `settle`.
2. Se a escolhida não estiver em `CLIPS`, acrescentar o arquivo e o número que a lista mostrou, e um ângulo em `TURN` (3,6 é um bom começo).
3. Mudar o herói em `POSE`.
4. Gerar numa pasta de teste, com `--heroes 4005 --out <pasta>`; quando estiver bom, sem `--out`. Os cinco levam cerca de 6 s.
5. `python tools/assets/make_hero_stills.py`, para a figura parada ficar igual.
6. Olhar na página: `first_hero.html?hero=4005`, por um servidor local.

O conversor diz quantas partes animadas existem naquele esqueleto (por exemplo, 41 de 59). As que sobram são armas e enfeites de outro personagem. Um número muito baixo quer dizer animação de outro tipo de corpo. As cinco usadas ficam entre 38 e 41.

### Acrescentar um herói

- **Nosso** (malha feita sobre o corpo do 1001, ver [NEW_HERO](NEW_HERO.md)): uma linha em `OURS`, `SKELETON` e `POSE`, com `<nome>_model.bundle` e `<nome>_color.png` ou `.jpg` em `offline/assets/ui`.
- **Do jogo:** uma linha em `ORIGINAL` com o arquivo do APK e o nome do objeto que tem a malha, mais `SKELETON` e `POSE`.
- Na página do primeiro herói, falta ainda o texto nas 16 línguas (`first_hero_i18n.js`) e o cartão (`make_first_hero_art.py`).

### Usar em outra página

```html
<div class="show"><img id="still" src="stand_1001.webp" alt=""><canvas id="hero"></canvas></div>
<script src="hero3d.js"></script>
<script>
  var drawn = window.Hero3D && Hero3D.start(document.getElementById('hero'), { onfail: flat });
  if (drawn) Hero3D.show(1001); else flat();   // flat(): esconde o canvas e mostra a figura parada
  // ao sair da página: Hero3D.stop();
</script>
```

- Os pés ficam sempre a 16% da altura do `canvas`. O pedestal é um elemento comum da página nessa altura.
- `show(id)` só carrega o arquivo daquele herói, na primeira vez que ele aparece.
- Uma cena por página: `hero3d.js` desenha um herói por vez, num só `canvas`.
- **Fechar a página:** ver a primeira armadilha abaixo. Hoje `retireOverlayUi` (`OfflineActivity.java`) só destrói `first_hero.html`; uma página nova com 3D precisa entrar ali.

### Usar para chefe, inimigo ou arma

Ainda não foi feito. O desenho não depende de ser herói, mas o conversor sim: ele procura a malha num objeto com esqueleto dentro de uma tela de exibição (`display_…`) e espera uma única pintura. Para um chefe, seria apontar para o objeto dele e conferir os limites abaixo. Uma arma sem esqueleto pede um caminho novo no conversor, com um osso só.

| Limite de hoje | Valor | De onde vem |
|---|---|---|
| Ossos | 55 | 165 linhas de matriz no programa de vídeo; o celular precisa aceitar 175 |
| Vértices | 65.535 | Índices de 16 bits. O maior herói tem 6.290 |
| Pintura | uma, até 2048×2048, sem transparência | `PAINT` no conversor |
| Movimento | 40 quadros por volta | `FRAMES`; o desenho emenda um no outro |

## Como o conversor funciona

1. **Malha e pintura.** Para os heróis do jogo, acha o objeto na tela de heróis, segue até a malha e, pelo material, até a pintura. As ligações entre arquivos do APK são seguidas por `Game.follow`.
2. **Esqueleto.** Lê cada parte do objeto da tela de heróis, com posição, rotação, tamanho e quem é o pai.
3. **Animação.** Decodifica o arquivo da Unity direto, sem abrir o jogo. São três tipos de curva no mesmo arquivo: por trechos, amostrada e constante. Cada curva aponta para um osso pelo CRC32 do caminho dele (`root/Bip001/…`); é assim que a animação de um herói serve em outro.
4. **Junção.** Para 40 momentos da animação, calcula a matriz de cada osso já combinada com a posição de repouso. A página não precisa saber o que é esqueleto: só mistura matrizes.
5. **Tamanho dos ossos.** Se a animação foi feita para aquele esqueleto (`OWN`), posição e tamanho também vêm dela. Se é emprestada, só a rotação, para o corpo não esticar.
6. **Enquadramento.** Mede em todos os quadros o pé mais baixo, o topo, o centro e o alcance para os lados. A página usa isso para o herói caber e ficar no chão.
7. **Gravação.** Tudo em números inteiros pequenos, em base64, dentro de um `.js`. É `.js` e não um arquivo de dados porque a página abre como `file://`, de onde o navegador não deixa ler arquivos.

## Como o desenho funciona

- **Sem biblioteca:** 168 linhas. O WebGL 2 faz as contas dos ossos na placa de vídeo.
- **Cara de desenho animado:** duas passadas. A primeira desenha o corpo um pouco inflado e escuro (contorno); a segunda, a pintura com sombra de borda dura e um brilho na beirada.
- **Movimento:** o herói entra girando até a frente, respira, gira com o dedo e volta sozinho. Quem pede menos movimento no aparelho vê a pose parada.
- **Plano B:** sem WebGL 2, sem o arquivo ou com a cena perdida, chama `onfail` e a página mostra `stand_<id>.webp`. `?flat` no navegador força esse caminho.

## O que foi tentado antes e por que não ficou

| Tentativa | Resultado |
|---|---|
| Gravar vídeos no emulador (`record_heroes.py`) | Funcionou, mas só com os heróis correndo, sem giro e com o dobro do tamanho |
| Ler a pose com o jogo aberto | O controlador da tela de heróis volta sozinho para a corrida. Os dados pareciam outra pose e eram a corrida em outro momento |
| A mesma pose para todos | O cachecol do Espadalma passava do chão. Cada herói tem a sua em `POSE` |

## Armadilhas

- **Página com 3D escondida e viva congela o BlueStacks** quando a seguinte abre. Destruir o `WebView` ao fechar e medir com `tools/qa/stress_first_hero.py`, porque o defeito não aparece em toda volta ([medição](../testing/FIRST_HERO.md#o-congelamento-encontrado-e-corrigido)).
- **Parece certo e não é.** Conferir a pose olhando a figura, não só os números.
- **`build.ps1` não regrava um APK que já existe.** Apagar o anterior, ou o teste roda sem a mudança.
- **Fotos automáticas com várias janelas do navegador ao mesmo tempo** saem sem imagens ou textos. Tirar uma por vez.
- **Direitos.** `hero3d_1001`, `4002` e `4003` levam o modelo original do jogo; o repositório é público. A decisão de publicar é do usuário ([decisão 0002](../decisions/0002-first-hero-night.md#atenção-antes-do-push)). Vale para qualquer outro modelo do jogo.

## Conferir antes de entregar

1. Página no navegador: todos os heróis, com giro, e com `?flat`.
2. As 16 línguas, em tela comprida (9:19,5) e curta (16:9).
3. No emulador: `test_first_hero.py` e `stress_first_hero.py`, ou o equivalente da página nova.
4. Num celular de verdade: fluidez e calor. O emulador não responde isso.

## A imagem do README

`tools/assets/make_readme_heroes.py` usa os mesmos modelos para gravar os cinco heróis girando (`docs/images/readme/heroes.webp`, 1,3 MB). O GitHub não mostra 3D nem roda script no README, mas toca WebP animado. Rodar de novo ao trocar modelo, pose ou logo.
