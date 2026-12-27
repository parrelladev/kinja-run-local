# Atividades: ganhos do Grande Reino e modificadores do Desafio Diário (após v3.0.0)

## Relato

(1) Ao finalizar o Grande Reino, os ganhos não aparecem. (2) No Desafio Diário, trocar Normal/Difícil/Pesadelo não muda a lista de modificadores.

## Causa (leitura estática do binário 1.9.1 e do bridge; não reproduzida em aparelho)

1. `GameSceneManager.OnGetActivityFightResult(G2C_EndBigSecret)` (`0x269791c`) abre `UIBigSecretFightResult` sem usar a resposta: o callback `b__1` (`0x26b2740`) só roda o tween. A classe não tem campo de dados nem `UpdatePage`. O bridge credita em `end_big_secret_hook`; faltava mostrar. O único lugar com os valores é o banner `lastRun` do hub, que deixou de reabrir sozinho no commit `f4f35d9`.
2. O original usa os primeiros `SelectHard + 1` buffs do dia, na lista (`DifficultyItem.RefreshItem`, `0x2bc51b0`) e na partida (`ActivityManager.GetActivityBuffs`, `0x2a6d294`): Normal 2, Difícil 3, Pesadelo 4. O hub mostrava sempre os 4. A partida usa o método original com o `SelectHard` sincronizado.

## Correção

- `GameSceneManager.Exit`, chamado depois que o jogador fecha a tela nativa, arma `returning_from_activity_run` só se a partida saiu da aba do Grande Reino e `EndBigSecret` gerou resumo. O `UIMainPanel.DoOpen` seguinte abre o hub na aba `big` com o banner. Os outros modos continuam voltando para a Home.
- `EnterBigSecret` limpa o resumo anterior.
- `activities.html` mostra `buffs.slice(0, dificuldade + 1)`; textos em português e inglês ajustados.

Nenhum crédito ou save mudou.

## Validação

- Bridge ARM64 compilado; `BackupStoreTest` passou; testes C++ só COMPILADOS, e nenhum cobre estes hooks.
- Página real no navegador, com estado simulado: 2/3/4 modificadores nos três níveis (pt e en) e banner na aba do Grande Reino.
- APK de teste `build/kinja-run-offline-v3.0.0-lab-summary1.apk` (código do commit `b45496d`, package `audit1`, chave de laboratório), SHA-256 `1FFAA07C75261A9F3FD4D0C2DE789FB23877722427D81273142A31F415BE59F8`; `.so` `CC7AA6F919E0838980CB35191CD038CB861C216F17BE9853FA2EE0571390F2C4`. Certificado, `.so`, seeds e `assets/ui` conferidos dentro do APK.
- 26/12/2026: depois do APK de teste, o usuário relatou "parece que foi tudo consertado", sem detalhar cada passo. O agente não instalou a build.

## Troca de nível sem voltar ao topo (após `v3.0.0-lab-summary1`)

- **Relato:** ao trocar o nível do Desafio Diário, a página voltava ao topo.
- **Causa:** toda resposta do bridge chamava `render()`, que refazia a página e zerava `scrollTop`.
- **Correção (só `activities.html`):** o toque troca na hora apenas o cartão do Desafio Diário; se o jogo confirmar o mesmo estado, a página não é refeita. Se recusar, volta ao estado do jogo. As demais atualizações da mesma aba (baús, fases) mantêm a rolagem; trocar de aba ou abrir a tela começa no topo.
- **Validação:** página real no navegador (375x560) com bridge simulado: 2/3/4 modificadores na hora, botões na mesma posição, outros cartões e banner mantidos, recusa, resgate de baú, troca de aba e abertura. APK de teste `build/kinja-run-offline-v3.0.0-lab-summary2.apk` (commit `d7486fe`, mesma `.so` da `summary1`), SHA-256 `C3A044FD3367441C75F6E80770DEEDDAD2E121C2F50A79E6006D68001217CEFE`; certificado, `.so`, seeds e `assets/ui` conferidos. **Não instalado pelo agente e sem jogo.**
- APK `v3.0.0-lab-summary3` (commit `ae8f38e`, mesma `.so`): igual ao `summary2`, mais a arte cristal do Primordial e do Mítico no tamanho certo ([PRIMORDIAL](PRIMORDIAL.md)). SHA-256 `954D7F05C6F1BA25938C1E946AD030582F237D170F9124D839540B968098B75D`. Conteúdo conferido; sem jogo.

## Tela final vazia do Grande Reino (após `v3.0.0-lab-summary1`)

