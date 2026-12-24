# Cortina na troca de telas HTML (após v2.6.0)

## Relato

Ao abrir uma tela HTML depois de outra (ex.: pausa e depois morte), a anterior aparece por um instante.

## Causa (leitura do código; não medida em aparelho)

O `WebView` único guarda a última página desenhada. `showOverlayUi` o tornava visível e só depois chamava `loadUrl`, então o quadro antigo aparecia até a página nova ser desenhada. Ao reabrir a mesma tela, o mesmo valia para os dados antigos.

## Correção (`OfflineActivity.java`)

1. Ao abrir uma tela que não estava visível, o `WebView` fica com alpha `0.01` antes do `VISIBLE` (não 0, para continuar sendo desenhado) e consome os toques.
2. Página carregada, `setState` e `enter` executados, `postVisualStateCallback` (API 23) avisa que está pronta para desenhar, e o alpha volta a 1.
3. Rede de segurança, porque o jogo pode estar congelado atrás: revela mesmo assim após 3 s sem carregar ou 1,5 s sem o aviso de desenho.
4. Sem cortina: atualização da tela já aberta (não pisca) e a primeira criação do `WebView` (não há quadro antigo).
5. `onPageFinished` ignora uma página que já foi substituída por outra durante o carregamento.

Limpar com `about:blank` ao fechar foi descartado: o carregamento é assíncrono e um `WebView` oculto e pausado pode não redesenhar.

## Validação

Compilação e validador do wrapper. Não há teste de host para a `OfflineActivity`. Tela não vista.

APK de teste `build/kinja-run-offline-v2.6.0-lab-curtain1.apk` (commit `2231417`), assinado com a chave de laboratório, SHA-256 `8D1BFD0AECE1C6CE6447F0D4DA0FCCB2CC2C88BC73771B13279B34F932A30AFB`. Não instalado pelo agente.

24/12/2026: o usuário testou essa build e relatou que ficou funcional. O relato não detalha quais passos do roteiro foram feitos.

## Não validado

- Cada passo do roteiro abaixo, individualmente, e os limites de segurança (3 s e 1,5 s). O carregamento não ficou mais rápido: pode haver um instante com o jogo parado antes da tela nova.
- Congelamento do compositor sobre o `SurfaceView` da Unity, como na v2.2.2. Lá a causa era uma animação; aqui o alpha muda uma única vez.

## Como testar

1. Pausar, continuar e morrer: a tela de morte não pode mostrar a pausa.
2. Pausar duas vezes seguidas: sem dados antigos. Pausar e encerrar a partida.
3. Loja, Desafios, Loja; Configurações, Backup; comprar um baú na Loja.
4. Tocar na tela durante a troca: nada chega à luta.
5. Reviver: o jogo responde.
6. Se o jogo ficar parado sem tela, esperar 3 s, depois minimizar e voltar, e anotar se a tela apareceu.
