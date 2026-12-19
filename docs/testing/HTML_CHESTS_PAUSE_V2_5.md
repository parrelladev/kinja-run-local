# Abertura de baús e pausa em HTML (v2.5, branch `feature/html-chests-pause`)

Duas telas novas no `WebView` compartilhado. Elas partem de dois protótipos entregues pelo usuário: `kinja_baus_animacao.zip` (animação GSAP com os 3 baús novos) e `pause.html`.

**Estado: compilado e conferido no navegador interno. Nada foi visto no aparelho.**

## 1. Nova Loja: baús novos e abertura animada

### Contrato

- **Cartões da Loja:** os cartões de `shop.html` usam os sprites fechados novos:
  - Bronze → `bau_madeira_1.webp`
  - Diamante → `bau_equipamentos_1.webp`
  - Armas → `bau_armamentos_1.webp`

  Os PNGs antigos (`chest_*.png`) saíram do APK.
- **Compra (ação 101):** a compra ×1 ou ×10 não sai mais para a `UIOpenChest`.
  1. A ação chama `html_buy_treasure_chest` com as mesmas guardas do hook: fusão em andamento, reentrância e toque duplo em 650 ms.
  2. A rota é chave primeiro (`payment_state 0`), sem herdar o contexto de `TreasureBoxItem.OnOpenByItem`.
  3. Ela devolve o estado da Loja com o campo `reveal`.
- **Modo HTML de `local_chest_purchase`:** sorteio, validações, journal, gravação, débito pelos setters originais e rollback são os mesmos da compra nativa. Mudam três pontos:
  - Não chama `ShopManager.OnBuyTreasureChestSucceed` (`0x26D7E58`). O disassembly mostra que, além de `DoOpenChest` (que abre a `UIOpenChest`), ela só faz `AnalysisManager.Ad`, `MMPManager.TrackEvent`, `AnalysisChest`, `AchievementTaskManager.SendUpdateProgress`, `MissionManager.UpdateMissionProgress` e um `PlaySound`. Nenhum deles tem rota offline.
  - O inventário vivo é atualizado por `refresh_local_chest_inventory`, que recarrega os saves pelos callbacks originais `OnItemInit` e `OnEquipDataInitResp`.
  - Com saldo insuficiente, devolve falha sem abrir nenhuma UI nativa.
- **Payload `reveal`:** é montado em `ui_payloads.h` com dados lidos na UnityMain. Para cada linha `TBContentCfg` sorteada:
  - **Nome:** `Util.ToTrans` de `EquipCfg.language` ou `Item.language`, no idioma do jogo.
  - **Raridade:** vem da qualidade do `TBContentCfg`, pela tabela `EquipQualityCfg`: 1 Comum, 2 Bom, 3 Raro, 4–6 Épico, 7–10 Lendário, 11–15 Mítico. `special = 1` vira Divino.
  - **Sprite:** `eq_<EquipCfg.icon>.webp` ou `it_<Item.icon>.webp`.
  - **Quantidade:** o `count` da linha.
  - **"Usar novamente":** recebe preço e ícone pela mesma regra da compra (`chest_price`), e fica desabilitado sem saldo.
- **Animação (`chest_open.js` + `gsap.min.js` 3.15.1 local):**
  - Nomes achatados no nível de `assets/ui`, porque `offline/build.ps1` não empacota subpastas.
  - O botão único "Coletar" virou **Fechar** (35%) + **Usar novamente** (65%, com preço).
  - "Usar novamente" chama `shopBuyChest` de novo, e o nativo confere o saldo.
