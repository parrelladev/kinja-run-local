# Baú de Armas na Loja — v153, corrigido na v154, imagens na v155, idioma na v158

## Nome dos cartões conforme o idioma — v158

- **Relato do usuário:** ao trocar o idioma do jogo, os cartões continuavam com o nome em português.
- **Causa (código):** `ensure_weapon_chest_cards` escrevia um texto fixo, "Baú de Armas" / "Baú de Armas x10". No 1.9.1 não existe texto traduzido para baú de armas: os cfg 102/116 se chamam "钻石宝箱" e não têm chave de idioma própria.
- **Correção:** a cada refresh da Loja, o bridge lê o idioma atual no campo estático original `ConfigTool.CurrentLanguageIndex` (`LanguageType` 0–15, a mesma ordem das colunas da `LanguageCfg`). O título sai de `kinja::weapon_chest_card_title` em `weapon_chest.h`.
  - São 16 nomes, montados com as palavras do próprio jogo para "baú" (`c_chest`) e "arma" (`goods_20001`, `box_3110x`).
  - O x10 mantém a forma "<nome> x10".
  - Índice inválido ou idioma ilegível: inglês.
- **As traduções, exceto o português, foram escritas para o projeto** e precisam de revisão de quem fala cada idioma.
- **Limite:** a Loja não tem rotina conhecida que redesenhe os cartões quando o idioma muda (só `OnGoldLanguageChange`). O nome novo aparece no próximo refresh da Loja, ou seja, ao abrir ou reabrir a página. Não foi adicionado hook de troca de idioma, porque hooks de UI já causaram crash.
- **Validação:** compilação ARM64 só com o aviso habitual. `weapon_chest_test` (com os títulos) só compilado; `BackupStoreTest` passou. APK QA `v158-weapon-chest-language-qa` no package `qa.cap2`, que também traz a Build 1 ([CHAPTER2_NO_ASSIST_V157](CHAPTER2_NO_ASSIST_V157.md)). `libkinjaoffline.so` `69CC4E6D6B6F488212FB5890F155BEF2DDBBE4583BECFE6688375599FFC4FF49`, igual à do APK. **Sem jogo.**

## Imagens dos baús — v155

- **Observado (relato do usuário sobre a v154):** os cartões funcionaram; o baú de diamante x1 aparece sem imagem.
- **Análise estática:** os cartões da Loja não usam ícone fixo; cada um desenha o baú com um efeito de partículas filho `boxEffect` (bronze `ui_blue_baoxiang`, diamante x1 `baoxiang_yanqiu`, x10 `baoxiang_shilian_rainbowglow`). As imagens de baú guardadas no jogo foram exportadas para o usuário escolher. O motivo de o efeito do diamante x1 não aparecer não foi identificado.
- **Escolha do usuário:** a imagem dourada `Ui_BOX_5` (`assets/res/effects/a_rxc/common/ui/tex/ui_box_5.png`, 128×128) para o Baú de Armas. Para o diamante x1, a textura `box2` (baú roxo fechado), proposta por este agente.
- **Implementação:** `apply_static_chest_picture` cria um filho `OfflineChestPicture` com `NGUITools.AddChild` + `AddComponent(UITexture)` (profundidade 10). Carrega a textura pelo carregador original `ResourceManager.GetPathByName` + `FetchTextureSync`, testando `Ui_BOX_5`/`ui_box_5` e `box2`/`Box2`. Só depois de aplicar a textura esconde o `boxEffect`. Posições e tamanhos estimados: cartões de armas em (−162, −37), 250; diamante x1 em (0, 50), 230. Qualquer falha deixa o cartão como antes.
- **Validação:** só compilação. Não se sabe se `GetPathByName` resolve esses nomes, nem como a imagem de 128 px fica ampliada.


## Resultado da v153 no celular do usuário (print) e correção v154