- **Relato (26/12/2026, `summary1` no BlueStacks):** o Grande Reino não entrega recompensa no fim, e a tela de recompensas aparece fora de ordem e vazia.
- **Evidência (logcat dessa partida):** `EndBigSecret(220) ... gold=70380 gems=10 items=5` às 11:27:12, com o saldo relido e gravado (`Coin=100181779 Diamond=996069`). A tela original ficou aberta até 11:27:20 e só então a Home abriu o hub com os valores. O crédito funcionava; faltava mostrá-lo na tela final. `UIBigSecretFightResult` só tem `DoAwake`, `DoOpen`, `DoClose` e `OnClickClose`.
- **Correção:** hook em `UIBigSecretFightResult.DoOpen` (`0x12a1ad0`) abre `activities.html` com `runResult` (estágio, ouro, gemas, EXP e pergaminhos) por cima da tela original. "Confirmar" ou voltar envia a ação 710, que fecha a janela e chama o `OnClickClose` original. O hub não abre mais sozinho depois; o caminho antigo só vale se o hook não rodar. Crédito e save não mudaram.
- **Validação:** bridge ARM64 compilado; janela vista no navegador com estado simulado (com e sem ganhos, toque fora, toque duplo, volta ao hub). **Sem jogo.**
- APK `v3.0.0-lab-summary5` (commit `7d5f07b`): inclui também o nome Celestial e as telas de fusão claras ([PRIMORDIAL](PRIMORDIAL.md)). SHA-256 `D2C049E9D7C6E47618D3AC9F55F519E5FE11DF2FBEE77F7A72417589C89D8E0A`; `.so` `9C0A3D0F0877757BC561B6F633EA263C9F817ADB54B78A20D8F1BEB07B4E2FDA`. Certificado, `.so`, seeds e `assets/ui` conferidos; sem jogo. A `summary4` foi interrompida e descartada.

## Como testar

1. Anotar ouro e gemas, jogar o Grande Reino e fechar a tela final. Esperado: a tela final já mostra os ganhos; "Confirmar" volta à Home, sem abrir o hub, e os saldos subiram. Repetir encerrando pela pausa.
2. Terminar o Reino Secreto e um Evento Diário: devem voltar para a Home, sem abrir o hub.
3. Antes da primeira entrada do dia no Desafio Diário, trocar o nível: 2, 3 e 4 modificadores.

Log: `Grand Realm result window opened` e depois `Grand Realm summary=0`.

## 16 línguas (27/12/2026)

A tela só tinha português e inglês; as outras 14 línguas viam inglês, embora o guia dissesse 16.

- **Textos:** `offline/assets/ui/activities_i18n.js`, uma linha por texto com as 16 línguas. Nomes de atividades, dificuldades, moedas e santuário vêm da tabela `Language` do jogo quando ela os tem. As demais traduções são da IA, **sem revisão de falantes**.
- **Missões, prêmios e dois efeitos** chegavam prontos do bridge, em português ou inglês. Agora `secret_runtime.h` manda um código (`@cond2:5`, `@gems`, `@buff651001`) e a página escreve na língua do jogador. As missões não usam `ConditionDesc_1` a `_7` do jogo: a primeira está errada fora do chinês ("desembaraço alfandegário") e as outras dizem "menos de N", quando a regra é "até N".
- **"Bônus do Grande Reino"**, usado quando o efeito não tem nome, também ganhou as 16 línguas, no próprio bridge.
- **Árabe:** a página vira da direita para a esquerda; os números continuam na ordem normal.
- **Ajustes de tela:** botão longo quebra em duas linhas; cartões de prêmio têm largura máxima.

![Algumas línguas, no navegador](images/activities-languages.jpg)

**Validação:** no navegador, com dados simulados, 16 línguas, 7 situações, 360×780 e 360×640: 4.576 textos medidos, nenhum cortado nem fora do lugar. Biblioteca ARM64 compilada; dos testes de host, os 5 de textos e backup passaram e os 15 de C++ só compilaram.

**Dentro do jogo (BlueStacks, cópia de teste, 27/12/2026):** as 16 línguas abertas nas abas Eventos e Reino Secreto (e Grande Reino, menos em japonês e vietnamita), com missões e efeitos traduzidos. Quatro baús resgatados: prêmio na tela e save conferidos. Nenhum crash. Não vistos no jogo: a janela de resultado do Grande Reino e a de informações.

**Defeito achado ali e corrigido:** em árabe, os nomes vindos do jogo apareciam ao contrário. `Util.ToTrans` devolve o texto já invertido, como os rótulos originais precisam, e o navegador invertia de novo. As páginas agora usam `page_text` (`challenges_runtime.h`), que lê a linha da tabela. Vale também para as habilidades da Pausa e os prêmios da Loja, que usam a mesma função e **não foram vistos em árabe depois da correção**. O "Bônus do Grande Reino" fica em inglês em árabe, porque um rótulo original o mostraria ao contrário.

![Atividades e Pausa em árabe, no jogo](images/activities-arabic.jpg)
