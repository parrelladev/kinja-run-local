# Tela de morte e ressurreição em HTML (v2.5, branch `feature/html-chests-pause`)

Integração do protótipo `death.html` como tela de morte/ressurreição no `WebView` compartilhado, seguindo o mesmo contrato da pausa HTML ([HTML_CHESTS_PAUSE_V2_5](HTML_CHESTS_PAUSE_V2_5.md)).

**Estado: compilado, empacotado num APK de laboratório (`build/kinja-run-offline-v2.5.0-lab-death1.apk`, `audit1`, chave de laboratório, sem registro no histórico e sem instalação) e conferido visualmente no navegador interno. Nada foi visto no aparelho.**

**Versão:** o rótulo "v2.5" é só o nome desta frente. `CURRENT_VERSION_CODE`/`CURRENT_DISPLAY_VERSION` (`OfflineActivity`) e `kOfflineDisplayVersion` (`backup_text.h`) continuam em 2.4.18; o bump vem junto da build normal, depois do merge.

## Disassembly (1.9.1, `libil2cpp.stripes.so`)

Verificação por disassembly + varredura do slot GOT `0x479d2f8` (`Method$UIManager.Open<UIResurgenceTips>()`, `0x4a44b68`):

| Método | RVA | O que faz |
|---|---|---|
| `GameSceneManager.OnHeroDie` | `0x26957DC` | **Único** chamador de `UIManager.Open<UIResurgenceTips>()` no binário inteiro (xrefs `0x2695950`, `0x2695d04`, `0x2695fd8`). Prólogo de 16 bytes (`f6 57 bd a9 f4 4f 01 a9 fd 7b 02 a9 fd 83 00 91`): `stp/stp/stp/add`, sem endereçamento relativo ao PC. |
| `UIResurgenceTips.DoOpen` | `0x145C7D4` | Inicia `_countdown = 10` (`mov w8, #0xa`), chama `Countdown()` (1 s via `MonoBehaviour.Invoke`). |
| `UIResurgenceTips.OnClickClose` → `<OnClickClose>b__10_0` → `<OnClickClose>b__10_1` | `0x145BE44` / `0x145D660` / `0xF7A92C` | Fecha o painel e chama `FightRecordManager.Instance.QuitMidway()` (`0x29CF5C4`), que dispara `FightRecordManager.ReqFightResult` → `ET.FightHelper.EndGame` → `end_game_hook` (preservando a liquidação de 100% no boss da v164). |
| `UIResurgenceTips.OnClickAd` → `<DoAdResurgence>d__8.MoveNext` | `0x145C154` / `0xF7AA2C` | Abre `UIFightPause` durante o anúncio (causa do bug antigo do menu de pausa reaparecer após o revive), chama `AdManager.ShowRewardAdWithCallback` → `ET.FightHelper.Resurgence(true)`. |
| `GameSceneManager.OnResurgenceSucceed` → `DoResurgence` (`<DoResurgence>d__93.MoveNext`) | `0x269433C` / `0x26B62B8` | Restaura o herói, dispara `FightBuffManager.TriggerResurgence()` e abre `UIResurgenceCountdown` (`0x145B354`, contagem 3-2-1 nativa pós-revive com `ReqPauseFight`). |
| `PlayerCtrl.TriggerFakeDie` | `0x271FBF0` | Apenas troca o estado visual (`SwitchState(10)`) e desabilita o `PlayerCtrl`; não dispara `GameSceneManager.OnHeroDie`. |

### Fluxo de revives em `GameSceneManager.OnHeroDie`

