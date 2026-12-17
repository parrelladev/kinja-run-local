<div align="center">

<img src="docs/images/kinja-run-icon.png" alt="Ícone do Kinja Run" width="128">

# Kinja Run Offline

**O Kinja Run 1.9.1 preservado e expandido como um jogo Android 100% offline — com novos sistemas, progressão reequilibrada e interfaces próprias.**

Combate, heróis, equipamentos e assets são os do cliente original 1.9.1. Uma biblioteca nativa (`libkinjaoffline.so`) substitui o servidor por regras e saves locais, enquanto uma camada de UI própria (HTML/CSS/JS em `WebView` único compartilhado) traz expansões inéditas fiéis ao visual original.

| Versão alvo | Build normal atual | Plataforma | Package do perfil |
|:---:|:---:|:---:|:---:|
| Kinja Run **1.9.1** | **v2.4.18** | Android · Unity IL2CPP ARM64 | `com.habby.kinjarun.offline.audit1` |

<img src="docs/testing/images/backup-native-menu.png" alt="Menu do jogo com o botão Backup acima de Configurações" width="420">

</div>

---

## Expansões offline (série v2.1–v2.4)

Além de restaurar o jogo completo sem servidor, o projeto passou a evoluir o Kinja Run como uma edição offline autônoma, seguindo o [Design System oficial](docs/development/DESIGN_SYSTEM.md) nos **16 idiomas do jogo**:

- **Pactos de Punição** (v2.4.0, chamados só de "Pactos" no jogo desde v2.4.16; ícone na coluna lateral da Home, 16 idiomas):
  - 5 Pactos para ligar antes da fase: **Hardcore** (sem renascimento, +30% e +2 fragmentos), **Canhão de Vidro** (+75% de dano causado e 2× de dano recebido, +25%), **Inimigos Blindados** (−30% de dano causado, +35%), **Golpe Brutal** (+60% de dano recebido, +30%) e **Fúria** (+10% de dano a cada 10 abates sem levar dano, até +50%, +25%);
  - Bônus somado (até **+145%**) só em vitória, sobre ouro e EXP de combate; selo "2 Pactos +55%" sob o botão;
  - Valem só no capítulo mais alto liberado e no anterior: em capítulos antigos, o Jogar fica bloqueado com aviso até desligar os Pactos.
  - Durante a partida, um selo com o bônus total ("+55%"), no mesmo estilo e fonte do contador de moedas, aparece logo abaixo dele (v2.4.11).
  - Na tela de resultado da vitória, tudo o que veio dos Pactos (ouro, EXP e, com Hardcore, os +2 fragmentos) aparece numa fileira acima dos cartões, com o ícone dos Pactos e o do item (v2.4.16).
- **Desafios e Conquistas** (5ª aba da barra inferior, com ícone customizado de escudo-pergaminho e notificação vermelha `[!]`):
  - **39 desafios diários** (3 sorteados por dia + bônus de 3/3 com cronômetro local);
  - **220 conquistas permanentes** em 50 famílias e 6 categorias (*Combate, Habilidade, Maestria, Progresso, Forja e Carreira*), totalmente traduzidas nos **16 idiomas** (`challenges_i18n.js`, com suporte RTL para árabe) e com sprites originais 1.9.1 nos cartões;
  - Rastreamento automático em combate, baús, forja, talentos, Inatividade e Loja; resgate unitário ou "Resgatar Tudo" com persistência idempotente em `challenges_state.json`.
- **Nova Loja em HTML** (aba da Loja, 16 idiomas):
  - 3 cartões largos simétricos com sprites originais do jogo: **Baú de Bronze** (`×1` por `1.000` ouro e **novo `×10`** por `9.000` ouro ou 10 chaves), **Baú de Diamante** (`×1` / `×10`, aceita Chave Especial `1002`) e **Baú de Armas** (`×1` / `×10`, aceita Chave Especial `1002`);
  - Modal `(i)` com probabilidades reais, **Resgate Diário Grátis (`60.000` ouro)** com contador regressivo ao vivo (`HH:MM:SS`) e sincronização imediata do badge vermelho, e trocas simétricas de **Gemas → Ouro**;
  - Abertura pela animação nativa `UIOpenChest` com suporte a **"Usar novamente"** consecutivo e retorno instantâneo para a Nova Loja (sem piscar) ao fechar o resultado.
