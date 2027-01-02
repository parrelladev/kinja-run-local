# Canal de testes

Deixa o PC mandar comandos para uma **cópia de teste** do jogo e ler o estado em texto, sem toques às cegas, fotos nem esperas fixas.

| Peça | Arquivo |
|---|---|
| Dentro do jogo | `offline/native/qa_channel.h` |
| Programa do PC | `tools/qa/kinja_qa.py` |
| Roteiro dos heróis | `tools/qa/test_heroes.py` |
| Roteiro do perfil | `tools/qa/test_profile.py` |
| Arena de teste | `offline/native/test_arena.h` e `tools/qa/measure_heroes.py` |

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
| `act <ação> <argumento>` | O mesmo que um botão das páginas HTML: Loja (101 a 103), resgates dos Desafios (1 a 7) e Atividades (701 a 706). Esperar uns 5 s depois de abrir a Home antes da 701. Só pelo Python: `game.must('act', 101, 1010)` |
| `probe stop`, `probe break`, `probe read` | Faz o próximo pulo encontrar o relógio parado, com a proteção (`stop`) ou sem ela (`break`, mostra o defeito do original), e diz o resultado. Quando a posição do herói fica inválida, os últimos 150 quadros vão para o log ("PROBE"). Só pelo Python: `game.must('probe', 'stop')` |
| `exp <n>` | Dá EXP de conta com a Home aberta, para testar a subida de nível |
| `arena on <velocidade>`, `off`, `seed`, `measure`, `read` | Arena de teste, abaixo |
| `arena attack [percentual]` | Fora da arena, em partida real: multiplica o dano dos inimigos (armadilhas e quedas não) e conta o que o herói levou de cada um. Com número, zera a contagem |
| `steer on`, `steer off`, `steer read`, `steer trace` | Piloto entre as lutas: leva o herói às flores e às plataformas, como um jogador. `read` diz quedas, pulos e tempo entre lutas; `trace` grava cada decisão no registro (`STEER`) |
| `arena speed <n>` | Fora da arena: velocidade do jogo em partida real, mantida até mudar. **Só compilado e instalado; não comparado com a velocidade 1.** O herói troca de faixa pelo relógio real |
| `arena dealt [start ou stop]` | Fora da arena: quanta vida os inimigos perderam para a arma, para o resto (herói e cartas) e para o especial Celestial, com o chefe separado. A unidade é a vida inteira do alvo, e o que passa da vida que restava não conta |
| `record <quadros> <por segundo> <pasta>`, `recorded` | Grava o herói 3D da tela de heróis, sem o fundo (`tools/assets/record_heroes.py`) |
| `boot`, `install`, `play`, `shot` | Reiniciar até a Home, instalar, começar a partida, tirar foto |

Em Python: `game = kinja_qa.Game(); game.boot(); game.click('UIMainPanel', 'tabHero/togHero')`.

## Roteiro dos heróis

Parte de um save fixo e confere: ícones de cada herói sozinho; ícones de cada um depois de cada outro, em todos os pares; obter, níveis, estrelas até 8, selecionar, reiniciar e começar uma partida; nenhum crash. Os heróis são os cartões que a cópia mostra; o último é o que evolui. Para um herói novo, acrescentar o ID em `CARDS`, na ordem dos cartões.

| BlueStacks, 26/12/2026 | Resultado | Tempo |
|---|---|---:|
| Código com o Robin, quatro heróis | tudo certo | 109 s |
| Código com o Mago, cinco heróis e a fila que arrasta | tudo certo | 194 s |
| Código da `main` (v3.1.0, três heróis) | tudo certo | 206 s, dos quais 129 s de instalação e primeira abertura |
| Com o defeito antigo dos ícones do Robin (`a6d481f`) | 12 falhas, com o nome dos ícones que somem | 131 s, com a instalação |

## Arena de teste: medir a força de um herói

`python tools/qa/measure_heroes.py` mede os cinco heróis em três estágios (nível 1 e 1 estrela, 45 e 4, 100 e 8). `--heroes 4005 --stages 60:5 --repeat 3 --weapon 1002 --json saida.json` escolhe o que medir; `--shots pasta` guarda uma foto de cada medida.

- **O lugar é sempre o mesmo:** o primeiro grupo do Capítulo 1, dois inimigos. O jogo sorteia a pista; `arena seed` repete os mesmos números até a medição, e outro `--seed` dá outra pista.
- **Ninguém morre.** Os inimigos têm vida enorme que se repõe, e o herói não sofre dano. Por isso não caem cartas nem ouro, e cada medida compara só o herói.
- **Rápido:** 60 segundos de luta levam 8 (velocidade 8). Com o reinício, cada medida leva uns 35 s.
- **O dano é a vida que o inimigo perdeu de verdade,** com críticos e bônus, separado em arma e habilidade do herói.