- **Licença do GSAP:** o arquivo vem com o cabeçalho da licença "Standard No Charge" da GreenSock, mantido intacto. Confira os termos em https://gsap.com/standard-license antes de publicar um release.
- **Textos:** os da animação (tocar para abrir, pular, fechar, usar novamente, falha, raridades) estão no `I18N` da Loja nos 16 idiomas, com RTL no árabe. Só pt e en foram revisados; os outros precisam de falante nativo.
- **Sons:** `chestSound(evento)` → JNI `playUiEvent` → `ui_sound_for_event`. A lista é fixa:

  | Evento | Som do jogo |
  |---|---|
  | land | `audio_e_stamp` |
  | charge | `audio_openchest_process` |
  | bump | `audio_open_chest_n` |
  | open | `audio_open_chest` |
  | fly | `audio_bounty_open_chest_card` |
  | tease | `audio_bounty_open_chest_haojiao` |
  | revelação épica/lendária | `audio_artifact_box_get` |
  | revelação mítica/divina | `audio_huanhu` |
  | collect | `audio_qianbi` |

  Nomes fora da lista não chegam ao `PlaySound`.
- **Voltar e ícone:** Voltar passa primeiro por `KinjaUI.handleBack()`: fecha a revelação ou o modal de taxas antes de fechar a Loja. O ícone flutuante da aba fica oculto durante a revelação.
- **Barra inferior:** continua ativa durante a revelação. Trocar de aba fecha a Loja (`on_reset_tab`). A compra já está gravada, então o efeito é só visual.
- **Fluxo nativo antigo:** os hooks da `UIOpenChest` (`DoClose`, `OnClickAgain` e as guardas) continuam instalados para a Loja original, mas a Nova Loja não passa mais por eles.

### Sprites

`tools/assets/extract_ui_sprites.py` lê do APK 1.9.1 (com o hash conferido):

- os `UIAtlas` NGUI `EquipIcon` (63), `ItemIcon` (102) e `Halidom` (102), em `clientgameobjectsuie.ht`;
- as texturas em `atlasequipicon.ht`, `atlasitemicon.ht` e `atlashalidom.ht`.

Ele recorta o retângulo de cada sprite (sem o padding do atlas), limita o lado maior a 128 px e grava WebP (q90, alfa sem perda). Resultado: 267 arquivos, cerca de 1,5 MB.

## 2. Pausa da partida em HTML

### Disassembly (1.9.1)

| Método | O que faz |
|---|---|
| `UIFightPanel.OnClickPauseFight` (`0x27B0BB0`) | `UIManager.Open<UIFightPause>()` |
| `UIFightPause.<OnClickClose>b__10_0` | `UIManager.Close(this)`. O `DoClose` chama `GameSceneManager.ReqPauseFight(this, false)` e dispara um evento. |
| `UIFightPause.<OnClickFinish>b__5_0` | `UIManager.Close(this)` + `FightRecordManager.QuitMidway()` + `PlayerCtrl.TriggerFakeDie()`. O original não tem confirmação. |
| `UIFightPause.DoOpen` | Monta a grade com `HalidomManager.SelectHalidomIds` (`+0x68`), usando `HalidomCfg.GetCfg`, `BuffCfg.GetCfg`, `icon` e `UpdateSkillBg`. |

### Contrato

- **Hook com trampolim** em `OnClickPauseFight`. Os 16 bytes copiados são `str`/`stp`/`stp`/`add`, sem endereçamento relativo ao PC.
  1. O original abre a `UIFightPause` e congela a partida.
  2. O bridge acha a instância por `Object.FindObjectOfType(UIFightPause)`.
  3. Monta o JSON da pausa.
  4. Põe `alpha 0` em todos os `UIPanel` da instância.
  5. Abre `pause.html` (modo modal `pause`, `WebView` transparente, sem margem).

  Se qualquer etapa falhar, a pausa nativa fica visível e intacta.
- **Continuar (501) e Encerrar (502):**
  - A `OfflineActivity` esconde o `WebView` no thread de UI, para o toque não chegar à Unity.
  - Depois, na UnityMain, restaura `alpha 1` (a UI pode ficar em cache e ser reaberta) e invoca `<OnClickClose>b__10_0` ou `<OnClickFinish>b__5_0` na mesma instância, guardada por GC handle.
  - Encerrar tem a confirmação interna da página.
  - Voltar fecha a confirmação ou continua a partida. Ele nunca esconde a página deixando o jogo congelado.
