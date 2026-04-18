from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np


ROOT = Path(__file__).resolve().parent
SVG_DIR = ROOT / "svg"
SVG_DIR.mkdir(parents=True, exist_ok=True)


def render_figure7():
    kernels = ["vadd8", "vdot3r", "4 x 4 tile"]
    scalar = np.array([41, 12, 597], dtype=float)
    custom = np.array([5, 5, 55], dtype=float)

    x = np.arange(len(kernels))
    width = 0.34

    fig, ax = plt.subplots(figsize=(7.2, 4.4), constrained_layout=True)
    bars1 = ax.bar(x - width / 2, scalar, width, label="Scalar baseline", color="#4C78A8")
    bars2 = ax.bar(x + width / 2, custom, width, label="Custom extension", color="#F58518")

    ax.set_title("Figure 7. Cycle comparison between scalar and custom kernels")
    ax.set_ylabel("Cycles per result / tile")
    ax.set_xticks(x, kernels)
    ax.set_ylim(0, 650)
    ax.grid(axis="y", linestyle="--", linewidth=0.6, alpha=0.5)
    ax.legend(frameon=False)

    for bars in (bars1, bars2):
        for bar in bars:
            h = bar.get_height()
            ax.annotate(
                f"{int(h)}",
                xy=(bar.get_x() + bar.get_width() / 2, h),
                xytext=(0, 4),
                textcoords="offset points",
                ha="center",
                va="bottom",
                fontsize=9,
            )

    fig.savefig(SVG_DIR / "figure7_cycle_comparison.svg", format="svg")
    plt.close(fig)


def render_figure8():
    values = [48, 7]
    labels = [
        "Matrix load/store movement\n48 cycles (87.3%)",
        "Compute + issue + scalar overhead\n7 cycles (12.7%)",
    ]
    colors = ["#54A24B", "#E45756"]

    fig, ax = plt.subplots(figsize=(6.4, 4.8), constrained_layout=True)
    wedges, texts = ax.pie(
        values,
        labels=labels,
        colors=colors,
        startangle=90,
        counterclock=False,
        wedgeprops={"linewidth": 1.0, "edgecolor": "white"},
        textprops={"fontsize": 10},
    )

    ax.set_title("Figure 8. End-to-end custom 4 x 4 matrix tile cost breakdown")
    ax.axis("equal")

    fig.savefig(SVG_DIR / "figure8_tile_breakdown.svg", format="svg")
    plt.close(fig)


if __name__ == "__main__":
    render_figure7()
    render_figure8()
