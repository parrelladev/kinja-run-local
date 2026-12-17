# Pactos de Punição: pontos de integração na Home (investigação, V2.4)

Status: **investigação estática**. Nenhum código foi alterado. Tudo abaixo que não cita arquivo/RVA é hipótese e precisa de validação em aparelho.

Fontes usadas:
- `analysis/native/game-method-map.json` (RVAs de métodos; coluna `native_address`).
- `analysis/metadata/libil2cpp.stripes.so` (binário-alvo, lido direto em offset = RVA; ver nota abaixo).
- `analysis/il2cpp/dump.cs` (nomes, campos, assinaturas; sem corpo de método).
- `kinja-run-1-9-1.apk` do acervo (`D:/Programacao/kinja-run/`), bundles `clientgameobjectsui78.ht` (UIMainPanel), `clientgameobjectsui86.ht` (UIResurgenceTips), `clientgameobjectsui2.ht` (UIFightPanel), lidos com UnityPy (`tools/bundles/python-libs`).
- `offline/native/offline_bridge.cpp` (`patch_entry` ~7335, `install_hook` ~7405, `resurgence_tips_do_open_hook` ~7207, compra de baú ~3446).

Nota sobre o binário: os 16 bytes lidos direto de `libil2cpp.stripes.so` (offset = RVA) batem byte a byte com os prólogos que o bridge já confere em runtime (ex.: `OnClickFight` `0xfda1fc`, `OnClickSetting` `0xfcaa88`, `OnClickPet` `0xfd3b8c`, `UIResurgenceTips.DoOpen` `0x145c7d4`). Por isso **não** apliquei XOR/permutação para esses endereços. Não rodei `decode_code_stripes.py` (que aplica XOR 0x66 em faixas e está marcado como "analysis only, não completo"); aplicá-lo aos mesmos RVAs gera lixo. Não usei `code-analysis.so`.

Sem disassembler no ambiente (capstone ausente). A checagem de PC-relative foi feita por máscara de encoding AArch64 sobre os 4 words de cada prólogo (ADR/ADRP, LDR literal, B/BL, B.cond, CBZ/CBNZ, TBZ/TBNZ). **Nenhum dos prólogos abaixo tem instrução PC-relative.**

---

## 1. Botão lateral para clonar como "Pactos de Punição"

### 1.1 Estrutura observada (prefab `UIMainPanel`, `clientgameobjectsui78.ht`, GameObject raiz `UIMainPanel`)

Caminhos a partir da raiz do prefab. Estado = `m_IsActive` do prefab (não do runtime).

Painel lateral esquerdo (ícones de evento):
- Pai: `UIMainPanel/Content/Page/Main/Top/leftIconGrid` (ativo, local `(-282, -408)`). Gerido por `UpdateMenusShrink` / `UpdateLeftShrink` com `imgLeftShrink` (`UIMainPanel/Content/Page/Main/Top/imgLeftShrink`, botão `btnLeftShrink`).
- Filhos ativos no prefab: `btnPiggy` (y 0), `btnDailyPromoShop` (y -120, sprite `box2`), `btnBountyOrderChest` (y -240, sprite `icon_haojiao`).
- Filhos inativos no prefab: `btnTask`, `btnSideQuestFlop`, `btnSideQuestKillBoss` (`zhixian_xuanshang`), `btnLittleBP`, `btnCarnival`, `btnConsumption`, `btnPromoShop`, `btnNewbieCarnival`, `btnSideQuestBossReward`, `GiftBagItem`.

Painel lateral direito:
- Pai: `UIMainPanel/Content/Page/Main/Top/rightIconGrid` (ativo, local `(282, -295)`). Shrink: `imgRightShrink` / `btnRightShrink`.
- Filhos ativos: `btnAccumulate`, `btnFund`, `btnInvestment`, `btnFailGift`, `btnMonthlyCard` (`yueka_11`), `btnFirstCharge`, `btnNewChapterGift`.
- Inativos: `btnChapterGift`, `btnAccumulate111`, `btnFund111` etc. (cópias `111`, ignorar).

Botão de evento fora dos grids (ativo): `UIMainPanel/Content/Page/Main/Top/btnTimeLimitChallenge` (local `(-142,-180)`), com `TimeLimitEffect`. Evento com contagem regressiva (não recomendo).

