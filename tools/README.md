# Ferramentas

Scripts próprios do projeto. Binários de terceiros (JDK, build-tools, NDK, ADB, UnityPy, Il2CppDumper) não são versionados: ficam dentro do checkout, fora do Git, e `tools/workspace/check-workspace.ps1` confere se estão todos lá.

## Uso diário

| Script | Para quê |
|---|---|
| `workspace/new-normal-build.ps1` | Gera uma build normal completa com conferências: main, config, package, testes, compilação, empacotamento, certificado, hashes e histórico. Ver [RELEASE.md](../docs/development/RELEASE.md). |
| `workspace/clean-builds.ps1` | Depois que o usuário terminar os testes: mantém em `build/` só o APK normal atual e o relatório de assinatura. `-WhatIf` mostra sem apagar. |
| `workspace/paths.ps1` | Resolve os caminhos de `config/local.json`. Não lê chave nem senha. |
| `workspace/build-history.ps1` | Helpers de leitura/escrita de `docs/development/build-history.json` (usados por `new-normal-build.ps1` e `offline/build.ps1`). |
| `workspace/check-doc-links.py` | Confere os links relativos de todos os `.md` versionados. |

## Usados pelo empacotamento (`offline/build.ps1`)

| Script | Para quê |
|---|---|
| `android/prepare_offline_lab.py` | Prepara manifest e `level0` do wrapper sobre o APK original. |
| `android/patch_resource_package.py` | Troca o nome do package em `resources.arsc`, preservando IDs. |
| `android/repack_apk.py` | Reempacota o APK original com substituições e adições explícitas, conferindo hash e CRC. |
| `android/sign_apk.ps1` | Alinha, assina com o keystore de laboratório e grava o relatório de verificação. |

## Assets gerados

| Script | O que faz |
|---|---|
| `assets/extract_ui_sprites.py` | Extrai do APK 1.9.1 (hash conferido) os ícones originais dos atlases NGUI `EquipIcon`, `ItemIcon`, `Halidom` e `Common_N` (retângulos em `clientgameobjectsuie.ht`, texturas em `atlas*.ht`) como `offline/assets/ui/eq_*`, `it_*`, `hal_*` e `cmn_*.webp` (nomes planos: o build só empacota o nível de `assets/ui`). Usados pela abertura de baús, pausa e tela de morte em HTML. Uso: `python tools/assets/extract_ui_sprites.py [--dry-run] [--out <pasta>]`. |
| `assets/make_robin_data.py`, `make_robin_model.py`, `make_robin_art.py` | Herói 4004 (Robin): linhas de tabela e textos (`--check` só compara), malha refeita para o esqueleto do herói 1001 (`--preview <png>`) e cartão, fragmento e ícones (`--sheet <png>`). Rode o modelo antes da arte. Só leem o APK. |
| `assets/make_mage_data.py`, `make_mage_model.py`, `make_mage_art.py` | Herói 4005 (Mago das Sombras): linhas de tabela e textos (`mage_data.h`), modelo 3D a partir do turnaround e arte 2D/ícones (`mage_icons.h`). |
| `assets/make_blade_data.py`, `make_blade_card.py` | Herói 1001 (Lâmina da Vingança como SR): gera `offline/native/blade_data.h` (`--check` só compara) e o cartão `offline/assets/ui/blade_card.png` com placa magenta. |
| `assets/make_first_hero_art.py` | Gera os cartões `hero_card_<id>.webp` da página de escolha do primeiro herói (`first_hero.html`). |
| `assets/make_hero_3d.py`, `make_hero_stills.py` | Heróis em 3D para páginas HTML (`hero3d_<id>.js`) e a figura parada de reserva (`stand_<id>.webp`). `--list idle` lista as animações do jogo. Passo a passo em [HERO_3D_PAGES](../docs/development/HERO_3D_PAGES.md). |
| `assets/record_heroes.py` | Grava quadros dos heróis correndo em uma cópia de teste (`test_camera.h`). Sem uso nas páginas atuais. |
| `assets/chests3d/` (`serve.py`, `export.py`, `render.html`, `chest.glsl`) | Modelagem e renderização WebGL2 dos 9 quadros dos baús da Loja ([source-art/chests](../docs/development/source-art/chests/README.md)). |
| `assets/make_chest_key.py` | Desenha a chave única dos baús de Armas e Equipamentos (item 1002): grava fonte em `docs/development/source-art/keys/` e ícones `icon_key.png` e `it_1002.webp` em `offline/assets/ui/`. |
| `assets/make_primordial_art.py`, `make_primordial_fx.py`, `make_primordial_text.py` | Armas Celestiais (Primordial): ícones PNG e tinta de tela, folha de efeitos (`prim_fx.png`/`primordial_atlas.h`) e geração de `offline/native/primordial_text.h` a partir de `primordial_i18n.js` (`--check` só compara). |
| `assets/make_readme_heroes.py`, `make_readme_screens.py` | Renderiza via Edge headless as imagens do `README.md` em `docs/images/readme/` (`heroes.webp`, `loja.webp`, `celestiais.webp`, `desafios.webp`). |
| `assets/remove_splash_logos.py` | Tira as marcas da abertura das configurações do motor. `offline/build.ps1` o chama. |
| `assets/make_loading_art.py` | Junta a arte e a logo da tela de carregamento em `offline/assets/loading.jpg`. |
| `assets/make_loading_image.py` | Põe uma imagem no lugar da original da tela de carregamento ([LOADING_SCREEN](../docs/development/LOADING_SCREEN.md)). `offline/build.ps1` o chama. |
| `assets/make_ui_font.py` | Refaz as letras com acento de `kinja_ui.woff2`, a fonte das telas HTML, com a forma grossa das outras. Rodar de novo não muda nada. |
| `assets/make_pacts_hud_numbers.py` | Gera o bônus dos Pactos na partida no estilo do contador de moedas: `offline/assets/ui/pacts_pct_<N>.png` para os 15 bônus possíveis (somas lidas de `pacts.h`) com os sprites de dígitos `InGameNumbers_0..9` do jogo, "+" e "%" da fonte `supercell_num` com o mesmo contorno; e `pacts_hud_bg.png` (sprite `tips_bg3` em 9 fatias, 195×53). Fontes em `docs/development/source-art/`. Uso: `python tools/assets/make_pacts_hud_numbers.py`. |

