# Abertura de baús e pausa em HTML (v2.5, branch `feature/html-chests-pause`)

Duas telas novas no `WebView` compartilhado. Elas partem de dois protótipos entregues pelo usuário: `kinja_baus_animacao.zip` (animação GSAP com os 3 baús novos) e `pause.html`.

**Estado: compilado, empacotado num APK de laboratório (`build/kinja-run-offline-v2.5.0-lab-htmlui12.apk`, `audit1`, chave de laboratório, sem registro no histórico e sem instalação) e conferido no navegador interno. Nada foi visto no aparelho.**

**Versão:** o rótulo "v2.5" é só o nome desta frente. `CURRENT_VERSION_CODE`/`CURRENT_DISPLAY_VERSION` (`OfflineActivity`) e `kOfflineDisplayVersion` (`backup_text.h`) continuam em 2.4.18; o bump vem junto da build normal, depois do merge.

## 1. Nova Loja: baús novos e abertura animada

### Contrato

- **Cartões da Loja:** os cartões de `shop.html` usam os sprites fechados novos, em 122×114 px saindo um pouco do cartão (pedido do usuário depois do primeiro teste: o baú de 90×86 ficava pequeno):
  - Baú Simples (antigo Bronze, ids 101/1010) → `bau_madeira_1.webp`
  - Baú de Equipamentos (antigo Diamante, ids 115/108) → `bau_equipamentos_1.webp`
  - Baú de Armas (102/116) → `bau_armamentos_1.webp`

  Os PNGs antigos (`chest_*.png`) saíram do APK.
- **Ordem e cores (pedido do usuário):** Simples → Armas → Equipamentos, porque o de Equipamentos é o mais completo. Os fundos seguem essa progressão:
  - Simples: aço azul `#6f93d6 → #3f5fa8`, onde a madeira contrasta.
  - Armas: brasa `#ff8a4c → #d2441c`, onde o ferro escuro contrasta.
  - Equipamentos: roxo real `#b45cff → #6a22cf`, com fio dourado na borda.

  Cada cartão tem um halo claro atrás do baú. O botão ×1 do Simples passou de azul para amarelo, como nos outros cartões, porque o azul sumia no fundo azul.
- **Nomes (pedido do usuário):** "Baú de Bronze" passou a "Baú Simples" e "Baú de Diamante" a "Baú de Equipamentos", nos 16 idiomas: títulos dos cartões, modal de taxas e título da abertura (`shop.html`), e textos dos Desafios (`d_chest_bronze`, `d_chest_rare`, `a_chest_bronze`, `a_chest_diamond` em `challenges_i18n.js` e o fallback pt/en de `challenges.h`). As conquistas viraram "Colecionador de Baús" e "Mestre do Equipamento". Ids, estatísticas e saves não mudam. A Loja nativa da Unity e o painel nativo de probabilidades (que a Nova Loja não usa) mantêm os nomes do jogo.
- **Compra (ação 101):** a compra ×1 ou ×10 não sai mais para a `UIOpenChest`.
  1. A ação chama `html_buy_treasure_chest` com as mesmas guardas do hook: fusão em andamento, reentrância e toque duplo em 650 ms.
  2. A rota é chave primeiro (`payment_state 0`), sem herdar o contexto de `TreasureBoxItem.OnOpenByItem`.
  3. Ela devolve o estado da Loja com o campo `reveal`.