Atlas dos sprites laterais: componente `UISprite` com `mAtlas` apontando para o MonoBehaviour de nome **`Common_N`** (PathID `-6548346067497122162`), neste mesmo bundle. Sprites confirmados: `icon_haojiao` (bounty), `box2` (promo), `yueka_11` (monthly), `jianianhua_qiu` (carnival), `icon_achieve_1` (task), `zhixian_xuanshang` (side quest), `shijiebei` (little BP).

Observação: os filhos dos grids **não têm `UIEventListener` no prefab** (componentes: `Transform`, `UISprite`, `BoxCollider`). A ligação do clique é feita em runtime (provavelmente em `DoAwake`/`DoStart`), não no prefab.

### 1.2 Handlers e prólogos (RVA do `game-method-map.json`, bytes do stripes.so, LE)

| Método | RVA | 16 bytes (hex, ordem de memória) | PC-rel |
|---|---:|---|---|
| `UIMainPanel.OnClickBountyOrderChest` | `0xfca35c` | `f50f1df8 f44f01a9 fd7b02a9 fd830091` | não |
| `UIMainPanel.OnClickDailyPromoShop` | `0xfca898` | (não lido; mesmo grupo `OnClickSetting`) | — |
| `UIMainPanel.OnClickPiggy` | `0xfcd1a8` | (não lido) | — |
| `UIMainPanel.OnClickFund` | `0xfcd6e8` | (não lido) | — |
| `UIMainPanel.OnClickAccumulate` | `0xfccfe8` | `f657bda9 f44f01a9 fd7b02a9 fd830091` | não |
| `UIMainPanel.OnClickFailGift` | `0xfc9b74` | `f657bda9 f44f01a9 fd7b02a9 fd830091` | não |
| `UIMainPanel.OnClickActivity` | `0xfc8f80` | `f657bda9 f44f01a9 fd7b02a9 fd830091` | não |
| `UIMainPanel.OnClickTimeLimitChallenge` | `0xfc98e4` | `f657bda9 f44f01a9 fd7b02a9 fd830091` | não |
| `UIMainPanel.OnClickGlobalBuff` | `0xfcce34` | `f50f1df8 f44f01a9 fd7b02a9 fd830091` | não |
| `UIMainPanel.OnClickSideQuestFlop` | `0xfdb494` | `f657bda9 f44f01a9 fd7b02a9 fd830091` | não |
| `UIMainPanel.OnClickSideQuestKillBoss` | `0xfdb764` | `f657bda9 f44f01a9 fd7b02a9 fd830091` | não |
| `UIMainPanel.OnClickFight` | `0xfda1fc` | `ff8301d1 f71300f9 f65703a9 f44f04a9` | não (já hookado, trampoline) |
| `UIMainPanel.OnClickFightForBoss` | `0xfda1a0` | `f44fbea9 fd7b01a9 fd430091 f30301aa` | não |

Já hookados pelo bridge (não reutilizar para o clone sem cuidado): `OnClickStorageBg` 0xfca444 e `OnClickSetting` 0xfcaa88 (mesmo prólogo `f50f1df8…`), `OnClickPet` 0xfd3b8c, `OnClickShop` 0xfd36c8, `OnClickUnion` 0xfc9ef4, `ResetTab` 0xfdaa2c, `DoOpen` 0xfd1bb8, `OnClickFight` 0xfda1fc.

Prólogos iguais entre métodos diferentes são normais (`patch_entry` confere por RVA, não por bytes).

### 1.3 Recomendação

**Clonar `btnBountyOrderChest` (grid esquerdo, ativo, sprite `icon_haojiao`) e interceptar `UIMainPanel.OnClickBountyOrderChest` (RVA `0xfca35c`).**

Motivos:
- Ativo no prefab, sprite próprio no atlas `Common_N`.
- Handler só usado por esse botão (não é um dos hooks já ocupados).
- Prólogo sem PC-relative: trampoline de 16 bytes seguro, igual ao padrão `make_entry_trampoline`.
- Alternativa se o handler de bounty tiver estado de servidor: `btnDailyPromoShop` (`box2`, `OnClickDailyPromoShop` 0xfca898), mas é promo online; evitar.