1. Se `GameSceneManager.IsDryRun`, `!PlayerGuideManager.CheckIsFinishNewPlayerGuide()`, `FreeResurgence` ou `FightRecordManager.CanRelay` → o hook delega ao `OnHeroDie` original (revive grátis de tutorial/buff ou modo Relay).
2. Caso contrário, avalia os 3 slots reais de revive do jogo, na ordem original:
   - **Slot 1 (base):** `!_resurgence && SceneDataManager.IsChallengedRegion(3)` → marca `_resurgence = true`, `FightOver = true`, chama `FeaturesManager.UpdateProgressLevel()`.
   - **Slot 2 (talento 109):** `TalentManager.CheckTalentActActive((TalentAct)109) && !FightDataManager.GetBool("talent_reborn")` → marca `talent_reborn = true`, `FightOver = true`. *(Correção pós-v2.5.0: a busca do método usava `System.Int32` em vez do enum `TalentAct`, fazendo o slot 2 ficar `false` na contagem e cair no `UIResurgenceTips` original na 3ª morte.)*
   - **Slot 3 (status "10"):** `PlayerDataManager.CheckPlayerStatusValue("10") >= 1 && !FightDataManager.GetBool("fail_gift_reborn")` → marca `fail_gift_reborn = true`, `FightOver = true`.
3. Se nenhum slot estiver disponível (revives esgotados ou capítulo 1 antes da região 3), o hook delega ao original (chama `QuitMidway()` após 1,0 s).

## Contrato

- **Sem `UIResurgenceTips`:** o hook `death_rt::on_hero_die_hook` (`offline/native/death_runtime.h`) congela a cena por `GameSceneManager.Instance.ReqPauseFight(self, true)`, aplica as mesmas mutações de estado do slot correspondente e abre `assets/ui/death.html` (modo modal `death` no `WebView` compartilhado). Se `ReqPauseFight` falhar, cai no `OnHeroDie` original (`UIResurgenceTips`, que mantém o hook `resurgence_tips_do_open_hook` como rede de segurança).
- **Guarda contra pausa por perda de foco:** `pause_rt::pause_click_hook` ignora chamadas enquanto `death_rt::is_open()` é verdadeiro, impedindo que a perda de foco troque a tela de morte pela pausa.
- **Total e uso de revives:** `revivesMax` é a soma dos slots elegíveis na run (normalmente 1; 2 com o Talento 109; até 3 com status `"10"`), e `revivesUsed` conta os já gastos antes da morte atual. Com 1 restante, o selo mostra `"Última chance!"`; com 2+, `"Restantes: N"`.
- **Pacto Hardcore (`pacts_rt::hardcore_active()`):** envia `canRevive: false`, `revivesMax: 0`, `hardcore: true`. A página exibe o anel estático com caveira, o selo com o nome traduzido do Pacto Hardcore e o botão único amarelo `"Ver Resultado"`. A ação `601` também recusa revive no nativo se Hardcore estiver ativo.
- **Reviver (ação `601`):** libera `ReqPauseFight`, chama `execute_local_resurgence(true, roots)` (mesmo caminho do `resurgence_hook`: desserializa `seed_resurgence.json`, conta na telemetria e invoca `GameSceneManager.OnResurgenceSucceed`, que roda `DoResurgence` e a contagem 3-2-1 nativa `UIResurgenceCountdown`) e fecha o overlay. Em caso de falha, re-congela a cena e devolve `{"reviveFailed":"..."}` sem fechar o modal.
- **Desistir / Ver Resultado / Timeout (ação `602`):** libera `ReqPauseFight`, chama `FightRecordManager.Instance.QuitMidway()` e fecha o overlay só após a execução na UnityMain (evita vazamento de toques).
- **Reset no `EnterFight`:** `death_rt::on_enter_fight()` libera qualquer `ReqPauseFight` pendente se uma nova partida começar com pedido antigo.
- **Botão Voltar:** `OfflineActivity.closeOverlayBack()` e `death.html` (`KinjaUI.handleBack()` → `true`) bloqueiam o fechamento sem decisão explícita.
- **Sprite oficial:** `tools/assets/extract_ui_sprites.py` extrai `hpp` (94×79) do atlas `Common_N` (`atlascommon_n.ht`) como `offline/assets/ui/cmn_hpp.webp` (~2 KB), substituindo o PNG em base64 do protótipo.
- **Textos:** 16 idiomas completos em `death.html` com RTL no árabe (`langIdx === 14`). Apenas pt e en foram revisados; os demais idiomas precisam de revisão de falante nativo.
- **Sons (`kinja::ui_sound_for_event`):**

  | Evento | Som do jogo |
  |---|---|
  | `ui_death_open`, `ui_last_chance` | `audio_e_stamp` |
  | `ui_countdown_tick`, `ui_countdown_tick_low` | `audio_resurgence_countdown` |
  | `ui_tap`, `ui_cancel`, `ui_error` | `audio_button` |

