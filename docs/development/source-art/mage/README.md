# Mago (quinto herói, em construção)

`reference_turnaround.jpg`: quatro vistas criadas pelo usuário no Gemini (26/12/2026). Foram desenhadas sobre o corpo do Robin e coincidem com ele em poucos pixels.

`model_preview.jpg`: em cima, a referência; no meio, o modelo nas mesmas vistas; embaixo, em diagonal.

## Como o modelo é feito

`tools/assets/make_mage_model.py`, sem Blender nem serviço externo:

1. cabeça, orelhas, braços, braceletes, garras, pernas e cauda são os do Robin, já com os movimentos;
2. chapéu, cachecol, capa, túnica, livro, bolsa, poções, brincos e argola da cauda são modelados no script;
3. a pintura é a própria referência, projetada das quatro vistas.

Cerca de 6.200 vértices e 5.900 triângulos (o Robin tem 4.900 e 5.800).

## Estado

- Modelo e pintura: vistos no BlueStacks em 26/12/2026, numa cópia de teste descartável com o mago no lugar do Robin ([in_game.jpg](in_game.jpg)): tela de heróis, treino, Equipamento, corrida, salto, queda e mergulho. A roupa acompanha braços e pernas; nenhum crash.
- Ajustes dessa sessão: pintura clareada (o pelo preto virava mancha na pista) e cor do pescoço. A cor nova do pescoço foi vista só no computador.
- Na pista ele ainda é escuro: ao ligar o herói, testar `_Emission` maior que o 1.1 do Robin.
- Falta: nome, poderes, cartão, ícones, textos, a execução para mais de um herói novo ([NEW_HERO](../../NEW_HERO.md)), arma na mão e uma partida inteira.
- No jogo, o personagem sai espelhado em relação à referência: o bracelete pontudo e o lado roxo da capa ficam do outro lado. É a orientação do corpo original.
- Os arquivos gerados ainda não vão para `offline/assets/ui`.
