# Escolha do primeiro herói

Pedido do usuário (27/12/2026): um jogador novo escolhe com qual herói começar; os outros são liberados depois.

![A tela, no navegador](images/first-hero.jpg)

**Estado:** ligada ao jogo, com o visual aprovado pelo usuário. Na branch `feature/primeiro-heroi`, à espera do teste dele no celular.

| Parte | Arquivo |
|---|---|
| Página e textos (16 línguas, sem revisão de falantes) | `offline/assets/ui/first_hero.html`, `first_hero_i18n.js` |
| Personagens correndo: `run_<id>.webp`, cerca de 3,4 MB no total | `offline/native/test_camera.h` e `tools/assets/record_heroes.py` gravam dentro do jogo, com fundo transparente; `make_hero_runs.py` acha a repetição |
| Cartões: `hero_card_<id>.webp` | `tools/assets/make_first_hero_art.py` |

**As marcas de 1 a 3** comparam os heróis, não são números do jogo. "Grupos" e "Um inimigo" vêm da [arena](../development/QA_CHANNEL.md#arena-de-teste-medir-a-força-de-um-herói), no nível máximo; no começo, os cinco são quase iguais. "Defesa" vem do que os talentos fazem, sem medição.

**Cuidados:** uma animação por vez, sem lista que rola e sem `transform` nos cartões, por causa da queda do driver descrita nas armadilhas do guia.

## Como funciona no jogo

O jogo espera o nosso login local terminar. Em `offline/native/first_hero.h`:

1. `account_init_hook` chama `hold_login`. Perfil novo é o que não tem nenhum `seed_*.json` em `offline_save/`. Quem já joga ou importou um Backup não vê nada disso.
2. A página abre e o login fica esperando. Voltar não a fecha. Fechar o jogo sem escolher não grava nada: ela volta na próxima vez.
3. `KinjaBridge.firstHero(id)` (ação 901) grava `seed_heroes.json` só com o escolhido e termina o login. O primeiro talento é preenchido pelo reparo que já existia.
4. Se a gravação falhar, a página volta e o jogador tenta de novo.

Os outros heróis se liberam com 80 fragmentos. A regra não mudou: a partir do Capítulo 5, as vitórias dão os do primeiro herói que falta, agora podendo ser a Lâmina (701001). Se os dados do Robin e do Mago não carregarem, a página oferece os três originais, e quem só tem um dos novos corre com a Lâmina naquela sessão, sem mudar o save.

![A Lâmina bloqueada e liberada](images/first-hero-locked.jpg)

## Validação (27/12/2026, BlueStacks, cópia de teste)

- `tools/qa/test_first_hero.py`, com os cinco heróis: escolha, save, segunda abertura sem a página, começo de partida, Voltar, fechar sem escolher, 25 s de demora e toque duplo. Tudo certo em 209 s.
- Lâmina bloqueada, liberada com 80 de 85 fragmentos.
- Sem os heróis novos: página com três heróis; save só com o Mago abre, joga e não muda.
- Página e depois Desafios: 8 voltas inteiras, sem queda do driver de vídeo.
- `test_heroes.py` em 190 s e os 20 testes de host, com um caso novo para a ordem dos fragmentos.

**Uma falha não explicada:** em cerca de 40 aberturas, uma não mostrou a página em 60 s. Não se repetiu em 20 seguidas. Suspeita, sem prova: o roteiro apertou Voltar duas vezes ao dispensar o login do Google Play.

**Não testado:** celular; build `v3.2.0-lab-first1` instalada; Backup de um save sem a Lâmina pela tela (a regra de validação aceita); ganhar os fragmentos dela numa vitória de verdade; falha de gravação.
