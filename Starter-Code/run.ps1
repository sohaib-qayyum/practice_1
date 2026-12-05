# ============================================================
#  run.ps1  -  compiles (if needed) and starts the game
#
#  Usage (from PowerShell):
#      .\run.ps1
#
#  Press Escape inside the game window to quit.
# ============================================================

$ErrorActionPreference = "Stop"

$exe = Join-Path $PSScriptRoot "game.exe"
$src = Join-Path $PSScriptRoot "game.cpp"

if (-not (Test-Path $exe) -or (Get-Item $src).LastWriteTime -gt (Get-Item $exe).LastWriteTime) {
    & (Join-Path $PSScriptRoot "build.ps1")
}

Write-Host "Starting Rush Hour ..." -ForegroundColor Cyan
Start-Process -FilePath $exe -WorkingDirectory $PSScriptRoot