- **Observado (tela):** o cartão unitário não apareceu. O "Baú de Armas x10" apareceu com título e preço certos, mas por cima da seção de Ouro, que não desceu.
- **Causa provada pelo código:** a seção de Ouro só descia 1.218 se *os dois* cartões estivessem prontos; com o unitário falhando, ela desceu só os 420 do x10 de diamante, e o x10 de armas, fixo em y −1492, caiu sobre ela.
- **Causa não identificada:** por que o clone do `DiamondBox` falhou. Os cfg 102 e 115 são iguais exceto `id`, chave e texto de probabilidade, então o problema está no clone (o `DiamondBox` tem contagem de grátis/anúncio, `RedPoint` e animação). Sem log do aparelho, não foi possível confirmar qual etapa falhou.
- **Correção v154:** os dois cartões passam a clonar o `TenDiamondBox` (largura inteira), que comprovadamente funcionou: `WeaponWideBox` (102) e `TenWeaponBox` (116). Cada cartão que funciona ocupa a próxima linha de 420 abaixo do x10 de diamante (−1114 e −1534), e a seção de Ouro desce 420 × (1 + linhas mostradas). Um cartão que falhar não deixa mais buraco nem sobreposição. Diferença visual em relação ao layout aprovado: o unitário fica em largura inteira, não pequeno e centralizado.
- **Validação v154:** só compilação. Não visto na tela.


## Pedido e decisões do usuário

Um baú da Loja focado só em armas, com cartão novo (layout aprovado pelo usuário: abaixo do x10 de diamante, unitário centralizado e x10 em largura inteira). Preço 250 gemas por sorteio e 2.200 no x10. Todas as armas podem sair, e as divinas com 2% por sorteio.

## O que existe no 1.9.1 (análise estática)

- A Loja tem três cartões fixos em `UITreasureBoxPage/obj/ContentPanel/Top/ChestBox`: `GoldBox` (bronze, y −295), `DiamondBox` (y −295) e `TenDiamondBox` (x10, y −694). Os três usam o componente `TreasureBoxItem` (prefab em `clientgameobjectsui48.ht`).
- `UITreasureBoxPage.UpdateTreasurePage` (RVA `0x13DF2CC`) busca cada cartão por caminho fixo e chama `TreasureBoxItem.UpdateItem(TreasureBoxCfg)` com 101, 115 e 108. Um cartão a mais não interfere nessa busca.
- `TreasureBoxItem.Awake` (`0x133FBBC`) liga os próprios botões por `UIEventListener.set_onClick`. Um clone feito por `Object.Instantiate` liga os seus.
- `TreasureBoxCfg` 102 (250 gemas, 1 sorteio, chave 1002) e 116 (2.200 gemas, 10 sorteios, chave 1004) existem completos e não eram usados pela Loja.
- Há 8 armas (`EquipCfg.part = 1`): 1001 Bumerangue de Ferro, 1002 Varinha Gelada e 1003 Arco de Chamas, mais as divinas 1004 Lança Eterna de Thor, 1005 Foice Estígia de Hades, 1006 Varinha Chamorcego, 1007 Inverno Rigoroso e 1008 Abate Cinzento (nomes pt da `LanguageCfg`, conferidos em [ITEM_AVAILABILITY_V159](ITEM_AVAILABILITY_V159.md)).
- **A 1008 não tem nenhuma linha em `TBContentCfg`.** A tela de resultado do baú identifica cada prêmio por essa linha, então a 1008 ficou de fora em vez de ser fabricada. **v160:** a pedido do usuário, a 1008 entra por uma linha 991008 registrada em memória (clone original da 3804, `item_id` 1008); ver [PROGRESSION_V159](PROGRESSION_V159.md). Tela de resultado com a 1008 ainda não vista em jogo.

## Regra implementada (`offline/native/weapon_chest.h`)