- **Modo HTML de `local_chest_purchase`:** sorteio, validações, journal, gravação, débito pelos setters originais e rollback são os mesmos da compra nativa. Mudam três pontos:
  - Não chama `ShopManager.OnBuyTreasureChestSucceed` (`0x26D7E58`). Chamadas identificadas no disassembly (os genéricos foram resolvidos com `analysis/il2cpp/script.json`):
    - `OnBuyTreasureChestSucceed`: `TBContentCfg.GetCfg`, `AnalysisManager.Ad`, `MMPManager.TrackEvent`, `AchievementTaskManager.SendUpdateProgress`, `AnalysisChest`, `TreasureBoxCfg.GetCfg`, `DoOpenChest`, `AudioManager.PlaySound`, mais as operações de pool e lista da análise (`ClassPoolManager<List<AnalysisOpenHeroBoxInfo>>.get_Instance/Pop/Push`, `List.Add/Clear`).
    - `DoOpenChest`: abre a `UIOpenChest` (`UIManager`), `Variable.GetCfg`, `Util.GetDisorderIntArray<int>`, `MissionManager.UpdateMissionProgress` e um `EventManager.TriggerEvent<T>` cujo nome de evento não foi resolvido. Provavelmente ele é escutado pelos handlers privados `UITreasureBoxPage`/`UIShopPanel.OnBuyTreasureChestSucceed`, da Loja nativa, que a Nova Loja não usa.
    - Nenhuma dessas chamadas tem rota offline conhecida. O evento não resolvido fica como ponto a observar.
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
- **Voltar e ícone:** Voltar passa primeiro por `KinjaUI.handleBack()`: fecha a revelação ou o modal de taxas antes de fechar a Loja. O ícone flutuante da aba ficava oculto durante a revelação; desde 2026-12-26 fica sempre visível, porque a barra inferior continua na tela e a aba Loja aparecia vazia (captura do usuário na `v3.0.0-lab-chests2`). Ele passa cerca de 2% da largura acima da barra e os botões da revelação ficam a 6%, então não se tocam.
- **Barra inferior:** continua ativa durante a revelação. Trocar de aba fecha a Loja (`on_reset_tab`). A compra já está gravada, então o efeito é só visual.
- **Fluxo nativo antigo:** os hooks da `UIOpenChest` (`DoClose`, `OnClickAgain` e as guardas) continuam instalados para a Loja original, mas a Nova Loja não passa mais por eles.

### Fundo dos itens (31/12/2026)

O fundo de cada item era um gradiente CSS da página, com cor pela raridade. Agora são os sprites do jogo, na regra lida no disassembly:

| Item | Fundo | Origem |
|---|---|---|
| Equipamento | `quality_1` a `quality_6`, pela qualidade; o losango `quality_part<n>` com o tipo da peça (`equip_part<n>`) no canto | `EquipItem.UpdateItem` (`0x2c312b0`), que a `UIOpenChest` original usa |
| Sanguis (`EquipCfg.special` maior que 1) | `S_quality_<n>`, o hexágono | mesmo método |
| Chaves e Manual do Herói | `quality_3` (azul), sem o losango | decisão do usuário (31/12/2026): o `item_kuang` do `GoodsItem` original é roxo e some no fundo roxo da tela |

- O payload leva `frame` (`q1`–`q6`, `s1`–`s6`, `item`) e `part`; a regra está em `equip_frame` (`ui_payloads.h`), com teste.
- Os 25 sprites ficam em um arquivo só, `item_frames.webp`, gerado por `extract_ui_sprites.py`.
- Peça divina usa o fundo da própria qualidade (roxo), como no jogo, e não mais o arco-íris da página. As asas douradas do jogo (`UI_special1`) são um efeito da Unity e não aparecem aqui. O brilho atrás da carta e as partículas continuam da página.
- O verso da carta, antes de revelar, é o `quality_1` (cinza) com o "?" (pedido do usuário).
- **Validação (BlueStacks, 900×1600, 31/12/2026):** oito aberturas ×10 do Baú de Equipamentos com fundos verde, azul e roxo, peças Sanguis no hexágono e a Chave Divina no azul; o verso cinza durante a animação. Peça única, cinza e divina vistas só no navegador. `ui_payloads_test` passou. Está na `v3.2.0-lab-energy3`; celular não testado.

### Sprites

`tools/assets/extract_ui_sprites.py` lê do APK 1.9.1 (com o hash conferido):

- os `UIAtlas` NGUI `EquipIcon` (63), `ItemIcon` (102) e `Halidom` (102), em `clientgameobjectsuie.ht`;
- as texturas em `atlasequipicon.ht`, `atlasitemicon.ht` e `atlashalidom.ht`.

Ele recorta o retângulo de cada sprite (sem o padding do atlas), limita o lado maior a 128 px e grava WebP (q90, alfa sem perda).

