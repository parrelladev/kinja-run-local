<div align="center">

<img src="docs/images/kinja-run-icon.png" alt="Ícone do Kinja Run" width="128">

# Kinja Run Offline

**O cliente original do Kinja Run 1.9.1 para Android, jogável sem servidor.**

Combate, telas e assets são os do jogo. Uma biblioteca nativa troca as respostas do servidor por regras e saves locais.

| Versão alvo | Build normal atual | Plataforma | Package do perfil |
|:---:|:---:|:---:|:---:|
| Kinja Run **1.9.1** | **v162** · regras dos baús | Android · Unity IL2CPP ARM64 | `com.habby.kinjarun.offline.audit1` |

<img src="docs/testing/images/backup-native-menu.png" alt="Menu do jogo com o botão Backup acima de Configurações" width="420">

</div>

---

## O que dá para fazer offline

| Área | O que funciona | Evidência |
|---|---|---|
| **Fases** | Entrar, vencer, perder, reviver; capítulos avançam e ficam salvos | jogo |
| **Recompensas de combate** | Ouro, gemas e EXP por abate, escalados pelo capítulo; moedas do chão; drops de livros | jogo até v158; escalas v159/v160 sem jogo |
| **Progressão** | Nível da conta, recompensas de nível e de capítulo, cristais azuis a cada 3 vitórias, fragmentos de herói | parte em jogo, parte sem jogo |
| **Inatividade** | Coleta de até 6 h e Volta Rápida grátis 3 vezes por dia | jogo |
| **Loja** | Baú de bronze (1.000 de ouro), diamante x1 e x10, **Baú de Armas** x1 e x10, resgate diário de 30.000 de ouro, troca de gemas por ouro | jogo nas versões anteriores; preços e regras novas sem jogo |
| **Equipamento** | Vestir, melhorar, melhoria em sequência, reciclar, unir individual e "Unir tudo" | jogo (exceto parte do coletivo) |
| **Heróis** | Escolher, obter por fragmentos, subir nível e estrela | jogo (perfil de teste) |
| **Talentos** | Comuns (ouro) e azuis (cristais) | jogo |
| **Backup** | Exportar e importar o save por arquivo, nos 16 idiomas do jogo | jogo (perfil de teste); textos por idioma sem jogo |

O nível de evidência de cada sistema, e o que falta testar, está no [guia de manutenção](MAINTENANCE_GUIDE.md#estado-por-sistema). "Sem jogo" quer dizer que a regra compila e tem teste, mas ainda não foi conferida no aparelho.

### Chances dos baús (v162)

| Baú | Divino | Épico | Raro | Bom | Itens |
|---|:---:|:---:|:---:|:---:|:---:|
| Diamante | 2% | 4,56% | 20,67% | 68,02% | 4,75% |
| Armas | 2% | 4,94% | 21,67% | 71,39% | — |

Sem garantia mínima e sem rodízio por período: cada sorteio é independente. Detalhes em [CHEST_RULES_V162](docs/testing/CHEST_RULES_V162.md).

### O que não existe offline

Correio, guilda, compras com dinheiro real e anúncios reais. Os anúncios de reviver são concluídos localmente, as compras reais são recusadas e o correio fica oculto. A aba da guilda continua trancada.

---

## Como funciona

```mermaid
flowchart LR
    A[APK original 1.9.1] --> B[OfflineActivity<br/>Java]
    B --> C[libkinjaoffline.so<br/>bridge nativo]
    C -->|confere o prólogo e redireciona<br/>40 métodos IL2CPP| D[Código original do jogo]
    D -->|login, loja, combate,<br/>equipamento, heróis| C
    C <--> E[(Saves locais<br/>offline_save/*.json)]
```

- O APK original **não é reescrito em disco**. O empacotamento acrescenta a Activity, a biblioteca nativa e os saves iniciais.
- Cada hook confere os 16 bytes do método antes de mexer. Se algo não bater, aquela função fica como no original e o jogo segue.
- Toda mudança de estado do jogo usa as APIs e os callbacks originais, na thread da Unity.
- Gastos e recompensas usam journal, gravação atômica e releitura. Um save existente nunca é substituído pelos seeds.

---

## Começar

| Quero… | Leia |
|---|---|
| Entender o estado atual, as regras e os hooks | [MAINTENANCE_GUIDE.md](MAINTENANCE_GUIDE.md) |
| Configurar a máquina | [docs/development/SETUP.md](docs/development/SETUP.md) |
| Gerar uma build para o celular | [docs/development/RELEASE.md](docs/development/RELEASE.md) |
| Rodar os testes | [tests/README.md](tests/README.md) |
| Ver o relatório de um sistema | [docs/testing/README.md](docs/testing/README.md) |
| Trabalhar com um agente de IA | [AGENTS.md](AGENTS.md) |

Gerar uma build normal:

```powershell
./tools/workspace/new-normal-build.ps1 -BuildId vNNN-descricao -DryRun   # só conferências e testes
./tools/workspace/new-normal-build.ps1 -BuildId vNNN-descricao           # gera, confere e registra
```

Para atualizar no celular sem perder o progresso, instale por cima com o mesmo package e o mesmo keystore de laboratório.

---

## Estrutura

| Pasta | Conteúdo |
|---|---|
| `offline/native/` | Bridge JNI/IL2CPP (`offline_bridge.cpp`) e a lógica separada em headers testáveis |
| `offline/java/` | Activity e backup manual |
| `offline/assets/` | Saves iniciais de um perfil novo |
| `offline/build.ps1` | Empacotamento e assinatura ([contrato](offline/BUILDING.md)) |
| `tests/` | Testes de host e o runner único |
| `tools/` | Scripts de build, workspace e análise ([índice](tools/README.md)) |
| `docs/` | Setup, build, relatórios por sistema, decisões e histórico ([índice](docs/README.md)) |
| `analysis/` | Análise estática do APK ([índice](analysis/README.md)) |
| `project-atlas/` | Painel visual de exploração (`./project-atlas/open.ps1`) |
| `config/` | `local.example.json`; o `local.json` pessoal não é versionado |
| `build/`, `offline/build/` | Saídas geradas, fora do Git |

O APK original, as toolchains, o keystore e as builds antigas ficam num acervo local fora do Git, apontado por `config/local.json`.

---

## Limites

- Projeto de preservação e estudo de **uma versão específica** (1.9.1). Endereços e conclusões não valem para outras versões.
- Compilar não valida instalação nem jogo. Cada sistema tem o nível de evidência registrado no guia.
- Não há licença definida para materiais cuja titularidade não foi estabelecida.
