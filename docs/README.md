# Documentação

| Pasta | O que tem | Quando ler |
|---|---|---|
| [`../MAINTENANCE_GUIDE.md`](../MAINTENANCE_GUIDE.md) | Estado atual do projeto inteiro | Sempre, antes de qualquer mudança |
| [`development/`](development/) | [DLC_NIVEL_PRETO.md](development/DLC_NIVEL_PRETO.md) (estudo do nível Primordial; o que foi feito está em [PRIMORDIAL](testing/PRIMORDIAL.md)), [PLAYER_PROFILE.md](development/PLAYER_PROFILE.md) (desenho do perfil do jogador), [HERO_3D_PAGES.md](development/HERO_3D_PAGES.md) (personagens do jogo em 3D numa página HTML: como foi feito e como repetir), [LOADING_SCREEN.md](development/LOADING_SCREEN.md) (trocar a imagem da tela de carregamento), [SETUP.md](development/SETUP.md) (dependências locais e `config/local.json`), [RELEASE.md](development/RELEASE.md) (passo a passo de uma build normal), [DESIGN_SYSTEM.md](development/DESIGN_SYSTEM.md) (sistema visual oficial das interfaces HTML/WebView do projeto), [NEW_HERO.md](development/NEW_HERO.md) (como criar um herói), [QA_CHANNEL.md](development/QA_CHANNEL.md) (testar o jogo por comandos), [NEXT_STEPS.md](development/NEXT_STEPS.md) (o que está combinado e as ideias em aberto), [PRIMORDIAL_BALANCE.md](development/PRIMORDIAL_BALANCE.md) e [PRIMORDIAL_ANIMATIONS.md](development/PRIMORDIAL_ANIMATIONS.md) (números e animações dos especiais Celestiais) e `build-history.json` (todo BuildId já usado, com package e hashes) | Ao configurar a máquina, projetar UI nova ou gerar uma build |
| [`testing/`](testing/) | Um relatório por sistema ou build: contrato, testes, evidência e limites. Índice em [testing/README.md](testing/README.md) | Ao mexer num sistema |
| [`releases/`](releases/) | Texto das notas publicadas no GitHub Releases, um arquivo por versão (ex.: [v3.2.0](releases/v3.2.0.md)) | Ao publicar uma versão |
| [`decisions/`](decisions/) | Decisões registradas (ADRs): organização do projeto e escolhas do jogo. Índice em [decisions/README.md](decisions/README.md) | Ao questionar a organização |
| [`history/`](history/) | Registros que não descrevem mais o estado atual: diário de builds, [builds normais anteriores](history/NORMAL_BUILDS.md), auditoria funcional, README antigo do bridge, investigação inicial e a migração para este checkout | Só para a causa, a evidência ou o RVA de uma mudança antiga |

Relatórios de análise estática do APK (metadata, bundles, código nativo) ficam em [`../analysis/`](../analysis/README.md).

## Convenções

- **A documentação do repositório é a fonte da verdade.** Memórias de assistentes de IA, quando existirem, são cópia de apoio: toda decisão que muda o projeto precisa estar aqui.
- **Estado atual** vai no guia, na linha do sistema. Não criar seção datada nem "Atualização vNN" no guia.
- **Detalhe de uma mudança** vai num relatório `docs/testing/<SISTEMA>_V<NNN>.md` e na mensagem de commit. Quando um relatório for superado, marcar no topo "Registro histórico, substituído por …" e atualizar o índice de `testing/`.
- **Nível de evidência** sempre explícito: estática, log, tela ou gameplay. Compilar não valida instalação nem jogo.
- Português do Brasil em textos novos. Arquivos antigos em inglês ficam como estão.
- Depois de mover ou renomear documentos: `python tools/workspace/check-doc-links.py`.