Os ícones de habilidade (`hal_*`) são **normalizados** (pedido do usuário: todos do mesmo tamanho na pausa). No jogo eles são cartas em pé (tela de 210×390) com desenhos de tamanhos diferentes e halos variados. Cada um é recortado pelo contorno visível (alfa > 48, sem o brilho fraco) e encaixado numa tela quadrada de 128 px, com o lado maior em 112 px; desenhos altos e finos (as armas secundárias `fu_*`) podem usar os 128 px de altura. Na grade, o ícone ocupa 84% do tile.

Só os ícones que as páginas podem pedir são extraídos (lista `ALLOW` no script): 38 de equipamento dos pools dos baús, 10 dos itens da `chest_item_table` e 64 da `HalidomCfg`, cerca de 0,75 MB. Isso não é só economia: o `offline/build.ps1` passa cada arquivo de `assets/ui` como um argumento do repack, e com os 267 sprites (310 arquivos) o Windows recusou a chamada por linha de comando longa demais. As pedras elementais 60002–60004 não existem no atlas `ItemIcon` do 1.9.1; a carta delas usa a reserva da animação (losango com a inicial).

## 2. Pausa da partida em HTML

### Disassembly (1.9.1)

| Método | O que faz |
|---|---|
| `UIFightPanel.OnClickPauseFight` (`0x27B0BB0`) | `UIManager.Open<UIFightPause>()` (`0x31524C0`, genérico compartilhado) → `DoLoadUI<T>` (`0x3151604`): com o painel em cache, abre na hora; sem cache, `ResourceManager.FetchPrefabAsync`, **assíncrono**. |
| `UIFightPause.<OnClickClose>b__10_0` | `UIManager.Close(this)`. O `DoClose` chama `GameSceneManager.ReqPauseFight(this, false)` e dispara um evento. |
| `UIFightPause.<OnClickFinish>b__5_0` | `UIManager.Close(this)` + `FightRecordManager.QuitMidway()` + `PlayerCtrl.TriggerFakeDie()`. O original não tem confirmação. |
| `UIFightPause.DoOpen` | Monta a grade com `HalidomManager.SelectHalidomIds` (`+0x68`), usando `HalidomCfg.GetCfg`, `BuffCfg.GetCfg`, `icon` e `UpdateSkillBg`. |

### Contrato

- **Rota trocada (v2.5, depois do teste no aparelho):** o hook em `OnClickPauseFight` **não chama mais o original**. A `UIFightPause` nunca abre. Antes ela abria por baixo e ficava invisível, mas no aparelho aparecia por um instante sobre a página: carga assíncrona (`FetchPrefabAsync`) e animação própria de alpha (`AlphaUpTween`). Agora o bridge faz o que ela faz por baixo:
  1. **Congelar:** `GameSceneManager.Instance.ReqPauseFight(UIFightPanel, true)`. `ReqPauseFight` guarda uma `List<Object>` de pedidos: o primeiro salva e zera `Time.timeScale`, e o último a sair restaura. O pedido vai em nome do `UIFightPanel` (nenhum código do `UIFightPanel` usa `ReqPauseFight`), guardado por GC handle.
  2. Monta o JSON e abre `pause.html` (modo modal `pause`, `WebView` transparente, sem margem).

  Se o pedido de congelamento falhar, o original roda e aparece a pausa nativa.
