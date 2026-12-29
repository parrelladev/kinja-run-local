# 0002 — Primeiro herói: habilidade, 3D e ícones do menu

> **Status:** Aplicada na `main` e incluída na build normal `v3.2.0` (ver [FIRST_HERO.md](../testing/FIRST_HERO.md)). O registro abaixo preserva o contexto original da deliberação.

Decisões tomadas pelo Claude na noite de 27/12/2026, com autorização do usuário para decidir sozinho. **Esperam a validação dele.** Tudo na branch `feature/primeiro-heroi`, sem push.

| # | Assunto | Decisão | Motivo |
|---|---|---|---|
| 1 | Ícones cinza no nível 2 | Redesenhar os cadeados na hora ([MENU_LOCKS](../testing/MENU_LOCKS.md)) | Defeito só de desenho |
| 2 | Habilidade do herói antes do Capítulo 5 | Funciona desde a primeira partida; o menu Heróis continua no Capítulo 5 | Votação, abaixo |
| 3 | Personagens da tela de escolha | Modelos 3D do jogo, parados numa pose, desenhados na página | Pedido do usuário |
| 4 | De onde vêm as poses | Animações paradas que o jogo já tem | Sem arte nova para fazer |
| 5 | Movimento | O herói respira, entra girando e gira com o dedo | A pose continua viva |
| 6 | Aparelho sem 3D | Mostra uma figura parada da mesma pose | A escolha é obrigatória: a página não pode ficar vazia |
| 7 | Vídeos antigos | Apagados do projeto (continuam no histórico do Git) | Ninguém mais usa |
| 8 | Congelamento ao abrir Desafios depois do 3D | Destruir a página logo após a escolha ([medição](../testing/FIRST_HERO.md#o-congelamento-encontrado-e-corrigido)) | Defeito que o 3D trouxe, achado no teste repetido |
| 9 | Fechamento raro ao abrir a página, no BlueStacks | Registrado, sem correção | Acontece antes de a nossa página existir |
| 10 | Texto do Cavaleiro | Sem mudança | A página já diz que ele freia tiros e mostra ataque 1 e defesa 3 |

## Votação: a habilidade do herói inicial

Três agentes deliberaram separados. Resultado: **3 a 0 para a opção B**.

- **A.** Manter como estava: menu e habilidade no Capítulo 5.
- **B.** Habilidade desde a primeira partida, menu no Capítulo 5.
- **D.** Abrir também o menu mais cedo. Foi a segunda opção dos votos, com datas diferentes.

Motivos: a tela prometia uma habilidade que não fazia nada; a economia e os fragmentos não mudam; é a menor alteração. Riscos levantados: o Cavaleiro só tem defesa, e a escolha não pode ser trocada até o Capítulo 5.

## Para voltar atrás

- **Habilidade:** tirar o hook de `FuncManager.FuncIsOpen` em `first_hero.h` e na instalação dos hooks.
- **Pose de um herói:** trocar uma palavra em `make_hero_3d.py` ([FIRST_HERO](../testing/FIRST_HERO.md#os-heróis-em-3d)).

## Atenção antes do push

`hero3d_1001.js`, `hero3d_4002.js` e `hero3d_4003.js` contêm a malha e a pintura originais do jogo, e o repositório é público. Ele já tem imagens do jogo, mas modelos 3D originais são novidade. A decisão de publicá-los é do usuário.
