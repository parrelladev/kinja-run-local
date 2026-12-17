# Validate a .kinjabak with the production BackupStore.decode (host Java from the workspace toolchain).
param([Parameter(Mandatory=$true)][string]$Backup)
$ErrorActionPreference = 'Stop'
$kinjaProject = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../..'))
. (Join-Path $kinjaProject 'tools/workspace/paths.ps1')
$kinjaToolchain = (Get-KinjaWorkspacePaths -ProjectRoot $kinjaProject).toolchainDirectory
$kinjaToolPaths = Get-Content -LiteralPath (Join-Path $kinjaToolchain 'paths.json') -Raw | ConvertFrom-Json
$kinjaJava = Join-Path $kinjaToolchain $kinjaToolPaths.java
$kinjaJavac = Join-Path (Split-Path -Parent $kinjaJava) 'javac.exe'
$kinjaClasses = Join-Path ([IO.Path]::GetTempPath()) ('kinja-validate-' + [Guid]::NewGuid().ToString('N'))
try {
    & $kinjaJavac --release 8 -encoding UTF-8 -d $kinjaClasses (Join-Path $kinjaProject 'offline/java/local/kinja/BackupStore.java') (Join-Path $kinjaProject 'offline/java/local/kinja/BackupCatalog.java') (Join-Path $PSScriptRoot 'ValidateBackup.java')
    if ($LASTEXITCODE -ne 0) { throw 'Validator compilation failed' }
    & $kinjaJava -cp $kinjaClasses local.kinja.ValidateBackup ([IO.Path]::GetFullPath($Backup))
    if ($LASTEXITCODE -ne 0) { throw 'Backup rejected by BackupStore.decode' }
} finally { Remove-Item -Recurse -Force -LiteralPath $kinjaClasses -ErrorAction SilentlyContinue }