- **Perda de foco:** `UIFightPanel.OnApplicationFocus` também termina em `OnClickPauseFight`, então a pausa HTML abre quando o app perde o foco. Uma segunda chamada com a página aberta é ignorada.
- **Continuar (501):** `ReqPauseFight(UIFightPanel, false)` e `EventManager.Instance.Raise(GameEventName.OnUserUnPauseGame)`, como o `DoClose` original. O ouvinte `OnClickAddTimeMask` que o `DoClose` remove só existe na própria `UIFightPause`.
- **Encerrar (502):** o mesmo descongelamento e evento, depois `FightRecordManager.Instance.QuitMidway()` e `GameSceneManager.Instance.PlayerCtrl.TriggerFakeDie()`, na ordem do `<OnClickFinish>b__5_0` original. O `PlayerCtrl` é lido pelo nome do campo, sem escrever offsets.
- **Toques:** a página se esconde, mas o `WebView` continua por cima recebendo toques até a UnityMain terminar a ação; só então o overlay fecha. A `OfflineActivity` aceita um único continuar/encerrar por abertura.
- **Pedido esquecido:** se uma nova partida começar com um pedido de pausa ainda guardado (pausa sem continuar/encerrar), o `EnterFight` o libera e registra no log.
- Encerrar tem a confirmação interna da página. Voltar fecha a confirmação ou continua a partida; nunca esconde a página deixando o jogo congelado.
- **Não hookados:** `UIFightPause.DoOpen` e `DoClose` (regra do crash da v141); com a rota nova, a `UIFightPause` nem é usada. Só o `UIFightPanel` usa a pausa nova; as telas de atividade, sem fim e recompensa mantêm a pausa nativa.
- **Dados da run:**

  | Campo | Origem |
  |---|---|
  | Capítulo | `active_region − 1`, gravado no `EnterFight` |
  | Fase | `FightDataManager.CurrentRegion`/`RegionCount` |
  | Pactos | `pacts_rt::run_mask`, com os acúmulos da Fúria (`n/5`) |
  | Habilidades | `SelectHalidomIds`; repetidas viram ×N. Nível de `HalidomCfg.level`, raridade de `qulity`, sprite `hal_<icon>.webp`, nome e descrição por `Util.ToTrans(BuffCfg.buff_name_key / buff_desc_key)` |
  | Áudio e sensibilidade | Os mesmos valores do modal de Configurações |

- **Cartas de habilidade (pedido do usuário, no desenho das cartas de escolha do jogo):** cada habilidade é uma carta com a moldura original `dikuang*` do atlas `Halidom`, o ícone normalizado no centro e as estrelas de nível (`skill_on`/`skill_off`, nível/nível máximo). Repetições aparecem num selo ×N; o nome "Nv.N" só aparece quando não há nível máximo. A moldura segue `UIFightPause.UpdateSkillBg` (`0x27BAF24`, literais resolvidos pelas relocações do `.so`):
  - nível máximo atingido: `dikuang_ss` se a habilidade for da arma equipada, senão `dikuang_s`;
  - habilidade da arma equipada (`HalidomCfg.equip_id` igual à arma do save): `qulity` 1 → `dikuang`, 2 → `dikuang_s`, 3 → `dikuang_sss`;
  - as demais: `dikuang`.

  A regra está em `ui_payloads.h` (`halidom_frame`), com teste.

  Linhas sem chave de tradução aparecem com o nome genérico "Habilidade". Linhas sem ícone usam o SVG de reserva.
- **Rodapé e cabeçalho (pedido do usuário):** os botões Encerrar e Continuar mostram só o texto, e não há botão X: ele repetia o Continuar. A confirmação de encerrar tem só o título e os botões, sem o ícone de bandeira. O botão Voltar do Android continua retomando a partida.
- **Detalhe do Pacto (pedido do usuário):** ao tocar num Pacto ativo, o cartão de baixo mostra só o nome e o efeito completo (sem limite de linhas), sem bônus nem acúmulo. O total "N Pactos · +X%" continua ao lado do rótulo.
- **Sem ouro (pedido do usuário):** a pausa não mostra mais o ouro da partida. O total dos Pactos ("2 Pactos · +55%") fica à direita do rótulo "Pactos ativos", e o JSON não tem mais o campo `gold`.
- **Ícones da aba Ajustes (pedido do usuário):** os mesmos SVGs e o mesmo quadradinho escuro do `settings.html` (alto-falante, nota musical, alvo da sensibilidade).
- **Ajustes:** usam as ações 301/302/303. Desligar manda volume 0, religar devolve o último volume, como em `settings.html`. Os sliders gravam ao soltar.
- **Textos:** os textos fixos estão nos 16 idiomas (RTL no árabe). Nomes e efeitos dos Pactos são copiados de `pacts.html`. Só pt e en foram revisados.
- **Sons:** eventos `ui_*` → `audio_button`.
- **Modo DEMO:** só abre sem `window.KinjaBridge` (navegador). Parâmetros: `?demo=empty`, `?demo=nopacts`, `?lang=N`, `?nodemo`.

