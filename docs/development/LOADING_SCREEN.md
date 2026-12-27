# Imagem da tela de carregamento

Pedido do usuário (27/12/2026): trocar a imagem por outras, **no lugar da original**, sem nada por cima. Uma tentativa antiga (v2.3.x) cobria a tela e foi desfeita na v2.3.6.

![A troca funcionando, com marcas de teste](loading-screen.jpg)

**Onde fica:** textura `loading` (`assets/res/textures/ui/loading.jpg`), sozinha no arquivo `assets/AssetBundles/Android/clienttexturesf2.ht` do APK. A cena de carregamento (`clientloading…ht`) depende dele. São 1024×2048, ASTC 4×4, 12 tamanhos.

**Arte atual:** `offline/assets/loading.jpg`, do usuário (27/12/2026), com os cinco heróis e o logo "Kinja Run Offline"; uma só, por escolha dele. Build `v3.2.0-lab-first7`, conferida, não instalada: esta arte ainda não foi vista no jogo. Em 16:9 o topo do logo é cortado; de 19,5:9 a 20:9 aparece inteiro.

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