Caveats (hipótese, não verificado):
- `CheckBountyOrderChestBtnState` (RVA `0xfd0780`) pode esconder o botão conforme dado do jogo. Por isso o clone **não deve ficar dentro de `leftIconGrid`**. Reparentar fora do grid (ex.: como filho de `UIMainPanel/Content/Page/Main/Top`) para que `UpdateMenusShrink` / `UpdateLeftShrink` (RVA `0xfcb6dc` / `0xfcb480`) e `UpdateMainMenu` (`0xfcf120`) não reposicionem nem desativem o clone. O grid pode tentar reposicionar apenas seus filhos diretos.
- Não consegui ler o corpo de `UpdateMenusShrink` sem disassembler, então não confirmo `panelName`/`gridName` usados pela chamada de `UpdateLeftShrink`. Os nomes que o prefab expõe são `leftIconGrid`, `imgLeftShrink`, `btnLeftShrink`, e os equivalentes à direita.

### 1.4 Como ligar o clique do clone (ponto de risco)

Hipótese: `DoAwake` (RVA `0xfc6598`) faz `UIEventListener.Get(go).onClick = ...` para cada botão. Como o `UIEventListener` é criado em runtime, `Instantiate` **não copia o delegate**; o clone ficaria sem handler.

Caminho sugerido (a validar em runtime, na thread Unity):
1. `Instantiate` do `btnBountyOrderChest` (ou uso do `GameObject` original como molde).
2. `UIEventListener.Get(clone).onClick` recebe o **mesmo delegate** que `UIEventListener.Get(original).onClick` contém. O NGUI chama o delegate com o `GameObject` do listener (= clone). O hook em `OnClickBountyOrderChest` então vê `go == clone`.
3. Se copiar o delegate não for possível pela API IL2CPP usada no bridge, a alternativa é criar um `VoidDelegate` apontando para o método `OnClickBountyOrderChest` da instância `UIMainPanel`. Mais trabalhoso; evitar se o passo 2 funcionar.

Trampoline: no hook, se `go != clone`, chamar o original via `make_entry_trampoline(base, 0xfca35c, prólogo)`. Prólogo para o `patch_entry`: `{0xf5,0x0f,0x1d,0xf8, 0xf4,0x4f,0x01,0xa9, 0xfd,0x7b,0x02,0xa9, 0xfd,0x83,0x00,0x91}` (mesmo array `backup_click` do bridge; LE conferido).

### 1.5 Posição do clone

- Conferir o `Bottom` da tela: o botão Jogar é `UIMainPanel/Content/Page/Main/Bottom/LevelHandle/Unclear/btnUnclearFight` (ativo, local `(0.1, 270, -10)`). Não foi possível confirmar qual handler ele usa (hipótese: `OnClickFight`, RVA `0xfda1fc`).
- Irmãos do Jogar dentro de `Unclear` (inativos no prefab): `btnToActivity` (local `(-165, 268)`) e `btnEnterHardFight` (local `(165, 267)`). Posição `(-165, 268)` **colide com `btnToActivity`**, que aparece quando a atividade está disponível.
- Sugestão: clone como irmão de `LevelHandle` (não dentro de `Unclear`), em posição ao lado do Jogar (hipótese: x `-165`, y `268`, z `-10`), para não ser escondido por `LevelHandle`/`LockHandle`/`Unclear` toggles. Medir em aparelho antes de fixar.

---

## 2. Entradas para iniciar fase na Home e seleção de capítulo

Entradas de início de fase (prefab, `UIMainPanel` no bundle 78):
- `Bottom/LevelHandle/Unclear/btnUnclearFight` (botão Jogar, ativo) → handler provável `OnClickFight` (RVA `0xfda1fc`, **já hookado com trampoline**, hoje só instrumentação). Hipótese: o botão é ligado a `OnClickFight`.
- `Bottom/LevelHandle/Unclear/btnEnterHardFight` (inativo) → handler provável `OnClickHardModel` (RVA `0xfc9390`). Hipótese.
- `OnClickFightForBoss` (RVA `0xfda1a0`), sem hook. Botão de boss não localizado no bundle 78 (não investiguei mais).
- `OnClickSideQuestFlop` / `OnClickSideQuestKillBoss` (`0xfdb494` / `0xfdb764`): side quests, não são entrada de fase normal.
- `OnClickFight` chama `FightHelper.EnterFight` (RVA `0x29c3728`, hook já existe: `enter_fight_hook`). Ponto de bloqueio "de verdade" alternativo, mas bloquear só no `EnterFight` deixa a UI no meio do fluxo. **Recomendo bloquear em `OnClickFight` / `OnClickFightForBoss` (antes de qualquer estado), e manter `EnterFight` só como rede de segurança (suspender pactos se a partida começar mesmo assim).**

