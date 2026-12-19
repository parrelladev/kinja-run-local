# Handoff: tela de morte/ressurreição em HTML (`death.html`)

Orientação para a próxima sessão de IA. Branch: **`feature/html-chests-pause`** (continuar nela; commitar localmente; **não fazer push**).

## Pedido

Integrar o protótipo `death.html` (entregue pelo usuário; copiar de `C:\Users\parrella\Downloads\death.html`) como tela de morte/ressurreição do jogo, **no mesmo esquema da pausa HTML** feita nesta branch. A tela tem:

- título "Você Caiu!" e capítulo/fase;
- anel com contagem regressiva;
- selo de renascimentos restantes/última chance;
- botões Reviver e Desistir ("Ver Resultado" quando não há revive, por exemplo com o Pacto Hardcore).

O protótipo é só visual: **não basta copiar**.

## Leia antes de codar

1. `AGENTS.md` e `MAINTENANCE_GUIDE.md` inteiros, em especial:
   - as armadilhas: **Revive** — não fechar só a UI com um `CloseTween`, porque o herói pode ficar morto ou sem input;
   - os hooks `UISetting.DoOpen`/`DoClose`, que causaram crash na v141;
   - as linhas da tabela de hooks: `AdManager.ShowRewardAdWithCallback`, `UIResurgenceTips.DoOpen` (`0x145c7d4`, já hookado: botão único Reviver e aviso do Hardcore) e `ET.FightHelper.Resurgence` (`0x29c54c0` → `GameSceneManager.OnResurgenceSucceed`).
2. `docs/testing/HTML_CHESTS_PAUSE_V2_5.md`: o modelo a seguir, com contrato, disassembly e validação.
3. O código da pausa:
   - `offline/native/pause_runtime.h` (hook com trampolim, `ReqPauseFight`, ações 501/502, GC handle, `on_enter_fight`);
   - `offline/native/ui_payloads.h` (JSON puro + testes em `tests/ui_payloads_test.cpp`);
   - `offline/assets/ui/pause.html` (contrato `KinjaUI.setState/enter/leave/handleBack`, 16 idiomas com RTL no árabe, DEMO só sem `window.KinjaBridge`);
   - `offline/java/local/kinja/OfflineActivity.java` (modo modal `pause`, `finishPause`, Voltar via `handleOverlayBack`, `chestSound` → `playUiEvent`).

## O que aprendemos com a pausa (aplicar aqui)

- **Não abrir o painel nativo e escondê-lo.** Na pausa isso falhou no aparelho: a UI carrega de forma assíncrona (`UIManager.DoLoadUI` → `FetchPrefabAsync`) e anima o próprio alpha (`UIBase.PopupObjTween` → `AlphaUpTween`), então o painel antigo aparecia sobre o HTML. O certo é interceptar quem **abre** a tela e reproduzir no bridge o que ela faz por baixo, chamando os métodos originais do jogo na UnityMain.
- **Congelar e descongelar:** `GameSceneManager.Instance.ReqPauseFight(Object req, bool)`, que mantém uma lista de pedidos e zera/restaura `Time.timeScale`. `UIResurgenceCountdown.DoOpen`/`DoClose` também usam essa função (xrefs `0x145b444` e `0x145b660`).
- **Toques:** o WebView só fecha **depois** que a ação nativa rodou, para nenhum toque vazar para a cena. A Activity aceita uma única ação por abertura.
- **Falhas:** se algo falhar, cair no fluxo nativo original. Nunca deixar o jogo congelado sem tela.
- **Sons:** só pela lista fixa de `kinja::ui_sound_for_event`; acrescentar os eventos da tela (`ui_death_open`, `ui_countdown_tick`, `ui_countdown_tick_low`, `ui_last_chance`, `ui_error`) mapeados para sons reais do jogo. Os nomes de som estão em `analysis/il2cpp/stringliteral.json` (`audio_*`, por exemplo `audio_resurgence_countdown`).
- **Ícones:** substituir o coração em base64 e os SVGs por sprites reais, extraídos com `tools/assets/extract_ui_sprites.py`.
  - Os atlases NGUI estão definidos em `clientgameobjectsuie.ht`. Para achar o sprite do coração, ver o atlas `Common_N` e `docs/development/atlascommon_gallery.html`.
  - Os nomes de arquivo ficam planos em `assets/ui`, porque `build.ps1` não empacota subpastas e a linha de comando tem limite: adicionar só os sprites usados à lista `ALLOW`.
