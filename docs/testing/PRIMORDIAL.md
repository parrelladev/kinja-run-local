# Nível Primordial e especiais das armas

**Validação: compilação, testes do Backup e conferência do APK. Nada foi visto no jogo ainda.** Build de laboratório: `v2.6.1-lab-primordial1`. Estudo e números de origem: [DLC_NIVEL_PRETO](../development/DLC_NIVEL_PRETO.md).

Código: `offline/native/primordial.h` (regras puras), `offline/native/primordial_runtime.h` (jogo), `offline/assets/ui/primordial.html` (forja). Arte: `tools/assets/make_primordial_art.py`.

## Como funciona

- **Despertar.** O botão de fundir de uma arma vermelha +4 abre a forja HTML. Ela consome cinco cópias vermelhas (qualidade 11), fora de uso, da mesma arma, começando pelas de menor nível. O estado é por arma (id), não por peça: qualquer vermelha +4 daquela arma passa a valer como Primordial.
- **Save.** `offline_save/primordial_state.json` = `{"Version":1,"WeaponMask":0..255}` (bit = id − 1001). A arma continua com qualidade 15 em `seed_equipment.json`. Por isso não há linha 16, e as telas originais, "Unir tudo" e a reciclagem não mudaram. O arquivo entra no Backup; versões até a v2.6.1 recusam um backup que o tenha.
- **Ordem da gravação.** O estado é salvo antes de remover as cópias. Uma queda entre as duas gravações deixa a arma desperta sem consumir as cópias, nunca o contrário.
- **Ataque igual.** O dano dos golpes é multiplicado para as oito armas chegarem ao equivalente a 11.416 de ataque no nível 300: ×1,442 (1001), ×1,335 (1002 e 1003), ×1,046 (divinas). O número de ataque mostrado nas telas do jogo não muda.
- **Botão.** Só existe com a arma Primordial equipada, na campanha. Ícone da arma escurecido enquanto carrega, com o contador embaixo; cor normal e pulsando quando disponível. O contador zera a cada partida e a cada uso.
- **Combo.** Conta golpes diretos da arma. Quebra após 5 s sem acertar (3 s a partir de 10 golpes, 2 s a partir de 20). O relógio para sem inimigo na tela. Quebrar zera a carga, mas não tira um especial já disponível.
- Golpes e abates do próprio especial não carregam o próximo.

| Arma | Especial | Condição | Efeito |
|---|---|---|---|
| 1001 Bumerangue de Ferro | Ciclone de Ferro | 25 abates | 8 s; 150% do ataque a cada 0,5 s nos 5 inimigos mais próximos; apaga tiros |
| 1002 Varinha Gelada | Era do Gelo | combo de 150 | 5 s; 99% mais lentos, dano ×2; chefe só recebe ×1,5 |
| 1003 Arco de Chamas | Chuva de Fogo | 30 abates | 4 s; 8 ondas de 375% em todos na tela |
| 1004 Lança de Thor | Julgamento de Thor | combo de 250 | atordoa por 2 s; 10 raios de 250% no inimigo com mais vida |
| 1005 Foice de Hades | Colheita de Almas | 50 abates | 800% em todos na tela; apaga tiros; cura 3% por inimigo, até 30% |
| 1006 Varinha Chamorcego | Noite Eterna | 50 abates | 8 s; 24 ataques de 150%; metade do dano recebido |
| 1007 Inverno Rigoroso | Nevasca sem Fim | combo de 250 | 6 s; golpes diretos ×3 |
| 1008 Abate Cinzento | Cinzas | combo de 400 | mata todos os inimigos vivos, menos o chefe |

Condições, durações e multiplicadores de ataque ficam na tabela `kPrimordial`.

## Laboratório

`build-native.ps1 -PrimordialLab` gera `libkinjaoffline-primordial-lab.so`: desperta qualquer arma, sem ser vermelha +4 e sem consumir cópias, e grava em `primordial_state_lab.json`, fora do Backup e ignorado pela build normal.

## Verificado

- Bridge ARM64 compilado nas duas versões.
- `tests/primordial_test.cpp`: as regras de carga, combo e dano são `static_assert`, avaliadas pelo compilador. A parte de JSON só foi compilada; este PC não executa os testes C++.
- `BackupStoreTest` passou, com ida e volta e recusas do arquivo novo.
- Forja renderizada em navegador no PC, com ícone, fonte e estados.
- APK: certificado `7508ca8d…a75b3f`, `.so` igual ao compilado, 13 seeds iguais às da v2.6.1.

## Não verificado

- Tudo que depende do jogo: abertura da forja, botão, carga, dano, congelamento, efeitos, remoção de tiros e desempenho.
- Equilíbrio entre as armas.
- Tentativa no BlueStacks em 24/12/2026: a conexão ADB abre, mas todo comando é recusado porque o acesso ADB está desligado no emulador.

## Limites conhecidos

- Forja em português, espanhol e inglês (os outros idiomas mostram inglês). O nome do especial na partida sai em português ou inglês.
- Sem moldura própria na bolsa: falta a arte.
