param([string]$Compiler='gcc',[string]$Archiver='ar',[string]$RomPath='')
$ErrorActionPreference='Stop'
$project=Split-Path -Parent $PSScriptRoot
New-Item -ItemType Directory -Force (Join-Path $project 'build') | Out-Null
if($RomPath){$RomPath=(Resolve-Path -LiteralPath $RomPath).Path}
if ($Compiler -eq 'gcc' -and -not (Get-Command gcc -ErrorAction SilentlyContinue)) {$Compiler='C:/msys64/ucrt64/bin/gcc.exe'}
if ($Archiver -eq 'ar' -and -not (Get-Command ar -ErrorAction SilentlyContinue)) {$Archiver='C:/msys64/ucrt64/bin/ar.exe'}
$sources=Get-ChildItem (Join-Path $project 'src') -Filter '*.c' | Where-Object Name -ne 'main.c' | Sort-Object Name
$objects=Join-Path $project 'build/setpiece-test-objects'
New-Item -ItemType Directory -Force $objects | Out-Null
Push-Location $objects
try {
    # The source list no longer fits in a Windows command line (32767 characters),
    # so GCC reads it from a response file.
    $sourceList = Join-Path $project 'build/setpiece-test.rsp'
    $sources.FullName | ForEach-Object { '"{0}"' -f ($_ -replace '\\', '/') } | Set-Content -LiteralPath $sourceList -Encoding Default
    & $Compiler -std=c11 -O0 -Wall -Wextra -Werror -I (Join-Path $project 'include') -c "@$sourceList"
    if($LASTEXITCODE -ne 0){exit $LASTEXITCODE}
    $library=Join-Path $objects 's3k-test.a'
    & $Archiver rcs $library @($sources | ForEach-Object {$_.BaseName+'.o'})
    if($LASTEXITCODE -ne 0){exit $LASTEXITCODE}
    # Write generated menu previews under this checkout's ignored build directory.
    Set-Location $project
    $rom=if($RomPath){(Resolve-Path -LiteralPath $RomPath).Path}else{Join-Path (Split-Path -Parent $project) 'Sonic & Knuckles + Sonic The Hedgehog 3 (USA) (Lock-on Combination).md'}
    foreach($test in 'setpiece_fixes','origins_peelout','lbz_big_arm','eggrobo') {
        $output=Join-Path $project "build/$test-test.exe"
        & $Compiler -std=c11 -O0 -Wall -Wextra -Werror -I (Join-Path $project 'include') (Join-Path $project "tests/${test}_test.c") $library -lm -o $output
        if($LASTEXITCODE -ne 0){exit $LASTEXITCODE}
        & $output $rom
        if($LASTEXITCODE -ne 0){exit $LASTEXITCODE}
    }
} finally {Pop-Location}
