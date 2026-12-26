# Chave dos baús de Armas e de Equipamentos

Arte própria para o item 1002, que abre os dois baús e era a chave roxa do antigo Diamond Chest. Só o desenho mudou: item, saldo e regras são os mesmos.

- **Desenho:** silhueta e contorno da chave original; corpo em marfim (friso do baú de Armas), chifres vermelhos e uma gema metade rubi (Armas), metade cristal (Equipamentos), com a pupila do baú original no meio. Marfim, e não ouro, para não sumir no botão amarelo.
- **Arquivos:** `chave_baus.svg` (fonte) e `chave_baus.png`. `python tools/assets/make_chest_key.py` refaz os dois e grava `icon_key.png` (107×140) e `it_1002.webp` (98×128) em `offline/assets/ui`.
- **Onde aparece:** Loja, Desafios, prêmios dos baús e das Atividades, todas em HTML.
- **Onde não aparece:** telas nativas do jogo que mostrem o item 1002 ainda leem a chave roxa do atlas `ItemIcon`. Quais telas são não foi levantado.
- **Validação:** Loja e Desafios no navegador. Sem aparelho.
