# Próximos passos e ideias em aberto

O que foi combinado ou proposto e ainda não está pronto. Ao concluir um item, tirar daqui e registrar no [guia](../../MAINTENANCE_GUIDE.md) e no relatório do sistema.

## Combinado

- **Publicar a v3.2.0 só depois da experiência do jogador iniciante** (decisão do usuário, 27/12/2026). Ele publica o release e o APK; a build normal deve ser refeita antes, porque a arte do cartão do Mago mudou depois dela.

## Em teste pelo usuário: escolha do herói inicial

Feita na branch `feature/primeiro-heroi` ([FIRST_HERO](../testing/FIRST_HERO.md)). Falta o usuário validar no celular as [decisões da noite de 27/12](../decisions/0002-first-hero-night.md) (heróis em 3D, habilidade desde o início, ícones do menu) e juntar na `main`.

Pedido do usuário: um jogador novo escolhe com qual herói começar, e o herói 1001 fica um pouco mais forte.

| Ponto | Proposta | Situação |
|---|---|---|
| Quando aparece | Só em perfil novo, antes da Home; nunca para quem já joga ou importa um Backup | proposta |
| Escolha | Um herói grátis, com desenho, nome e uma frase de como luta; confirmação antes de seguir | proposta |
| Os outros heróis | Liberados com 80 fragmentos, como hoje | proposta |
| Lâmina da Vingança (1001) não escolhida | Bloqueada, liberada com 80 fragmentos | **decidido** pelo usuário (27/12/2026) |
| Raridade da Lâmina | Passa de R para SR | **feito** ([HERO_BLADE_SR](../testing/HERO_BLADE_SR.md)) |
| Tela | Página HTML, a primeira coisa que um perfil novo vê: o personagem em 3D, parado numa pose, e um resumo curto | página pronta para aprovar ([FIRST_HERO](../testing/FIRST_HERO.md)) |
| Pular a escolha | Não: obrigatória | proposta |

Cuidados técnicos levantados na leitura do código, ainda não testados:

- perfil novo é o que não tem nenhum `seed_*.json` em `offline_save/`, conferido antes de qualquer `load_seed`;
- `EquipHeroId` precisa estar na lista de heróis; `session_payload` volta para o 1001 sem conferir se ele existe;
- conferir `can_receive` do 1001: se for 0, ele não poderia ser obtido depois.

**Equilíbrio (medido em 27/12/2026).** O cálculo anterior, que punha a Lâmina cerca de 40% abaixo do Robin e do Mago, **estava errado**: não contava que as shurikens acertam os inimigos várias vezes. Na [arena](QA_CHANNEL.md#arena-de-teste-medir-a-força-de-um-herói), ela empata no começo, fica no mesmo nível no meio e, no máximo, bate cerca de 50% mais forte que o Arqueiro. Não precisa de mais ataque para virar SR; a proposta de atributos [11, 99] e habilidade a cada 4 s está descartada. Contra um inimigo só, ela fica cerca de 25% abaixo da Espadalma e do Arqueiro: as shurikens precisam saltar entre inimigos. O saldo é um herói de grupos, equilibrado com os outros. Falta medir em chefe de verdade.

**Mago e aranhas penduradas.** As estrelas dele não acertaram aranhas penduradas no teto (pistas 1, 5, 7 e 9 da arena). Descobrir por quê e corrigir.

**Imagem de carregamento.** Montada com a logo inteira em todas as telas ([LOADING_SCREEN](LOADING_SCREEN.md)); vista no BlueStacks e na build `v3.2.0-lab-first8`; falta o celular. **Começo da abertura:** arte no lugar da tela preta e marcas removidas, na build `v3.2.0-lab-first9`; falta ver no celular ([LOADING_SCREEN](LOADING_SCREEN.md)).

**Abrir mais rápido (investigado em 27/12/2026, nada mudado).** Registro de uma abertura da `v3.2.0-lab-first5` no BlueStacks, segundos desde o início do processo:

| Trecho | O que é | Dá para cortar? |
|---|---|---|
| 0 a 1,2 | Android carrega o app, mais Facebook, AppLovin, Firebase e outros serviços que se ligam sozinhos (`provider` no manifest) | Talvez, com cuidado: o jogo chama alguns |
| 1,9 a 4,0 | Motor e metadados; entre 3,2 e 4,0, a instalação dos nossos hooks | Pouco |
| 4,0 a 6,0 | **Motor parado.** Volta no mesmo instante de "Timeout while trying to pause the Unity Engine" | Provável. A Unity pede `READ_EXTERNAL_STORAGE` em toda abertura; no Android 13+ o sistema recusa sozinho, mas a tela do pedido pausa o jogo. Teste: `unityplayer.SkipPermissionsDialog` no manifest |
| 7,2 a 9,4 | Cena de carregamento. Só 0,3 s são espera fixa (`Init.StartLoading`, `WaitForSeconds(0.3)`); o resto não foi explicado | Falta descobrir |
| 9,4 a 9,6 | Nosso login | Não |

É leitura do registro, não prova: o ganho só se sabe medindo com e sem cada mudança.

**Baixar a atualização pelo jogo (pedido do usuário, 27/12/2026, não feito).** Botão "Baixar" no aviso, ao lado do que abre o GitHub. Proposta: `DownloadManager` do Android com o `browser_download_url` do APK da release, progresso na barra de notificações e instalação pelo toque do usuário; sem permissão nova. O navegador fica de reserva.

**Tutorial.** Nada o desliga de propósito: `seed_regions` começa na região 2, e o tutorial fica na 1. Leitura do código, sem teste.

## Adiado

- **Sexto herói.** A fila já arrasta; falta criar o sexto cartão ([NEW_HERO](NEW_HERO.md)).
- **Tela de heróis em HTML.** Protótipo funcional na branch `feature/tela-herois-html`. O usuário preferiu a tela original.
