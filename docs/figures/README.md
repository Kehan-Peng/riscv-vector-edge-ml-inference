# Figure Asset Workflow

This directory externalizes the report figures so that the paper can embed stable SVG assets instead of inline Mermaid code.

## Directory layout

```text
docs/figures/
├─ mermaid/                  # Mermaid source files (.mmd) for Figures 1-6
├─ svg/                      # Exported SVG assets embedded by RISCV_Report.md
├─ export_all_figures.ps1    # One-shot export helper
├─ export_mermaid_svg.ps1    # Mermaid -> SVG export helper
└─ render_matplotlib_figures.py
```

## Exporting all figures

From the repository root:

```powershell
powershell -ExecutionPolicy Bypass -File docs/figures/export_all_figures.ps1
```

This performs two steps:

1. exports all Mermaid `.mmd` sources in `docs/figures/mermaid/` to `docs/figures/svg/`;
2. runs the Python/matplotlib script to regenerate Figures 7 and 8 as SVG.

## Mermaid export only

If Node.js is available, the Mermaid figures can be exported with:

```powershell
powershell -ExecutionPolicy Bypass -File docs/figures/export_mermaid_svg.ps1
```

This uses Mermaid CLI via:

```powershell
npx -y @mermaid-js/mermaid-cli@10.9.1
```

## Matplotlib export only

If Python 3 with matplotlib is available:

```bash
python3 docs/figures/render_matplotlib_figures.py
```

The script writes:

- `docs/figures/svg/figure7_cycle_comparison.svg`
- `docs/figures/svg/figure8_tile_breakdown.svg`

## Embedded assets in the report

`docs/RISCV_Report.md` now embeds the exported SVG files directly, so the recommended submission workflow is:

1. regenerate SVGs with the scripts above;
2. open the Markdown/PDF pipeline using the SVG assets;
3. submit the exported PDF with vector figures preserved.