- **Botão Voltar do Android e perda de rede em combate (correção pós-v2.5.0):** auditoria completa de todos os 12 chamadores de `UIManager.Open<UIFightPause>()` em `libil2cpp.stripes.so` mostrou dois caminhos que contornavam `UIFightPanel.OnClickPauseFight` em partidas normais:
  1. `UIManager.ClickBack` (`0x125f780`, botão Voltar do Android): o hook `pause_rt::click_back_hook` espelha as verificações originais (`SceneDataManager.CurRegion != 1`, `InFight`, ausência de `UIActivity7FightPanel`/`UIQuickBuyDiamond`/`UIFightFail`/`UIFightPause` e presença de `UIFightPanel`) para abrir `pause.html` e delegar todos os demais casos ao original.
  2. `GameSceneManager.OnNetworkStateChange` (`0x2694170`): no 1.9.1, só agenda `UIManager.Open<UIFightPause>()` quando a rede cai durante uma luta; neutralizado via `pause_rt::network_state_change_hook` no modo offline.
  - Os demais chamadores são exclusivos de painéis de outros modos (`UIActivity*FightPanel`, `UIEndlessFightPanel`, `UIBountyOrderFightPanel`, `UIGuideFightProgressPanel`) ou do fallback `UIResurgenceTips.OnClickAd`. **Compilado (ARM64) e empacotado em `v2.5.1-lab-back`, aguardando confirmação no aparelho.**

## Validação

- `offline/native/build-native.ps1`: compila com os avisos habituais. Os exports JNI `configure`, `closeBackupWindow`, `handleChallengesAction` e `playUiEvent` foram conferidos.
- `offline/prepare_wrapper.ps1`: o wrapper compila e o validador passa.
- `offline/build.ps1 -PackageApk` (BuildId `v2.5.0-lab-htmlui2`, `audit1`): APK gerado e assinado. `assets/ui` tem 165 membros (`pause.html`, `gsap.min.js`, `chest_open.*`, 9 `bau_*`, 38 `eq_*`, 10 `it_*`, 64 `hal_*`), sem os `chest_*.png` antigos, e a `.so` dentro dele é igual à compilada (SHA-256 `00C6DCE5…EAF61`). A tentativa anterior (`v2.5.0-lab-htmlui`, com 310 arquivos) falhou pelo limite da linha de comando.
- `tests/run-host-tests.ps1`: `BackupStoreTest` PASSOU. Os testes C++, incluindo o novo `ui_payloads_test` (raridades, preços, sprites, escape, UTF-8 para JNI, payloads e lista de sons), ficaram só COMPILADOS, porque não há compilador de host.
- **Navegador interno**, com estado simulado:
  - Loja em pt com os baús novos.
  - Revelação ×10 e ×1, Fechar, "Usar novamente" disparando `shopBuyChest`, sons emitidos, ícone oculto e restaurado, RTL no árabe.
  - Pausa em pt e ar: grade com sprites reais e reserva, Pactos com acúmulos, Ajustes, continuar, encerrar com confirmação, Voltar, repetição do `pauseAttach` até a confirmação e um único `resume` com toque duplo.

## A confirmar no aparelho

1. A pausa abre sem nenhum quadro do menu antigo; o log mostra `HTML pause opened without UIFightPause`. O jogo fica parado com a página aberta, Continuar retoma a velocidade normal e Encerrar leva ao resultado de derrota. Perder o foco do app também abre a página.
2. Continuar retoma sem input preso; a pausa reabre várias vezes na mesma partida; o revive (que tem seu próprio `ReqPauseFight`) continua funcionando depois de uma pausa.
3. Nenhum outro sistema depende de a `UIFightPause` ter aberto (por exemplo, contagem de pausas ou guias).
4. Compra pela Nova Loja: saldo e inventário corretos depois de reiniciar, "Usar novamente" sem saldo desabilitado, ×10 da Bronze (1010), chaves 1004 nos baús 115/116.
5. Fluidez da animação no Xiaomi 12T (no navegador interno em segundo plano a animação anda a ~1 quadro/s, o que não diz nada sobre o aparelho).
6. Nomes traduzidos de todos os itens dos baús nos 16 idiomas.
7. O `EventManager.TriggerEvent<T>` de `DoOpenChest`, que a compra HTML deixa de disparar, não tem consumidor fora da Loja nativa (por exemplo red points).
