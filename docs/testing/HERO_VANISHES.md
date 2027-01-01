# O herói some e a partida para de andar

Achado em 31/12/2026, no Desafio Diário, durante os testes de progressão. **Defeito do jogo original 1.9.1**, presente também na v3.2.0. Corrigido na v3.2.1 e na branch `feature/progressao-justa`.

## O que o jogador vê

No meio da corrida o herói desaparece, a pista some e nada mais acontece. O botão de pausa não responde. O Voltar do Android ainda abre a pausa, e Encerrar funciona.

No log da Unity: `Infinity or NaN floating point numbers appear when calculating the transform matrix for a Collider`, com `SceneWidgetCreator/Static/Player`.

## Causa

1. Quando o herói apanha, `GameSceneManager.OnHeroBruise` para o relógio por um instante (`Time.timeScale = 0`, em `0x269554c`), para dar peso ao golpe.
2. `PlayerCtrl.FixedUpdate` (`0x272040c`) aplica o próximo pulo da fila como `força × (1 ÷ timeScale)` (`0x27205f8`). Com zero, dá infinito, e infinito × 0 no eixo Z dá NaN.
3. A Unity não roda a física com o relógio parado. Mas se o quadro foi lento, ainda há passos dele por rodar depois do golpe, e o seguinte encontra o zero.

Precisa de três coisas juntas: apanhar, um pulo na fila e um quadro lento. Por isso varia de partida para partida e aparece mais com o aparelho cansado. **Pode acontecer em qualquer modo.**

## Correção

`offline/native/physics_guard.h`: com o relógio em zero, o passo de física é pulado. Nenhum tempo passou, então não há o que mover; o pulo fica na fila e sai no passo seguinte. Nada muda com o relógio andando.

## Validação

BlueStacks, cópia isolada.

- **Reprodução forçada, na campanha (Cap. 20), na mesma partida** (`probe stop` e `probe break`, no [canal de testes](../development/QA_CHANNEL.md)): com a proteção, 4 pulos em 4 seguiram normais; sem ela, o primeiro levou a posição de `9.07,-47.70,3.67` para `nan,nan,nan` e a tela ficou como no defeito.
- **Repetido no código da v3.2.1 (01/01/2027), também no Cap. 20:** com a proteção, 13 pulos forçados em 13 seguiram normais, em duas partidas; sem ela, 3 em 4 levaram a posição a `nan`. Um pulo forçado sem proteção **nem sempre** quebra, então a primeira série, de 4, provava menos do que parecia. Na v3.2.1 final, já com os baús, o som e a abertura: 4 em 4 com a proteção, e `nan` no primeiro pulo sem ela.
- **Partidas comuns do Desafio Diário:**

| Versão | Travou | Não travou |
|---|---:|---:|
| Sem a correção (`main` e branch) | 5 | 9 |
| Com a correção | 0 | 4 |

Nas quatro partidas com a correção, a proteção agiu sozinha pelo menos 5 vezes em cada uma (o registro para em 5): o relógio parado no meio da física é comum; o travamento é que depende do pulo na fila. Essas partidas foram mais curtas (160 a 180 s, contra cerca de 260), então os números sozinhos provam menos que a reprodução forçada.

**Não visto:** celular.

## Uma queda à parte

Na primeira abertura depois de instalar a cópia com a sonda, o jogo fechou uma vez, dentro de `libil2cpp.so` (`0xdebf6c`). Não se repetiu em quatro aberturas do zero. Causa desconhecida; soma-se à queda rara já anotada em [LOADING_SCREEN](../development/LOADING_SCREEN.md#o-pedido-de-permissão).
