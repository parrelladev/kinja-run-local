# Mago das Sombras: fontes da arte

`reference_turnaround.jpg`: quatro vistas criadas pelo usuário no Gemini (26/12/2026). Foram desenhadas sobre o corpo do Robin e coincidem com ele em poucos pixels.

`model_preview.jpg` (com a primeira pintura): em cima, a referência; no meio, o modelo nas mesmas vistas; embaixo, em diagonal.

## Como o modelo é feito

`tools/assets/make_mage_model.py`, sem Blender nem serviço externo:

1. cabeça, orelhas, braços, braceletes, garras, pernas e cauda são os do Robin, já com os movimentos;
2. chapéu, cachecol, capa, túnica, livro, bolsa, poções, brincos e argola da cauda são modelados no script;
3. a pintura é a própria referência: cada pixel mistura as vistas que o enxergam ([por quê](../../../testing/HERO_MAGE.md#pintura-refeita-27122026)).

Cerca de 6.200 vértices e 5.900 triângulos (o Robin tem 4.900 e 5.800).

## Artes do usuário (`art/`)

Geradas por ele no Gemini a partir dos pedidos do projeto: `card.png`, `portrait.png`, `icon_1.png` a `icon_8.png` e as quatro vistas em alta definição. `turnaround_hd.jpg` são essas vistas já alinhadas à primeira referência (coincidência de 97% do contorno); é ela que pinta o modelo. Trocar um arquivo e rodar `make_mage_model.py` e `make_mage_art.py` atualiza o jogo.

O herói e o que foi testado: [HERO_MAGE](../../../testing/HERO_MAGE.md).
