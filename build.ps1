# DataForge Windows Build & Test Script
$ErrorActionPreference = "Stop"

if (-not (Test-Path "bin")) {
    New-Item -ItemType Directory -Path "bin" | Out-Null
}

Write-Host "[1/3] Compiling DataForge CLI (Zero-STL C++17)..." -ForegroundColor Cyan
g++ -std=c++17 -O2 -Wall -Wextra -Isrc src/main.cpp -o bin/dataforge.exe

Write-Host "[2/3] Compiling Unit & Integration Test Suite..." -ForegroundColor Cyan
g++ -std=c++17 -O2 -Wall -Wextra -Isrc tests/test_dataforge.cpp -o bin/test_dataforge.exe

Write-Host "[3/3] Running All Unit & Integration Tests..." -ForegroundColor Green
& .\bin\test_dataforge.exe

Write-Host "`nBuild & tests completed successfully!" -ForegroundColor Green
Write-Host "Run '.\bin\dataforge.exe' for interactive mode or '.\bin\dataforge.exe --demo' for automated viva demo."

