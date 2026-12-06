import csv
import sys

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt

ROWS = [
    ("start", "start button", "#555555"),
    ("reset", "reset button", "#555555"),
    ("estop_pressed", "emergency stop pressed", "#555555"),
    ("entry", "entry sensor", "#1f6f8b"),
    ("end", "end sensor", "#1f6f8b"),
    ("motor", "conveyor motor", "#2e7d32"),
    ("green", "green lamp", "#2e7d32"),
    ("yellow", "yellow lamp", "#b8860b"),
    ("red", "red lamp", "#c0392b"),
]

EVENTS = [
    (5.0, "motor starts"),
    (12.0, "part at end sensor"),
    (70.0, "transit timeout"),
    (78.0, "reset"),
    (100.0, "emergency stop"),
    (142.0, "pickup timeout"),
]


def load(path):
    with open(path, newline="") as f:
        rows = list(csv.DictReader(f))
    return {k: [float(r[k]) for r in rows] for k in rows[0]}


def main(csv_path, png_path):
    data = load(csv_path)
    t = data["time_s"]

    fig, axes = plt.subplots(len(ROWS), 1, figsize=(12, 7.5), sharex=True)
    for ax, (key, label, color) in zip(axes, ROWS):
        ax.fill_between(t, 0, data[key], step="post", color=color, alpha=0.85, lw=0)
        ax.set_ylim(0, 1.15)
        ax.set_yticks([])
        ax.set_ylabel(label, rotation=0, ha="right", va="center", fontsize=8)
        for spine in ("top", "right"):
            ax.spines[spine].set_visible(False)
        for x, _ in EVENTS:
            ax.axvline(x, color="grey", linewidth=0.6, linestyle=":")

    for i, (x, text) in enumerate(EVENTS):
        height = 1.3 if i % 2 == 0 else 2.6
        axes[0].text(x + 0.6, height, text, fontsize=7.5, va="bottom", ha="left", clip_on=False)

    axes[-1].set_xlabel("time [s]")
    axes[-1].set_xlim(0, t[-1])
    fig.suptitle("Conveyor PLC program, scenario run on the compiled code", fontsize=11)
    fig.tight_layout(rect=(0, 0, 1, 0.93))
    fig.savefig(png_path, dpi=140)


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2])
