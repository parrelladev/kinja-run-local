# Imagem da tela de carregamento

Pedido do usuário (27/12/2026): trocar a imagem por outras, **no lugar da original**, sem nada por cima. Uma tentativa antiga (v2.3.x) cobria a tela e foi desfeita na v2.3.6.

![No jogo: 16:9, 19,5:9 e 20:9](loading-screen.jpg)

**Onde fica:** textura `loading` (`assets/res/textures/ui/loading.jpg`), sozinha no arquivo `assets/AssetBundles/Android/clienttexturesf2.ht` do APK. A cena de carregamento (`clientloading…ht`) depende dele. São 1024×2048, ASTC 4×4, 12 tamanhos.

**Arte atual:** cena com os cinco heróis e logo "Kinja Run Offline", do usuário (27/12/2026), em arquivos separados (`source-art/loading/`). `tools/assets/make_loading_art.py` junta os dois em `offline/assets/loading.jpg`, antes da build; `--height` e `--top` mudam o tamanho e o lugar da logo. Decisão do usuário: a logo aparece sempre, e o corte fica para os personagens de baixo. Ela começa logo abaixo do que uma tela 16:9 corta. Uma imagem só, por escolha dele. Está na build `v3.2.0-lab-first8` (a `first7` tem a versão anterior, com a logo cortada em 16:9).

**A imagem sobe em tela comprida.** O usuário achou a logo baixa no celular. No original a imagem fica no meio, então subir a logo a cortaria em 16:9. `make_loading_image.py` muda também a cena (`clientloading49e5….ht`, objeto `LoadingUI/imgLogin`, um `UITexture` da NGUI de 722×1925): as âncoras de cima e de baixo passam a seguir a tela, com o topo em 74% da altura + 621 (`HANG`). Em 16:9 fica onde estava; em 20:9 sobe 76 unidades (de 720 de largura). O chão da arte foi esticado (`FLOOR`) para cobrir até 20:9. `--middle` desliga isso.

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

**Validação da arte atual (27/12/2026, BlueStacks, cópia de teste):** vista no jogo em 720×1280, 720×1560 e 720×1600, igual à simulação, e o jogo chegou à tela inicial nas três. Build `v3.2.0-lab-first8` gerada e conferida, não instalada. Durante uma medição o BlueStacks inteiro caiu: `nvoglv64.dll`, driver OpenGL da NVIDIA, com dois jogos abertos, aberturas repetidas e troca do tamanho da tela. Depois, 13 aberturas seguidas no tamanho normal, sem o outro jogo aberto, sem falha. Não prova que a imagem é inocente, mas nada aponta para ela.

**As marcas antes do carregamento** (Habby, Hotoon, Gorilla) são a abertura da Unity (`PlayerSettings.m_SplashScreenLogos` em `globalgamemanagers`, 3 s configurados). No BlueStacks ficam visíveis 1,5 s, de 6,9 a 8,4 s de uma abertura de 12,5 s. **Decisão do usuário (27/12/2026):** saem, sem crédito no jogo (ele já está no código-fonte), e a arte aparece desde o começo, no lugar da tela preta, sem piorar o desempenho.

![A abertura nova: ícone do Android, arte, barra, tela inicial](startup.jpg)

- `tools/assets/remove_splash_logos.py` esvazia a lista de marcas; `build.ps1` o chama quando há imagem nossa.
- `StartupArt.java` mostra `assets/ui/loading.jpg` numa `View` do Android enquanto o motor liga. Lê o arquivo em outra thread. A cada 100 ms compara a tela do jogo (`PixelCopy`) com a arte e sai assim que forem iguais; também sai 1,5 s depois do login, ao abrir uma página ou em 25 s. O log diz quando entrou, quando saiu e por quê. Difere da tentativa da v2.3.x, que cobria a barra e só saía no fim do login.
- A posição repete `HANG` e `SHAPE` de `make_loading_image.py`: mudar um exige mudar o outro. O jogo estica a imagem 1,6% na altura (1925/2835 contra 722/1080), e a `View` também.
- **A leitura da tela ignora a transparência:** o jogo muda o alfa enquanto a imagem dele surge.

**Medido no BlueStacks (27/12/2026), do início do processo ao fim do login:** abertura antiga 8,14 a 8,25 s (9 vezes); nova 8,16 a 8,19 s (4 vezes, código final). **Tirar as marcas não encurtou a abertura:** esse tempo passa a ser uma tela branca do motor, agora coberta pela arte. A arte aparece cerca de 0,9 s depois de o app iniciar; antes dela, o ícone é do próprio Android. Ela saiu ao reconhecer a imagem do jogo em todas as aberturas do código final, com diferença 0 em 720×1280 e 2 em 720×1600. `test_first_hero.py`, com o Mago, passou antes do ajuste final de posição.

Uma abertura da cópia **antiga**, logo após instalar, não terminou o login em cerca de 20 s e não se repetiu; causa não investigada. Build `v3.2.0-lab-first9` gerada e conferida, não instalada. Falta celular de verdade, inclusive com recorte de câmera e barra de navegação.

## O pedido de permissão

A Unity pergunta por permissões em toda abertura. No Android 13+ o sistema recusa sozinho, mas a tela do pedido pausa o jogo e o motor fica parado até desistir ("Timeout while trying to pause the Unity Engine"). O manifest usa a chave da própria Unity, `unityplayer.SkipPermissionsDialog`, no lugar de `unityplayer.UnityActivity`, que só o editor lê (`patch_manifest`). O lugar de `READ_EXTERNAL_STORAGE`, que o jogo não usa, foi para `REQUEST_INSTALL_PACKAGES`.

