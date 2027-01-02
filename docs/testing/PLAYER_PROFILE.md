# Perfil do jogador: nome, retrato e moldura

Pedido do usuário (02/01/2027): reativar o perfil do jogo para trocar o nome e o retrato, com os personagens à escolha. O desenho e as decisões estão em [PLAYER_PROFILE](../development/PLAYER_PROFILE.md).

![Perfil, lista de retratos e topo da Home](images/player-profile.jpg)

**Estado:** na v3.3.0. Visto no BlueStacks. No celular, o usuário confirmou que a versão funciona (relato geral, 02/01/2027), **sem confirmar o perfil em particular**.

| Parte | Arquivo |
|---|---|
| Regras (IDs, padrão, nome, lista) | `offline/native/player_profile.h`, teste `tests/player_profile_test.cpp` |
| Respostas locais e telas | `offline/native/player_profile_runtime.h` |
| Retratos 401 a 410 e cinco nomes em 16 línguas (sem revisão de falantes) | `tools/assets/make_portraits.py` → `offline/assets/ui/portrait_icons.png`, `offline/native/player_portraits.h` |
| Troca de atlas | `icon_sheet` em `offline/native/extra_heroes_runtime.h` |

## O que o original exige

Descoberto no teste; sem isto as telas abrem quebradas:

1. **Medalhas.** `UIPersonalPanel.RefreshPanel` para na primeira medalha sem dados, antes de escrever nome e nível, e ficam os textos de exemplo ("Hanahana", 88). `UpdatePage` regrava `_dataLength` a cada abertura, por isso o zero entra em `RefreshPanel`, não em `DoAwake`.
2. **Lista vazia.** A tela de retratos não desenha nada enquanto `PlayerHeadManager.PlayerIconAppStart` está vazia. O login online a preenchia.
3. **`CurHeadId` 0.** O topo mantém a figura do prefab, mas a primeira troca pediria o retrato 0, que não existe, e lançaria exceção. Quem nunca escolheu começa com 100 e 312, as mesmas figuras do prefab.
4. **Nome na primeira vez.** Com `RenameCount` 0, o perfil abre a troca de nome sozinho, num modo que não fecha. A sessão usa 1 na memória; o save só muda quando o jogador troca.
5. **Molduras 301 e 302.** Apareciam com cadeado, porque a tela mostra a tabela inteira. Saem de `PortraitFrameCfgs`.

Se as tabelas dos heróis novos não entrarem, os retratos 401 a 410 também ficam fora, e quem usa um deles vê o 100 naquela sessão. O save não muda.

## Validação (BlueStacks, 900x1600, 02/01/2027)

| Teste | Resultado |
|---|---|
| `player_profile_test`, executado no emulador | passou |
| `tools/qa/test_profile.py`: nome com aspas pelo teclado, os 15 retratos, as 7 opções de moldura, lista que rola, topo da Home na hora e após reabrir, save com escolha desconhecida | tudo certo, sem queda |
| Fechar a tela de nome sem trocar | fecha |
| Jogador novo (`test_first_hero.py`, herói 4005) e perfil aberto em seguida | tudo certo |
| `test_heroes.py`, cinco heróis | tudo certo em 172 s |
| Exportar e importar backup com nome, retrato 405 e moldura 203, por cima de outro perfil (v3.3.0) | voltou igual |

**Não testado:** celular físico, o mesmo backup num APK antigo, nome em outros alfabetos pelo teclado e as outras línguas na tela.
