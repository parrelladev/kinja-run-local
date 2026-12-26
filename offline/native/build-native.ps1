param(
    [string]$NdkDirectory,
    [switch]$DiagnosticNoWorker,
    [switch]$QaMaxProfile,
    [switch]$QaFusionRepeats,
    [switch]$QaHeroCombat,
    [switch]$PrimordialFast,
    [switch]$PrimordialArena,
    [switch]$ExtraHeroesOff,
    [switch]$QaChannel
)
$ErrorActionPreference = 'Stop'
$offlineNativeRoot = $PSScriptRoot
$offlineProjectRoot = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../..'))
. (Join-Path $offlineProjectRoot 'tools/workspace/paths.ps1')
if (-not $NdkDirectory) { $NdkDirectory = (Get-KinjaWorkspacePaths -ProjectRoot $offlineProjectRoot).ndkDirectory }
$offlineBuildRoot = Join-Path (Split-Path -Parent $offlineNativeRoot) 'build\arm64-v8a'
$offlineCompiler = Join-Path $NdkDirectory 'toolchains\llvm\prebuilt\windows-x86_64\bin\aarch64-linux-android23-clang++.cmd'
if (-not (Test-Path -LiteralPath $offlineCompiler -PathType Leaf)) {
    throw "Android ARM64 compiler unavailable: $offlineCompiler"
}
New-Item -ItemType Directory -Path $offlineBuildRoot -Force | Out-Null
$offlineSource = Join-Path $offlineNativeRoot 'offline_bridge.cpp'
$offlineOutput = Join-Path $offlineBuildRoot 'libkinjaoffline.so'
if ($QaHeroCombat) { $offlineOutput = Join-Path $offlineBuildRoot 'libkinjaoffline-qa-heroes.so' }
$offlineExtraFlags = @()
if ($PrimordialFast) {  # local QA only: short charge, tough enemies, extra log
    $offlineOutput = Join-Path $offlineBuildRoot 'libkinjaoffline-primordial-fast.so'
    $offlineExtraFlags += '-DKINJA_OFFLINE_PRIMORDIAL_FAST=1'
}
if ($PrimordialArena) {  # local QA only: enemies that do not die, special always ready, weapon switch
    if ($PrimordialFast) { throw 'Choose PrimordialFast or PrimordialArena' }
    $offlineOutput = Join-Path $offlineBuildRoot 'libkinjaoffline-primordial-arena.so'
    $offlineExtraFlags += '-DKINJA_OFFLINE_PRIMORDIAL_ARENA=1'
}
if ($ExtraHeroesOff) {  # local QA only: the session a player would get if the data of the new heroes failed to load
    $offlineOutput = Join-Path $offlineBuildRoot 'libkinjaoffline-extra-heroes-off.so'
    $offlineExtraFlags += '-DKINJA_OFFLINE_EXTRA_HEROES_OFF=1'
}
if ($QaChannel) {  # test copies only: commands from tools/qa/kinja_qa.py. The name is what build.ps1 checks, so it comes last.
    $offlineOutput = $offlineOutput -replace '\.so$', '-qa-channel.so'
    $offlineExtraFlags += '-DKINJA_OFFLINE_QA_CHANNEL=1'
}
if ($DiagnosticNoWorker) { $offlineExtraFlags += '-DKINJA_OFFLINE_DIAGNOSTIC_NO_WORKER=1' }
if ($QaMaxProfile) { $offlineExtraFlags += '-DKINJA_OFFLINE_QA_MAX_PROFILE=1' }
if ($QaFusionRepeats) { $offlineExtraFlags += '-DKINJA_OFFLINE_QA_FUSION_REPEATS=1' }
if ($QaHeroCombat) { $offlineExtraFlags += '-DKINJA_OFFLINE_QA_HERO_COMBAT=1' }
& $offlineCompiler -std=c++17 -O2 -Wall -Wextra -fPIC -shared -static-libstdc++ '-Wl,-z,max-page-size=16384' @offlineExtraFlags $offlineSource -o $offlineOutput -llog -landroid -ldl
if ($LASTEXITCODE -ne 0) { throw "Native compilation failed with code $LASTEXITCODE" }
Get-FileHash -LiteralPath $offlineOutput -Algorithm SHA256