Seleção de capítulo:
- Estado da seleção: `SceneDataManager.CurSelectRegion` (campo `public int` em `SceneDataManager`, offset `0x18`, singleton `MonoSingletonTemplate`). O bridge já lê este campo (`offline_bridge.cpp` ~1677). Getter/método relacionado: `SceneDataManager.get_CurSelectRegionStage` (`0x277a064`), `UpdateSelectRegion` (`0x277db78`), `GetCurSelectRegionCfg` (`0x277ed64`).
- Navegação na Home: `UIMainPanel.OnClickSelectRegion` (`0xfcdd90`), `OnClickLeftRegion` (`0xfce5c4`), `OnClickRightRegion` (`0xfcddec`), `UIMainPanel.UpdateSelectRegion(int)` (`0xfd50b8`). Botões: `Bottom/btnLeftRegion`, `Bottom/btnRightRegion`, `Main/btnSelectRegion`.
- Máximo liberado: no save, a chave `"MaxRegion"` de `seed_regions.json` (o bridge já lê e grava em ~631–636 e ~1441–1465). Em memória: `ET.G2C_RegionData.get_MaxRegion` (`0x2688c3c`) e `ET.G2C_RegionUpdate.get_MaxRegion` (`0x268919c`), que são getters de objetos de protocolo; **não confirmei qual instância está viva na Home**. Recomendo ler do save (fonte que o bridge já usa), não do getter.
- Unidade: `CurSelectRegion` e `MaxRegion` estão em espaço de região. `Chapter = region - 1` (fronteira = `MaxRegion - 1`), como o contrato pede.

---

## 3. Mensagem de erro nativa (toast/tip)

Existe API nativa:
- **`UIManager.ShowPopupTips(string content, Color textColor, bool isSet = false)`**, RVA **`0x1262034`** (`game-method-map.json`, índice 95453). Instância: singleton de `UIManager`. Já usado pelo bridge em `offline_bridge.cpp` ~3446–3454 (mensagem "Moedas insuficientes", cor branca via struct `{r,g,b,a}` passada por ponteiro em `runtime_invoke`). Assinatura confirmada no dump (`ShowPopupTips(string, Color, bool)`).
- `UIManager.ShowPopupTipsExpand(string title, string content)`, RVA `0x1261e18`. Versão com título.
- `UIManager.ShowTextTipsToPlayerBody(string, Color, float sizeRate=1, bool withScale=true)`, RVA `0x1261804`. Texto flutuante sobre o herói (pouco adequado para frase longa).
- `UIManager.ShowTextTips(string, Vector3 worldPos, Color, float, bool)`, RVA `0x1261a20`; `ShowTextTipsWithWorldPos`, RVA `0x1261d04`.

Recomendação: `ShowPopupTips` (ou `ShowPopupTipsExpand` se quiser título). Prólogos sem PC-relative: `ShowPopupTips` `eb2bba6d e923016d f71300f9 f65703a9`; `ShowTextTipsToPlayerBody` `ef3bb86d ed33016d eb2b026d e923036d`.

Cuidado: a mensagem passa pela UI do jogo, então deve ser disparada na thread Unity, como o resto. A forma já usada no bridge (`find_method` com `{"System.String","UnityEngine.Color","System.Boolean"}`) é um precedente, mas o caminho de bloqueio de Jogar ainda não foi exercitado em aparelho.

---

## 4. UIResurgenceTips (revive / morte) e modo Hardcore

Prefab `clientgameobjectsui86.ht`, raiz `UIResurgenceTips/Centent/Obj`:
- `btnClose` (ativo, local `(0, -336)`): botão de fechar. **Não é tocado pelo hook de `DoOpen`**.
- `btnResurgence` (ativo, `(-140,-110)`) e `btnBuy` (inativo, `(-140,-110)`): escondidos pelo hook atual.
- `btnAd` (ativo, `(140,-110)`, com `imgAd`, `txtAd`, `txtAd (1)`): é o botão "Reviver" único atual (reposicionado para `(0,-110)` pelo hook).
- `txtCountdown`, `imgCountdownBg`, `nextGainGrid`, `txtLevelUpHint`: contagem regressiva.