- **Não hookados:** `UIFightPause.DoOpen` e `DoClose` (regra do crash da v141). Só o `UIFightPanel` usa a pausa nova; as telas de atividade, sem fim e recompensa mantêm a pausa nativa.
- **Dados da run:**

  | Campo | Origem |
  |---|---|
  | Capítulo | `active_region − 1`, gravado no `EnterFight` |
  | Fase | `FightDataManager.CurrentRegion`/`RegionCount` |
  | Ouro | `run_gold_payout` (abates) + moedas do chão desde o `EnterFight`, sem o bônus dos Pactos, que só vale na vitória |
  | Pactos | `pacts_rt::run_mask`, com os acúmulos da Fúria (`n/5`) |
  | Habilidades | `SelectHalidomIds`; repetidas viram ×N. Nível de `HalidomCfg.level`, raridade de `qulity`, sprite `hal_<icon>.webp`, nome e descrição por `Util.ToTrans(BuffCfg.buff_name_key / buff_desc_key)` |
  | Áudio e sensibilidade | Os mesmos valores do modal de Configurações |

  Linhas sem chave de tradução aparecem com o nome genérico "Habilidade". Linhas sem ícone usam o SVG de reserva.
- **Ajustes:** usam as ações 301/302/303. Desligar manda volume 0, religar devolve o último volume, como em `settings.html`. Os sliders gravam ao soltar.
- **Textos:** os textos fixos estão nos 16 idiomas (RTL no árabe). Nomes e efeitos dos Pactos são copiados de `pacts.html`. Só pt e en foram revisados.
- **Sons:** eventos `ui_*` → `audio_button`.
- **Modo DEMO:** só abre sem `window.KinjaBridge` (navegador). Parâmetros: `?demo=empty`, `?demo=nopacts`, `?lang=N`, `?nodemo`.

## Validação

- `offline/native/build-native.ps1`: compila com os avisos habituais. Os exports JNI `configure`, `closeBackupWindow`, `handleChallengesAction` e `playUiEvent` foram conferidos.
- `offline/prepare_wrapper.ps1`: o wrapper compila e o validador passa.
- `tests/run-host-tests.ps1`: `BackupStoreTest` PASSOU. Os testes C++, incluindo o novo `ui_payloads_test` (raridades, preços, sprites, escape, UTF-8 para JNI, payloads e lista de sons), ficaram só COMPILADOS, porque não há compilador de host.
- **Navegador interno**, com estado simulado:
  - Loja em pt com os baús novos.
  - Revelação ×10 e ×1, Fechar, "Usar novamente" disparando `shopBuyChest`, sons emitidos, ícone oculto e restaurado, RTL no árabe.
  - Pausa em pt e ar: grade com sprites reais e reserva, Pactos com acúmulos, Ajustes, continuar, encerrar com confirmação e Voltar.

## A confirmar no aparelho

1. A `UIFightPause` existe logo depois do `Open` (carga síncrona) e o `alpha 0` nos `UIPanel` esconde o painel inteiro. Se a carga for assíncrona, o log mostra `UIFightPause not found` e a pausa nativa fica.
2. Continuar retoma sem input preso; Encerrar leva ao resultado de derrota normal; a pausa reabre várias vezes na mesma partida.
3. A pausa que o jogo abre sozinho (perda de foco) continua nativa, porque não passa pelo botão.
4. Compra pela Nova Loja: saldo e inventário corretos depois de reiniciar, "Usar novamente" sem saldo desabilitado, ×10 da Bronze (1010), chaves 1004 nos baús 115/116.
5. Fluidez da animação no Xiaomi 12T (no navegador interno em segundo plano a animação anda a ~1 quadro/s, o que não diz nada sobre o aparelho).
6. Nomes traduzidos de todos os itens dos baús nos 16 idiomas.
