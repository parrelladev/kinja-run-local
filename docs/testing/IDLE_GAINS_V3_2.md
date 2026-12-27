# Ganhos parados sem a Volta Rápida (v3.2.0)

Pedido do usuário (27/12/2026): a Volta Rápida vendia anúncio e cristal no original; aqui eram três toques grátis por dia. Os ganhos dela passam a fazer parte dos ganhos parados, e a janela fica só com o botão Receber.

![A janela a 3 horas e cheia](images/idle-gains.jpg)

| | Antes | Agora |
|---|---|---|
| Ganho por hora | 1× | 2× (`kHangUpSpeed`): ouro, XP e pergaminhos |
| Acumula até | 6 h | 12 h (`kHangUpMaxHours`) |
| Volta Rápida | 3 por dia, 6 h cada | não há |
| Uma visita por dia paga | 24 h de ganho (6 + 18), usando tudo na ordem certa | 24 h |
| Duas visitas por dia | 30 h | 48 h |

Capítulo 13, cheio: 36.720 de ouro, 12.240 de XP e 8 pergaminhos de cada tipo.

## Defeitos corrigidos

- **A Volta Rápida apagava o que estava acumulado:** ela também mudava o horário do último resgate.
- **O relógio mentia:** o jogo conta até um limite próprio de 16 h, e o ganho parava em 6. Mandamos o início deslocado (`hangup_shown_start`), e o relógio e a marca de cheio seguem as 12 h, na janela e na tela inicial.
- **"Hora de Desligar"** (tradução de *hang-up time*) virou "Enche em", e "Recompensas Inteiras" virou "Cheio!", nas 16 línguas.

## Como funciona

- `idle_panel.h`: depois de `UITimeGainPanel.UpdatePage` (`0x135ff14`), esconde `Quick/btnQuickReturn` e centraliza o Receber. O desenho do topo mora no mesmo grupo e fica.
- `reward_hangup_hook` recusa qualquer tipo que não seja o resgate normal, e a contagem de voltas usadas vai sempre como 3 de 3.
- `hangup_local_state.json` não mudou de formato; os campos da Volta Rápida ficam sem uso. Quem atualiza com mais de 6 h guardadas já recebe pela regra nova.

## Validação

- `combat_scrolls_test` e `combat_exp_test`: taxa, limite de 12 h e equivalência com as três voltas.
- **No jogo (BlueStacks, cópia de teste):** janela com 3 h e com 30 h paradas (pagou 12), resgate conferido no save, relógio voltando a 11h59, relógio da tela inicial.
- `test_heroes.py` (156 s) e `test_first_hero.py` (60 s) passaram com a mudança.
- **Não visto:** celular; as outras línguas na janela (textos sem revisão de falantes); a passagem de "Enche em" para "Cheio!" com a janela aberta.
