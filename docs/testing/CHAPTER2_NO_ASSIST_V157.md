# Capítulo 2 sem assistência fixa — Build 1 (P8)

Segunda build do plano de rebalanceamento, depois da telemetria (Build 0, [COMBAT_TELEMETRY_V156](COMBAT_TELEMETRY_V156.md)). O usuário relatou que testou a Build 0 e que tudo parecia certo. **As linhas `KINJA_TELEMETRY` não foram enviadas**, então os três pontos de parada da Build 0 continuam sem leitura:

- moedas do chão em dobro (que levaria à Build 0B);
- composição de inimigos;
- derrota × abandono.

O P8 não depende de nenhum deles.

## Mudança

Até a v156, `offline_bridge.cpp` aplicava na região 3 (Capítulo 2), também na build normal:

- `deduct_enemy_hp_hook`: dano do herói de no mínimo 9.999;
- `deduct_player_hp_hook`: dano recebido reduzido a 10% (arredondado para cima), exceto morte forçada.

As duas linhas foram removidas. Os hooks continuam instalados, porque ainda servem a três coisas:

- a build QA de heróis (`KINJA_OFFLINE_QA_HERO_COMBAT`, só no package `qa.heroes`);
- a telemetria (contagem de golpes recebidos);
- um log diagnóstico das 8 primeiras ocorrências no Cap. 2: `Chapter 2 hero hit without assist … damage=X->X` e `Chapter 2 incoming hit without assist … damage=X->X`. Nesses logs, os dois valores devem ser iguais.

Nenhuma migração, ledger ou save mudou. As recompensas do Cap. 2 (chave de prata, marcos) não mudaram.

## Validação

- Compilação ARM64: só o aviso habitual (`equipment_rewards`). `libkinjaoffline.so` SHA-256 `7867EC91FB0C453F691DD6712F00227782200F64ABFEBA9265555168686DE2E1`, igual à do APK.
- `run-host-tests.ps1`: `BackupStoreTest` passou; os testes C++ ficaram só compilados. Não há teste de host para esta mudança: ela está no hook, que só roda no aparelho.
- APK de teste: `build/kinja-run-offline-lab-v157-cap2-no-assist-qa.apk`, SHA-256 `5565303967685D61F71A01D939E2C990C60420E07866EB6A5D33FD13FC87CB1C`, package **`com.habby.kinjarun.offline.qa.cap2`**. É um perfil novo: não importar backup.
- **Sem instalação e sem jogo.**

## Gate em perfil novo (obrigatório antes do `audit1`)

1. Instalar o APK `qa.cap2` e começar o perfil do zero.
2. Jogar o Cap. 1 e depois o Cap. 2 até vencer. Usar revives se precisar, e anotar quantos.
3. Capturar o log:
   ```powershell
   adb logcat -s KinjaOffline | Select-String 'Chapter 2|KINJA_TELEMETRY'
   ```
4. Conferir:
   - `damage=X->X` iguais nas duas linhas de diagnóstico;
   - que o Cap. 2 pode ser completado sem travar;
   - a linha `run_end` do Cap. 2. O Cap. 2 também serve de referência para a composição: `kills_*`.

Se um perfil novo travar de forma anormal no Cap. 2, por exemplo com inimigo impossível de matar ou dano letal instantâneo, isso volta para decisão antes de promover. Só depois do gate a mudança entra numa build normal do `audit1`.
