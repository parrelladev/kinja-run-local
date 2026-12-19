# Abertura de baús e pausa em HTML (v2.5, branch `feature/html-chests-pause`)

Duas telas novas no `WebView` compartilhado. Elas partem de dois protótipos entregues pelo usuário: `kinja_baus_animacao.zip` (animação GSAP com os 3 baús novos) e `pause.html`.

**Estado: compilado, empacotado num APK de laboratório (`build/kinja-run-offline-v2.5.0-lab-htmlui7.apk`, `audit1`, chave de laboratório, sem registro no histórico e sem instalação) e conferido no navegador interno. Nada foi visto no aparelho.**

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
- **Voltar e ícone:** Voltar passa primeiro por `KinjaUI.handleBack()`: fecha a revelação ou o modal de taxas antes de fechar a Loja. O ícone flutuante da aba fica oculto durante a revelação.
- **Barra inferior:** continua ativa durante a revelação. Trocar de aba fecha a Loja (`on_reset_tab`). A compra já está gravada, então o efeito é só visual.
- **Fluxo nativo antigo:** os hooks da `UIOpenChest` (`DoClose`, `OnClickAgain` e as guardas) continuam instalados para a Loja original, mas a Nova Loja não passa mais por eles.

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

- **Hook com trampolim** em `OnClickPauseFight`. Os 16 bytes copiados são `str`/`stp`/`stp`/`add`, sem endereçamento relativo ao PC.
  1. O original pede a `UIFightPause`, que congela a partida ao abrir.
  2. O bridge monta o JSON da pausa (os dados não dependem da instância) e abre `pause.html` na hora (modo modal `pause`, `WebView` transparente, sem margem).
  3. Ele procura a instância por `Object.FindObjectOfType(UIFightPause)` e põe `alpha 0` em todos os `UIPanel` dela.
  4. Como a carga pode ser assíncrona, a página repete o passo 3 pela ação 503 (`pauseAttach`) a cada 120 ms. Depois da primeira resposta `{"attached":true}`, continua por mais ~2 s; sem resposta, para em ~5 s. Cada pedido reaplica a ocultação. Na primeira pausa da sessão, o painel nativo pode aparecer escurecido por alguns quadros antes de sumir.
  5. **Animação de abertura (corrigido depois do teste no aparelho, onde o menu antigo aparecia sobre o novo):** `DoOpen` → `UIBase.PopupObjTween` → `AlphaUpTween` (`0x141E0F0`) põe a escala em 1,1 e inicia `DOTween.To(alpha → 1)` com `SetTarget(this)` e `SetUpdate(true)`, sem depender do tempo do jogo. Isso desfazia o alpha 0 um quadro depois. Agora o bridge chama `DOTween.Kill(UIFightPause, false)` antes de zerar o alpha. O callback dessa animação é um lambda vazio (`<>c.<DoOpen>b__11_0`).

  Se o painel não puder ser escondido, a página fecha e a pausa nativa fica.
- **Continuar (501) e Encerrar (502):**
  - A página se esconde, mas o `WebView` continua por cima, recebendo os toques. Assim nenhum toque chega aos botões invisíveis da pausa nativa (um segundo toque rápido em "Continuar" não pode cair no "Encerrar" nativo).
  - Na UnityMain, o bridge invoca `<OnClickClose>b__10_0` ou `<OnClickFinish>b__5_0` na mesma instância (guardada por GC handle) e só então fecha o overlay. O alpha não é restaurado: uma `UIFightPause` reaproveitada do cache recebe o alpha de volta do `AlphaUpTween` na próxima abertura, e restaurar antes de uma possível animação de fechamento faria o menu antigo piscar.
  - A `OfflineActivity` aceita um único continuar/encerrar por abertura.
  - Encerrar tem a confirmação interna da página.
  - Voltar fecha a confirmação ou continua a partida. Ele nunca esconde a página deixando o jogo congelado.
- **Não hookados:** `UIFightPause.DoOpen` e `DoClose` (regra do crash da v141). Só o `UIFightPanel` usa a pausa nova; as telas de atividade, sem fim e recompensa mantêm a pausa nativa.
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
- **Detalhe do Pacto (pedido do usuário):** ao tocar num Pacto ativo, o cartão de baixo mostra só o nome e o efeito completo (sem limite de linhas), sem bônus nem acúmulo. O total "N Pactos · +X%" continua ao lado do rótulo.
- **Sem ouro (pedido do usuário):** a pausa não mostra mais o ouro da partida. O total dos Pactos ("2 Pactos · +55%") fica à direita do rótulo "Pactos ativos", e o JSON não tem mais o campo `gold`.
- **Ajustes:** usam as ações 301/302/303. Desligar manda volume 0, religar devolve o último volume, como em `settings.html`. Os sliders gravam ao soltar.
- **Textos:** os textos fixos estão nos 16 idiomas (RTL no árabe). Nomes e efeitos dos Pactos são copiados de `pacts.html`. Só pt e en foram revisados.
- **Sons:** eventos `ui_*` → `audio_button`.
- **Modo DEMO:** só abre sem `window.KinjaBridge` (navegador). Parâmetros: `?demo=empty`, `?demo=nopacts`, `?lang=N`, `?nodemo`.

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

1. Com o `DOTween.Kill` + `alpha 0`, o menu antigo não aparece mais sobre o novo (na primeira versão ele aparecia, pela causa do passo 5). O log deve mostrar `HTML pause killed N UIFightPause tween(s)` e `UIFightPause alpha=0 on N/N panels`. Na primeira pausa da sessão (carga assíncrona), o log `HTML pause opened (… attached=0)` é seguido pelo sucesso de uma tentativa 503, e o painel nativo não fica visível por mais que um instante.
2. Continuar retoma sem input preso; Encerrar leva ao resultado de derrota normal; a pausa reabre várias vezes na mesma partida.
3. A pausa que o jogo abre sozinho (perda de foco) continua nativa, porque não passa pelo botão.
4. Compra pela Nova Loja: saldo e inventário corretos depois de reiniciar, "Usar novamente" sem saldo desabilitado, ×10 da Bronze (1010), chaves 1004 nos baús 115/116.
5. Fluidez da animação no Xiaomi 12T (no navegador interno em segundo plano a animação anda a ~1 quadro/s, o que não diz nada sobre o aparelho).
6. Nomes traduzidos de todos os itens dos baús nos 16 idiomas.
7. O `EventManager.TriggerEvent<T>` de `DoOpenChest`, que a compra HTML deixa de disparar, não tem consumidor fora da Loja nativa (por exemplo red points).
