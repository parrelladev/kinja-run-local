# Próximos passos e ideias em aberto

O que foi combinado ou proposto e ainda não está pronto. Ao concluir um item, tirar daqui e registrar no [guia](../../MAINTENANCE_GUIDE.md) e no relatório do sistema.

## Combinado

- **Publicar a v3.2.1.** A tag `v3.2.1` vai no commit `680bec0`, não na ponta da `main`: depois dele a `main` já tem as regras de progressão e a barra única das Celestiais, que não estão nesse APK. A v3.2.0 saiu em 27/12/2026. O usuário faz o push e publica o release com o APK. O texto está em [v3.2.1](../releases/v3.2.1.md).
- **Depois de publicar**, ver no celular o que só foi visto no BlueStacks: tempo de abertura, imagem de carregamento, botão Baixar e o que falta em [CHALLENGES_V3_2](../testing/CHALLENGES_V3_2.md#validação). Observar se o jogo fecha sozinho ao abrir ([LOADING_SCREEN](LOADING_SCREEN.md#o-pedido-de-permissão)).
- **Começo do jogo:** o usuário achou rápido demais e os prêmios baixaram na `v3.2.0-lab-first11`; falta ele dizer se ficou bom.

## Em aberto

**A `main` trava ao abrir do zero (02/01/2027). Não publicar nem gerar build antes de corrigir.** O travamento entrou com o perfil do jogador (`943cfb4`): a UnityMain fica em 100% em `WeaponBehaviourManager.get_Instance`, chamada por `add_volleys`. Visto no BlueStacks, package normal, em duas instalações limpas. Com só a linha de `kPortraitRows` desligada em `inject`, abre em 9 s; a v3.2.1 e a `v3.2.1-lab-barra1` também. O porquê ainda não se sabe. A sessão do perfil está corrigindo. Até lá, o APK de teste é a `v3.2.1-lab-anel1`, sem o perfil (branch `anel-sem-perfil`).

**Perfil do jogador (pedido em 02/01/2027).** Trocar nome, retrato e moldura nas telas originais do jogo. Na `main`; visto no BlueStacks ([relatório](../testing/PLAYER_PROFILE.md)). Falta ver no celular e testar backup com retrato novo.

**Tela preta numa abertura (01/01/2027).** Vista uma vez, com o computador ocupado, numa versão sem a espera pelo motor. A v3.2.1 final tem essa espera e abriu em todas as tentativas, mas a causa não foi provada. Observar depois de publicar: [LOADING_SCREEN](LOADING_SCREEN.md#tela-preta-numa-abertura).

**Progressão (na `main` desde 02/01/2027, a pedido do usuário).** Regras novas implementadas e vistas no BlueStacks; entram na versão seguinte à v3.2.1. Falta o usuário jogar a `v3.2.1-lab-anel1`. Jornada jogada pelo piloto em 01/01/2027: o longo prazo está bom e o começo é fácil demais. Dez agentes deliberaram: o ataque ×1,5 do Cap. 2 ao 10 foi testado em 16 partidas pareadas e **precisa ser refeito** com o piloto que acerta os pulos; o resultado antigo era não recomendar (sem efeito no Cap. 3, aperta o Cap. 8). **Decisões pendentes do usuário:** confirmar isso, metade dos manuais na derrota antes do chefe e como lançar. Detalhes: [PROGRESSION_HEALTH_V3_2](../testing/PROGRESSION_HEALTH_V3_2.md#14-deliberação-com-10-agentes). Fora desta leva: "Unir tudo" até a vermelha, progresso da Celestial na tela e modo difícil (441 fases prontas nos arquivos).

**Equilíbrio (medido em 27/12/2026).** O cálculo anterior, que punha a Lâmina cerca de 40% abaixo do Robin e do Mago, **estava errado**: não contava que as shurikens acertam os inimigos várias vezes. Na [arena](QA_CHANNEL.md#arena-de-teste-medir-a-força-de-um-herói), ela empata no começo, fica no mesmo nível no meio e, no máximo, bate cerca de 50% mais forte que o Arqueiro. Não precisa de mais ataque para virar SR; a proposta de atributos [11, 99] e habilidade a cada 4 s está descartada. Contra um inimigo só, ela fica cerca de 25% abaixo da Espadalma e do Arqueiro: as shurikens precisam saltar entre inimigos. O saldo é um herói de grupos, equilibrado com os outros. Falta medir em chefe de verdade.

**Mago e aranhas penduradas.** As estrelas dele não acertaram aranhas penduradas no teto (pistas 1, 5, 7 e 9 da arena). Descobrir por quê e corrigir (ponto de partida no estudo: `HangToGroundBehaviour` 103 e `HangToTargetBehaviour` 108 em [ENEMIES_BOSSES_TRACKS](../../analysis/study/ENEMIES_BOSSES_TRACKS.md)).

**Tutorial.** Nada o desliga de propósito: `seed_regions` começa na região 2, e o tutorial fica na 1. Leitura do código, sem teste.

## Adiado

- **Sexto herói.** A fila já arrasta; falta criar o sexto cartão ([NEW_HERO](NEW_HERO.md)).
- **Tela de heróis em HTML.** Protótipo funcional na branch `feature/tela-herois-html`. O usuário preferiu a tela original.
