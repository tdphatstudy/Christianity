$ErrorActionPreference = 'Stop'
$application = Join-Path $PSScriptRoot 'dist/Lumen/Lumen.exe'
if (-not (Test-Path -LiteralPath $application)) {
    throw 'The current Lumen package is missing. Build and package it with scripts/package-windows.ps1.'
}
Start-Process -FilePath $application -WorkingDirectory (Split-Path $application -Parent)
