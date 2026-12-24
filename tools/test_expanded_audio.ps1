param([string]$Compiler='gcc',[string]$RomPath='')
$ErrorActionPreference='Stop'
if ($Compiler -eq 'gcc' -and -not (Get-Command gcc -ErrorAction SilentlyContinue)) {$Compiler='C:/msys64/ucrt64/bin/gcc.exe'}
$project=Split-Path -Parent $PSScriptRoot
New-Item -ItemType Directory -Force (Join-Path $project 'build') | Out-Null
if($RomPath){$RomPath=(Resolve-Path -LiteralPath $RomPath).Path}
$sourceNames='core.c','origins_assets.c','kosinski.c','smps.c','ym2612.c','psg.c','audio_mix.c','host_audio.c'
$sources=$sourceNames | ForEach-Object {Join-Path $project "src/$_"}
$output=Join-Path $project 'build/expanded-audio-test.exe'
& $Compiler -std=c11 -O2 -Wall -Wextra -Werror -I (Join-Path $project 'include') @sources (Join-Path $project 'tests/expanded_audio_test.c') -lm -o $output
if($LASTEXITCODE -ne 0){exit $LASTEXITCODE}
$rom=if($RomPath){(Resolve-Path -LiteralPath $RomPath).Path}else{Join-Path (Split-Path -Parent $project) 'Sonic & Knuckles + Sonic The Hedgehog 3 (USA) (Lock-on Combination).md'}
& $output $rom
exit $LASTEXITCODE
