# Pista de um capítulo, partida de outro

Vitória contada como derrota no Capítulo 1 (`enemyCount=79`), achada nos testes do Robin. **Não é da variante de teste nem do dano:** vale para qualquer build até a v3.1.0.

## Causa

O traçado de 79 inimigos não é do Capítulo 1. É a pista do **Capítulo 2**. O Capítulo 1 dá de 106 a 112 inimigos.

1. A pista que aparece na Home é a mesma da partida. Trocar de capítulo manda refazê-la 0,5 s depois, com uma carga de cena assíncrona.
2. `SceneMerger.LoadMergeScene` (`0x2781198`) devolve `false` e **descarta o pedido** se outra cena ainda está carregando. Trocando duas vezes seguidas com a carga lenta, o rótulo muda e a pista fica a do capítulo anterior, sem se corrigir sozinha.
3. Jogar entra com a pista velha e a lista de trechos do capítulo escolhido:

| | Trechos antes do chefe | Trecho do chefe |
|---|---:|---:|
| Capítulo 1 (região 2) | 44 | 45º |
| Capítulo 2 (região 3) | 40 | 41º |

`CurrentRegion` só é gravado por `UIFightPanel.UpdateProgress` (`0x27b0d4c`), que procura o número do trecho atual na lista do capítulo escolhido. O chefe do Capítulo 2 fica no 41º, que na lista do Capítulo 1 é "fase 10, onda 2/4". Só depois do 44º o valor passaria a 11, que é a condição de vitória. O herói nunca chega lá, e `fight_won` conclui derrota. A regra de vitória está certa; o dado de entrada é que não era daquele capítulo.

Outra forma da mesma corrida: tocar em Jogar **antes** de a carga terminar. A partida começa com a pista velha e, 0,2 a 0,4 s depois, a pista é refeita por baixo dela. É a **"corrida presa"** no trecho inicial, "Fase 1/10", que estava sem causa.

## Correção

`home_track_ready` em `offline_bridge.cpp`, chamada por `OnClickFight` e `OnClickFightForBoss`. O toque em Jogar é ignorado enquanto:

- faz menos de 0,7 s que o capítulo mudou, ou há uma cena carregando;
- a pista construída (`SceneWidgetCreator._curRegionCfg.id`) é de outro capítulo. Nesse caso o jogo é mandado refazer a pista (`UIMainPanel.UpdateScenePlatform`), e o toque seguinte entra.

O horário da troca vem de um gancho novo em `UIMainPanel.DoUpdateScenePlatform` (`0xfcdeec`). Se algum valor não puder ser lido, ou se duas recargas não resolverem, o Jogar segue como antes: a conferência nunca prende o jogador na Home. `fight_won` não mudou.

## Validação (26/12/2026)

BlueStacks, só no pacote `com.habby.kinjarun.offline.qa.heroes`. Herói 1001 no nível 20, com o **dano dele original** (354 e 708 nos golpes registrados).

| Capítulo 1 escolhido, correção desligada | Pista do Capítulo 1 | Pista do Capítulo 2 |
|---|---|---|
| Inimigos | 111 | 79 |
| Trecho em que o chefe morreu | 45 | 41 (fase 10, onda 2/4) |
| Abates | 110, com o chefe | 79, com o chefe |
| `CurrentRegion` / `RegionCount` | 11 / 10 | 10 / 10 |
| Vida / `DropDie` | 753 / 0 | 945 / 0 |
| Resultado | `passed=1` | `passed=0` |

Nessas duas partidas uma biblioteca de diagnóstico, que não foi para o repositório, impedia o herói de perder vida, porque o toque automático não desvia de armadilhas. Sem isso ele morreu antes do chefe. Para provocar o descarte, a CPU do emulador foi ocupada por 5 s durante a troca; sem carga na CPU, o descarte só apareceu nos capítulos intermediários de uma sequência de trocas.

Com a correção, na mesma biblioteca de uma build normal (sem opção QA), com o Robin selecionado:

- **Pista errada parada na Home** (`built=3 selected=2`): o primeiro toque pediu a recarga; o segundo, 3 s depois, entrou com 107 inimigos.
- **Jogar 0,3 s depois da troca:** toque ignorado nas duas vezes; o seguinte entrou na pista do Capítulo 1 e a corrida andou. Com a correção desligada, a mesma sequência prendeu a corrida por 25 s.
- **Jogar sem trocar de capítulo:** entrou no primeiro toque.
- Os 18 testes de host passaram, com os C++ no emulador. Eles não cobrem este código, que depende do jogo.

**Não testado:** partida inteira até a vitória com a correção ligada, celular físico, entrada do chefe pela Home (`OnClickFightForBoss`) e a saída de segurança depois de duas recargas sem efeito. O toque ignorado não mostra aviso na tela.

## Limites

- As recompensas de uma partida já contada como derrota não são corrigidas: ouro, gemas e EXP do chefe foram pagos, o capítulo não.
- Eventos e Reinos carregam a própria cena pelo mesmo `LoadMergeScene`. Se sofrem do mesmo descarte, não foi verificado.
