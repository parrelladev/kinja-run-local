<div align="center">

<img src="docs/images/kinja-run-icon.png" alt="Ícone do Kinja Run" width="120">

# Kinja Run Offline

**O Kinja Run voltou: sem servidor, sem anúncios e com conteúdo novo.**

[**⬇️ Baixar a versão mais recente**](https://github.com/parrelladev/kinja-run-local/releases/latest) · [Novidades](docs/releases/v3.0.0.md) · [Grupo no Telegram](https://t.me/+qQOFTsU3Vyw0YWFh) · [Relatar um problema](https://github.com/parrelladev/kinja-run-local/issues)

Versão **v3.0.0** · Android · 16 idiomas · testado em celular e no BlueStacks

<img src="docs/images/readme/especiais.webp" alt="Quatro especiais Primordiais em ação: Chuva de Fogo, Era do Gelo, Noite Eterna e Ciclone de Ferro" width="820">

</div>

Quando os servidores do Kinja Run saíram do ar, o jogo ia acabar esquecido. Este projeto de fã trouxe a versão 1.9.1 de volta para rodar inteira no aparelho e, depois, passou a acrescentar modos, desafios e armas.

O combate, os heróis e a arte continuam sendo os do jogo original.

## O que há de novo

### ⚔️ Armas Primordiais

Um nível acima do Mítico +4. Junte uma arma Mítica +4 com três cópias Míticas dela, na tela **Criar**, e ela ganha fundo preto e dourado e um **especial próprio**. São oito armas e oito especiais, carregados por abates ou por um combo sem quebrar.

<p align="center"><img src="docs/images/readme/primordial.webp" alt="Armas Primordiais na bolsa e detalhes da Abate Cinzento" width="620"></p>

### 🎮 Eventos e Reinos Secretos

| Modo | Quando jogar |
|---|---|
| **Confronto Sushi de Baiacu** | 2 vezes por dia |
| **Boss Infinito** | terça, quinta, sábado e domingo, 2 vezes por dia |
| **Desafio Diário** | a partir do Capítulo 15 |
| **Reino Secreto** | 30 fases, com três estrelas cada |
| **Grande Reino Secreto** | 20 níveis, a partir do Capítulo 5 |

<p align="center"><img src="docs/images/readme/eventos.webp" alt="Telas de Eventos Diários e do Reino Secreto" width="620"></p>

### 🔥 Pactos, desafios e conquistas

- **Pactos:** cinco dificuldades opcionais, como jogar sem reviver ou receber o dobro de dano. Vença e ganhe até **+145%** de ouro e EXP.
- **Desafios:** três por dia, com um bônus para quem completa todos.
- **Conquistas:** 237 permanentes, todas com prêmio.

<p align="center"><img src="docs/images/readme/pactos-conquistas.webp" alt="Telas de Pactos e de Conquistas" width="620"></p>

### 🎁 Loja, pausa e muito mais

- **Loja nova**, com abertura de baús animada, chances visíveis e 60.000 de ouro grátis por dia.
- **Pausa** que mostra suas habilidades e os Pactos ativos.
- **Reviver grátis**, sem anúncio e sem gastar gemas.
- **Backup** do progresso em um arquivo, para guardar ou trocar de aparelho.
- **Pergaminhos garantidos** em toda vitória e recompensa mesmo ao perder para o chefe.

<p align="center">
<img src="docs/images/readme/loja.webp" alt="Loja nova e abertura de baú" width="410">
<img src="docs/images/readme/pausa-reviver.webp" alt="Telas de pausa e de reviver" width="410">
</p>

<sub>Algumas telas foram geradas a partir das páginas do jogo; o progresso e os saldos mostrados são exemplos.</sub>

## Como instalar

1. Baixe o arquivo `.apk` na [página de versões](https://github.com/parrelladev/kinja-run-local/releases/latest).
2. Abra o arquivo no Android e permita a instalação, se ele pedir.
3. Jogue. O app é separado do original e começa com um progresso novo.

**Já joga uma versão anterior?** Exporte seu progresso em **Backup → Exportar** e instale a nova por cima, sem desinstalar.

**Prefere sem as expansões?** A [v2.0.5](https://github.com/parrelladev/kinja-run-local/releases/tag/v2.0.5) é a última antes delas. A mais recente é a recomendada: está mais equilibrada. Para voltar de uma versão nova para a v2.0.5, é preciso desinstalar e começar de novo.

## Perguntas rápidas

<details>
<summary><b>Precisa de internet?</b></summary>

Não. O jogo só consulta o GitHub ao abrir, para avisar se há versão nova. Sem internet, tudo funciona igual.
</details>

<details>
<summary><b>O que não funciona?</b></summary>

Correio, guilda e compras com dinheiro real. Eles dependiam do servidor. Também não há anúncios.
</details>

<details>
<summary><b>Quais são as chances dos baús?</b></summary>

| Baú | Preço ×1 / ×10 | Divino | Épico | Raro | Bom | Itens |
|---|---|:---:|:---:|:---:|:---:|:---:|
| **Simples** | 1.000 / 9.000 ouro | — | — | 25% | 75% | — |
| **Equipamentos** | 250 / 2.200 gemas | 2% | 4,56% | 20,67% | 68,02% | 4,75% |
| **Armas** | 250 / 2.200 gemas | 2% | 4,94% | 21,67% | 71,39% | — |

Chaves também abrem os baús. Cada sorteio é independente, sem garantia mínima. [Regras completas](docs/testing/CHEST_RULES_V162.md).
</details>

<details>
<summary><b>Encontrei um problema. E agora?</b></summary>

Use **Configurações → Reportar Bug**, o [Telegram](https://t.me/+qQOFTsU3Vyw0YWFh) ou as [issues](https://github.com/parrelladev/kinja-run-local/issues). Modelo do aparelho, versão do Android e uma captura de tela ajudam muito. As traduções ainda não passaram por falantes nativos, então correções são bem-vindas.
</details>

## Para quem quer mexer no código

O APK original não é reescrito em disco. O empacotamento acrescenta uma biblioteca nativa, que responde no lugar do servidor, e as telas novas em HTML. O progresso fica salvo no aparelho.

```mermaid
flowchart LR
    A[Jogo original 1.9.1] <--> B[Biblioteca nativa<br/>no lugar do servidor]
    B <--> C[Telas novas<br/>em HTML]
    B <--> D[(Progresso salvo<br/>no aparelho)]
```

| Quero… | Comece por |
|---|---|
| Entender como tudo funciona | [Guia de manutenção](MAINTENANCE_GUIDE.md) |
| Preparar o computador | [Setup](docs/development/SETUP.md) |
| Gerar uma versão | [Builds](docs/development/RELEASE.md) |
| Rodar os testes | [Testes](tests/README.md) |
| Criar telas no visual do jogo | [Design System](docs/development/DESIGN_SYSTEM.md) |
| Ver o que foi testado em cada sistema | [Relatórios](docs/testing/README.md) |
| Trabalhar com um agente de IA | [AGENTS.md](AGENTS.md) |

<details>
<summary><b>Pastas do projeto</b></summary>

| Pasta | Conteúdo |
|---|---|
| `offline/` | Biblioteca nativa, Activity Android, telas e empacotamento |
| `tests/` | Testes automatizados |
| `tools/` | Scripts de build, workspace e análise |
| `docs/` | Guias, relatórios, notas de versão e histórico |
| `analysis/` | Análise estática do APK |
| `project-atlas/` | Painel visual para explorar o projeto |

O APK original, as ferramentas pesadas e a chave de assinatura ficam fora do Git.
</details>

## Créditos

Obrigado à equipe que criou o Kinja Run. O jogo, a arte e o conteúdo original pertencem aos seus respectivos donos.

Este é um projeto de fã, não oficial e sem ligação com a Habby, feito com engenharia reversa assistida por IA. O endereço de cada função vale só para a versão 1.9.1.
