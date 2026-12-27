# Mago das Sombras (herói 4005)

Quinto herói. Diferente do Robin, não existia no jogo: o personagem foi criado pelo usuário no Gemini. Tema de escuridão, a pedido dele, porque a Espadalma Luafria já é a heroína da lua.

![Mago das Sombras no jogo](images/hero-mage.jpg)

## O que ele faz

| Estrela | Talento | Efeito |
|---|---|---|
| 1 | Estrelas Sombrias | 3 estrelas que perseguem os inimigos a cada 5 s, 100% do ataque cada |
| 2 | Aprimoramento de ataque | ATQ do herói +20% (buff original 20300101) |
| 3 | Constelação Sombria | 5 estrelas |
| 4 | Fome da Escuridão | Cada inimigo abatido aumenta o dano (cópia do buff 16) |
| 5 | Núcleo do Abismo | Dano das estrelas +100% |
| 6 | Trato Sombrio | Quanto menos HP, mais dano (cópia do buff 37) |
| 7 | Constelação Sombria II | 7 estrelas |
| 8 | Senhor da Escuridão | Estrelas a cada 3 s |

Níveis 20/40/60/80/100: velocidade de ataque +20%, ATQ +20%, dano crítico +30%, HP +20% e velocidade de ataque de todos +10%. Atributos e custos são os do herói 4003. Fragmento 704005: as vitórias o dão a quem já tem os quatro anteriores. **O equilíbrio foi só calculado.**

## Como funciona

| Parte | Arquivo |
|---|---|
| Dados e textos nas 16 línguas | `tools/assets/make_mage_data.py` → `offline/native/mage_data.h` |
| Modelo e pintura | `tools/assets/make_mage_model.py` → `mage_model.bundle`, `mage_color.jpg`, `mage_light.png` ([como é feito](../development/source-art/mage/README.md)) |
| Cartão, retratos, fragmento e ícones | `tools/assets/make_mage_art.py` → `mage_card.png`, `mage_icons.png`, `offline/native/mage_icons.h` |
| Execução | `offline/native/extra_heroes_runtime.h`, a mesma do Robin, agora com uma lista de heróis |

- **Estrelas.** Cópia do tiro da Varinha Gelada (`Weapon_1002_1`), que faz curva até o inimigo, com o efeito roxo `FX_zidan_fenshen_advance`. O jogo guarda o nome do efeito em campos privados: cada objeto do caminho é copiado antes da troca, e a Varinha não muda.
- **Aparência própria nas tabelas.** Linha nova em `HeroShow` (1010, com as câmeras do Robin) e duas em `ResourceCfg` (1010 e 2010).
- **Fila de heróis que arrasta.** Os cartões têm o tamanho original. O jogo já tinha a fila numa lista de rolagem (`UIScrollView` em `HeroItemPanel`, `UIDragScrollView` em cada cartão), mas na vertical e com janela de 986 unidades, maior que a tela: nunca se mexia. `free_row` a põe na horizontal, com a largura da tela, perguntando a escala ao `UIRoot` (durante a criação da tela ela ainda não está embaixo dele, e a resposta seria 1). `show_card` traz inteiro para a vista o herói escolhido. A primeira versão encolhia os cartões (`v3.1.0-lab-mage1` e `mage2`), e a moldura não encaixava: rejeitada pelo usuário.
- **Fila e treino.** Ao abrir o treino, o jogo empurra a fila uma distância fixa, que só basta para a fila não arrastada: com o Mago sobrava um pedaço do primeiro cartão no canto (visto pelo usuário na `mage3`). `train_hook` a devolve ao início na saída, e `train_back_hook` a traz de volta, sem passar do fim.
- **Limite de 3 MB** por arquivo em `read_asset` (era 1 MB): a pintura é um JPG de 2048×2048.

## Validação (26/12/2026)

**Visto no BlueStacks**, pacote isolado, código da `v3.1.0-lab-mage4`, salvo indicação:

