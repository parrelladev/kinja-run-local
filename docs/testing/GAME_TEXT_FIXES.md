# Traduções erradas do jogo original

Relato do usuário (27/12/2026): na tela de heróis, o botão da esquerda dizia "Perto" em português; em inglês é "Close".

**Causa:** erro da tabela `Language` da 1.9.1. A chave `c_kingpassclose` (关闭, fechar) virou "próximo" em alemão, francês, espanhol, português e russo. Em italiano, indonésio, tailandês, vietnamita, árabe e turco a palavra era outra forma, tinha sobra ou queria dizer "desligar" ou "fechado".

**Correção:** `offline/native/game_text_fixes.h` tem uma lista de chaves e textos certos, aplicada na memória no começo do login (`finish_login`). Nada vai para o disco. O log mostra `Game texts corrected: N`. Para corrigir outra palavra, basta uma linha na lista.

| Chave | Era | Ficou |
|---|---|---|
| `c_kingpassclose` | Perto, Cerca, Proche, Nah dran, Близко… | Fechar, Cerrar, Fermer, Schließen, Закрыть… |
| `c_train` | Treine; em espanhol "Tren", o trem | Treinar; Entrenar |
| `c_hangup_time` | Hora de Desligar, Hang Up Time, Temps de raccrochage… | Enche em, Full in, Plein dans… (16 línguas) |
| `c_full_reward` | Recompensas Inteiras, Full Rewards… | Cheio!, Full!… (16 línguas) |

![Português e espanhol, no jogo](images/hero-close-button.jpg)

**Validação (BlueStacks):** botões vistos em português, inglês, alemão, francês, espanhol, russo, turco, árabe, tailandês e vietnamita; italiano e indonésio não foram vistos. Depois da mudança, `test_heroes.py` passou inteiro (194 s). Build `v3.2.0-lab-first5`, não instalada.

As duas dos ganhos parados foram vistas só em português ([IDLE_GAINS_V3_2](IDLE_GAINS_V3_2.md)); as outras línguas não tiveram revisão de falantes.

**Vistas na tabela e não corrigidas, porque não achei onde aparecem:** `c_claimed` ("Apreendido", deveria ser "Obtido") e `c_set` ("Definir", deveria ser "Conjunto").