**Confiança.** Na pista 7, cinco medidas da Lâmina no máximo ficaram entre 38.208 e 39.125 (2,4%). Em velocidade 1 ou 8, a força por ponto de ataque foi parecida (habilidade 7,1 e 7,2; arma 5,3 e 4,9). Na pista 6, duas medidas da Lâmina diferiram 0,5%, mas as do Cavaleiro, 20%: a arma erra quando o inimigo se mexe. Diferenças de até 20% entre heróis não querem dizer nada sem `--repeat`.

**Pulos (`test_steer.h`, 02/01/2027).** O dedo só escolhe a faixa lateral. O herói corre sozinho e só pula ao tocar numa flor azul (`teleport_port`, tipo 6). Um teste que mexe o dedo às cegas erra as flores, cai e perde vida a cada queda: um minuto gravado teve cerca de 7 quedas em meio minuto. Isso gasta tempo e mata o herói, o que falseia a comparação entre armas ou heróis. **Partida real automática deve usar `steer on`.** Na luta, a faixa volta a ser do dedo.

Visto no BlueStacks: pista 12 do Cap. 65, 25 pulos em duas partidas curtas; pista 13 do Cap. 43, 17 pulos. Nenhuma queda. Na pista 12, a altura do herói em cada instante confirmou isso. O dano de armadilha que sobra vem de obstáculos da pista.

**Todo toque move o herói.** O jogo lê o toque cru: bater no botão do especial (canto direito) por coordenada arrasta o herói para a beirada, mesmo sem especial pronto. Usar `click 0 UIFightPanel OfflinePrimordial.Special`, que não é toque, e levar o dedo ao centro quando a luta começa.

**Armadilhas já caídas.** A pista 7 tem aranhas penduradas, que a habilidade do Mago não acerta. E o herói caía num buraco: ferida, a Lâmina ganha ataque (nível 60). Por isso a pista padrão é a 6, a arena ignora quedas, e o comando avisa `FERIDO`.

O que a arena **não** mede: talentos que dependem de abater (Mago, estrela 4), de pouca vida (Mago, estrela 6) ou de apanhar (Lâmina, nível 60 e estrela 7); grupos grandes; chefe; e a defesa, que é a função do Cavaleiro.

**Pare se o emulador cair.** Em 27/12/2026, durante uma bateria longa, o driver NVIDIA reiniciou (evento 153, `LiveKernelEvent 141`) e o BlueStacks fechou. O usuário estava abrindo o Valorant ao mesmo tempo, o que é a causa provável. Medir em blocos curtos e com o computador livre de jogos.

### Força dos heróis (27/12/2026, antes de a Lâmina virar SR, pista 6, dois inimigos, sem arma equipada)

Dano por segundo, somando os dois inimigos. Uma medida por célula, exceto Lâmina e Cavaleiro no máximo, com duas.

| Herói | Nível 1, 1 estrela | Nível 45, 4 estrelas | Nível 100, 8 estrelas | Quanto vem da habilidade, no máximo |
|---|---:|---:|---:|---:|
| Lâmina da Vingança | 21 | 2.661 | **21.700** | 71% |
| Cavaleiro Estelar | 15 | 1.251 | 3.600 a 4.500 | 0: campo de defesa |
| Espadalma Luafria | 17 | 2.673 | 12.800 | 44% |
| Arqueiro do Bosque | 22 | 2.983 | 14.400 | 40% |
| Mago das Sombras | 21 | 2.444 | 11.400 | 50% |

Contra **um inimigo só** (`--seed 2 --speed 4 --seconds 40`), nível 100 e 8 estrelas:

| Herói | Dano por segundo | Medidas |
|---|---:|---:|
| Espadalma Luafria | 19.800 | 1 |
| Arqueiro do Bosque | 18.900 | 2, com 7% de diferença |
| Mago das Sombras | 15.700 | 2, com 3% |
| Lâmina da Vingança | 14.500 | 2, com 5% |
| Cavaleiro Estelar | 5.400 | 1 |

A habilidade da Lâmina cai de 15.700 para 3.500: as shurikens rendem quando têm entre quem saltar. É a melhor contra grupos e a mais fraca das ofensivas contra um alvo. O inimigo é comum, não um chefe.

Só existe nas cópias de teste, como o resto do canal. A biblioteca normal continua a mesma, byte a byte.

## Limites

- Das janelas HTML, aciona só a Loja, os Desafios e as Atividades (`act`). Backup, Pactos e pausa ainda são toque por posição.
- Não joga: começa a partida, mas não desvia. Dano, só na arena.
- Confere se o ícone existe no atlas, não se está bonito. Modelo 3D, cor e posição ainda pedem uma olhada na foto que o roteiro salva.
- O jogo precisa estar na frente. Em segundo plano o Unity para, e o canal avisa em vez de travar.
- Na primeira abertura depois de instalar do zero, o login do Play Jogos abre por cima e o Unity para. `boot` o cancela com um Voltar; a abertura leva uns 20 s, e as seguintes, 10 s.
- `quality_lv_4`, um enfeite do jogo original, não tem desenho para nenhum herói; o roteiro o ignora.
