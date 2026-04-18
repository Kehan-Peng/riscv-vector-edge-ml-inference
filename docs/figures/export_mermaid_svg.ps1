$ErrorActionPreference = "Stop"

$repoRoot = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$srcDir   = Join-Path $PSScriptRoot "mermaid"
$outDir   = Join-Path $PSScriptRoot "svg"

New-Item -ItemType Directory -Force -Path $outDir | Out-Null

$figures = @(
    "figure1_system_architecture",
    "figure2_custom0_bit_layout",
    "figure3_custom1_bit_layout",
    "figure4_matrix_state_diagram",
    "figure5_matrix_mac_dataflow",
    "figure6_validation_stack"
)

foreach ($name in $figures) {
    $inFile  = Join-Path $srcDir "$name.mmd"
    $outFile = Join-Path $outDir "$name.svg"
    Write-Host "Exporting $inFile -> $outFile"
    npx -y @mermaid-js/mermaid-cli@10.9.1 -i $inFile -o $outFile -b transparent
}

Write-Host "Mermaid SVG export completed."
