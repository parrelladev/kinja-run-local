# Próximos passos e ideias em aberto

O que foi combinado ou proposto e ainda não está pronto. Ao concluir um item, tirar daqui e registrar no [guia](../../MAINTENANCE_GUIDE.md) e no relatório do sistema.

## Combinado

- **Publicar a v3.2.0 só depois da experiência do jogador iniciante** (decisão do usuário, 27/12/2026). Ele publica o release e o APK; a build normal deve ser refeita antes, porque a arte do cartão do Mago mudou depois dela.

## Em decisão: escolha do herói inicial

Pedido do usuário: um jogador novo escolhe com qual herói começar, e o herói 1001 fica um pouco mais forte.

| Ponto | Proposta | Situação |
|---|---|---|
| Quando aparece | Só em perfil novo, antes da Home; nunca para quem já joga ou importa um Backup | proposta |
| Escolha | Um herói grátis, com desenho, nome e uma frase de como luta; confirmação antes de seguir | proposta |
| Os outros heróis | Liberados com 80 fragmentos, como hoje | proposta |
| Lâmina da Vingança (1001) não escolhida | Bloqueada, liberada com 80 fragmentos | **decidido** pelo usuário (27/12/2026) |
| Raridade da Lâmina | Passa de R para SR, com rebalanceamento | ideia do usuário; números a medir |
| Tela | Página HTML, a primeira coisa que um perfil novo vê: o personagem correndo e um resumo curto | ideia do usuário; formato a aprovar |
| Pular a escolha | Não: obrigatória | proposta |

Cuidados técnicos levantados na leitura do código, ainda não testados:

- perfil novo é o que não tem nenhum `seed_*.json` em `offline_save/`, conferido antes de qualquer `load_seed`;
- `EquipHeroId` precisa estar na lista de heróis; `session_payload` volta para o 1001 sem conferir se ele existe;
- conferir `can_receive` do 1001: se for 0, ele não poderia ser obtido depois.

**Equilíbrio (calculado, não medido).** Os atributos base dos cinco heróis são iguais. O 1001 começa equivalente aos outros e, no máximo, fica cerca de 40% abaixo do Robin e do Mago em dano por segundo. Proposta: `HeroCfg` 1001 com `attribute_value` [11, 99] e a habilidade (`SkillEditorCfg` 100101 a 100104) a cada 4 s em vez de 5 s. Não alterar o buff 20300101, que é compartilhado. Medir em partidas antes de fechar os números.

**R e SR nas tabelas.** `HeroCfg.quality` (1 = R, 2 = SR) não muda atributos: os três heróis originais têm os mesmos valores base e o mesmo preço de 80 fragmentos. A diferença de força vem dos talentos. O bônus do nível 100 dos SR vale para todos os heróis (`buff_target` 1); o da Lâmina, só para ela.

**Tutorial.** Nada o desliga de propósito: `seed_regions` começa na região 2, e o tutorial fica na 1. Leitura do código, sem teste.

## Adiado

- **Sexto herói.** A fila já arrasta; falta criar o sexto cartão ([NEW_HERO](NEW_HERO.md)).
- **Tela de heróis em HTML.** Protótipo funcional na branch `feature/tela-herois-html`. O usuário preferiu a tela original.
