$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$web = Join-Path $root 'web-experience'
$clang = (Get-Command clang.exe -ErrorAction Stop).Source
$include = Join-Path $root 'shared-core\include'
$core = Join-Path $root 'shared-core\src\pavi_ecu_shared_core.c'
$bridge = Join-Path $web 'src\pavi_ecu_experience_wasm.c'
$output = Join-Path $web 'dist\pavi_ecu_experience.wasm'
$clangArgs = @(
    '--target=wasm32', '-std=c99', '-O2', '-nostdlib', "-I$include",
    $core, $bridge, '-Wl,--no-entry', '-Wl,--strip-all',
    '-Wl,--export-memory', '-Wl,--initial-memory=131072',
    '-Wl,--max-memory=131072', '-o', $output
)
& $clang @clangArgs
if ($LASTEXITCODE -ne 0) { throw "clang failed with exit $LASTEXITCODE" }
Write-Output "OUTPUT=$output"
Get-FileHash -LiteralPath $output -Algorithm SHA256 | Format-List
