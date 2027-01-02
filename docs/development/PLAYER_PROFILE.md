# Perfil do jogador: nome, retrato e moldura

**Estado: aprovado, programado e testado no BlueStacks em 02/01/2027.** O resultado e o que o teste corrigiu estão em [PLAYER_PROFILE](../testing/PLAYER_PROFILE.md); abaixo fica o desenho original. Plano: [2027-01-02-player-profile](../superpowers/plans/2027-01-02-player-profile.md).

## Objetivo

Reativar o perfil do jogo original para o jogador trocar o nome e o retrato que aparecem no topo da Home, escolhendo entre os personagens que quiser.

**Fora do escopo:** mudar o herói em uso, liberar heróis, medalhas, perfil de outros jogadores e qualquer função online.

## O que o jogador vê

1. Toca no retrato ou nível, no topo da Home, e o perfil original abre, com o herói em 3D e os equipamentos.
2. Toca no nome e a tela original de troca abre. A troca é sempre grátis e sem limite de vezes.
3. Toca no retrato e a tela original abre, com as abas de retratos e molduras. Tudo vem liberado.
4. O topo da Home muda na hora, e a escolha continua depois de fechar o jogo.

Quem não mudar nada continua como está hoje.

## Abordagens

| Abordagem | A favor | Contra |
|---|---|---|
| **Telas originais (escolhida pelo usuário)** | Visual do jogo; perfil com herói 3D e equipamentos prontos | Exige respostas locais e uma folha de retratos própria |
| Página HTML nova | Visual livre | Refaz o que existe, e o topo da Home ainda teria de ser atualizado no jogo |

## Regras

- **Abertura:** disponível desde o começo. O original pedia nível 2.
- **Nome:** de 3 a 12 caracteres, o limite original. O perfil original abre a troca de nome sozinho enquanto o jogador nunca trocou; isso fica desligado, para não forçar ninguém.
- **Retratos:** os 5 avatares originais (100 a 103 e 151) e 10 personagens, com IDs novos de 401 a 410.
- **Molduras:** 201, 202, 203, 251, 311 e 312, mais a 200 ("sem moldura"). Ficam fora a 301 e a 302, que expiram em 7 dias e usam a mesma arte da 311 e da 312.
- **Medalhas:** dependiam do servidor. A área fica escondida no perfil.

| ID | Sprite de origem | Nome em português | Situação |
|---:|---|---|---|
| 401 | `shizhe` | Lâmina da Vingança | jogável |
| 402 | `hanfengqishi` | Cavaleiro Estelar | jogável |
| 403 | `zhanyue` | Espadalma Luafria | jogável |
| 404 | `linke` | Arqueiro do Bosque | jogável |
| 405 | `anying` | Mago das Sombras | jogável, arte nossa |
| 406 | `paluoluo` | Barril | sobrou no jogo |
| 407 | `huya` | Presa de Tigre | sobrou no jogo |
| 408 | `jieke` | Jack | sobrou no jogo |
| 409 | `huangya` | Dente Amarelo | sobrou no jogo |
| 410 | `cangyingzhizhua` | Açor | sobrou no jogo |

Os nomes de 406 a 410 são proposta nossa, a partir dos nomes internos em chinês (酒桶, 虎牙, 杰克, 黄牙, 苍鹰). Os textos novos saem nos 16 idiomas.

## Como funciona

- **Porta de entrada.** `UIResourceBar.OnClickLv` (`0x12433bc`) só abre `UIPersonalPanel` se `FuncIsOpen(209)`. A 209 ("informações pessoais" em `FunctionCfg`) não está na lista de `set_local_opening_functions`; basta incluí-la.
- **Respostas do servidor a substituir**, com a tarefa local já usada no projeto (`complete_local_task`):

| Método | RVA | Resposta local |
|---|---:|---|
| `PlayerHeadHelper.GetPlayerHeadData` | `0x279cfb0` | lista liberada, retrato e moldura em uso |
| `PlayerHeadHelper.ReqChangePlayerHead` | `0x279d098` | valida o ID, grava `Icon` ou `IconFrame` |
| `PlayerHeadHelper.ReqDischargePlayerHeadFrame` | `0x279d19c` | grava "sem moldura" |
| `PlayerInfoHelper.SetName` | `0x279f534` | valida, grava `PlayerName`, fecha a tela e avisa o topo da Home |

- **`SetName` faz mais que responder.** O corpo original (`0x27ee888`) também fecha `UIRoleName` e dispara o evento de mudança de nome. A substituição precisa repetir isso.
- **Custo.** `UIRoleName.UpdatePage` (`0x14644c0`) escolhe entre o botão grátis e o pago, e `NameCheck` (`0x1464864`) barra por falta de gemas. O caminho grátis tem de valer sempre.
- **Tabela.** As dez linhas novas entram em `PlayerPortraitCfg` antes de `PlayerHeadManager.InitPortraitData` (`0x279d384`), que monta as listas. `GetPortraitCfgByIconId` usa `get_Item`, que lança exceção com ID desconhecido: todo ID é conferido antes de chegar ao jogo.
- **Arte.** A tela de retratos usa um atlas que tem `touxiang_*` e `kuang_5`, ou seja, o `ItemIcon`. Os personagens estão no `HeroIcon`, e o Mago, na folha dele. Só pôr o nome do sprite na tabela deixaria o retrato vazio. Um script em `tools/assets/` gera uma folha única com os dez retratos sobre fundo colorido, servida pela troca de atlas de `extra_heroes_runtime.h`. Os sprites têm nomes próprios (`perfil_401`…), para não afetar as telas de herói.
- **Save.** `PlayerName`, `Icon`, `IconFrame` e `RenameCount` já existem em `seed_player.json` e no backup. A gravação é por arquivo temporário e troca, com leitura de conferência. O nome passa por escape JSON (aspas, barra, emoji). ID desconhecido volta ao retrato padrão (100).

## A confirmar na implementação

- O que o topo mostra hoje com `Icon` 0, e de onde vem `CurHeadId` na abertura.
- O teclado do Android na tela original de nome, sobre a nossa Activity.
- Se um APK antigo aguenta um backup com retrato 401 a 410.
- Se as listas da tela original rolam com 15 retratos.

## Validação

1. **Host:** nome (vazio, 2, 3, 12 e 13 caracteres, aspas, emoji), IDs aceitos e recusados, leitura e gravação do save.
2. **BlueStacks, cópia de teste:** abrir o perfil, trocar nome, retrato e moldura, ver o topo mudar, reabrir o jogo, exportar e restaurar backup.
3. **Sem regressão:** tela de heróis com os cinco, ícones do Robin e do Mago, perfil novo com a escolha do primeiro herói.
4. **Celular do usuário:** teclado e aparência.

## Limites aceitos

O nome e o retrato são só locais; ninguém mais os vê.
