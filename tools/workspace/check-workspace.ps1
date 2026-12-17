<#
Confere se este checkout é autossuficiente: tudo o que o build, os testes e as análises usam
existe DENTRO do repositório (parte fora do Git, pelo .gitignore) e nada aponta para fora dele.

Uso: ./tools/workspace/check-workspace.ps1
Só lê arquivos e roda keytool -list (certificado público). Não imprime senha.
#>
$ErrorActionPreference = 'Stop'
$project = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../..'))
. (Join-Path $PSScriptRoot 'paths.ps1')
$paths = Get-KinjaWorkspacePaths -ProjectRoot $project
$expectedOriginalSha = '7953EB369BA9B8C814C4736DAC4A7E3AA116A5583837F6F12D795EA70C20595E'
$expectedCertSha = '7508ca8dd3ad4914f42b7d6dbd537c564a78925fb8f41b76a905324220a75b3f'
$failures = 0
function Check([bool]$ok, [string]$what, [string]$detail = '') {
    if ($ok) { Write-Host "   ok: $what" -ForegroundColor Green }
    else { Write-Host "   FALTA: $what $detail" -ForegroundColor Red; $script:failures++ }
}
function Inside([string]$path) {
    return $path -and ([IO.Path]::GetFullPath($path) + '\').StartsWith($project + '\', [StringComparison]::OrdinalIgnoreCase)
}
function Ignored([string]$path) {
    $relative = [IO.Path]::GetFullPath($path).Substring($project.Length + 1).Replace('\', '/')
    Push-Location $project
    try { git check-ignore -q -- $relative; return $LASTEXITCODE -eq 0 } finally { Pop-Location }
}

Write-Host "`n== Caminhos de config/local.json dentro do repositório" -ForegroundColor Cyan
foreach ($key in @('originalApk','ndkDirectory','toolchainDirectory','keystore','storePasswordFile','methodMap')) {
    Check (Inside $paths.$key) $key "aponta para fora do checkout: $($paths.$key)"
}

Write-Host "`n== Arquivos locais (fora do Git)" -ForegroundColor Cyan
$apkOk = Test-Path -LiteralPath $paths.originalApk -PathType Leaf
Check ($apkOk -and (Get-FileHash -LiteralPath $paths.originalApk -Algorithm SHA256).Hash -eq $expectedOriginalSha) 'APK original 1.9.1 (hash conferido)' $paths.originalApk
Check (Test-Path -LiteralPath (Join-Path $paths.ndkDirectory 'toolchains/llvm/prebuilt/windows-x86_64/bin/clang++.exe')) 'NDK r27d (clang++)' $paths.ndkDirectory
$toolPathsFile = Join-Path $paths.toolchainDirectory 'paths.json'
Check (Test-Path -LiteralPath $toolPathsFile) 'toolchain/paths.json' $toolPathsFile
if (Test-Path -LiteralPath $toolPathsFile) {
    $tools = Get-Content -LiteralPath $toolPathsFile -Raw | ConvertFrom-Json
    foreach ($tool in $tools.PSObject.Properties) {
        Check (Test-Path -LiteralPath (Join-Path $paths.toolchainDirectory $tool.Value)) "toolchain: $($tool.Name)" $tool.Value
    }
}
Check (Test-Path -LiteralPath $paths.methodMap -PathType Leaf) 'mapa de métodos (methodMap)' $paths.methodMap
Check (Test-Path -LiteralPath (Join-Path $project 'analysis/bundles/tables/clientdata.ht/150393219823674535_AccountLevelCfgCfgData.json')) 'tabelas 1.9.1 extraídas (analysis/bundles/tables)'
Check (Test-Path -LiteralPath (Join-Path $project 'analysis/il2cpp/dump.cs')) 'listagem IL2CPP (analysis/il2cpp/dump.cs)'
Check (Test-Path -LiteralPath (Join-Path $project 'tools/bundles/python-libs/UnityPy')) 'UnityPy (tools/bundles/python-libs)'

Write-Host "`n== Chave de laboratório" -ForegroundColor Cyan
$keyOk = (Test-Path -LiteralPath $paths.keystore -PathType Leaf) -and (Test-Path -LiteralPath $paths.storePasswordFile -PathType Leaf)
Check $keyOk 'keystore e arquivo de senha' "$($paths.keystore)"
if ($keyOk -and $tools) {
    $keytool = Join-Path $paths.toolchainDirectory $tools.keytool
    # keytool warns on stderr for JKS stores; Windows PowerShell 5.1 would turn that into an error.
    $previousPreference = $ErrorActionPreference
    $ErrorActionPreference = 'Continue'
    try { $listing = & $keytool -list -v -keystore $paths.keystore "-storepass:file" $paths.storePasswordFile 2>&1 | Out-String }
    finally { $ErrorActionPreference = $previousPreference }
    $digest = ([regex]::Match($listing, 'SHA256:\s*([0-9A-F:]{95})')).Groups[1].Value.Replace(':', '').ToLowerInvariant()
    Check ($digest -eq $expectedCertSha) 'certificado igual ao das builds normais' "($digest)"
}

Write-Host "`n== Nada disso vai para o Git" -ForegroundColor Cyan
foreach ($path in @($paths.originalApk, $paths.ndkDirectory, $paths.toolchainDirectory, $paths.keystore, $paths.storePasswordFile,
                    $paths.methodMap, (Join-Path $project 'config/local.json'), (Join-Path $project 'tools/bundles/python-libs'))) {
    if (Test-Path -LiteralPath $path) { Check (Ignored $path) ("ignorado: " + $path.Substring($project.Length + 1)) }
}

Write-Host ''
if ($failures) { throw "$failures item(ns) faltando: o checkout não é autossuficiente." }
Write-Host 'Checkout autossuficiente. Guarde uma cópia de config/signing/ fora do computador.' -ForegroundColor Green