- **Textos fixos:** em 16 idiomas. Só pt e en são revisados; avisar que os outros precisam de revisão nativa.

## Investigação necessária (por disassembly, antes de codar)

Usar `analysis/metadata/libil2cpp.stripes.so` (XOR + permutação) com capstone (`tools/native/python-libs`) e os nomes de `analysis/il2cpp/dump.cs`.

- **Genéricos:** resolver com `analysis/il2cpp/script.json` (`ScriptMethod`).
- **Literais e metadados** (`adrp` + `ldr [x, #off]`): ler o slot pelas relocações RELA do `.so` e comparar com `ScriptString`/`ScriptMetadata`/`ScriptMetadataMethod`. Os scripts usados nesta branch eram temporários: recriar `dis.py`, `lit2.py` e `xref.py`, que fazem disassembly anotado, resolução de literais e busca de chamadas BL/B para um RVA.

Mapear:

1. **Quem abre a tela de morte:** `UIResurgenceTips` e/ou `UIResurgenceCountdown`. Usar a busca de xrefs para o `DoOpen`/`Open<T>` correspondente, a partir da morte do jogador em `PlayerCtrl`/`GameSceneManager`.
2. **O que o botão Reviver chama** hoje no fluxo offline: o anúncio é completado por `complete_offline_ad_hook` e segue para `resurgence_hook` → `OnResurgenceSucceed`. A tela nova deve disparar exatamente essa rota.
3. **O que Desistir/Pular chama:** o fechar original da `UIResurgenceTips`, que leva ao `EndGame`/derrota. Atenção à liquidação de derrota da v164 (100% ao chegar ao boss).
4. **De onde vêm o total e o uso de revives**, para "Restantes/Última chance". Se o jogo não tiver limite, informar isso e decidir com o usuário.
5. **Contagem:** se o jogo tem contagem própria (`UIResurgenceCountdown`) e o valor dela.
6. **Hardcore:** `pacts_rt::hardcore_active()`. Sem revive, mostrar o aviso `OfflinePacts.HardcoreNote` e só "Ver Resultado".

## Implementação esperada

- **Nativo:** um hook novo (trampolim, prólogo de 16 bytes conferido, sem endereçamento PC-relativo) no ponto que abre a tela. JSON em `ui_payloads.h` (`death_json`) com teste. Ações nativas (ex.: 601 reviver, 602 desistir) despachadas em `Java_local_kinja_OfflineActivity_handleChallengesAction`. Reset de estado no `EnterFight`.
- **Java:** modo modal `death` em `showOverlayUi`/`closeOverlayBack`. Voltar não fecha a tela sem decisão (`handleBack` devolve `true`).
- **`death.html`:** trocar `window.KinjaAndroid` por `window.KinjaBridge`; `openDeath` passa a ser alimentado por `KinjaUI.setState`. Como o revive é assíncrono, o nativo responde com um estado (ex.: `{"closed":true}` ou `{"reviveFailed":"msg"}`) que a página trata.

## Validação e documentação (mesmo padrão)

- `offline/native/build-native.ps1`: rodar por `powershell.exe -NoProfile -File`, porque o aviso de `unused parameter` quebra quando chamado direto no PowerShell. Rodar também `offline/prepare_wrapper.ps1` e `tests/run-host-tests.ps1` (testes C++ só COMPILADOS nesta máquina).
- Navegador interno com a página e uma ponte simulada. A pasta `.claude/launch.json` pode ser criada temporariamente, servindo `offline/assets/ui`; apagar no fim. Com o painel em segundo plano as animações andam devagar: forçar o painel visível.
- APK de laboratório: `offline/build.ps1 -BuildId v2.5.0-lab-deathN -PackageName com.habby.kinjarun.offline.audit1 -NativeLibrary offline/build/arm64-v8a/libkinjaoffline.so -PackageApk`. Apagar o APK de laboratório anterior; não registrar no `build-history.json`; não instalar.
- Atualizar:
  - `MAINTENANCE_GUIDE.md`: tabela de hooks (o contador sobe), linha "Revive" e testes;
  - um relatório novo em `docs/testing/`, mais o índice `docs/testing/README.md`;
  - conferir links com `python tools/workspace/check-doc-links.py`.
- Um commit por etapa, com a validação na mensagem. Dizer com clareza o que **não** foi visto no aparelho.

## Estado desta branch ao entregar

O último APK de laboratório é `build/kinja-run-offline-v2.5.0-lab-htmlui12.apk`. A versão ainda é 2.4.18: o bump vem junto da build normal, depois do merge.
