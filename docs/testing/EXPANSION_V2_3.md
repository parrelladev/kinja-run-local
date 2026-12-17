# Expansão Offline v2.3 — Desafios, Nova Loja e Backup em HTML

Alvo: APK 1.9.1, SHA-256 `7953EB369BA9B8C814C4736DAC4A7E3AA116A5583837F6F12D795EA70C20595E`.
Build normal validada: **`v2.3.2`**, package `com.habby.kinjarun.offline.audit1`, APK SHA-256 `FF2761883556F0B847102ADFAABD3288D05E0BBD4CBCA4CEFFAFCCA114C7DE9B`, `libkinjaoffline.so` SHA-256 `BE09DC3658CDE4A21603E5ECE0DF535D6E2FBE3AC66EFE8BFA8672956DA15F89`.

## Resumo da expansão

Entre `v2.1.0` e `v2.3.2`, o projeto evoluiu de um cliente offline de preservação para um jogo offline expansível, introduzindo uma arquitetura de **`WebView` único compartilhado** (com `onPause()`/`onResume()`) e um [Design System oficial](../development/DESIGN_SYSTEM.md) nos 16 idiomas do jogo:

1. **Desafios e Conquistas (`offline/native/challenges.h`, `challenges_runtime.h`, `assets/ui/challenges.html`)**
   - 5ª aba da barra inferior (`UIMainPanel.OnClickPet` `0xFD3B8C` / `OnClickUnion` `0xFC9EF4`, menu `125` liberado, fechamento automático em `UIMainPanel.ResetTab` `0xFDAA2C`).
   - **39 desafios diários** (3 por dia + bônus 3/3) e **220 conquistas permanentes** (50 famílias em 6 categorias).
   - Persistência idempotente em `offline_save/challenges_state.json` (incluído opcionalmente no `BackupStore` formato v2).
   - Ícone customizado de escudo-pergaminho (`assets/ui/icon_challenges.png`, carregado na barra inativa via `UITexture` + `Texture2D` + `ImageConversion.LoadImage` e exibido na `ImageView` flutuante com `ScaleType.FIT_CENTER` quando ativo).
   - Badge vermelho (`OfflineChallengesRed`) exibido automaticamente quando `claimable_daily_count + claimable_achievement_count > 0`. Desde **v2.4.15** é uma cópia do badge nativo da aba Loja (`tabShop/togShop/RedPoint/point`: sprite `red_point_new` 40×44, pivô inferior esquerdo, profundidade 101), na mesma posição relativa (30, 30); antes era um sprite `red_point` 46×46 criado à mão, diferente das outras abas (relato do usuário). O badge nativo da própria aba fica sob o `imgIcon` original, escondido pelo ícone customizado.

2. **Nova Loja em HTML (`assets/ui/shop.html`) + Baú de Bronze ×10 (`1010`)**
   - Hook em `UIMainPanel.OnClickShop` (`0xFD36C8`) abre a Loja HTML deslizando pela esquerda com `icon_shop.png` flutuante.
   - 3 cartões largos simétricos com sprites originais: **Bronze** (`×1` por `1.000` ouro / 1 chave `1001`; **`×10`** por `9.000` ouro / 10 chaves `1001` via linha `TreasureBoxCfg` `1010` clonada em memória em `ensure_cloned_bronze_ten_box`), **Diamante** (`×1`/`×10`) e **Armas** (`×1`/`×10`).
   - Ao comprar um baú, o `WebView` se oculta para exibir a animação original `UIOpenChest`, e o hook em `UIOpenChest.DoClose` (`0x10C3F38`) reabre a Loja HTML automaticamente com os saldos atualizados (com restauração automática em caso de falha pré-abertura).
   - Modal `(i)` com probabilidades reais v162, Resgate Diário Grátis (`60.000` ouro) e trocas de Gemas → Ouro (`100 → 20.000`, `500 → 118.888`).

3. **Backup reimaginado em HTML (`assets/ui/backup.html`)**
   - `backup_ui::click` abre o modal HTML no mesmo `WebView` compartilhado com resumo vivo do save (Capítulo, Nível, Conquistas `X/220`, Ouro, Gemas), botões 3D de Exportar/Importar ligados ao fluxo SAF/SHA-256 existente, selo de versão e banner de atualização do GitHub Releases.

## Causas raiz resolvidas na série v2.1–v2.3

- **Gatilho da 5ª aba (`v2.1.1`):** a aba direita da barra chama `UIMainPanel.OnClickPet` (`0xFD3B8C`) verificando `Func 125` (não `Func 104`, que expunha Eventos Diários).
- **Resgate de itens (`v2.1.2`):** `apply_local_reward_items` reconcilia `ItemManager.OnItemInit` contra `seed_items.json`; é obrigatório atualizar e gravar `seed_items.json` antes de invocá-lo.
- **Congelamento da transição (`v2.2.2`):** animar `WebView.setTranslationX` sobre o `SurfaceView` da Unity trava o compositor do Chromium; mover a transição para CSS `translate3d` com o `WebView` fixo em `0` eliminou o problema.
- **Ícone flutuante (`v2.2.5`–`v2.3.2`):** `UIRect.get_worldCorners` é abstrato (precisa resolver em `UIWidget`), `ScaleType.FIT_CENTER` evita distorção, e o centro/tamanho do ícone deve ser calculado a partir da altura da placa e da largura final da aba ativa (`13,15%` / `86,85%`) para ficar imune ao `TweenScale` inicial do `ResetTab`.
- **Baú de Bronze ×10 (`v2.3.1`–`v2.3.2`):** exigiu clonar `TreasureBoxCfg` `101` para `1010` (`item_nums = 10`) e substituir todas as checagens `chest_id != 101` por `!bronze_chest` em `local_chest_purchase`.

## Validação e limites

- **Testes automatizados:** `BackupStoreTest` passou (`2.342` asserções, incluindo `challenges_state.json`); `challenges_test` e as demais 8 suites C++ compilaram sem erro (sem compilador de host nesta máquina).
- **Validação em aparelho físico pelo usuário (`v2.3.2`):** instalação sobre o package `com.habby.kinjarun.offline.audit1` preservando o save; Desafios & Conquistas (resgate, ícone customizado, notificação vermelha), Nova Loja (incluindo Bronze ×10, Diamante, Armas, modal `(i)`, Resgate Diário e trocas) e Backup HTML funcionando.
- **Pendente para rodadas futuras:** pequenos polimentos residuais apontados pelo usuário para uma próxima iteração e futuras expansões (como sistema de nomes/títulos e Pactos).
