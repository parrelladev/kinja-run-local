# Estudo estático complementar do Kinja Run 1.9.1

Material de referência gerado a partir do APK original `kinja-run-1-9-1.apk` (SHA-256 `7953eb36…c20595e`), reunindo cruzamento do Portable PDB (`Assembly-CSharp.pdb`), fórmulas decompiladas de combate e movimento, anatomia do prefab do herói, comportamentos de inimigos/chefes/pistas, catálogo completo de opcodes ET e inventário de conteúdo não usado.

> **Aviso de revisão:** este estudo foi produzido com apoio de IA a partir de leitura estática e **precisa de conferência pontual** antes de basear um hook ou mudança de gameplay nele — em especial nos itens classificados como **P** (provável).

## Método e limites

- **Binário lido:** nas análises de código nativo deste estudo, a decompilação foi feita apenas sobre as faixas já em texto claro do `libil2cpp.so` original (~75% do código; funções dentro das listras XOR/permutadas, como `PlayerCtrl.Init`, `PlayerCtrl.DoUpdate` e `Util.RandomThousand`, ficaram fora do alcance). Quando precisar ler uma função em listra, use `analysis/il2cpp/libil2cpp.stripes.so` com `tools/native/disasm_stripes.py` (ver [RECOVERY.md](../metadata/RECOVERY.md)).
- **IFix:** os métodos do jogo verificam `IFix.WrappersManagerImpl.IsPatched(id)`; tudo aqui descreve o comportamento embutido no APK 1.9.1 (sem hotfixes remotos).
- **Legenda:** **C** = confirmado no código/tabela/prefab · **C\*** = herdado de relatórios anteriores do `kinja-run-local` (mesmo SHA-256) · **P** = provável · **D** = desconhecido.

## Documentos versionados

| Arquivo | Conteúdo | Uso no `kinja-run-local` |
|---|---|---|
| [CODE_MAP.md](CODE_MAP.md) | Cruzamento `Assembly-CSharp.pdb` × metadata IL2CPP (25.161 métodos), separação jogo × SDKs, 15 sistemas e visão geral do ET | Localizar rapidamente arquivo-fonte original, linhas e variáveis locais antes de investigar um sistema |
| [MECHANICS.md](MECHANICS.md) | Ficha detalhada de mecânicas: fórmulas de dano causado/recebido, crítico, elemento, física e movimento do `PlayerCtrl` | Conferir ordem exata de multiplicadores/truncamentos ao ajustar Pactos, Primordial ou equilíbrio |
| [DAMAGE_FORMULA.md](DAMAGE_FORMULA.md) | Resumo executivo dos 16 passos do dano causado e do dano recebido (comum × elite × chefe) | Referência rápida para hooks em `DeductEnemyHp` e `DeductPlayerHp` |
| [HERO_PREFAB.md](HERO_PREFAB.md) | Hierarquia de `Player.prefab` e `hero_cat01.prefab`, `HeroOperationCfg`, controlador `Cat01` (34 estados / 22 clipes sem eventos) e camadas 8–20 | Apoio para criação de novos heróis ([NEW_HERO.md](../../docs/development/NEW_HERO.md)) e ajustes de modelo/animação |
| [CONTROL_AND_MATCH_LOOP.md](CONTROL_AND_MATCH_LOOP.md) | Controle do herói e ciclo completo da partida (entrada, combate, derrota, vitória, cliente × servidor) | Referência de fluxo de partida e sinais locais de vitória/derrota |
| [ENEMIES_BOSSES_TRACKS.md](ENEMIES_BOSSES_TRACKS.md) | Os 63 tipos de `MonsterAction`, os 24 passos `BossBehaviourType`, IA de chefes em 2 níveis (`ActionGroupCfg` + `*_bd`) e montagem de pistas | Investigar inimigos específicos (ex.: aranhas penduradas `HangToGroundBehaviour` 103 / `HangToTargetBehaviour` 108), chefes e pistas |
| [NETWORK_PROTOCOL.md](NETWORK_PROTOCOL.md) | Transporte ET (KCP/ProtoBuf), classificação dos 394 opcodes, camada legada `C2S_`/`S2C_` e cliente × servidor | Entender contratos de rede ao portar modos ou recursos offline |
| [NETWORK_MESSAGES.md](NETWORK_MESSAGES.md) | Catálogo completo dos 394 opcodes `ET.OuterOpcode` e das 163 classes legadas `C2S_`/`S2C_` com campos, tratadores e helpers | Consulta rápida de opcodes, campos e `AMHandler<T>` |
| [UNUSED_CONTENT.md](UNUSED_CONTENT.md) | Conteúdo desligado/não usado na 1.9.1 (`ThrowBullet`, 16 ações de inimigo, 912 roteiros `*_bd`, `UIGmPanel`, `FunctionCfg.enable = 0`, 6 mensagens sem handler) | Referência de recursos dormentes no APK original |

## Dados locais (fora do Git) e scripts

- Os arquivos grandes gerados por este estudo ficam localmente em `analysis/study/data/` (ignorados pelo `.gitignore`, que versiona só `.md` em `analysis/`): `metodos_pdb_metadata.csv`, `assemblies.csv`, `inventario_pastas_codigo.txt`, `joined.json`, `pdb-map.json`, `rva-index.json`, `callscan.json`, `messages.json`, `mechanics.json`, `fightbuffsubtype.json`, `unused.json`, `unused_evidence.json` e dumps de disassembly (`dis_*.txt`).
- Os scripts reutilizáveis para regerar ou consultar esses insumos estão em `tools/study/` (listados em [tools/README.md](../../tools/README.md)).