## Validação

- `offline/native/build-native.ps1`: compilado com êxito (`libkinjaoffline.so` SHA-256 `97BF112A76DE35E3C249AEE88B3DD5805B47C329BEE32399EC9929F816729207`, avisos habituais pré-existentes, zero avisos em `death_runtime.h`).
- `offline/prepare_wrapper.ps1`: wrapper Java compilado e validado (`classes.dex` SHA-256 `aba0788e73ebf2f1c6e78ceb0cfd0afe52556c27882bf24471730e6c466e202b`).
- `tests/run-host-tests.ps1`: `BackupStoreTest` **PASSOU** (2.450 asserções); os 11 testes C++ (incluindo `ui_payloads_test` com `death_json` e os eventos de som novos) **COMPILADOS** com clang do NDK (não executados, sem compilador de host).
- `offline/build.ps1 -PackageApk` (`v2.5.0-lab-death1`, `audit1`): APK assinado (`build/kinja-run-offline-v2.5.0-lab-death1.apk`, SHA-256 `F78458A357205EE0E3DF308FB57A29ED0E55C1B37E8935AB4A47E6965BCCCDC4`). Conferido no zip: 173 arquivos em `assets/ui/` (incluindo `death.html` e `cmn_hpp.webp`) e `libkinjaoffline.so` idêntica à compilada. APK de laboratório anterior (`v2.5.0-lab-htmlui12`) removido.
- **Navegador interno** (`http://127.0.0.1:8766/death.html`, viewport 390×844, zero erros de console):
  - `?used=0&notimer`: título `"Você Caiu!"`, subtítulo `"Capítulo 12 · Fase 5/10"`, `cmn_hpp.webp` carregado (HTTP 200, 1.972 B), selo `"Restantes: 2"`, botões `"Reviver"` e `"Desistir"` visíveis.
  - `?used=1&notimer`: selo pulsante vermelho (`last`) `"Última chance!"`.
  - `?hardcore`: anel estático com caveira, selo `"Pacto Hardcore"`, `#btnRevive` oculto, `#btnQuit` amarelo `"Ver Resultado"`.
  - `?lang=14&used=0&notimer`: `dir="rtl"` e textos árabes completos.
  - `?nodemo`: carregou limpo aguardando `KinjaUI.setState` (injeção direta de `window.KinjaBridge` em guest-JS não é suportada pelo worker isolado do subagente de navegador; o contrato `KinjaUI` foi verificado por inspeção de código).

## A confirmar no aparelho

1. Morrer em partida normal (capítulo ≥ 2): `death.html` abre sem nenhum quadro da `UIResurgenceTips` antiga; o log mostra `HTML death opened without UIResurgenceTips`. A cena fica congelada durante a contagem de 10 s.
2. Tocar em **Reviver**: o overlay fecha, `DoResurgence` + contagem nativa 3-2-1 (`UIResurgenceCountdown`) rodam normalmente, o herói volta vivo com input responsivo e **sem** o menu de pausa aparecer por cima.
3. Morrer pela segunda vez sem Talento 109: vai direto para a derrota após 1 s (fluxo original). Com Talento 109: abre uma segunda vez com `"Última chance!"`.
4. Tocar em **Desistir** ou deixar a contagem chegar a 0: fecha o overlay, chama `QuitMidway` e abre a tela de derrota (`UINewFightResult`), mantendo 100% de ouro/gemas/EXP ao morrer no boss (v164).
5. Pacto Hardcore ativo: abre sem botão Reviver, com caveira, selo `"Pacto Hardcore"` e botão amarelo `"Ver Resultado"`, levando à derrota.
6. Botão Voltar do Android na tela de morte não fecha a tela. Perder foco do app na tela de morte pausa a contagem sem abrir `pause.html` por cima.
