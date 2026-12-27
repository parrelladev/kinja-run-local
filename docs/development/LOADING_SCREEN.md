# Imagem da tela de carregamento

Pedido do usuário (27/12/2026): trocar a imagem por outras, **no lugar da original**, sem nada por cima. Uma tentativa antiga (v2.3.x) cobria a tela e foi desfeita na v2.3.6.

![A troca funcionando, com marcas de teste](loading-screen.jpg)

**Onde fica:** textura `loading` (`assets/res/textures/ui/loading.jpg`), sozinha no arquivo `assets/AssetBundles/Android/clienttexturesf2.ht` do APK. A cena de carregamento (`clientloading…ht`) depende dele. São 1024×2048, ASTC 4×4, 12 tamanhos.

**Arte atual:** cena com os cinco heróis e logo "Kinja Run Offline", do usuário (27/12/2026), em arquivos separados (`source-art/loading/`). `tools/assets/make_loading_art.py` junta os dois em `offline/assets/loading.jpg`, antes da build; `--height` e `--top` mudam o tamanho e o lugar da logo. Decisão do usuário: a logo aparece sempre, e o corte fica para os personagens de baixo. Ela começa logo abaixo do que uma tela 16:9 corta. Uma imagem só, por escolha dele. A build `v3.2.0-lab-first7` tem a versão anterior, com o topo da logo cortado em 16:9; a atual ainda não está em nenhuma build.

**A imagem sobe em tela comprida (ainda sem teste no jogo).** O usuário achou a logo baixa no celular. No original a imagem fica no meio, então subir a logo a cortaria em 16:9. `make_loading_image.py` muda também a cena (`clientloading49e5….ht`, objeto `LoadingUI/imgLogin`, um `UITexture` da NGUI de 722×1925): as âncoras de cima e de baixo passam a seguir a tela, com o topo em 74% da altura + 621 (`HANG`). Em 16:9 fica onde estava; em 20:9 sobe 76 unidades (de 720 de largura). O chão da arte foi esticado (`FLOOR`) para cobrir até 20:9. `--middle` desliga isso.

## Trocar

1. Salvar a imagem como `offline/assets/loading.png` (ou `.jpg`). `build.ps1` a põe no pacote sozinho; sem esse arquivo, fica a original.
2. Para testar outra sem mudar o projeto: `build.ps1 -LoadingPicture <arquivo>`.

`tools/assets/make_loading_image.py` faz a troca: mantém o arquivo do jogo e muda só os pixels, e atualiza a assinatura e o tamanho em `md5.bytes` e `version.bytes`. Não se sabe se o jogo confere essas listas offline.

## Tamanho da arte: 1080×2400

| Parte (altura) | O que é |
|---|---|
| 255 a 2145 | Todo celular mostra. Personagens aqui |
| Acima de 255 e abaixo de 2145 | Só celular mais comprido que 16:9 |
| 1850 a 2300 | O jogo escreve "Fazendo login...", a porcentagem e a barra |

O jogo espreme o arquivo para 8:21; a ferramenta compensa. O que passa de 20:9 é preenchido com um reflexo desfocado.

## Armadilhas

- **Blocos com transparência apagam a imagem.** Os que o UnityPy gera têm canal alfa; no BlueStacks a tela ficou preta e vazada, sem erro no log. A ferramenta usa o compressor direto, só com cor.
- **São 12 tamanhos.** O UnityPy grava 9; nessa versão a tela também ficou preta, mas as duas causas estavam juntas, então não se sabe se isso basta.

## Limites

Uma imagem só por build. Sortear entre várias a cada abertura exige mudar o código do jogo; não foi feito.

**Validação:** BlueStacks, cópia de teste, 720×1280, 720×1560 e 720×1600, abrindo o jogo. Celular de verdade: não testado. Outras telas que usem a mesma imagem: não procuradas.
