# Baús da Loja: arte nova

Três baús em 3D com a forma do Diamond Chest original do jogo e os materiais de três peitorais. Substituíram os `bau_*` antigos, que destoavam.

| Arquivos | Materiais | Destino em `offline/assets/ui/` |
|---|---|---|
| `bau_simples_{1,2,3}` | Couro emborrachado, lona oliva e âmbar (`eq_2001`) | `bau_madeira_{1,2,3}.webp` |
| `bau_armas_{1,2,3}` | Laca carmesim, marfim e olho de fenda | `bau_armamentos_{1,2,3}.webp` |
| `bau_equipamentos_{1,2,3}` | Ouro, cristal azul e gema ciano (`eq_2004`) | `bau_equipamentos_{1,2,3}.webp` |

- Quadros: `_1` fechado, `_2` entreaberto, `_3` aberto, os mesmos que `chest_open.js` alterna. `.png` 1280×1280, `.webp` 640×640, fundo transparente.
- **Forma:** modelada do zero, olhando os quadros originais (blocos laterais, miolo em barril, aba grossa, medalhão com espinhos, pés quadrados). A malha do jogo não foi extraída nem usada.
- A sombra no chão não está embutida: `shop.html` e `chest_open.css` já a aplicam. O brilho interno dos quadros 2 e 3 está embutido.
- `prancha.png`: original e referência em cima, os três quadros, e a comparação em 122 px.

**Gerar de novo** (`tools/assets/chests3d/`; precisa de GPU com WebGL2, numpy, scipy e Pillow):

1. `python serve.py <pasta temporária> 8942`
2. Abrir `http://127.0.0.1:8942/render.html` e rodar `all(1280, 512)` no console. Terminou quando `res` tem 9 itens.
3. `python export.py <pasta temporária> docs/development/source-art/chests`

Forma, materiais e câmera ficam em `chest.glsl`; ângulo da tampa e enquadramento, em `render.html`.

**Estado:** em uso em `offline/assets/ui`. Vistos na Loja e na animação de abertura no navegador (420×800). Arte e animação aprovadas pelo usuário na `v3.0.0-lab-chests1`.

**Posição no cartão:** o quadro fechado tem espaço vazio em cima, reservado à tampa aberta, então o desenho fica baixo. `shop.html` compensa por baú com `--art-x`/`--art-y`. Se o enquadramento mudar, meça de novo.

**APK atual:** `v3.0.0-lab-chests2` (commit `af2a518`), igual ao anterior mais a centralização na Loja, SHA-256 `CE6221E0B84AD2F8DF17A30E6E7CFA3D9CEEF64BD8AB198B4194D50A601DA5B9`; mesmas conferências, não instalado.

**APK anterior:** `v3.0.0-lab-chests1` (commit `85728b1`, package `audit1`, mesma `.so` da `lab-summary5`), SHA-256 `1EA0172BD2B176939FB99896E368B587BDA5E61BF16EEDD2CE0D9377BEEB8BAF`. Certificado, `.so`, seeds e os 244 arquivos de `assets/ui` conferidos; visto pelo usuário no jogo.

Ao gerar de novo, copie os `.webp` para os nomes de destino da tabela. As versões desenhadas no VectorCraft foram descartadas; estão no commit `f86550b`.
