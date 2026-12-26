# Baús da Loja: arte nova (fechados)

Três baús desenhados no VectorCraft a partir de peças do próprio jogo, para substituir os atuais `bau_*_1.webp`, que destoam (contorno de tinta, rebites, veios de madeira).

| Arquivo | Referência | Destino proposto em `offline/assets/ui/` |
|---|---|---|
| `bau_simples` | Peitoral de couro com broche âmbar (`eq_2001`) | `bau_madeira_1.webp` |
| `bau_armas` | Peitoral carmesim com olho | `bau_armamentos_1.webp` |
| `bau_equipamentos` | Peitoral de ouro e cristal (`eq_2004`) | `bau_equipamentos_1.webp` |

- `.vectorcraft`: fonte editável, uma peça por grupo nomeado. `.svg`: o mesmo desenho, com filtros de luz. `.png`: 1280×1280. `.webp`: 640×640, o tamanho que a Loja usa. Todos com fundo transparente.
- **Pintura (2ª versão):** a primeira era chapada demais perto dos originais. Agora cada peça tem relevo iluminado, espessura, sombra de contato e um material próprio: emborrachado, laca, marfim polido, ouro e gema.
- **Gerador:** `tools/assets/chests/` (`paint.py` = materiais; `simples.py`, `armas.py` e `equipamentos.py` = peças). `python tools/assets/chests/armas.py saida.svg` refaz o SVG. Abra-o no VectorCraft, ajuste os efeitos raster para 144 ppi e exporte o PNG em escala 2.
- A sombra no chão e o halo não estão embutidos: `shop.html` e `chest_open.css` já os aplicam.
- `prancha.png`: comparação com a referência, sobre as cores de cada cartão, em 480 e 114 px.

**Estado:** arte pronta e vista em `shop.html` no navegador (cópia temporária, 420×800). **Não está no jogo** e não foi vista no aparelho.

**Antes de trocar:** `chest_open.js` alterna três quadros (`_1` fechado, `_2` entreaberto, `_3` aberto). Só existe o quadro fechado; trocar apenas o `_1` faz o baú virar o antigo no meio da abertura.
