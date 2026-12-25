# Como as animações dos especiais Primordiais foram feitas

Guia para refazer, ajustar ou criar um especial. O que cada um mostra e o que foi testado está em [PRIMORDIAL](../testing/PRIMORDIAL.md); os números de dano, em [PRIMORDIAL_BALANCE](PRIMORDIAL_BALANCE.md). Código: `offline/native/primordial_fx.h`.

## Ideia geral

Todo especial tem quatro partes:

1. **Entrada.** A luz fecha no herói e explode (`gather`), com a cor do especial.
2. **Clima.** A tela muda de cor (`tint`) e algo acontece no fundo: neve, brasas, lua (`ambience`).
3. **Impacto.** Cada inimigo atingido mostra o efeito em cima dele, e o dano cai no mesmo instante (`land`).
4. **Final.** Uma onda, um estouro ou uma revoada avisa que acabou (`end_fx`).

A primeira versão falhou por usar desenhos que caíam na tela sem relação com os inimigos. A regra que resolveu: **nada acontece "na tela"; tudo acontece em alguém.**

## As três camadas

| Camada | O que é | Serve para | Fica |
|---|---|---|---|
| Desenho (`Part`) | Imagem 2D na interface | Entrada, clima, cortes, garras, almas, flechas | Sempre por cima do cenário e dos personagens |
| Efeito do jogo (`Vfx`) | Prefab original de partículas ou modelo 3D | Impactos, raio, tornado, morcegos | Dentro do cenário |
| Chão (`ground_*`) | Placa 3D deitada no chão | Aura da Nevasca | Embaixo do herói |

Para pôr algo **embaixo** de um personagem, use a camada do chão: um desenho da interface sempre cobre o cenário, em qualquer profundidade.

## Desenhos

- `tools/assets/make_primordial_fx.py` desenha tudo em Python e gera `offline/assets/ui/prim_fx.png` (uma folha com todas as imagens) e `offline/native/primordial_atlas.h` (onde está cada uma). Também gera `prim_rune.png`, a aura do chão. A única arte que vem do jogo é a lâmina do Ciclone.
- Imagens brancas (brilho, anel, risco, fumaça, corte) recebem cor na hora, então servem para todos os especiais.
- São 64 imagens reaproveitadas, 14 delas atrás das outras. Se faltarem, o desenho extra é pulado.
- `emit(Art::X, x, y, vida, tamanho inicial, tamanho final, cor, opacidade)` cria um desenho; `emit_on(id, ...)` o prende a um inimigo ou ao herói (`kHero`).
- Movimentos (`Move`): `Free` (velocidade e gravidade), `Fly` (voa até um alvo que se mexe, com curva), `Sweep` (varre em arco em volta do herói) e `Orbit` (lâminas).
- `age` negativa atrasa o começo. É assim que um golpe espera a flecha chegar.

## Efeitos do jogo

- Os prefabs foram escolhidos em um mostruário: a arena criou 56 deles, um por vez, em cima de um inimigo, e a gravação mostrou quais servem. A prancha está em `docs/testing/images/primordial-game-effects.jpg`.
- `play(caminho, id, segundos, atraso, escala)` cria com `SceneWidgetCreator.FetchPrefab` e devolve com `ResourceManager.Destroy`, as chamadas do próprio jogo.
- O cenário anda, e um efeito solto fica para trás. Por isso a posição é refeita a cada quadro a partir de `EntitysManager.GetEnemyDamagePoint`. Se o inimigo morre, o efeito mantém o lugar em relação ao herói.
- Os morcegos são o prefab `skill_bianfu`. Voam em círculo à frente do herói e mergulham na presa. O colisor é desligado enquanto voam e religado antes de voltar ao jogo, que usa o mesmo prefab.

## Chão

`ground_begin` cria uma placa (`GameObject.CreatePrimitive`), sem colisor, com o shader `Sprites/Default`, na camada do herói. `move_ground` a deita aos pés dele e a gira. Se o herói pula, ela fica no chão.

## Medidas do cenário

O caminho segue o eixo **X**, a lateral é **Z** e a altura é **Y**. Uma unidade vale de 6 a 8 pixels da interface, que tem 720 de largura, origem no topo ao centro e Y negativo para baixo. Modelos sem rotação olham para +X. `Track` guarda, por inimigo, a posição nos dois sistemas e o tamanho na tela (`size_of`); multiplicar por ele faz o mesmo efeito servir em um comum e no chefe.

## Dano junto com a imagem

O golpe entra na fila `blows` com o mesmo atraso do desenho que o causa. Quando o tempo chega, `land` mostra o impacto e `strike` aplica o dano. O tremor de câmera usa os métodos da própria `CameraFollow`.

## Como criar ou mudar um especial

1. Desenhe o que faltar em `make_primordial_fx.py` e rode o script.
2. Edite os quatro blocos do especial, separados pelo id da arma: `start_fx`, `pulse`, `land` e `end_fx` (e `ambience`, se tiver clima próprio).
3. Gere a arena (`build-native.ps1 -PrimordialArena`), onde os inimigos não morrem, o especial está sempre pronto e **TROCAR** passa para o próximo.
4. Grave com `screenrecord` e olhe quadro a quadro. Várias falhas só apareceram assim: lua cobrindo o inimigo, geada parecendo teia, morcegos de lado.
5. Veja também com um grupo e no chefe. **FASE** mata a onda e avança.
6. Confira se o inimigo continua visível e se nada importante, como tiros, fica escondido.
