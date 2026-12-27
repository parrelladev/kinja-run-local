# Lâmina da Vingança como SR (herói 1001)

Pedido do usuário (27/12/2026): o jogador novo vai escolher o primeiro herói, e a Lâmina, única R, precisa valer o mesmo que os outros.

![Em cima, antes; embaixo, depois](images/hero-blade-sr.jpg)

## O que mudou

| | Antes | Agora |
|---|---|---|
| Raridade dela e do fragmento 701001 | R | SR |
| Nível 20 | velocidade de ataque +15% | +20% |
| Nível 40 | ataque +15% | +20% |
| Nível 60 | ataque +20% por 3 s ao levar dano | igual |
| Nível 80 | HP +20% | igual |
| Nível 100 | resiste a 1 golpe fatal por partida, só ela | vale para **todos os heróis** |

Atributos base, habilidade e preço (80 fragmentos) não mudaram: já eram iguais aos dos SR, ou não precisavam de mudança. Vale para quem já joga, sem mexer no save, que não guarda raridade nem bônus.

## Como funciona

- `tools/assets/make_blade_data.py` gera `offline/native/blade_data.h`: um buff e um texto novos, e as linhas mudadas de `HeroCfg` 1001 e `Item` 701001.
- `extra_heroes_runtime.h`: `plan_blade` confere tudo antes; `change_blade` muda só `quality`, `level_buff` e `buff_target` dos objetos originais, antes de `HeroManager.InitCfgData`. Se a preparação dos heróis novos falhar, ela continua R.
- `tools/assets/make_blade_card.py` troca o azul do cartão original pelo magenta dos SR (`blade_card.png`). `blade_plate` o põe na fila. As outras telas mudam sozinhas pela raridade.

## Validação (27/12/2026, BlueStacks, cópia de teste)

- As telas da imagem, em português.
- **Nível 100 em outro herói:** Mago no nível 1, mesma pista, mesmo golpe. Com a Lâmina no 99, morre direto; no 100, fica com 1 de vida e cai no golpe seguinte, 0,3 s depois. Repetido em duas pistas. Não há tempo de proteção.
- **Força, nível 100 e 8 estrelas** ([arena](../development/QA_CHANNEL.md#arena-de-teste-medir-a-força-de-um-herói)): dois inimigos, 25.800 por segundo (antes 21.700); um inimigo, 14.100 (antes 14.500, dentro da variação).
- `test_heroes.py` com os cinco heróis: tudo certo em 191 s. Os 20 testes de host passaram, com os C++ no emulador.

**Não testado:** celular; build `v3.2.0-lab-blade1` instalada; o texto curto do nível 100 na tela (a foto mostra o anterior, que não cabia); outras línguas, sem revisão de falantes; o Pacto que proíbe reviver junto com a proteção.
