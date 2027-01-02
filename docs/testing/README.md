# Relatórios de sistemas e builds

Um relatório por sistema ou correção. O estado resumido de cada sistema fica no [guia](../../MAINTENANCE_GUIDE.md#estado-por-sistema); aqui está o detalhe. Relatórios citam arquivos em `build/` que podem já ter sido apagados pelas limpezas autorizadas.

## Vigentes

| Relatório | Sistema | Evidência mais alta |
|---|---|---|
| [ACTIVITIES_SUMMARY_V3_0](ACTIVITIES_SUMMARY_V3_0.md) | Atividades: ganhos do Grande Reino e modificadores do Desafio Diário por nível, com troca sem voltar ao topo | gameplay (relato geral do usuário, `v3.0.0-lab-summary1`); troca sem voltar ao topo só no navegador |
| [OVERLAY_CURTAIN_V2_6](OVERLAY_CURTAIN_V2_6.md) | Telas HTML: cortina que esconde a tela anterior na troca (v2.6.1) | tela (relato do usuário, `v2.6.0-lab-curtain1`) |
| [CHAPTER_TRACK_V3_1](CHAPTER_TRACK_V3_1.md) | Home e Jogar: pista de um capítulo na partida de outro (vitória contada como derrota, corrida presa) | visto no BlueStacks |
| [MENU_LOCKS](MENU_LOCKS.md) | Home: cadeados do menu que continuavam depois de subir de nível | visto no BlueStacks |
| [GAME_TEXT_FIXES](GAME_TEXT_FIXES.md) | Traduções erradas do jogo original, corrigidas na memória ("Perto" no botão de fechar) | visto no BlueStacks |
| [FIRST_HERO](FIRST_HERO.md) | Escolha do primeiro herói por um jogador novo | visto no BlueStacks |
| [STARTUP_HANG_STACK_WALK](STARTUP_HANG_STACK_WALK.md) | Travamento na abertura por causa do layout da biblioteca | corrigido, visto no BlueStacks |
| [PLAYER_PROFILE](PLAYER_PROFILE.md) | Perfil do jogador: nome, retrato e moldura | visto no BlueStacks |
| [HERO_BLADE_SR](HERO_BLADE_SR.md) | Lâmina da Vingança (1001) como SR: raridade, bônus e cartão | visto no BlueStacks |
| [CHALLENGES_V3_2](CHALLENGES_V3_2.md) | Desafios do dia e da semana, conquistas e o que pagam | visto no BlueStacks |
| [IDLE_GAINS_V3_2](IDLE_GAINS_V3_2.md) | Ganhos parados: o dobro por hora, 12 horas, sem Volta Rápida | visto no BlueStacks |
| [HERO_MAGE](HERO_MAGE.md) | Mago das Sombras, o quinto herói (4005) | visto no BlueStacks |
| [HERO_ROBIN](HERO_ROBIN.md) | Robin, o quarto herói (4004): dados, modelo, habilidades e limites | aprovado pelo usuário (relato geral, `v3.1.0-lab-hero3`) |
| [PRIMORDIAL](PRIMORDIAL.md) | Nível Primordial: fusão, fundo, carga e os oito especiais das armas | visto no BlueStacks; testado em celular físico (relato do usuário) |
| [ENDLESS_BOSS_CHESTS_V2_6](ENDLESS_BOSS_CHESTS_V2_6.md) | Boss Infinito: baús ausentes na tela de resultado (v2.6.1) | gameplay (relato do usuário, `v2.6.0-lab-boss1`) |
| [COMBAT_SCROLLS_V2_5](COMBAT_SCROLLS_V2_5.md) | Balanceamento de pergaminhos (`20001`–`20006`): Fase 1 em combate, Fase 2 no HangUp conservador, pergaminhos nas diárias e Pactos Fase 3 | gameplay (validado pelo usuário no aparelho) |
| [HTML_DEATH_V2_5](HTML_DEATH_V2_5.md) | Tela de morte e ressurreição em HTML (`death.html`, sem `UIResurgenceTips`) via `GameSceneManager.OnHeroDie` | gameplay (validado pelo usuário no aparelho) |
| [HTML_CHESTS_PAUSE_V2_5](HTML_CHESTS_PAUSE_V2_5.md) | Nova Loja com baús novos e abertura animada em HTML (sem `UIOpenChest`) e pausa da partida em HTML (`pause.html`) | gameplay (validado pelo usuário no aparelho) |
| [PACTS_V2_4](PACTS_V2_4.md) | Pactos (antes "Pactos de Punição"), v2.4.0–v2.4.18: 5 modificadores, bônus na vitória, janela de capítulos com bloqueio do Jogar, ícone na Home, modal HTML, Backup, selo "+N%" na partida e pílulas do que veio dos Pactos na tela de resultado | gameplay (relatos do usuário até v2.4.18) |
| [EXPANSION_V2_3](EXPANSION_V2_3.md) | Expansão v2.3: Desafios & Conquistas (39 diárias + 220 conquistas + badge `[!]`), Nova Loja HTML (+ Bronze ×10), Backup HTML e `WebView` único | gameplay (v2.3.2, relato do usuário) |
| [QOL_VERSION_REVIVE_BOSS_V164](QOL_VERSION_REVIVE_BOSS_V164.md) | Versão no Backup (`1.64`), verificador GitHub Releases (a cada abertura desde v2.3.9), 100% ao chegar no boss e botão único Reviver | compilação + BackupStoreTest; sem jogo |
| [BUGFIX_GOLD_V163](BUGFIX_GOLD_V163.md) | Combate (`fight_won`), baús (chaves no "Abrir de novo", guarda `UIOpenChest`) e ouro 3× / diário 60.000 | gameplay (relato do usuário) |
| [HERO_VANISHES](HERO_VANISHES.md) | O herói some e a partida para de andar: divisão por zero no pulo, no jogo original; correção | gameplay (BlueStacks): reproduzido e corrigido na mesma partida |
| [PROGRESSION_HEALTH_V3_2](PROGRESSION_HEALTH_V3_2.md) | Saúde da progressão F2P na v3.2.0: réguas, mapa da economia, sessões, deliberação e plano de ajustes (sem mudança de regra) | gameplay (BlueStacks, piloto automático) + cálculo |
| [PROGRESSION_V159](PROGRESSION_V159.md) | Builds 2–5 (P2, P3a+P4, P1, P5a) e backup em 16 idiomas; roteiro único no telefone | compilação + BackupStoreTest; sem jogo |
| [ITEM_AVAILABILITY_V159](ITEM_AVAILABILITY_V159.md) | Auditoria: armas, equipamentos e itens que existem e os que são obteníveis offline | estática (tabelas + código) |
| [CHAPTER2_NO_ASSIST_V157](CHAPTER2_NO_ASSIST_V157.md) | Build 1 (P8): Cap. 2 sem assistência fixa de dano | compilação; sem jogo |
| [COMBAT_TELEMETRY_V156](COMBAT_TELEMETRY_V156.md) | Build 0 (P9): telemetria de combate somente leitura e auditoria estática das tabelas | compilação + teste de host compilado; sem jogo |
| [PROGRESSION_ECONOMY_V155](PROGRESSION_ECONOMY_V155.md) | Diagnóstico de progressão e economia (análise, sem mudança de código) | estática (tabelas + código) |
| [CHEST_RULES_V162](CHEST_RULES_V162.md) | Loja: painel de regras dos baús (taxas reais, textos de Divino e garantia, botão no baú de armas) | compilação; sem jogo |
| [WEAPON_CHEST_V153](WEAPON_CHEST_V153.md) | Loja: baú de armas (cartões novos, unitário e x10); correção de layout v154; título por idioma v158 | tela (v153, com defeito); v154 só compilada |
| [SHOP_PRICES_V152](SHOP_PRICES_V152.md) | Loja: texto do ouro diário (30.000) e bronze a 1.000 | compilação; sem jogo |
| [CHAPTER_REWARDS_V151](CHAPTER_REWARDS_V151.md) | Recompensas de capítulo (cristais 40001) | teste de host; build v151 sem QA |
| [GROUND_COINS_V151](GROUND_COINS_V151.md) | Moedas coletadas do chão | build v151 sem QA |
| [HERO_FRAGMENTS_V151](HERO_FRAGMENTS_V151.md) | Fragmentos de herói por vitória | teste de host; build v151 sem QA |
| [COMBAT_EXP_V150](COMBAT_EXP_V150.md) | EXP de combate e nível da conta | gameplay em QA |
| [CHESTS_V148](CHESTS_V148.md) | Baús da Loja: preços, Divino 2% | gameplay em QA (saldo exato) |
| [MANUAL_BACKUP_V141](MANUAL_BACKUP_V141.md) | Backup manual nativo | gameplay em QA |
| [COMBAT_INVENTORY_V129](COMBAT_INVENTORY_V129.md) | Crédito imediato de materiais | gameplay; aprovado pelo usuário |
| [HERO_QA_COMBAT_V127](HERO_QA_COMBAT_V127.md) | Build QA de heróis fortes | gameplay em QA |
| [HEROES_V126](HEROES_V126.md) | Heróis: seleção, nível, estrela, obter | gameplay em QA |
| [EQUIPMENT_RECYCLE_V120](EQUIPMENT_RECYCLE_V120.md) | Reciclagem individual | gameplay em QA |
| [ACCOUNT_LEVEL_QA_V116](ACCOUNT_LEVEL_QA_V116.md) | Nível da conta (migração e crédito) | gameplay em QA |
| [BLUESTACKS](BLUESTACKS.md) | Uso do emulador para testes | log e tela |

## Superados (registro histórico)

| Relatório | Substituído por |
|---|---|
| [ACCOUNT_LEVEL_V112](ACCOUNT_LEVEL_V112.md) | ACCOUNT_LEVEL_QA_V116 |
| [HERO_MATERIAL_V126](HERO_MATERIAL_V126.md) | HERO_QA_COMBAT_V127 e COMBAT_INVENTORY_V129 |
| [MANUAL_BACKUP_V131](MANUAL_BACKUP_V131.md) | MANUAL_BACKUP_V141 |

Os arquivos `.json` com o mesmo nome guardam as sínteses de evidência e hashes. `images/` tem as capturas citadas pelos relatórios de backup.

## Ao criar um relatório

Nome `<SISTEMA>_V<NNN>.md`. Incluir: relato ou problema, causa provada vs hipótese, regra implementada, testes executados e nível de evidência, o que não foi validado e como testar. Acrescentar a linha aqui e atualizar a linha do sistema no guia.