| Resultado | Chance por sorteio | Linhas `TBContentCfg` |
|---|---|---|
| Divina: Thor, Hades, Cajado dos Morcegos ou Inverno (uniforme) | 2% | 1229, 1235, 3803, 3804 (qualidade 4) |
| Base, qualidade 2 (cada uma das 3 armas igual) | 98% × 491/2022 ≈ 71,4% | 1175, 1176, 1177 |
| Base, qualidade 3 | 98% × 149/2022 ≈ 21,7% | 1193, 1194, 1195 |
| Base, qualidade 4 | 98% × 34/2022 ≈ 4,9% | 1211, 1212, 1213 |

As chances por qualidade são as das armas do pool do diamante (1021). Dentro de cada qualidade, as três armas base têm a mesma chance, inclusive o Cajado de Gelo, que no diamante original tem peso 0. Antes de cada compra, o bridge confere cada linha da tabela: `item_id`, `quality` e `type = 1` em `TBContentCfg`, e `part = 1` e `special` em `EquipCfg`.

## Integração no bridge

- **Estado da Loja:** no login, `kinja::add_weapon_chest_states` acrescenta registros 102/116 ao `G2C_ShopChestState`, **só em memória**, para `ShopManager.GetShopChestState` nunca devolver nulo (o crash v31–v34). O `seed_shop_chests.json` salvo não muda. Se a inclusão falhar, o login segue com o estado salvo e os cartões ficam ocultos.
- **Cartões (texto da v153; ver correção v154 acima):** `ensure_weapon_chest_cards`, chamada no ajuste de layout que já roda depois de `UpdateTreasurePage`/`UpdatePage`/`DoRefreshPage`. Clona `DiamondBox` → `WeaponBox` (0, −1093) e `TenDiamondBox` → `TenWeaponBox` (−2, −1492) com `Object.Instantiate(Object, Transform, false)`. Chama `UpdateItem` com 102/116, troca o título para "Baú de Armas" / "Baú de Armas x10" e oculta o botão de detalhes e as frases de garantia, que descrevem o pool do diamante. Os clones são achados pelo nome a cada atualização, nunca guardados. Qualquer falha oculta o clone e deixa a Loja como antes.
- **Layout:** a seção de Ouro desce 1.218 (420 do x10 + 2 × 399) quando os dois cartões estão prontos; senão, só os 420 de antes. Depois, os limites da rolagem são recalculados.
- **Compra:** `local_chest_purchase` aceita 102/116. Confere 1 sorteio a 250 gemas e 10 a 2.200, e sorteia pela tabela acima. O resto é o caminho já validado dos baús: débito, journal, seeds, `OnBuyTreasureChestSucceed`.
- **Chave:** como nos cartões de diamante originais, se o jogador tiver a chave (1002 no unitário, 1004 no x10), o próprio cartão oferece a abertura por chave, e o bridge aceita. Para pagar só em gemas, é preciso bloquear essa rota (decisão do usuário).

Sem hooks novos, sem escrita por offset; tudo na thread Unity.

## Validação

- `tests/weapon_chest_test.cpp`: tabela, chances iguais por qualidade, limites do sorteio, distribuição exaustiva e inclusão idempotente do estado. **Só compilado** (sem compilador de host).
- Compilação ARM64 sem erro novo. `BackupStoreTest` passou.
- **Não validado:** se o clone aparece e responde ao toque, o posicionamento real, a rolagem, a compra (débito, animação de abertura com as linhas 3803/3804 da tabela 31703, inventário) e o reinício. Mexer nos cartões da Loja já causou crash (v86).

## Teste sugerido (QA)

1. Abrir a Loja: os cartões "Baú de Armas" e "Baú de Armas x10" aparecem abaixo do x10 de diamante, sem sobrepor a seção de Ouro, e a rolagem chega ao fim.
2. Comprar o unitário com ≥ 250 gemas: debita 250 e chega uma arma. Com < 250: aviso de gemas insuficientes, sem débito.
3. Comprar o x10 com ≥ 2.200: 10 armas.
4. Reiniciar: gemas e armas persistem; os cartões reaparecem uma vez só (sem duplicar).
5. No log: `Created weapon chest card`, `TreasureBoxItem.UpdateItem weapon chest`, e nenhum `Weapon chest ... unavailable`.
