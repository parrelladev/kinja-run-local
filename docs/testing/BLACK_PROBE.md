# Sonda do nível preto (fase 1)

Build de laboratório que só mede. Não muda dano, ganhos, inventário nem save. Plano: [DLC_NIVEL_PRETO](../development/DLC_NIVEL_PRETO.md).

O código está em `offline/native/black_probe.h` (contas) e `black_probe_runtime.h` (leituras e tela). Só entra com `build-native.ps1 -BlackProbe`; a build normal não contém nada dela.

## O que aparece na partida da campanha

Um botão provisório à direita, com o ícone dos Pactos, e um texto acima dele. `?` quer dizer que a leitura falhou.

| Campo | Significado |
|---|---|
| `arma`, tempo | Id da arma equipada e segundos com o painel de luta ativo. Pode incluir pausa e escolha de habilidade; para os limites de carga vale o total de golpes |
| `golpes` / `outros` | Chamadas de dano com `mainAttack`, contadas antes do original (golpes rejeitados podem entrar) / demais danos |
| `combo`, `quebras` | Maior combo / quantas vezes caiu |
| `abates 80+1` | Inimigos comuns + chefe |
| `ligados`, `atraso` | Abates cujo inimigo já tinha levado golpe / maior tempo entre o último golpe e o aviso de abate |
| `max`, `fora`, `dist` | Mais inimigos ao mesmo tempo / mais inimigos fora da tela / distância do mais longe |
| `chefe` | Se o chefe entrou na lista de inimigos |
| `tiros` | Mais projéteis inimigos ao mesmo tempo |
| `arrastes de botao` | Arrastes iniciados em qualquer botão. Sozinho não prova que o herói se moveu |
| `ANTES` | Resumo da partida anterior, até fechar o jogo |

As leituras são feitas a cada meio segundo; picos menores que isso podem escapar. `fora` usa a posição do objeto na câmera, não o contorno do desenho.

## Roteiro

1. Exportar um Backup e instalar por cima da versão atual, sem desinstalar.
2. Na primeira partida, ver se o botão e o texto aparecem e se há poucos `?`. **Se não, parar e enviar uma captura.**
3. Perto do chefe, tirar uma captura: `quebras` só aparece durante a partida.
4. Jogar uma partida da campanha com cada arma disponível, de preferência no mesmo capítulo e até o chefe.
5. No começo da partida seguinte, tirar uma captura: `ANTES` traz o resultado da anterior.
6. Com a `trava desligada`, pôr o dedo no botão, arrastar para os lados e soltar. **Anotar se o herói se moveu.**
7. Tocar no botão (a trava muda para `LIGADA`) e repetir o arraste.
8. Anotar se o jogo engasgou, se o texto cobriu algo importante e se pausa e morte funcionaram.

## Validação

- Bridge ARM64 compilado com e sem a sonda. `BackupStoreTest` passou.
- `black_probe_test` e os outros 14 testes C++ só foram **compilados**: este PC não tem compilador de host.
- Prólogos de `UIFightPanel.DoUpdate` (`0x27b74dc`) e `PlayerCtrl.ProcessRequest` (`0x2721534`) lidos no binário 1.9.1.
- APK `build/kinja-run-offline-v2.6.1-lab-black1.apk` (commit `f31a41c`), package `com.habby.kinjarun.offline.audit1`, SHA-256 `E0CEE740F0826BBB6421C372AF1BAC49F3668557110A41B0963E16BA221B69FD`; `.so` `BA2649B3EF8408AD19B17BAD42CFC8884FBF1CF5F3E32B40E067FC05ABB11035`. Certificado de laboratório esperado; `.so` e 13 seeds do APK iguais às fontes.
- Captura do usuário no início de uma partida (estágio 1/10, arma 1004): botão, texto, arma, tempo e as leituras de combo, inimigos e câmera funcionam. Ainda sem golpes nem abates, então os contadores não foram vistos subindo.
- **`dist` mostra `?`** nessa captura: a posição do herói (`GameSceneManager.PlayerPoint`) não foi lida; causa não rastreada. Não bloqueia: Cinzas atinge todos os inimigos carregados, e `fora` já mostra os que estão fora da tela.
- `arrastes de botao` marcou 15 com zero toques no botão. O contador não zera entre partidas, então pode incluir toques anteriores; causa não confirmada.
