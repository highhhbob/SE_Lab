# Build Windows portable package: dist/HeZhang/HeZhang.exe
# Usage: powershell -ExecutionPolicy Bypass -File build_portable.ps1
$ErrorActionPreference = "Stop"

$client = $PSScriptRoot
$code = Split-Path $client -Parent
$server = Join-Path $code "build\ledger_server.exe"

Write-Host "[1/4] Build C++ server"
cmake -S $code -B (Join-Path $code "build") -G Ninja -DCMAKE_BUILD_TYPE=Release | Out-Host
cmake --build (Join-Path $code "build") | Out-Host

Write-Host "[2/4] Copy server"
Copy-Item $server (Join-Path $client "ledger_server.exe") -Force

Write-Host "[3/4] PyInstaller package"
Push-Location $client
python -m PyInstaller --noconfirm --clean --windowed --name HeZhang --onedir `
    --paths ledger_ui `
    --hidden-import app --hidden-import pages --hidden-import theme --hidden-import api `
    --add-binary "ledger_server.exe;." `
    launcher.py
Pop-Location

Write-Host "[4/4] Finalize output"
python (Join-Path $client "postbuild.py")

Write-Host "Done."