- `test_heroes.py` com os cinco heróis: tudo certo em 194 s. Arrastar a fila, treino sem sobra de cartão, ícones, 24 alternâncias entre heróis, obter, nível 5, 8 estrelas, selecionar, reiniciar e começar partida, sem crash;
- estrelas saindo em leque, fazendo curva e acertando inimigos (369 de dano por acerto, nível 20 e 8 estrelas);
- fila de heróis: arrastar em cinco velocidades, tocar num cartão cortado, abrir com o Mago escolhido, ir ao treino e voltar. Vai até o último cartão em 720×1280, 1080×2400 e 1200×1600. Não responde no primeiro meio segundo, enquanto os cartões entram;
- treino aberto e fechado com cada um dos cinco heróis, e com a fila ainda deslizando: nada sobra no canto e a fila volta ao lugar;
- **Capítulo 1 até a vitória** (código da `mage2`; só a fila mudou depois), com a Varinha Gelada: 106 inimigos, chefe incluído, em 238 s, e 5 fragmentos dele (10 → 15). Foi com a variante de teste que aumenta o dano, então não diz nada sobre equilíbrio;
- as oito armas nível 100 (1001 a 1008) no menu e no começo de uma partida, sem crash;
- tela de heróis (troca dos cinco e giro) e depois Desafios, 30 voltas sem queda na `mage2` e 15 com arraste na fila nova. É o caminho que congelou no protótipo em HTML, que não faz parte desta versão;
- cartão, retrato, fragmento, oito ícones e textos em português; corrida, salto e queda;
- login com a preparação falhando no meio (um método que o jogo não tem): abriu normalmente, sem os heróis novos. Essa falha não tinha sido exercitada com o Robin.

**Testes de host:** os 19 passaram, com os C++ executados no emulador.

**Cartão (27/12/2026):** quarta arte do usuário, vista na fila no BlueStacks; build `v3.2.0-lab-card1`, não instalada.

**Usuário:** testou a `v3.1.0-lab-mage4` e relatou que passou, sem detalhes por item.

**Não testado item por item:** especial Celestial, Pactos, eventos e Reinos; efeito medido dos talentos 4 e 6; outras línguas na tela (traduções sem revisão de falantes); importar o `save-mago.kinjabak` pela tela.

## Pintura refeita (27/12/2026)

**Relato do usuário:** o desenho está em alta qualidade, mas o Mago em 3D parece craquelado e mal definido.

| Causa | Correção |
|---|---|
| Cada triângulo copiava uma das quatro vistas; onde a vista mudava, a pintura quebrava em zigue-zague | Cada pixel calcula onde está no corpo e mistura as vistas que o enxergam |
| Desenho com 3 pixels por ponto, reduzido a 1,3 e a 256 cores (e a 0,9 na tela de escolha) | 2048×2048 em cores cheias: 1,7 no corpo e cerca de 2,5 no rosto |
| A dobra da máscara do Robin passava por cima dos olhos | Olhos e bochechas alisados (`smooth_face`) |
| Garras pintadas com pedaços de dedo | A pintura do Robin diz onde elas estão |
| Na tela de escolha, o contorno vazava nas dobras, em linhas pretas finas | Contorno recuado em `hero3d.js`, para os cinco heróis |

![Antes e depois](images/mage-paint.jpg)

**Validação:** no navegador, de quatro ângulos. **No jogo (BlueStacks, cópia de teste com o mesmo código):** tela de heróis de três lados e começo de partida, com `test_heroes.py` inteiro certo em 196 s. Build `v3.2.0-lab-first6` gerada e conferida; não instalada.

![O Mago no jogo](images/mage-paint-in-game.jpg)

 Sobra: a barra da capa e o cachecol ainda têm poucas pontas e atravessam o corpo em algumas poses.

## Limites conhecidos

- **Aranhas penduradas:** as estrelas não as acertam. Visto na arena de teste em 27/12/2026; causa não investigada.
- **Backup:** qualquer versão sem ele recusa um backup que o tenha, inclusive a que lançar só o Robin. Instalar uma versão assim por cima de um save com ele não é seguro.
- Os dois heróis novos entram juntos: se a preparação de um falhar, os dois ficam fora da sessão.
- Aparece espelhado em relação ao desenho: o bracelete pontudo fica do outro lado.
- "Caminho do Herói" (Conquistas) não o conta.