## Conferência do checkout

| Script | O que faz |
|---|---|
| `workspace/check-workspace.ps1` | Confere que o checkout é autossuficiente: caminhos de `config/local.json` dentro dele, APK original (hash), NDK, toolchain, extrações de `analysis/`, UnityPy, certificado da chave de laboratório e que nada disso está no Git. |

## Testes no jogo

| Script | O que faz |
|---|---|
| `qa/kinja_qa.py` | Comandos para uma cópia de teste com o canal de testes: estado, botões, toques, esperas, saves e fotos ([QA_CHANNEL](../docs/development/QA_CHANNEL.md)). |
| `qa/test_heroes.py` | Testa todos os heróis de ponta a ponta em cerca de três minutos. |
| `qa/test_first_hero.py` | Começa um jogo novo com cada herói. Apaga os dados da cópia de teste. |
| `qa/stress_first_hero.py` | Repete o fluxo jogador novo → página 3D → Home → Desafios em voltas para detectar travamento gráfico. Apaga os dados da cópia de teste a cada volta. |
| `qa/stress_start.py` | Abre a cópia de teste muitas vezes e conta quedas antes de o bridge ficar pronto; `--mode rush` tira as pausas e `--mode crash` força a queda antiga. Blocos curtos: o emulador perde memória de vídeo. |
| `qa/measure_heroes.py` | Mede o dano por segundo de cada herói na arena de teste. |

## Saves de teste

| Script | O que faz |
|---|---|
| `saves/make_god_save.py` | Gera os backups de teste em `.local/saves/` (fora do Git): **Save God Mod** (os 38 equipamentos em qualidade 15 / nível 300 com o conjunto lendário 5 equipado, talentos 210 + 26, os 3 heróis com 8 estrelas / nível 100, Capítulo 1), **Save Primordial**, **Save Robin** (`--robin-shards N`) e **Save Mago**. A variante recomendada do God Mod usa `--guides fresh --account-level 100` (tutoriais como perfil novo, conta nível 100; recompensas de nível 1..99 marcadas como pagas). Limites lidos de `BackupCatalog.java`. Uso: `python tools/saves/make_god_save.py --output .local/saves/save-god-mod.kinjabak --guides fresh --account-level 100`. |
| `saves/validate.ps1` | Roda o `BackupStore.decode` de produção (formato, hash e todas as regras de validação) sobre um `.kinjabak`. Uso: `./tools/saves/validate.ps1 -Backup .local/saves/save-god-mod.kinjabak`. |

## Análise estática (histórico, uso pontual)

Ferramentas que produziram os relatórios de [`analysis/`](../analysis/README.md). Muitas exigem as extrações locais em `analysis/` e os pacotes Python de `tools/*/python-libs`. **Não rodar só para "preencher" pastas vazias** nem refazer engenharia reversa já registrada.

| Pasta | Scripts | Uso |
|---|---|---|
| `android/` | `inspect_android_static.py` | Inspeção de AXML/DEX do APK original. |
| `bundles/` | `extract_bundles.py`, `find_bootstrap_assets.py`, `summarize_content.py`, `trace_bootstrap.py`, `nrbf_reader.py`, `inspect_backup_ui.py` | Bundles Unity, tabelas `.ht` e prefabs de UI. |
| `metadata/` | `recover_metadata.py`, `recover_native_stripes.py`, `index_game_types.py`, `extract_fight_models.py`, `map_native_patch.py`, `native_xrefs.py`, `trace_offline_player.py` | Recuperação da metadata IL2CPP e do código protegido; mapeamento de métodos. |
| `metadata/` | `build_backup_catalog.py` | **Ainda em uso:** regenera `BackupCatalog.java`/`backup_regions.h` a partir das tabelas 1.9.1 (`python tools/metadata/build_backup_catalog.py <tabelas>`). |
| `native/` | `decode_code_stripes.py`, `recover_rodata.py`, `elf_probe.py`, `map_game_methods.py`, `trace_game_native.py`, `disasm_stripes.py` | Imagens de análise, disassembly anotado com resolução GOT/RELA e xrefs do `libil2cpp.stripes.so`. |
| `study/` | `PdbMap/`, `join_pdb.py`, `validate_join.py`, `code_inventory.py`, `readable.py`, `got_string.py`, `switch_map.py`, `call_scan.py`, `callsite_args.py`, `boss_script.py`, `msg_table.py`, `unused_report.py`, `unused_evidence.py` | Estudo complementar da 1.9.1 ([`analysis/study/`](../analysis/study/README.md)): leitura do Portable PDB (`Assembly-CSharp.pdb`), cruzamento PDB × metadata, catálogo de opcodes ET, resumo de roteiros `*_bd.json`, jump tables e conteúdo não usado. |

