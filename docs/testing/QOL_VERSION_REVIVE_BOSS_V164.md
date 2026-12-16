# Versão no Backup, aviso de atualização, 50% ao chegar no boss e botão único Reviver (v164)

Alterações solicitadas pelo usuário após validar em jogo as correções da v163 (`a519064`).

## 1. Versão offline no menu Backup

- `offline/native/backup_text.h` define `kOfflineDisplayVersion = "1.64"` e o prefixo traduzido nos 16 idiomas (`Offline versão 1.64` em português).
- `offline/native/backup_ui.h` adiciona o rótulo `Version` no rodapé da janela `OfflineBackup.Window` (atualizado a cada abertura da janela no idioma atual), sem tocar em `UISetting.DoOpen`/`DoClose` (mantendo a regra da v141).

## 2. Aviso de nova versão via GitHub Releases

- `offline/java/local/kinja/OfflineActivity.java` executa em thread daemon (após `super.onCreate`) um `GET` leve (timeout 4 s, cache de 12 h em `SharedPreferences("kinja_update")`) para `https://api.github.com/repos/parrelladev/kinja-run-local/releases/latest`.
- Sem internet, em timeout ou erro HTTP, falha silenciosamente sem nenhum impacto no jogo offline.
- O parser `parseReleaseBuildNumber()` aceita tags nos formatos `v1.65`, `1.65`, `v165`, `v165-descricao` e `1.9.1-v165`. Se a release remota for maior que `CURRENT_BUILD_NUMBER` (`164`) e não estiver ignorada, abre um `AlertDialog` traduzido nos 16 idiomas (`BackupText.java`) com **Abrir no GitHub** (validado sob `https://github.com/parrelladev/kinja-run-local/`), **Ignorar** e **Depois**.

## 3. Recompensa parcial (50%) ao chegar ao boss sem derrotá-lo

- Em `end_game_hook` (`offline/native/offline_bridge.cpp`), quando `passed == false`, `hero_reached_boss()` consulta `GameSceneManager.FightingBoss`, `GameSceneManager.KillBoss`, `FightDataManager.get_InBossRoom()` e `FightDataManager.get_EnterBoss()`.
- Se o jogador chegou ao boss, recebe **50%** (`kinja::boss_fail_partial_reward`) do ouro acumulado (abates + moedas do chão), gemas de abates e EXP de abates, exibidos na resposta `G2C_EndGame` e creditados uma única vez via `grant_local_currency_reward`.
- Derrota no boss **não** desbloqueia capítulo, não paga recompensas de capítulo/fragmentos/cristal azul e não ativa `run_success_confirmed`.

## 4. Tela de Renascimento com botão único "Reviver"

- Hierarquia verificada no prefab original `clientgameobjectsui86.ht` (`UIResurgenceTips`): `Centent/Obj/btnBuy`, `Centent/Obj/btnResurgence`, `Centent/Obj/btnAd` (com `imgAd`, `txtAd (1)` e `txtAd`).
- Hook com trampoline em `UIResurgenceTips.DoOpen` (RVA `0x145C7D4`, prólogo de 16 bytes conferido em `libil2cpp.stripes.so`, sem instruções PC-relative): oculta `btnBuy` e `btnResurgence`, centraliza `btnAd` em `(0, -110, 0)`, oculta o ícone `imgAd`, centraliza `txtAd (1)` (`50% HP`) e define `txtAd` como **"Reviver"** no idioma do jogo (`BackupText::kRevive`).

## Validação

- Compilação ARM64 de `libkinjaoffline.so` sem novos avisos.
- `BackupStoreTest` passou; `combat_exp_test` atualizado com `boss_fail_partial_reward` (compilado com clang do NDK).
- **Sem jogo:** versão no Backup, aviso do GitHub, 50% ao morrer no boss e layout do botão único Reviver ainda não foram validados em aparelho/emulador.

## Como testar

1. Abrir o menu Backup acima de Configurações e conferir `Offline versão 1.64` no rodapé da janela.
2. Publicar um release com tag maior (ex.: `v1.65` ou `v165`) em `parrelladev/kinja-run-local` e abrir o jogo com internet; testar também em modo avião (deve abrir sem erro nem atraso).
3. Chegar até o boss de uma fase e morrer sem derrotá-lo: confirmar 50% de ouro/gemas/EXP creditados e mostrados na tela de derrota, sem desbloquear o próximo capítulo.
4. Morrer durante uma fase: conferir que a tela de Renascimento exibe apenas um botão verde centralizado escrito "Reviver" (sem botão de gemas nem ícone de anúncio) e que o toque revive normalmente.