**Medido no BlueStacks (27/12/2026):** do início do processo até a arte sair, 9,3 a 9,4 s antes (5 vezes) e 5,1 a 5,2 s depois (5 vezes). Trocar só a permissão, sem a chave, não mudou nada. Desligar depois os anúncios e a estatística ([SECURITY](../../SECURITY.md)) também não encurtou: 5,2 s (6 vezes).

- **O login espera os hooks.** Sem a pausa, o motor chega ao login cerca de 1 s depois de os hooks ficarem prontos. `take_over_login` assume o `AccountInit` 1 s depois de a biblioteca carregar, e `account_init_gate` espera o resto (até 30 s). Testado atrasando os hooks 5 s: o login esperou 3,8 s e o jogo abriu.
- **O aviso de versão nova só aparece depois do login.** Por cima da abertura, ele tira o foco da janela e o motor não liga até alguém responder.

**Uma queda sem explicação.** Em cerca de 120 aberturas forçadas, o jogo fechou uma vez, 1 s depois de abrir, dentro de `libunity.so` (`0x584020`), na partida do motor. Não se repetiu nas mesmas condições (29 vezes na versão nova, 28 na antiga). Por prudência, nada nosso mexe mais no código nesse primeiro segundo; depois disso, 26 aberturas seguidas sem queda. O BlueStacks também travou uma vez, depois de umas 150 aberturas na mesma sessão dele. A causa não é conhecida, e a relação com esta mudança não está provada nem descartada.

**Queda na abertura, corrigida (31/12/2026).** Na primeira abertura depois de instalar a `energy-qa1`, o jogo fechou 0,4 s depois de a Unity registrar o início: SIGSEGV do nosso worker em `libil2cpp.so` e SIGABRT na UnityMain (`0xdebf6c`). `wait_for_game` esperava 2 s fixos depois de a biblioteca carregar e chamava o IL2CPP; numa abertura lenta, o motor ainda estava ligando.

- **Correção.** Depois da pausa, `wait_for_engine` espera `Runtime::Init` (`0xd9ab94`) terminar. Ela segura uma trava (`0x4a95da0`) do começo ao fim e soma um contador (`0x4a95e08`) com a trava na mão: contador maior que 0 e trava livre só acontece com o motor pronto. O bridge só lê as duas palavras, depois de conferir quatro instruções de `Runtime::Init`. Se elas não baterem, registra `No sign that the engine is ready` e segue como antes. Não fazer gancho em `il2cpp_init`: a entrada dela é desviada pela proteção da biblioteca.
- **Prova (BlueStacks, `tools/qa/stress_start.py`, cópia de teste).** Sem pausa e sem espera (`crash`): 4 quedas em 4, com o mesmo SIGABRT em `0xdebf6c`. Sem pausa e com a espera (`rush`): 19 aberturas sem queda; o motor levou de 510 a 1.570 ms a mais. Em 11 delas a linha da espera se perdeu no log, e a ferramenta passou a guardá-la. Normal: 19 sem queda, 5 logo após instalar; a espera extra foi 0, então a abertura não ficou mais lenta.
- **Falta.** Cada abertura foi medida até os ganchos ficarem prontos, não até a Home. Celular não testado. A queda em `libunity.so` acima é outra e segue sem explicação.
- **Cuidado com o teste.** Depois de umas 60 aberturas seguidas, o BlueStacks ficou sem memória de vídeo (eventos do driver NVIDIA) e parou de responder. Rodar em blocos curtos e reiniciar o emulador entre eles.

## Tela preta numa abertura

Em 01/01/2027, na primeira abertura depois de instalar a v3.2.1 no BlueStacks, com o computador compilando ao mesmo tempo, o jogo ficou em tela preta. O processo seguia vivo, sem uso de CPU, e o log parou em "Installed AccountInit memory hook", antes dos outros hooks. Fechar e abrir de novo resolveu.

**Hipótese, não provada:** `wait_for_game` espera 2 s fixos depois de a biblioteca carregar e chama `il2cpp_domain_get`. O comentário do código já avisa que consultar durante o `il2cpp_init` disputa com a Unity. Nessa abertura o motor ligou 2,0 s depois da biblioteca, no instante da consulta; em cinco aberturas da v3.2.0 com o emulador ocupado, ligou entre 0,8 e 1,3 s e todas abriram. Esse trecho é igual na v3.2.0 publicada. A v3.2.1 final já tem a correção acima (`wait_for_engine`), que espera o sinal do motor; a versão em que a tela preta apareceu não tinha. Como ela não foi reproduzida, falta provar que também some.

**Medido:** v3.2.1 com o computador livre, 5 em 5; v3.2.0 com o emulador ocupado, 5 em 5. A tela preta não foi reproduzida. v3.2.1 final: 6 em 6 com o computador compilando e 3 em 3 com o emulador ocupado.

## Baixar a atualização

Aviso, download da `v3.1.0` (380 MB) com progresso nas notificações, jogo aberto durante o download e conferência do arquivo: vistos no BlueStacks. **Não visto:** a instalação pela notificação ou pelo botão "Instalar" (trocaria o jogo do usuário pela v3.1.0), a recusa de um arquivo errado, a release sem APK e o celular de verdade.

**Validação da técnica:** BlueStacks, cópia de teste, nos mesmos três formatos, com imagens de teste. Celular de verdade: não testado. Outras telas que usem a mesma imagem: não procuradas.