- **Nova Página de Configurações em HTML** (menu Home → Configurações, 16 idiomas):
  - Sliders `0–100%` e toggles `LIG/DES` para **Efeitos Sonoros** e **Música**, slider de **Sensibilidade** com botão **Padrão (33%)**, seletor dos **16 idiomas com atualização ao vivo em 100% do jogo** (menus nativos Unity + telas HTML, sem precisar reiniciar), atalho para Backup e botão **Reportar Bug** ligado ao [grupo da comunidade no Telegram](https://t.me/+qQOFTsU3Vyw0YWFh).
- **Novo Modal de Backup em HTML** (menu Home → Backup, 16 idiomas):
  - Resumo vivo do progresso (Capítulo, Nível, Conquistas `X / 220`, Ouro e Gemas), exportação/importação `.kinjabak` via Android SAF, rodapé limpo com selo de versão centralizado e aviso opcional de atualização via GitHub Releases.
- **Aviso de nova versão a cada abertura** (v2.3.9): o jogo consulta o GitHub Releases sempre que é aberto, em segundo plano e sem atrasar a abertura. O banner do Backup mostra sempre a versão mais recente. No popup, **Depois** adia o aviso daquela versão por 24 h e **Ignorar** silencia aquela versão de vez; uma versão ainda mais nova volta a avisar na próxima abertura.
- **Arquitetura leve de `WebView` único com som e tipografia nativos:** todas as 4 telas HTML compartilham uma única instância de `WebView` (`onPause()`/`onResume()`, aceleração de hardware via `FLAG_HARDWARE_ACCELERATED` + `LAYER_TYPE_HARDWARE`, fundo opaco `#1E337A` nas abas cheias para fluidez em GPUs Mali), usam a **fonte original do jogo** (`Alibaba PuHuiTi 2.0 95 ExtraBold` em subset WOFF2 de 40,6 KB, `assets/ui/kinja_ui.woff2`), disparam os sons nativos do jogo nos cliques e resgates (`audio_button` / `audio_qianbi`) e mantêm a barra inferior nativa persistente com ícones ativos sobressaindo (`FIT_CENTER`).

---

## O que dá para fazer offline

| Área | O que funciona | Evidência |
|---|---|---|
| **Pactos** | 5 modificadores de partida com bônus somado na vitória (até +145%), janela de capítulos com bloqueio do Jogar, ícone na Home, modal HTML nos 16 idiomas, selo "+N%" na partida e marcação do que veio dos Pactos no resultado | jogo (até v2.4.17); altura da fileira do resultado da v2.4.18 sem jogo |
| **Desafios e Conquistas** | 39 diárias + 220 conquistas nos 16 idiomas, sprites originais 1.9.1 nos cartões, ícone customizado, badge `[!]` e resgate transacional | jogo (v2.3.6); ícones PNG v2.3.7 sem jogo |
| **Nova Loja** | Baú de Bronze (`×1` e `×10`), Diamante (`×1` e `×10`), Armas (`×1` e `×10`), "Usar novamente" consecutivo, retorno sem piscar, modal `(i)`, resgate diário (`60.000` ouro) com cronômetro e troca de gemas por ouro | jogo (v2.3.6) |
| **Configurações** | Modal HTML nos 16 idiomas com som, música, sensibilidade (Padrão 33%), troca de idioma ao vivo em todo o jogo, atalho de Backup e Reportar Bug (Telegram) | jogo (v2.3.6) |
| **Backup e atualizações** | Modal HTML limpo com resumo vivo do save, exportar/importar `.kinjabak` (inclui Desafios) nos 16 idiomas, versão centralizada e aviso do GitHub Releases consultado a cada abertura (popup adiado 24 h após "Depois") | jogo (v2.3.6); rodapé v2.3.7 e verificação a cada abertura v2.3.9 sem jogo |
| **Fases** | Entrar, vencer, perder, reviver grátis (botão único **"Reviver"**); capítulos avançam só em vitória real e ficam salvos | jogo (v2.0.4) |
| **Recompensas de combate** | Ouro (3×), gemas (`ouro/2`) e EXP por abate escalados pelo capítulo; moedas do chão; drops de livros; **100% dos recursos coletados ao chegar ao boss**, mesmo em derrota | jogo (v2.0.4) |
| **Progressão** | Nível da conta, recompensas de nível e de capítulo, cristais azuis a cada 3 vitórias, fragmentos de herói | jogo (v2.0.4) |
| **Inatividade (HangUp)** | Coleta de até 6 h (ouro 3×) e Volta Rápida grátis 3 vezes por dia | jogo (v2.0.4) |
| **Equipamento** | Vestir, melhorar, melhoria em sequência, reciclar, unir individual e "Unir tudo" | jogo (exceto parte do coletivo) |
| **Heróis** | Escolher, obter por fragmentos, subir nível e estrela | jogo (perfil de teste) |
| **Talentos** | Comuns (ouro) e azuis (cristais) | jogo |

O nível de evidência de cada sistema, e o que falta testar, está no [guia de manutenção](MAINTENANCE_GUIDE.md#estado-por-sistema) e em [EXPANSION_V2_3](docs/testing/EXPANSION_V2_3.md).

### Chances dos baús

| Baú | Preço | Divino | Épico | Raro | Bom | Itens |
|---|---|:---:|:---:|:---:|:---:|:---:|
| **Bronze** (`×1` / `×10`) | `1.000` / `9.000` ouro (ou chave `1001`) | — | — | 25% | 75% | — |
| **Diamante** (`×1` / `×10`) | `250` / `2.200` gemas (ou chave `1002`) | 2% | 4,56% | 20,67% | 68,02% | 4,75% |
| **Armas** (`×1` / `×10`) | `250` / `2.200` gemas (ou chave `1002`) | 2% | 4,94% | 21,67% | 71,39% | — |

Sem garantia mínima e sem rodízio por período: cada sorteio é independente (conjunto Sanguis em 3% dos sorteios do Diamante; todas as 8 armas no Baú de Armas). Detalhes em [CHEST_RULES_V162](docs/testing/CHEST_RULES_V162.md).

### O que não existe offline

Correio, guilda online, compras com dinheiro real e anúncios reais. A antiga 5ª aba da barra inferior (antes bloqueada) agora hospeda **Desafios e Conquistas**; o reviver é gratuito com botão único (sem anúncios nem gasto de gemas), as compras reais são recusadas e o correio fica oculto. O único acesso de rede opcional é a verificação silenciosa de novas versões em GitHub Releases a cada abertura do jogo (uma requisição pequena com timeout de 4 s; sem internet, falha em silêncio e não afeta nada).

---

## Como funciona

```mermaid
flowchart LR
    A[APK original 1.9.1] --> B[OfflineActivity<br/>Java + WebView único]
    B <-->|assets/ui/*.html<br/>16 idiomas| F[UI de Expansões<br/>Desafios · Loja · Backup · Configurações]
    B --> C[libkinjaoffline.so<br/>bridge nativo]
    C -->|confere prólogo e redireciona<br/>52 métodos IL2CPP| D[Código original do jogo]
    D -->|login, loja, combate,<br/>equipamento, heróis| C
    C <--> E[(Saves locais<br/>offline_save/*.json)]
```

- O APK original **não é reescrito em disco**. O empacotamento acrescenta a Activity, a biblioteca nativa, os assets de UI (`assets/ui/`) e os saves iniciais.
- Cada hook confere os 16 bytes do método antes de mexer. Se algo não bater, aquela função fica como no original e o jogo segue.
- Toda mudança de estado do jogo usa as APIs e os callbacks originais, na thread da Unity (`UnityMain`).
- Gastos e recompensas usam journal, gravação atômica e releitura. Um save existente nunca é substituído pelos seeds.

---

## Começar

| Quero… | Leia |
|---|---|
| Entender o estado atual, as regras e os hooks | [MAINTENANCE_GUIDE.md](MAINTENANCE_GUIDE.md) |
| Conhecer a expansão v2.3 (Desafios, Loja e Backup HTML) | [docs/testing/EXPANSION_V2_3.md](docs/testing/EXPANSION_V2_3.md) |
| Projetar novas telas no visual oficial do jogo | [docs/development/DESIGN_SYSTEM.md](docs/development/DESIGN_SYSTEM.md) e [galeria de sprites](docs/development/atlascommon_gallery.html) |
| Configurar a máquina | [docs/development/SETUP.md](docs/development/SETUP.md) |
| Gerar uma build para o celular | [docs/development/RELEASE.md](docs/development/RELEASE.md) |
| Rodar os testes | [tests/README.md](tests/README.md) |
| Ver o relatório de um sistema | [docs/testing/README.md](docs/testing/README.md) |
| Trabalhar com um agente de IA | [AGENTS.md](AGENTS.md) |

Gerar uma build normal:

```powershell
./tools/workspace/new-normal-build.ps1 -BuildId v2.4.18 -DryRun   # só conferências e testes
./tools/workspace/new-normal-build.ps1 -BuildId v2.4.18           # gera, confere e registra
```

Para atualizar no celular sem perder o progresso, instale por cima com o mesmo package (`com.habby.kinjarun.offline.audit1`) e o mesmo keystore de laboratório.

---

## Estrutura

| Pasta | Conteúdo |
|---|---|
| `offline/native/` | Bridge JNI/IL2CPP (`offline_bridge.cpp`), motor de Desafios (`challenges.h` / `challenges_runtime.h`) e regras em headers testáveis |
| `offline/java/` | `OfflineActivity` (`WebView` único, backup manual SAF e verificador de releases do GitHub) e `BackupStore` |
| `offline/assets/` | Saves iniciais de um perfil novo e `offline/assets/ui/` (telas HTML + sprites PNG das expansões) |
| `offline/build.ps1` | Empacotamento e assinatura ([contrato](offline/BUILDING.md)) |
| `tests/` | Testes de host (`BackupStoreTest`, `challenges_test` e 8 suites C++) e o runner único |
| `tools/` | Scripts de build, workspace e análise ([índice](tools/README.md)) |
| `docs/` | Setup, build, Design System, relatórios por sistema, decisões e histórico ([índice](docs/README.md)) |
| `analysis/` | Análise estática do APK ([índice](analysis/README.md)) |
| `project-atlas/` | Painel visual de exploração (`./project-atlas/open.ps1`) |
| `config/` | `local.example.json`; o `local.json` pessoal não é versionado |
| `build/`, `offline/build/` | Saídas geradas, fora do Git |

O checkout é autossuficiente: o APK original, o NDK, a toolchain, as extrações de análise e o keystore ficam dentro dele, fora do Git (ver [SETUP](docs/development/SETUP.md) e `./tools/workspace/check-workspace.ps1`). Mantenha uma cópia de `config/signing/` fora do computador.

---

## Limites

- Projeto de preservação, estudo e expansão offline de **uma versão específica** (1.9.1). Endereços e conclusões não valem para outras versões.
- Compilar não valida instalação nem jogo. Cada sistema tem o nível de evidência registrado no guia.
- Não há licença definida para materiais cuja titularidade não foi estabelecida.
