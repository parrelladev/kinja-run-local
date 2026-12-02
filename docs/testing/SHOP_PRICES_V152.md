# Loja: texto do ouro diário e preço do bronze — v152

## Pedido

1. O cartão de ouro grátis diário da Loja mostrava **5000**, mas o resgate local credita **30.000** desde a v151 (`kShopDailyGold`). O usuário pediu que o cartão mostre 30.000.
2. O baú de bronze (101) deve custar **1.000** de ouro, não 10.000.

## Causa do 5000 (análise estática)

Disassembly de `UITreasureBoxPage.UpdateBuyCoin` (RVA `0x13DFDF0`, `libil2cpp.stripes.so` 1.9.1, `tools/native/trace_game_native.py`). O texto é `Int32.ToString` de:

```
valor = floor((ad_buy_coin[0] + p1*n + p2*n²) / param_d) * param_d
```

`ad_buy_coin[0]` vem de `self._adBuyCoin` (offset `0x90`). `p1`/`p2` são `ad_buy_coin_param_a`/`_b` e `param_d` é `ad_buy_coin_param_d`, lidos por `ConfigDataManager.GetConstantCfgByKey`. `n` é um valor de progresso menos 1, lido de um objeto do jogador. Na tabela 1.9.1: base 4000, `param_a=0`, `param_b=100`, `param_d=500`. Com o progresso do usuário, o resultado é 5000. A atribuição exata de `p1`/`p2` a `param_a`/`param_b` não foi conferida e não importa para a correção, porque os dois vão para 0. Também não foi identificado se `n` vem do nível da conta ou do capítulo.

O bridge já credita um valor fixo; só o texto vinha da fórmula original.

## Correção

- `align_shop_daily_claim_display`, chamada no hook já existente de `UpdateBuyCoin` antes do método original. Uma vez por processo, lê `Variable.GetCfg` das quatro chaves e confere os valores exatos da 1.9.1 (ou os já alinhados). Depois grava `ad_buy_coin[0] = 30000`, `param_a = 0` e `param_b = 0` via `System.Array.SetValue`, com o Int32 obtido por `Int32.Parse`. `param_d` fica 500. A fórmula original então exibe exatamente 30.000. Se algum valor diferir, nada é alterado e o cartão mantém o texto original (log `Shop daily claim card keeps the original amount text`).
- `kBronzeChestGold = 1000` substitui o `10000` literal nos dois lugares: no débito em `local_chest_purchase` e no `cost_coin` exibido no cartão (`show_local_ten_draw_chest`). A rota por chave (Item) e os outros baús não mudam.

Sem escrita por offset; tudo via APIs IL2CPP na thread Unity (dentro do hook de UI).

## Validação

- Compilação ARM64 (`build-native.ps1`) sem erro novo.
- **Não validado em jogo:** se o cartão passa a mostrar 30.000; se `ConfigDataManager.GetConstantCfgByKey` devolve os mesmos objetos que `Variable.GetCfg` (hipótese; se não, o texto pode continuar 5000 e o log mostra o alinhamento mesmo assim); compra do bronze por 1.000 com saldo abaixo, exato e acima; persistência após reiniciar.

## Teste sugerido

1. Abrir a Loja: o cartão de ouro diário deve mostrar 30000. Resgatar: o saldo sobe 30.000. Procurar no log `Shop daily claim display aligned`.
2. O cartão do baú de bronze deve mostrar 1000. Comprar com saldo ≥ 1000: o saldo cai 1.000 e chega uma peça. Com saldo < 1000: a compra é recusada sem débito.
3. Reiniciar e conferir os saldos.
