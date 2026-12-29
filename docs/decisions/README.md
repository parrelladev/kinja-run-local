# Decisões registradas (ADRs)

Registros curtos de decisões arquiteturais ou de produto. Decisões antigas não são apagadas quando o contexto muda: o status no topo indica se continuam vigentes ou se foram superadas.

| ADR | Assunto | Status |
|---|---|---|
| [0001-light-workspace](0001-light-workspace.md) | Checkout leve no Git e dependências pesadas fora do controle de versão | Parcialmente superada (desde 2026-12-17 as dependências ficam dentro do checkout, ignoradas pelo Git; não há mais acervo externo — ver [SETUP](../development/SETUP.md)) |
| [0002-first-hero-night](0002-first-hero-night.md) | Escolha do primeiro herói: habilidade desde o início, 3D na página e ícones do menu | Aplicada na `main` (v3.2.0) |