Métodos:
- `UIResurgenceTips.OnClickClose(GameObject)` RVA `0x145be44`. Bytes `f50f1df8 f44f01a9 fd7b02a9 fd830091` (sem PC-rel). Corpo não lido.
- `<OnClickClose>b__10_0` RVA `0x145d660` (closure), bytes `f657bda9 f44f01a9 fd7b02a9 fd830091`, sem PC-rel.
- `CloseTween(TweenCallback)` RVA `0x145c594`.
- `OnClickAd` RVA `0x145c154`, `OnClickBuy` (async) `0x145bf0c`, `OnClickResurgence` (async) `0x145c030`.
- `DoOpen` RVA `0x145c7d4` (hook do bridge: `resurgence_tips_do_open_hook`), `DoClose` RVA `0x145d3ec`.
- `Countdown()` RVA `0x145cff0` (privado): provavelmente encerra o diálogo ao zerar. Hipótese.

Observado no bridge: o `FightHelper.EndGame` (RVA `0x29c3f44`, hook `end_game_hook`) decide vitória/derrota pela `CurrentRegion`, `GetCurPlayerHp() > 0` e `DropDie`. O `FightHelper.Resurgence` (RVA `0x29c54c0`, hook `resurgence_hook`) faz o revive local.

Hipótese principal (não confirmada sem disassembly do corpo de `OnClickClose`): `OnClickClose` → `CloseTween(b__10_0)` → sequência de fechamento que, no fluxo original, leva à derrota (EndGame). **Não confirmei.** A própria armadilha do guia ("não fechar só a UI com `CloseTween` isolado") indica que fechar a UI sem o fluxo de morte deixa o herói morto ou sem input.

Recomendação para Hardcore (no `resurgence_tips_do_open_hook`, quando o pacto estiver ativo):
1. Esconder `btnAd` (e manter `btnBuy`/`btnResurgence` escondidos). Hoje o hook **reposiciona** `btnAd` para "Reviver"; no Hardcore, o caminho certo é **não exibir revive nenhum** (`SetActive(false)` em `btnAd`).
2. Deixar `btnClose` visível como "desistir", e fazer ele chamar o `OnClickClose` original (não `CloseTween` isolado), para seguir o fluxo de morte original. Verificar em aparelho que a partida termina em derrota e que a tela de resultado aparece.
3. Reforço obrigatório no servidor local: no `resurgence_hook` (`FightHelper.Resurgence`, `0x29c54c0`), recusar o revive quando o Hardcore estiver ativo, para que o bloqueio não dependa só da UI (`btnAd` escondido não impede outro caminho, como `OnClickAd` / `AdEndCallback`).
   - **Decisão na implementação (v2.4.0):** o `resurgence_hook` **não recusa** o revive. Recusar uma resposta local de `FightHelper.Resurgence` sem conhecer o fluxo que a espera pode deixar a tela escura ou sem input (armadilha do guia sobre o revive). Com `btnBuy`, `btnResurgence` e `btnAd` escondidos, a UI não oferece revive; se algum caminho imprevisto ainda reviver, o revive é aceito e a partida **perde o Pacto Hardcore** (sem bônus e sem os +2 fragmentos). Ver [PACTS_V2_4](../../docs/testing/PACTS_V2_4.md).
4. Não chamar `OnClickClose` direto sem entender o fluxo (ver hipótese acima); validar em aparelho antes.

---

## 5. UIFightPanel (lista de pactos sob as moedas): só anotação

- `UIFightPanel` está em `clientgameobjectsui2.ht` (raiz `UIFightPanel`).
- Métodos relevantes: `get_ShowResourceBar` (`0x27af608`), `DoAwake` (`0x27af660`), `DoOpen` (`0x27b1594`), `UpdateProgress` (`0x27b0d4c`), `ShowOrHidePanel` (`0x27b2bac`), `OnKillMonster` (`0x27b2ea8`), `UpdateAchievement` (`0x27b579c`).
- Não localizei nos bundles, nesta passada, o caminho exato do contador de moedas da HUD. Ficou para uma fase futura, como pedido.

---

## Resumo de validação

- Observado (leitura estática): caminhos, estados `m_IsActive`, sprites/atlas, RVAs de `game-method-map.json`, assinaturas no dump, prólogos no `stripes.so` (LE) e ausência de PC-rel nos prólogos citados.
- Hipótese: ligação de clique do clone (copiar delegate), `UpdateMenusShrink` escondendo/reposicionando, binding Jogar → `OnClickFight`, corpo de `OnClickClose`, papel de `Countdown`.
- Não validado: nada em aparelho; nenhum hook foi instalado.
