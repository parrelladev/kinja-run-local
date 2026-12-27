# Escolha do primeiro herói (em construção)

Pedido do usuário (27/12/2026): um jogador novo escolhe com qual herói começar; os outros são liberados depois.

![A tela, no navegador](images/first-hero.jpg)

**Estado:** só a página, vista no navegador. Ainda **não está ligada ao jogo**, e o visual espera a aprovação do usuário.

| Parte | Arquivo |
|---|---|
| Página e textos (16 línguas, sem revisão de falantes) | `offline/assets/ui/first_hero.html`, `first_hero_i18n.js` |
| Personagens correndo: `run_<id>.webp`, cerca de 3,4 MB no total | `offline/native/test_camera.h` e `tools/assets/record_heroes.py` gravam dentro do jogo, com fundo transparente; `make_hero_runs.py` acha a repetição |
| Cartões: `hero_card_<id>.webp` | `tools/assets/make_first_hero_art.py` |

**As marcas de 1 a 3** comparam os heróis, não são números do jogo. "Grupos" e "Um inimigo" vêm da [arena](../development/QA_CHANNEL.md#arena-de-teste-medir-a-força-de-um-herói), no nível máximo; no começo, os cinco são quase iguais. "Defesa" vem do que os talentos fazem, sem medição.

**Cuidados:** uma animação por vez, sem lista que rola e sem `transform` nos cartões, por causa da queda do driver descrita nas armadilhas do guia. Repetir aquele teste quando estiver no jogo.

**Falta:** abrir só em perfil novo, gravar a escolha, liberar a Lâmina por fragmentos, `KinjaBridge.firstHero`, Backup, e testar no BlueStacks e no celular.
