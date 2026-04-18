$ErrorActionPreference = "Stop"

$repoRoot = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)

& (Join-Path $PSScriptRoot "export_mermaid_svg.ps1")

$winPyScript = Join-Path $PSScriptRoot "render_matplotlib_figures.py"
$wslPyScript = (wsl.exe wslpath -a ($winPyScript -replace '\\','/')).Trim()

Write-Host "Exporting matplotlib SVG figures via Python..."
wsl.exe bash -lc "python3 '$wslPyScript'"

Write-Host "All figure assets regenerated."
