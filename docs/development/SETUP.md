# Setup do workspace leve

## Dependências locais explícitas

Copie `config/local.example.json` para `config/local.json` e preencha caminhos. Caminhos relativos são resolvidos na raiz do checkout. A configuração pessoal é ignorada pelo Git; não contém senha em texto, somente o caminho do arquivo privado existente. O helper `tools/workspace/paths.ps1` apenas resolve caminhos, sem ler a chave/senha.

| Chave | Uso |
|---|---|
| `originalApk` | Artefato 1.9.1, conferido por SHA256 antes de empacotar |
| `ndkDirectory` | NDK ARM64 utilizado pelo build nativo |
| `toolchainDirectory` | JDK/SDK/D8/zipalign/apksigner/ADB existentes, com `paths.json` |
| `keystore`, `storePasswordFile` | Caminhos privados de assinatura (padrão `config/signing/`, ignorado pelo Git); preservar identidade das instalações existentes. Perder a chave obriga a desinstalar o jogo e restaurar pelo Backup. |
| `methodMap` | Índice recuperado (`analysis/native/game-method-map.json`); Atlas funciona sem ele e declara a ausência |

### Checkout autossuficiente

Desde 2026-12-17 tudo o que o build, os testes e as análises usam fica **dentro deste checkout**, nos caminhos padrão acima; o acervo antigo `D:\Programacao\kinja-run` não é mais usado e o conceito `archiveRoot` foi removido dos scripts. Ficam fora do Git (`.gitignore`):

| Local | Conteúdo | Tamanho aprox. |
|---|---|---|
| `kinja-run-1-9-1.apk` | APK original 1.9.1 (SHA-256 `7953EB36…`) | 355 MB |
| `tools/android/native-toolchain/` | NDK r27d | 2,9 GB |
| `tools/android/toolchain/` | JDK 17, build-tools (apksigner, zipalign, D8), platform-tools (ADB), `paths.json` | 1 GB |
| `config/signing/` | keystore de laboratório e arquivo de senha | poucos KB |
| `config/local.json` | caminhos locais (todos relativos ao checkout) | — |
| `analysis/**` (exceto `.md`) | extrações: tabelas 1.9.1, `il2cpp/dump.cs`, `native/game-method-map.json`, bundles | 1,3 GB |
| `tools/bundles/python-libs/`, `tools/native/python-libs/` | UnityPy e dependências | 110 MB |
| `tools/native/` (`Cpp2IL*.exe`, `Il2CppDumper/`, `bundle-cache/`, `downloads/`) | ferramentas de análise de terceiros | 45 MB |

Confira a qualquer momento com:

```powershell
./tools/workspace/check-workspace.ps1
```

Ele exige que todo caminho de `config/local.json` esteja dentro do checkout, confere o hash do APK original, a presença do NDK, da toolchain, das extrações e do UnityPy, o certificado da chave (igual ao das builds normais) e que nada disso esteja rastreado pelo Git. Verificado com o acervo antigo renomeado (fora de alcance): conferidor, `build-native.ps1`, testes de host, gerador do Save God Mod e UnityPy funcionaram.

**Backup:** o Git não guarda esses arquivos. Copie a pasta do checkout inteira (ou ao menos `config/signing/`, o APK original e `config/local.json`) para outro disco ou nuvem. Perder `config/signing/` obriga todos os jogadores a desinstalar e restaurar pelo Backup.

Os scripts usam Python 3 e **Windows PowerShell 5.1** (o PowerShell 7 não está instalado nesta máquina; os scripts funcionam nos dois). Não há compilador C++ de host: os testes C++ são compilados com o clang do NDK e executados só com `-Serial` no emulador (ver [tests/README.md](../../tests/README.md)). Scripts `.ps1` com texto acentuado precisam ser salvos em UTF-8 **com BOM**, senão o 5.1 lê como ANSI. Scripts de análise em `tools/metadata`, `tools/bundles` e `tools/native` são históricos (ver [tools/README.md](../../tools/README.md)): não executá-los só para preencher pastas vazias ou refazer trabalho já realizado.

## Comandos

```powershell
# Fonte ARM64, sem opções de QA
./offline/native/build-native.ps1

# Contrato do wrapper, diretório de saída deve ser novo
./offline/prepare_wrapper.ps1 -OutputDirectory ./build/wrapper-check-novo

# Atlas; não executa engenharia reversa
python project-atlas/build_inventory.py
```

Para gerar a build normal, siga [RELEASE.md](RELEASE.md). Empacotamento manual usa `offline/build.ps1 -BuildId <novo> -PackageName <package-alvo> -NativeLibrary ./offline/build/arm64-v8a/libkinjaoffline.so -PackageApk`. O package default histórico do script não identifica automaticamente seu alvo: informe explicitamente. Saídas são criadas no checkout novo; original e toolchain são lidos dos caminhos configurados. O script de assinatura não instala o APK.

Hash esperado do APK original: `7953eb369ba9b8c814c4736dac4a7e3aa116a5583837f6f12d795ea70c20595e`. O guard original permanece no empacotamento.

## Git e painel

`git status --short --untracked-files=all` mostra material candidato a versionamento. `.gitignore` exclui APKs, chave/senha, toolchains, bibliotecas, saídas, índice gerado e configuração pessoal. Não executar `git add -f` para contornar essas regras. Antes de publicação, revisar o diff e a titularidade do que será publicado.

O Atlas indexa o checkout e identifica referências centrais que só existem no acervo externo. Métodos do índice recuperado podem ser consultados sem copiar o índice-fonte para cá. `inventory.js`/`inventory.json` são gerados locais e podem conter caminhos absolutos; não são publicados automaticamente. Sem configuração/índice externo, os sistemas, arquivos de fonte, documentos e hooks continuam navegáveis; referências ausentes são declaradas.

O empacotamento também recusa BuildIds já presentes em `archiveRoot/build`, além das saídas locais. A pasta nova não reinicia o histórico de versões.

## Limpeza após concluir testes

Manter somente o APK normal atual e seu relatório de assinatura em `build`, conforme preferência do usuário. Após documentar a validação e encerrar os testes da versão:

```powershell
./tools/workspace/clean-builds.ps1 -KeepBuildId <build-normal-atual> -WhatIf
./tools/workspace/clean-builds.ps1 -KeepBuildId <build-normal-atual>
```

Nas próximas versões, informar o novo BuildId normal. A limpeza remove os outros APKs, unsigned, intermediários e evidências brutas locais; não usar no meio de uma investigação que ainda precisa desses arquivos. Mantém as identidades pequenas em `docs/development/build-history.json`, consultado pelo empacotamento para não reutilizar IDs apagados. Não remove acervo externo, dependências, credenciais ou saves Android. O script recusa links/arquivos desconhecidos e confere o hash do APK mantido. Relatórios versionados continuam como síntese histórica, mesmo quando seus logs/capturas antigos já foram removidos.
