# Canal de testes

Deixa o PC mandar comandos para uma **cópia de teste** do jogo e ler o estado em texto, sem toques às cegas, fotos nem esperas fixas.

| Peça | Arquivo |
|---|---|
| Dentro do jogo | `offline/native/qa_channel.h` |
| Programa do PC | `tools/qa/kinja_qa.py` |
| Roteiro dos heróis | `tools/qa/test_heroes.py` |

## Nunca na versão do jogador

- Só entra com `build-native.ps1 -QaChannel`, que gera `libkinjaoffline-qa-channel.so`. Sem a opção, a biblioteca normal é a mesma, byte a byte (conferido em 26/12/2026 contra a v3.1.0 publicada).
- `build.ps1` recusa essa biblioteca fora de um pacote `com.habby.kinjarun.offline.qa.*`; o próprio canal também não liga fora dele.
- Só o adb consegue conectar: o canal confere o usuário do outro lado. O programa do PC se recusa a falar com o pacote do jogador.

## Usar

```powershell
./offline/native/build-native.ps1 -QaChannel
./offline/build.ps1 -BuildId <id-de-teste> -PackageName com.habby.kinjarun.offline.qa.heroes -HeroFixture -NativeLibrary ./offline/build/arm64-v8a/libkinjaoffline-qa-channel.so -PackageApk
python tools/qa/test_heroes.py --apk build/kinja-run-offline-<id-de-teste>.apk
```

A cópia de teste abre por cima do jogo do usuário. **Perguntar antes** se ele estiver usando o emulador: toques dele também atrapalham o teste. Ao terminar, desinstalar a cópia e devolver o jogo dele para a frente.

| Comando | O que faz |
|---|---|
| `state` | Telas abertas, página HTML por cima, capítulo, herói, níveis e estrelas (save e memória lado a lado) e, em partida, vida, fase e abates |
| `buttons <tela>` | Botões ativos, com o texto e se um dedo conseguiria tocar neles |
| `click <tela> <botão>` | Toca, esperando até o botão existir e estar livre. Recusa botão coberto. O nome é o fim do caminho (`btnGain`, `heroItem4/imgIconTex`) |
| `wait open <tela>` e `closed`, `page`, `text` | Espera, conferindo dentro do jogo |
| `sprites <tela>` | Cada ícone à vista e se o atlas tem mesmo o desenho |
| `labels <tela>` | Textos à vista |
| `save <arquivo>`, `put` | Lê um save; troca saves e reinicia, para começar de um estado escolhido |
| `boot`, `install`, `play`, `shot` | Reiniciar até a Home, instalar, começar a partida, tirar foto |

Em Python: `game = kinja_qa.Game(); game.boot(); game.click('UIMainPanel', 'tabHero/togHero')`.

## Roteiro dos heróis

Parte de um save fixo e confere: ícones de cada herói sozinho; ícones de cada um depois de cada outro, em todos os pares; obter, níveis, estrelas até 8, selecionar, reiniciar e começar uma partida; nenhum crash. Os heróis são os cartões que a cópia mostra; o último é o que evolui. Para um herói novo, acrescentar o ID em `CARDS`, na ordem dos cartões.

| BlueStacks, 26/12/2026 | Resultado | Tempo |
|---|---|---:|
| Código com o Robin, quatro heróis | tudo certo | 109 s |
| Código com o Mago, cinco heróis e a fila que arrasta | tudo certo | 188 s |
| Código da `main` (v3.1.0, três heróis) | tudo certo | 206 s, dos quais 129 s de instalação e primeira abertura |
| Com o defeito antigo dos ícones do Robin (`a6d481f`) | 12 falhas, com o nome dos ícones que somem | 131 s, com a instalação |

## Limites

- Não controla as janelas HTML (Loja, Backup, Pactos, pausa): só diz qual está aberta. Nelas, ainda é toque por posição.
- Não joga: começa a partida, mas não desvia nem mede dano.
- Confere se o ícone existe no atlas, não se está bonito. Modelo 3D, cor e posição ainda pedem uma olhada na foto que o roteiro salva.
- O jogo precisa estar na frente. Em segundo plano o Unity para, e o canal avisa em vez de travar.
- Na primeira abertura depois de instalar do zero, o login do Play Jogos abre por cima e o Unity para. `boot` o cancela com um Voltar; a abertura leva uns 20 s, e as seguintes, 10 s.
- `quality_lv_4`, um enfeite do jogo original, não tem desenho para nenhum herói; o roteiro o ignora.
