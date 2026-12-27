# Cadeados do menu depois de subir de nível

Relato do usuário (27/12/2026, celular, `v3.2.0-lab-first1`): no nível 2, a Loja e o Equipamento abriram, mas os ícones ficaram cinza até reiniciar o jogo.

![Antes: os ícones continuam cinza. Depois: acendem na hora](images/menu-locks.jpg)

**Causa.** O nível é creditado com a Home aberta. O bridge atualizava a lista de menus liberados, e o jogo só redesenha os cadeados ao montar a Home.

**Correção.** Depois de atualizar a lista, `refresh_menu_locks` (`offline_bridge.cpp`) chama `UIMainPanel.UpdateFuncLock`, do próprio jogo. Vale para a subida de nível e para a vitória.

**Validação (BlueStacks, cópia de teste).** Reproduzido na build antiga com o comando `exp` do [canal de teste](../development/QA_CHANNEL.md): os cadeados ficavam. Com a correção, Loja e Equipamento acendem na hora, e Talentos continua fechado, como deve ser, até o Capítulo 1. **Falta** ver no celular.
