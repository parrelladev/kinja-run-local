# Baús da Loja: arte nova (fechados)

Três baús desenhados no VectorCraft a partir de peças do próprio jogo, para substituir os atuais `bau_*_1.webp`, que destoam (contorno de tinta, rebites, veios de madeira).

| Arquivo | Referência | Destino proposto em `offline/assets/ui/` |
|---|---|---|
| `bau_simples` | Peitoral de couro com broche âmbar (`eq_2001`) | `bau_madeira_1.webp` |
| `bau_armas` | Peitoral carmesim com olho | `bau_armamentos_1.webp` |
| `bau_equipamentos` | Peitoral de ouro e cristal (`eq_2004`) | `bau_equipamentos_1.webp` |

- `.vectorcraft`: fonte editável, em grupos nomeados (base, tampa, emblema). `.svg`: vetor. `.png`: 1280×1280. `.webp`: 640×640, o tamanho que a Loja usa. Todos com fundo transparente.
- Sem sombra nem halo embutidos: `shop.html` e `chest_open.css` já os aplicam.
- `prancha.png`: comparação com a referência, o baú atual e `act_starbox_2`, sobre as cores de cada cartão, em 410, 114 e 60 px.

**Estado:** arte pronta e vista em `shop.html` no navegador (cópia temporária, 420×800). **Não está no jogo** e não foi vista no aparelho.

**Antes de trocar:** `chest_open.js` alterna três quadros (`_1` fechado, `_2` entreaberto, `_3` aberto). Só existe o quadro fechado; trocar apenas o `_1` faz o baú virar o antigo no meio da abertura.
