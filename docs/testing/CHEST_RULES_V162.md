# Painel de regras dos baús (v162)

Pedido do usuário: mostrar as regras também nos baús de armas e conferir se as regras do baú de diamante ainda valem. Captura do usuário (dez/2026, build normal v156) mostrou o painel do diamante com as taxas do v148, o texto "Regras do Equip. Divino" e "Regras de Garantia Mín. Adicionais".

## O painel original

`TreasureBoxItem.OnOpenDetail` abre `UIProbabilityPanel`; `UIProbabilityPanel.UpdatePage(TreasureBoxCfg)` (RVA `0x159c168`) cria uma linha por entrada de `TreasureBoxCfg.probability_desc` (`ícone$qualidade$chave de idioma$taxa`, via `UIProbabilityItem.DetailsLoad`). O resto vem do prefab `Prefabs/UI/Common/UIProbabilityPanel` (`clientgameobjectsuif.ht`, lido com UnityPy, sem uso do texto pelo código):

- `Content/rule/imgRuleBg/txtRuleTitle` + `txtRuleDesc`: "Regras do Equip. Divino" / baú divino com equipamento limitado por período.
- `Content/rule/imgDetailsBg/txtDetailsTitle` + `txtDetailsDesc`: "Regras de Garantia Mín. Adicionais" / contador de garantia zerado ao obter Épico ou Divino.

## O que valia e o que não valia (até v161)

| Item do painel | Mostrado | Regra local | Situação |
|---|---|---|---|
| Taxas do diamante (108/115) | 2 / 4,793382 / 21,693580 / 71,513037 % | Divino 2%; depois Sanguis 3% e itens 5% dos sorteios restantes (v160/v161) | Desatualizado: Sanguis e itens não entravam |
| Equipamento Divino limitado por período | sim | 2% fixo sobre todos os Divinos; não há rodízio (o baú divino rotativo era online) | Não vale offline |
| Garantia mínima | contador zerado ao obter Épico/Divino | o bridge não tem contador (CHESTS_V148) | Não vale offline |
| Baú de armas (102/116) | botão `btnOpenDetail` oculto desde v153 | — | Sem painel |

## Regra implementada

`offline/native/chest_rules.h` (puro) e `probability_panel_update_hook` em `offline_bridge.cpp`.

- Taxas (duas casas, maior resto para somar 100):
  - Diamante: Divino 2%, Épico 4,56%, Raro 20,67%, Bom 68,02% e, no texto, itens 4,75%. Sanguis entram na linha da sua qualidade (2,94% no total: 2,12 / 0,68 / 0,15). Cálculo: 98% × 97% × 95% sobre os pesos 4058/1231/272 do pool 1021.
  - **Desde 26/12/2026, por decisão do usuário:** Divino 2%, Épico 4,67%, Raro 21,20%, Bom 69,80% e itens 2,33%. Saíram os dez itens sem uso offline (pedras elementais, ingresso de Boss, distintivo infinito, Pedra da Alma, Cristal de Melhoria, Pedra de Talento e Moeda de reviver); a parte deles foi para os equipamentos, e chaves e Manual mantêm a chance de antes. O Manual do Herói vem de 100 em 100. Entraram as cinco peças que a 1.9.1 deixa com peso 0 (2003, 3003, 4003, 5003 e 6003), com os pesos da segunda peça da mesma posição (`extra_piece_table`). A Varinha Gelada continua fora deste baú e com 32,7% no Baú de Armas. O Baú Simples não mudou. No emulador, 171 sorteios deram 47 das peças novas, 4 itens e nenhum dos removidos. Na `v3.0.0-lab-celestial6`, o usuário testou e relatou tudo certo (26/12/2026, relato sem detalhes por item). Ele notou que o "i" do baú ainda dizia 14 itens; corrigido para 4 nos 16 idiomas.
  - Armas: Divino 2%, Épico 4,94%, Raro 21,67%, Bom 71,39% (98% × 34/149/491 ÷ 674).
  - Gravadas em `probability_desc` de 108/115/102/116 em `show_local_ten_draw_chest`, só se o array tiver as 4 linhas originais (`System.Array.get_Length`).
- Textos: depois do `UpdatePage` original, o hook troca `txtRuleDesc` (diamante ou armas) e `txtDetailsDesc` (sem garantia) por `UILabel.set_text`, no idioma de `ConfigTool.CurrentLanguageIndex`. Os títulos ficam os originais. O baú de bronze (101) não muda. Traduções fora do português escritas para o projeto, sem revisão nativa.
- Baú de armas: o botão `txtBoxName/btnOpenDetail` dos dois cartões volta a aparecer (é ativado a cada atualização da Loja); o painel usa o cfg do cartão (102/116).
- Novo hook: `UIProbabilityPanel.UpdatePage` `0x159c168`, prólogo `f5 0f 1d f8 f4 4f 01 a9 fd 7b 02 a9 fd 83 00 91` (str/stp/stp/add, sem endereçamento relativo ao PC), com original. Falha: segue com os textos da 1.9.1.

## Validação

- Compilação ARM64 sem erro (só o aviso habitual `equipment_rewards`).
- `tests/chest_rules_test.cpp` recalcula as taxas a partir de `weapon_chest.h` e confere linhas e idiomas: só COMPILADO (sem compilador de host). `BackupStoreTest` passou.
- Build normal `v162-regras-baus` (APK `C32A747E…D86ACC`) gerada e conferida; não instalada.
- **Sem jogo.** Pendente: abrir as regras do diamante x1 e x10 e dos dois cartões de armas; conferir taxas, os dois textos, idioma, ajuste do texto ao quadro e que o botão abre o painel do baú certo (hipótese: o clone do cartão registra o próprio botão no `Awake` do `TreasureBoxItem` copiado).
