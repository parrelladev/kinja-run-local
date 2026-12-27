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
| Modelo e pintura | `tools/assets/make_mage_model.py` → `mage_model.bundle`, `mage_color.png`, `mage_light.png` ([como é feito](../development/source-art/mage/README.md)) |
| Cartão, retratos, fragmento e ícones | `tools/assets/make_mage_art.py` → `mage_card.png`, `mage_icons.png`, `offline/native/mage_icons.h` |
| Execução | `offline/native/extra_heroes_runtime.h`, a mesma do Robin, agora com uma lista de heróis |

- **Estrelas.** Cópia do tiro da Varinha Gelada (`Weapon_1002_1`), que faz curva até o inimigo, com o efeito roxo `FX_zidan_fenshen_advance`. O jogo guarda o nome do efeito em campos privados: cada objeto do caminho é copiado antes da troca, e a Varinha não muda.
- **Aparência própria nas tabelas.** Linha nova em `HeroShow` (1010, com as câmeras do Robin) e duas em `ResourceCfg` (1010 e 2010).
- **Cinco cartões na tela.** A barra não rola e só cabiam quatro. `fit_cards` encolhe a fila e o conteúdo dos cartões. O jogo desliza os cartões 880 unidades ao abrir o treino; a margem à esquerda existe para nenhum pedaço sobrar no canto.
- **Limite de 1 MB** por arquivo em `read_asset`: a pintura vai em 256 cores.

## Validação (26/12/2026)

**Visto no BlueStacks**, pacote isolado, com o mesmo código da `v3.1.0-lab-mage2` (a `mage1` com o cartão final):

- `test_heroes.py` com os cinco heróis: tudo certo em 169 s. Ícones, 24 alternâncias entre heróis, obter, nível 5, 8 estrelas, selecionar, reiniciar e começar partida, sem crash;
- estrelas saindo em leque, fazendo curva e acertando inimigos (369 de dano por acerto, nível 20 e 8 estrelas);
- **Capítulo 1 até a vitória**, com a Varinha Gelada: 106 inimigos, chefe incluído, em 238 s, e 5 fragmentos dele (10 → 15). Foi com a variante de teste que aumenta o dano, então não diz nada sobre equilíbrio;
- as oito armas nível 100 (1001 a 1008) no menu e no começo de uma partida, sem crash;
- tela de heróis (troca dos cinco e giro) e depois Desafios, 30 voltas sem queda. É o caminho que congelou no protótipo em HTML, que não faz parte desta versão;
- cartão, retrato, fragmento, oito ícones e textos em português; corrida, salto e queda;
- login com a preparação falhando no meio (um método que o jogo não tem): abriu normalmente, sem os heróis novos. Essa falha não tinha sido exercitada com o Robin.

**Testes de host:** os 19 passaram, com os C++ executados no emulador.

**Não testado:** celular físico; `v3.1.0-lab-mage2` instalada; especial Celestial, Pactos, eventos e Reinos; efeito medido dos talentos 4 e 6; outras línguas na tela (traduções sem revisão de falantes); importar o `save-mago.kinjabak` pela tela.

## Limites conhecidos

- **Backup:** qualquer versão sem ele recusa um backup que o tenha, inclusive a que lançar só o Robin. Instalar uma versão assim por cima de um save com ele não é seguro.
- Os dois heróis novos entram juntos: se a preparação de um falhar, os dois ficam fora da sessão.
- Aparece espelhado em relação ao desenho: o bracelete pontudo fica do outro lado.
- O último cartão da barra perde uma pontinha do aviso vermelho no canto.
- "Caminho do Herói" (Conquistas) não o conta.
