param([string]$Compiler = 'gcc')
$ErrorActionPreference = 'Stop'
if ($Compiler -eq 'gcc' -and -not (Get-Command gcc -ErrorAction SilentlyContinue) -and (Test-Path 'C:/msys64/ucrt64/bin/gcc.exe')) {
    $Compiler = 'C:/msys64/ucrt64/bin/gcc.exe'
}
$project = Split-Path $PSScriptRoot -Parent
$destination = Join-Path $project 'build'
New-Item -ItemType Directory -Force -Path $destination | Out-Null
$sources = Get-ChildItem -LiteralPath (Join-Path $project 'src') -Filter '*.c' | Sort-Object Name | ForEach-Object FullName
& $Compiler -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror "-I$project/include" @sources -o (Join-Path $destination 's3k-inspect.exe')
if ($LASTEXITCODE -ne 0) { throw 'C build failed' }
Write-Output (Join-Path $destination 's3k-inspect.exe')
