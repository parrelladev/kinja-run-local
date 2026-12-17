# Versão no Backup, aviso de atualização, 100% ao chegar no boss e botão único Reviver (v164)

Alterações solicitadas pelo usuário após validar em jogo as correções da v163 (`a519064`).

## 1. Versão offline no menu Backup

- `offline/native/backup_text.h` define `kOfflineDisplayVersion = "1.64"` e o prefixo traduzido nos 16 idiomas (`Offline versão 1.64` em português).
- `offline/native/backup_ui.h` adiciona o rótulo `Version` no rodapé da janela `OfflineBackup.Window` (atualizado a cada abertura da janela no idioma atual), sem tocar em `UISetting.DoOpen`/`DoClose` (mantendo a regra da v141).

## 2. Aviso de nova versão via GitHub Releases

- `offline/java/local/kinja/OfflineActivity.java` executa em thread daemon (após `super.onCreate`) um `GET` leve (timeout 4 s) para `https://api.github.com/repos/parrelladev/kinja-run-local/releases/latest`. Desde a **v2.3.9** a consulta ocorre **a cada início do processo do jogo** (guarda estática `updateCheckStarted`; voltar pelos apps recentes sem o Android ter encerrado o processo não consulta de novo). Até a v2.3.8 havia um cache de 12 h (`last_check_ms`) que pulava a consulta e, como efeito colateral, deixava o banner de atualização do Backup vazio nessas aberturas; o cache foi removido e a chave antiga fica sem uso.
- Popup na v2.3.9: **Ignorar** grava `ignored_tag` e silencia aquela tag para sempre; **Depois** (ou fechar com Voltar) grava `later_tag` + `later_ms` e adia o popup **daquela tag** por 24 h (`UPDATE_PROMPT_SNOOZE_MS`); uma tag mais nova aparece na próxima abertura. Relógio voltado para trás anula o adiamento. O banner do Backup não é afetado pelo adiamento nem por Ignorar.
- Limite da API do GitHub sem autenticação: 60 requisições/hora por IP; se excedido, a resposta não é 200 e a consulta falha em silêncio.
- Sem internet, em timeout ou erro HTTP, falha silenciosamente sem nenhum impacto no jogo offline.
- O parser `parseReleaseBuildNumber()` aceita tags nos formatos `v1.65`, `1.65`, `v165`, `v165-descricao` e `1.9.1-v165`. Se a release remota for maior que `CURRENT_BUILD_NUMBER` (`164`) e não estiver ignorada, abre um `AlertDialog` traduzido nos 16 idiomas (`BackupText.java`) com **Abrir no GitHub** (validado sob `https://github.com/parrelladev/kinja-run-local/`), **Ignorar** e **Depois**.

## 3. Recompensa de 100% ao chegar ao boss sem derrotá-lo

- Em `end_game_hook` (`offline/native/offline_bridge.cpp`), quando `passed == false`, `hero_reached_boss()` consulta `GameSceneManager.FightingBoss`, `GameSceneManager.KillBoss`, `FightDataManager.get_InBossRoom()` e `FightDataManager.get_EnterBoss()`.
- Se o jogador chegou ao boss, recebe **100%** (`kinja::boss_fail_payout`) do ouro acumulado (abates + moedas do chão), gemas de abates e EXP de abates, exibidos na resposta `G2C_EndGame` e creditados uma única vez via `grant_local_currency_reward`.
- Derrota no boss **não** desbloqueia capítulo, não paga recompensas de capítulo/fragmentos/cristal azul e não ativa `run_success_confirmed`.

## 4. Tela de Renascimento com botão único "Reviver"

