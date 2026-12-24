# Builds the Windows frontend with MSYS2/MinGW GCC (or any GCC on PATH).
param([string]$Compiler = 'gcc', [string]$OutputPath = '', [string]$ResourceCompiler = '')
$ErrorActionPreference = 'Stop'
if ($Compiler -eq 'gcc' -and -not (Get-Command gcc -ErrorAction SilentlyContinue) -and (Test-Path 'C:/msys64/ucrt64/bin/gcc.exe')) {
    $Compiler = 'C:/msys64/ucrt64/bin/gcc.exe'
}
$project = Split-Path -Parent $PSScriptRoot
$sources = Get-ChildItem -LiteralPath (Join-Path $project 'src') -Filter '*.c' | Where-Object Name -ne 'main.c' | Sort-Object Name | ForEach-Object FullName
$sources += Join-Path $project 'platform/win32/s3k_win32.c'
# TONGARA-EXTRAS: pads by the controller database (DCRSDK_FIX_SEGA_PADS)
$sources += Join-Path $project 'platform/win32/dcrsdk_pads.c'
$sources += Get-ChildItem -LiteralPath (Join-Path $project 'host/pads') -Filter '*.c' | Sort-Object Name | ForEach-Object FullName
New-Item -ItemType Directory -Force (Join-Path $project 'build') | Out-Null
if (-not $OutputPath) { $OutputPath = Join-Path $project 'build/s3k-win32.exe' }
if (-not $ResourceCompiler) {
    $compilerCommand = Get-Command $Compiler -ErrorAction Stop
    $compilerDirectory = Split-Path -Parent $compilerCommand.Source
    $resourceName = [IO.Path]::GetFileName($compilerCommand.Source) -replace 'gcc(?=\.exe$|$)', 'windres'
    $ResourceCompiler = Join-Path $compilerDirectory $resourceName
    if (-not (Test-Path -LiteralPath $ResourceCompiler)) { $ResourceCompiler = 'windres' }
}
$resources = Join-Path $project 'platform/win32'
$resourceObject = Join-Path $project 'build/dcrsdk-icon.o'
& $ResourceCompiler -I $resources -i (Join-Path $resources 'dcrsdk.rc') -o $resourceObject -O coff
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& $Compiler -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -I (Join-Path $project 'include') -I (Join-Path $project 'host/pads') @sources $resourceObject -lgdi32 -luser32 -lwinmm -ldinput8 -ldxguid -lhid -mwindows -o $OutputPath
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
Write-Host "Built $OutputPath"
$mapping = Join-Path $project 'build/gamepad.ini'
if (-not (Test-Path -LiteralPath $mapping)) {
    Copy-Item -LiteralPath (Join-Path $project 'platform/win32/gamepad.ini') -Destination $mapping
}
