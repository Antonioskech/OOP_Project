$ErrorActionPreference = "Stop"

$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$toolBin = Join-Path $root "tools\w64devkit\bin"

if (-not (Test-Path (Join-Path $toolBin "g++.exe"))) {
    throw "Local compiler not found at tools\w64devkit\bin. Ask Codex to run the setup step again."
}

$env:Path = "$toolBin;$env:Path"

cmake -S $root -B (Join-Path $root "build") -G Ninja
cmake --build (Join-Path $root "build")