- Hierarquia verificada no prefab original `clientgameobjectsui86.ht` (`UIResurgenceTips`): `Centent/Obj/btnBuy`, `Centent/Obj/btnResurgence`, `Centent/Obj/btnAd` (com `imgAd`, `txtAd (1)` e `txtAd`).
- Hook com trampoline em `UIResurgenceTips.DoOpen` (RVA `0x145C7D4`, prólogo de 16 bytes conferido em `libil2cpp.stripes.so`, sem instruções PC-relative): oculta `btnBuy` e `btnResurgence`, centraliza `btnAd` em `(0, -110, 0)`, oculta o ícone `imgAd`, centraliza `txtAd (1)` (`50% HP`) e define `txtAd` como **"Reviver"** no idioma do jogo (`BackupText::kRevive`).

## Build normal v2.0.5

- `v2.0.5` (`com.habby.kinjarun.offline.audit1`, sem QA, commit `f077a20`), gerada por `new-normal-build.ps1` com certificado de laboratório conferido e 13 seeds iguais a `offline/assets`. Adiciona espaçamento superior de 33 unidades acima de `TenDiamondBox` na Loja (`y = -727.0f`), preservando o espaçamento entre os cartões de armas e deslocando `BuyCoin`/`imgDownFill` na mesma proporção.
- APK: `build/kinja-run-offline-v2.0.5.apk`, SHA-256 `6DCA60BF5F25D1D384946B7DDD2AB42629CF0501FD9668423FB18178F2CCC528`.
- `libkinjaoffline.so`: SHA-256 `3463D695881C587BDD38EEABCE7AA06B2D4745E0ECD6CDC5B13495973B836E9D` (igual à do APK).
- Validada pelo usuário em jogo: o aviso de nova versão disparou na v2.0.4 ao publicar o release `v2.0.5` no GitHub, e o espaçamento da Loja ficou correto na v2.0.5.

## Build normal v2.0.4

- `v2.0.4` (`com.habby.kinjarun.offline.audit1`, sem QA, commit `d947f1f`), gerada por `new-normal-build.ps1` com certificado de laboratório conferido e 13 seeds iguais a `offline/assets`. Corrige a visibilidade do botão **Confirmar** nos baús x10 (checa eixo X `|x| > 500` e `localScale == 0` em `UIOpenChest.ShowOpenChestAnim`, além de fallback em `UIOpenChest.OnClickChestReusltMask` `0x10C7A80` quando `_complete == true`).
- APK: `build/kinja-run-offline-v2.0.4.apk`, SHA-256 `61B7405DA86541E8B53DBA11E848A26E1085FC8B1029DA04F64745AA9D95D392`.
- `libkinjaoffline.so`: SHA-256 `F7192ABD0C9FC3EE174F96978E9446F71A6EE631FB2366E88DF97010A6CB2C52` (igual à do APK).
- Não instalada nem testada em jogo.

## Build normal v2.0.3

- `v2.0.3` (`com.habby.kinjarun.offline.audit1`, sem QA, commit `49fdc22`), gerada por `new-normal-build.ps1` com certificado de laboratório conferido e 13 seeds iguais a `offline/assets`. Corrige validação de `shop_daily_claim.json` no `BackupStore.java` para aceitar `60000`, garante `btnClose`/`btnCenterClose` visível ao concluir `UIOpenChest.ShowOpenChestAnim` (`0x10C2FE8`) e ajusta o espaçamento da janela de Backup.
- APK: `build/kinja-run-offline-v2.0.3.apk`, SHA-256 `DB9D3516A926C78705BC73CE8061E72C8A12D4C4D4F14AA4B91995FDEE719BBD`.
- `libkinjaoffline.so`: SHA-256 `114CC1D155211C6C5B7A11702C1186EA31303621EE58E9EFFA34D3CDFAD93292` (igual à do APK).
- Não instalada nem testada em jogo.

## Build normal v2.0.2

- `v2.0.2` (`com.habby.kinjarun.offline.audit1`, sem QA, commit `0b182df`), gerada por `new-normal-build.ps1` com certificado de laboratório conferido e 13 seeds iguais a `offline/assets`. Nome do app alterado para `Kinja Run Offline` (sem `Lab`) e `android:versionName` do manifest atualizado para `2.0.2`.
- APK: `build/kinja-run-offline-v2.0.2.apk`, SHA-256 `98D58442733DF5D3BE5F980F6F5C48D29945FC3D9F22111BC477EC535EA9FDAC`.
- `libkinjaoffline.so`: SHA-256 `72446719D58E4760AA4057AECFC6C52C5C50FE06D9588746DB9AF7F996C800F5` (igual à do APK).
- Não instalada nem testada em jogo.

