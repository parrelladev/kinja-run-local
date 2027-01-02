# Próximos passos e ideias em aberto

O que foi combinado ou proposto e ainda não está pronto. Ao concluir um item, tirar daqui e registrar no [guia](../../MAINTENANCE_GUIDE.md) e no relatório do sistema.

## Combinado

- **Publicar a v3.2.1.** A v3.2.0 saiu em 27/12/2026. O usuário faz o push e publica o release com o APK. O texto está em [v3.2.1](../releases/v3.2.1.md).
- **Depois de publicar**, ver no celular o que só foi visto no BlueStacks: tempo de abertura, imagem de carregamento, botão Baixar e o que falta em [CHALLENGES_V3_2](../testing/CHALLENGES_V3_2.md#validação). Observar se o jogo fecha sozinho ao abrir ([LOADING_SCREEN](LOADING_SCREEN.md#o-pedido-de-permissão)).
- **Começo do jogo:** o usuário achou rápido demais e os prêmios baixaram na `v3.2.0-lab-first11`; falta ele dizer se ficou bom.

## Em aberto

**Perfil do jogador (pedido em 02/01/2027).** Trocar nome, retrato e moldura nas telas originais do jogo. Aprovado e programado na branch `claude/elastic-shtern-f2d79b`; visto no BlueStacks ([relatório](../testing/PLAYER_PROFILE.md)). Falta ver no celular, testar backup com retrato novo e juntar à `main`.

**Tela preta numa abertura (01/01/2027).** Vista uma vez, com o computador ocupado, numa versão sem a espera pelo motor. A v3.2.1 final tem essa espera e abriu em todas as tentativas, mas a causa não foi provada. Observar depois de publicar: [LOADING_SCREEN](LOADING_SCREEN.md#tela-preta-numa-abertura).

**Progressão (estudo de 31/12/2026; regras novas só na branch `feature/progressao-justa`, para o usuário jogar e decidir).** Os dois problemas são a derrota antes do chefe, que paga zero, e os Manuais do Herói, que levam cerca de dez vezes mais que os outros recursos. O plano com arquivos e valores está em [PROGRESSION_HEALTH_V3_2](../testing/PROGRESSION_HEALTH_V3_2.md#7-plano-de-ação-etapa-4); falta o usuário escolher o que entra. O preço das Celestiais e a duração do jogo (cerca de um ano até o Capítulo 150 para o jogador médio, 3 a 7 meses para quem joga muito bem) estão nas seções 9 e 10, que mudam a ordem do plano. O pacote atual, com cristais, conta, herói e arma no mesmo passo, é o F1 a F4 da seção 11.

**Equilíbrio (medido em 27/12/2026).** O cálculo anterior, que punha a Lâmina cerca de 40% abaixo do Robin e do Mago, **estava errado**: não contava que as shurikens acertam os inimigos várias vezes. Na [arena](QA_CHANNEL.md#arena-de-teste-medir-a-força-de-um-herói), ela empata no começo, fica no mesmo nível no meio e, no máximo, bate cerca de 50% mais forte que o Arqueiro. Não precisa de mais ataque para virar SR; a proposta de atributos [11, 99] e habilidade a cada 4 s está descartada. Contra um inimigo só, ela fica cerca de 25% abaixo da Espadalma e do Arqueiro: as shurikens precisam saltar entre inimigos. O saldo é um herói de grupos, equilibrado com os outros. Falta medir em chefe de verdade.

**Mago e aranhas penduradas.** As estrelas dele não acertaram aranhas penduradas no teto (pistas 1, 5, 7 e 9 da arena). Descobrir por quê e corrigir (ponto de partida no estudo: `HangToGroundBehaviour` 103 e `HangToTargetBehaviour` 108 em [ENEMIES_BOSSES_TRACKS](../../analysis/study/ENEMIES_BOSSES_TRACKS.md)).

**Tutorial.** Nada o desliga de propósito: `seed_regions` começa na região 2, e o tutorial fica na 1. Leitura do código, sem teste.

## Adiado

- **Sexto herói.** A fila já arrasta; falta criar o sexto cartão ([NEW_HERO](NEW_HERO.md)).
- **Tela de heróis em HTML.** Protótipo funcional na branch `feature/tela-herois-html`. O usuário preferiu a tela original.
