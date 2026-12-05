# ============================================================
#  build.ps1  -  builds the Rush Hour starter code on Windows
#
#  Uses the portable MSYS2 / MinGW-w64 (UCRT64) toolchain that
#  lives in  <workspace>\.tools\msys64  - nothing is installed
#  system-wide and no admin rights are needed.
#
#  Usage (from PowerShell):
#      .\build.ps1
# ============================================================

$ErrorActionPreference = "Stop"

$toolchain = Join-Path (Split-Path $PSScriptRoot -Parent) ".tools\msys64\ucrt64\bin"
if (-not (Test-Path (Join-Path $toolchain "g++.exe"))) {
    throw "MinGW-w64 toolchain not found in '$toolchain'."
}

$env:PATH = "$toolchain;$env:PATH"
Set-Location $PSScriptRoot

Write-Host "Compiling game.cpp + util.cpp ..." -ForegroundColor Cyan

# -DFREEGLUT_STATIC + -static  ->  one self-contained game.exe, no DLLs needed
# -Wno-...                     ->  silence warning noise coming from CImg.h
# The compile runs through cmd.exe so that compiler warnings on stderr do
# not trip PowerShell's "Stop" error handling.
$cmd = 'g++ -g3 -Wall -fmessage-length=0 -Wno-class-memaccess ' + `
       '-Wno-misleading-indentation -Wno-char-subscripts ' + `
       '-DFREEGLUT_STATIC -static ' + `
       'game.cpp util.cpp -o game.exe ' + `
       '-lfreeglut -lopengl32 -lglu32 -lgdi32 -lwinmm -luser32 2>&1'

cmd /c $cmd

if ($LASTEXITCODE -ne 0) {
    throw "Build failed (g++ exit code $LASTEXITCODE)."
}

Write-Host "Built game.exe" -ForegroundColor Green
