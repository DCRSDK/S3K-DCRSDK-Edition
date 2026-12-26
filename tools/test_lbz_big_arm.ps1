param([string]$Compiler='gcc',[string]$RomPath='')
$ErrorActionPreference='Stop'
$project=Split-Path -Parent $PSScriptRoot
New-Item -ItemType Directory -Force (Join-Path $project 'build') | Out-Null
if($RomPath){$RomPath=(Resolve-Path -LiteralPath $RomPath).Path}
if ($Compiler -eq 'gcc' -and -not (Get-Command gcc -ErrorAction SilentlyContinue)) {$Compiler='C:/msys64/ucrt64/bin/gcc.exe'}
$sources=Get-ChildItem (Join-Path $project 'src') -Filter '*.c' | Where-Object Name -ne 'main.c' | Sort-Object Name | ForEach-Object FullName
$output=Join-Path $project 'build/lbz-big-arm-test.exe'
# The source list no longer fits in a Windows command line (32767 characters),
# so GCC reads it from a response file.
$sourceList = Join-Path $project 'build/lbz-big-arm-test.rsp'
$sources | ForEach-Object { '"{0}"' -f ($_ -replace '\\', '/') } | Set-Content -LiteralPath $sourceList -Encoding Default
& $Compiler -std=c11 -O0 -Wall -Wextra -Werror -I (Join-Path $project 'include') "@$sourceList" (Join-Path $project 'tests/lbz_big_arm_test.c') -lm -o $output
if($LASTEXITCODE -ne 0){exit $LASTEXITCODE}
$rom=if($RomPath){(Resolve-Path -LiteralPath $RomPath).Path}else{Join-Path (Split-Path -Parent $project) 'Sonic & Knuckles + Sonic The Hedgehog 3 (USA) (Lock-on Combination).md'}
& $output $rom
exit $LASTEXITCODE
