# Testes

Todos de uma vez:

```powershell
./tests/run-host-tests.ps1                 # Java executa; C++ só compila se não houver g++/clang++ no PATH
./tests/run-host-tests.ps1 -Serial <adb>   # executa também os C++ no BlueStacks, sem instalar APK
```

A saída vai para `build/tests/host-<data>/`, que `clean-builds.ps1` remove depois. O resultado de cada teste é **PASSOU**, **FALHOU**, **COMPILADO** (compilou e não foi executado) ou **IGNORADO** (falta dependência local em `analysis/`).

| Teste | Cobre | Observação |
|---|---|---|
| `backup/BackupStoreTest.java` | Codec, validação, transação e recuperação do backup manual | Usa o JDK do toolchain. `backup/run.ps1` roda sozinho; `backup/run-android.ps1` roda no ART do emulador. |
| `chapter_rewards_test.cpp` | `offline/native/chapter_rewards.h` | |
| `hero_fragments_test.cpp` | `offline/native/hero_fragments.h` | Inclui destino dos fragmentos (com o Robin) e linhas/ícones gerados dele. |
| `combat_exp_test.cpp` | `offline/native/combat_exp.h` | EXP de combate, escala por capítulo e gemas = ouro/2. |
| `combat_scrolls_test.cpp` | `offline/native/combat_scrolls.h` | Pity com `6001`, pisos por capítulo na vitória, consolação na derrota no boss e HangUp conservador. |
| `combat_telemetry_test.cpp` | `offline/native/combat_telemetry.h` | Acumuladores, zeragem entre partidas e linhas `KINJA_TELEMETRY`. |
| `reward_ledger_test.cpp` | `offline/native/reward_ledger.h` | Formato do ledger, retroativo de nível (nv 3/15/50/200), idempotência e janela de cristais. |
| `crystal_exchange_test.cpp` | `offline/native/crystal_exchange.h` | Cristais que sobram, sem tocar nos dos próximos talentos. |
| `chest_rules_test.cpp` | `offline/native/chest_rules.h` | Taxas do painel de regras recalculadas das tabelas; textos nos 16 idiomas. |
| `weapon_chest_test.cpp` | `offline/native/weapon_chest.h` | Tabela e chances do baú de armas; estado em memória da Loja. |
| `challenges_test.cpp` | `offline/native/challenges.h` | 259 conquistas, 57 diários e 12 semanais: sorteio, pagamentos, resgates idempotentes, saves v1/v2 e JSON. |
| `pacts_test.cpp` | `offline/native/pacts.h` | Pactos: bônus, dano, Fúria, janela de capítulos, JSON e textos. |
| `primordial_test.cpp` | `offline/native/primordial.h` | Nível Primordial: carga, combo, dano (`static_assert` na compilação) e JSON. |
| `player_profile_test.cpp` | `offline/native/player_profile.h` | Perfil: retratos e molduras aceitos, padrão, nome e sua gravação no save. |
| `ui_payloads_test.cpp` | `offline/native/ui_payloads.h` | Payloads JSON da revelação de baús, pausa e morte HTML, raridades, sprites, UTF-8 e lista de sons. |
| `activity_modes_test.cpp` | `offline/native/activity_modes.h` | Eventos Diários: calendário, entradas, Fugu sem teto, Desafio Diário e persistência JSON. |
| `secret_modes_test.cpp` | `offline/native/secret_modes.h` | Reinos Secretos: 3 estrelas, baús 101–130, Grande Reino 201–220 e persistência JSON. |
| `account_progression_test.cpp` | `offline/native/account_progression.h` | Gera a fixture a partir da tabela `AccountLevelCfg` em `analysis/bundles/tables/`. `run-account-progression.ps1 -Serial` é o script antigo, só deste teste. |

## O que não é coberto

O `offline_bridge.cpp` em si (hooks, chamadas IL2CPP e edição dos JSON dos saves) não tem teste de host. Ele só é validado no emulador ou no aparelho. Por isso, lógica nova que puder ser separada do runtime vai num header puro em `offline/native/` com um `tests/<nome>_test.cpp`, que o runner descobre sozinho pelo sufixo `_test.cpp`.

## Escrevendo um teste C++

- Só biblioteca padrão; `assert` para as verificações (o runner não define `NDEBUG`).
- Retornar 0 em sucesso. Imprimir uma linha de resumo ajuda no log.
- Incluir o header com caminho relativo: `#include "../offline/native/<nome>.h"`.