## Build normal v2.0.1

- `v2.0.1` (`com.habby.kinjarun.offline.audit1`, sem QA, commit `59de89e`), gerada por `new-normal-build.ps1` com certificado de laboratório conferido e 13 seeds iguais a `offline/assets`. Corrige o layout do botão único de Renascimento visto no teste da `v2.0` (oculta `50% HP`, amplia o botão verde para `460×108` e centraliza o texto **"Reviver"** nos 16 idiomas via `SetAnchor` + `Pivot.Center` + `Alignment.Center`).
- APK: `build/kinja-run-offline-v2.0.1.apk`, SHA-256 `E3F75049F9298D6876F76EAC02A8F17CC3E496C84303683D14B1AA7A6934593F`.
- `libkinjaoffline.so`: SHA-256 `368EBA29C189BB42D1F6BBDD6CF3630C48C41174F61A2EAB0F1FFD2A3BACC409` (igual à do APK).
- Não instalada nem testada em jogo.

## Build normal v2.0 (versão pública sobre a v1.64)

- `v2.0` (`com.habby.kinjarun.offline.audit1`, sem QA, commit `fa0db10`), gerada por `new-normal-build.ps1` com certificado de laboratório conferido e 13 seeds iguais a `offline/assets`. Adota `Offline versão 2.0` no painel Backup e comparação semver (`v2.x`/`v2.x.y`) no verificador GitHub Releases.
- APK: `build/kinja-run-offline-v2.0.apk`, SHA-256 `24475060DE687B0DF605F57894845A98C00C75F42EEC4E463EF22BC2D7BBC3AD`.
- `libkinjaoffline.so`: SHA-256 `602AB3A104727ED253DA30FA03DE5C733A133E7929373E43D38B65B111E4E3BF` (igual à do APK).
- Não instalada nem testada em jogo.

## Build normal v1.64

- `v1.64` (`com.habby.kinjarun.offline.audit1`, sem QA, commit `2c84c0d`), gerada por `new-normal-build.ps1` com certificado de laboratório conferido e 13 seeds iguais a `offline/assets`.
- APK: `build/kinja-run-offline-v1.64.apk`, SHA-256 `9D91C35C000192ECA21E0FD4205759C984B38E9431D970743BDC95755EE8226C`.
- `libkinjaoffline.so`: SHA-256 `49D256ED4324D7E8C6093CEB92D71ECB2B68E4DAE0F3A91D29B30C970EB69D72` (igual à do APK).
- Não instalada nem testada em jogo.

## Validação

- Compilação ARM64 de `libkinjaoffline.so` sem novos avisos.
- `BackupStoreTest` passou; `combat_exp_test` atualizado com `boss_fail_payout` (compilado com clang do NDK).
- **Sem jogo:** versão no Backup, aviso do GitHub, 100% ao morrer no boss e layout do botão único Reviver ainda não foram validados em aparelho/emulador.

## Como testar

1. Abrir o menu Backup acima de Configurações e conferir `Offline versão 1.64` no rodapé da janela.
2. Publicar um release com tag maior (ex.: `v1.65` ou `v165`) em `parrelladev/kinja-run-local` e abrir o jogo com internet; testar também em modo avião (deve abrir sem erro nem atraso).
3. Chegar até o boss de uma fase e morrer sem derrotá-lo: confirmar 100% de ouro/gemas/EXP coletados creditados e mostrados na tela de derrota, sem desbloquear o próximo capítulo.
4. Morrer durante uma fase: conferir que a tela de Renascimento exibe apenas um botão verde centralizado escrito "Reviver" (sem botão de gemas nem ícone de anúncio) e que o toque revive normalmente.
