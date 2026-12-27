# Fragmentos de herói — fonte offline (código pronto, sem build)

## O jogador escolhe quem recebe (v3.2.0, 27/12/2026)

Pedido do usuário: com a escolha do primeiro herói, a ordem fixa fazia quem começasse com a Lâmina esperar 64 vitórias pelo Mago.

![O botão num herói liberado, num bloqueado e no Mago escolhido](images/hero-shards.jpg)

- **Tela de heróis:** botão "Juntar fragmentos" abaixo dos botões do jogo, em qualquer herói que ainda use fragmentos (bloqueado, para liberar; liberado, para estrelas). Fica verde, "Juntando fragmentos", em quem recebe.
- **Selo "+5"** no cartão de quem recebe agora, escolhido ou pela ordem automática. O Hardcore dá mais, mas o selo mostra sempre 5.
- **Sem escolha, nada muda.** Ao liberar o herói escolhido, ou quando ele chega às oito estrelas, volta a ordem automática. Os fragmentos já ganhos ficam com cada herói.
- **Antes do fim do Capítulo 5** o menu de heróis está fechado e a escolha não existe: vão para o herói em uso.
- Código em `offline/native/hero_shards.h`. O botão é uma cópia do "Obter" e usa o clique de "Treinar" (`train_hook`), que o reconhece pelo nome. Save em `hero_shards.json`, também no backup.

**Validação (BlueStacks, cópia de teste):** escolher, trocar, sumir no treino e voltar, continuar depois de reabrir o jogo, liberar o Mago (a escolha volta a 0 e o selo vai para o Cavaleiro). Vitória de verdade no Capítulo 1, com a Lâmina em uso e o Mago escolhido: ele foi de 20 para 25 fragmentos, na tela de resultado e no save. O botão coube em português, alemão, francês (duas linhas) e árabe. `hero_fragments_test` e `BackupStoreTest` cobrem a regra e o arquivo. **Não visto:** celular, telas largas, as outras 12 línguas dentro do jogo (textos sem revisão de falantes).

## Problema

O save do usuário (26/11/2026) não tem nenhum fragmento de herói (701001, 704002, 704003). Gastar fragmentos já funciona offline: obter 4002/4003 (80) e subir estrela (`HeroStarCfg.item_cost`, ex.: 120, depois 160), validado em QA na v124–v126. Mas nenhuma rota offline **gerava** fragmentos:

- os pools de combate (`RewardCfg` 1000x0) entregam livros, manuais e 300101;
- o HangUp entrega só ouro/EXP;
- os baús da Loja entregam equipamento.

No 1.9.1 os fragmentos vinham de ofertas pagas e eventos online, que não existem offline. Sem fonte, os heróis 4002/4003 não são liberados e as estrelas não sobem.

## Regra local aprovada pelo usuário

- Fonte: drop na vitória. Derrota ou abandono não dão nada.
- Quantidade: **5 fragmentos por vitória** (`kinja::kVictoryHeroFragments`).
- Destino (`choose_fragment_hero`, em `offline/native/hero_fragments.h`):
  1. Com o menu de heróis aberto (função 107, depois do Capítulo 5), vão para o primeiro herói não obtido com `can_receive=1`, na ordem 4002 e depois 4003.
  2. Senão, vão para o herói selecionado, se ele ainda tiver uma próxima estrela.
  3. Senão, vão para o primeiro outro herói obtido que ainda tenha uma próxima estrela.
  4. Se nenhum herói puder usar fragmentos, nada é concedido.
- O ID do fragmento vem de `HeroManager.GetHeroCfg(id).fragment_id` (tabela original). O limite de estrela vem de `GetHeroStarCfgOne(id, estrela+1)`. Um ID fora do catálogo do backup é recusado.
- Entrega: os fragmentos entram na lista de itens da vitória. Por isso, são salvos em `seed_items.json`, aparecem na tela de resultado original e são reconciliados por `ItemManager.OnItemInit`, como os outros drops. Qualquer falha de leitura só gera log e não bloqueia a vitória.
- Não há concessão retroativa por vitórias passadas.

## Validação alcançada

- `tests/hero_fragments_test.cpp` passou (save do usuário, ordem de liberação, limite de estrela, herói não recebível, ID inválido).
- `clang++ -fsyntax-only` do bridge não trouxe erros novos.

**Não validado:** NDK/APK/instalação, leitura real de `HeroCfg` na vitória, tela de resultado, inventário após reinício, liberação do 4002 com fragmentos ganhos. Logs esperados: `Victory hero fragments hero=… item=… count=5`, ou `Victory hero fragments skipped: …`.

## Teste sugerido (QA)

Restaurar o save do usuário num package QA. Vencer uma fase e conferir `701001 +5` no resultado e no herói 1001 (receita de estrela). Reiniciar e conferir o saldo. Num perfil com o Capítulo 5 vencido, conferir que os fragmentos vão para o 4002 até 80, e que o botão Obter libera o herói.

## Build normal v151

Incluído em `v151-chapter-rewards-fragments-coins` (audit1, APK SHA-256 `944BB564…2F7958`). Compilado com NDK e assinado com o certificado de laboratório; **não instalado nem testado no jogo**. Ver `MAINTENANCE_GUIDE.md`, seção "Build normal v151". Os itens "Não validado" acima continuam pendentes, exceto compilação ARM64 e empacotamento/assinatura.
