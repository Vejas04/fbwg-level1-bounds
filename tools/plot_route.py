#!/usr/bin/env python3
"""Draw the recorded paths over the level geometry. Needs matplotlib.

    python3 tools/plot_route.py        first run:  writes paper/route.pdf and media/route.png
    python3 tools/plot_route.py 748    best run:   writes media/route_748.png
    python3 tools/plot_route.py 767    earlier run
    python3 tools/plot_route.py 771    earlier run
"""
import sys
from pathlib import Path
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Polygon, Rectangle

ROOT = Path(__file__).resolve().parent.parent
END = {"fireboy": 724, "watergirl": 890}          # tick at which each reaches the door
START = {"fireboy": 944, "watergirl": 848}
C = {"fireboy": "#d9480f", "watergirl": "#2a78d6"}
INK, MUTED = "#191919", "#666666"
SUFFIX = "_" + sys.argv[1] if len(sys.argv) > 1 else ""
TRACE = {"fireboy": "fireboy", "watergirl": "watergirl"}
LABELS = {
    "fireboy": [(257, "lever platform"), (466, "on lift"), (626, "on platform"), (657, "diamond"), (724, "door")],
    "watergirl": [(626, "on platform"), (800, "jump"), (824, "diamond"), (890, "door")],
}
OFF = {("fireboy", 257): (55, 14), ("fireboy", 466): (-105, 48), ("fireboy", 626): (24, 44),
       ("fireboy", 657): (-200, 62), ("fireboy", 724): (-55, 70), ("watergirl", 626): (-190, 42),
       ("watergirl", 800): (34, 40), ("watergirl", 824): (70, -62), ("watergirl", 890): (-48, 112)}


if SUFFIX == "_771":
    END = {"fireboy": 698, "watergirl": 720}
    TRACE = {"fireboy": "fb_771", "watergirl": "wg_771"}
    LABELS = {
        "fireboy": [(270, "lever platform"), (475, "on lift"), (629, "on platform"), (653, "diamond"), (698, "door")],
        "watergirl": [(475, "on lift"), (623, "jump"), (678, "diamond"), (720, "door")],
    }
    OFF = {("fireboy", 270): (55, 14), ("fireboy", 475): (-170, 48), ("fireboy", 629): (24, 70),
           ("fireboy", 653): (-215, -40), ("fireboy", 698): (-55, 70), ("watergirl", 475): (-190, 48),
           ("watergirl", 623): (34, 60), ("watergirl", 678): (70, -62), ("watergirl", 720): (-48, 112)}
if SUFFIX == "_748":
    END = {"fireboy": 631, "watergirl": 697}
    TRACE = {"fireboy": "fb_748", "watergirl": "wg_748"}
    LABELS = {
        "fireboy": [(270, "lever platform"), (475, "on lift"), (552, "on platform"), (568, "diamond"), (631, "door")],
        "watergirl": [(475, "on lift"), (611, "jump"), (662, "diamond"), (697, "door")],
    }
    OFF = {("fireboy", 270): (55, 14), ("fireboy", 475): (-170, 48), ("fireboy", 552): (-190, 50),
           ("fireboy", 568): (-215, -40), ("fireboy", 631): (-55, 70), ("watergirl", 475): (-190, 48),
           ("watergirl", 611): (34, 60), ("watergirl", 662): (70, -62), ("watergirl", 697): (-48, 112)}


if SUFFIX == "_767":
    END = {"fireboy": 702, "watergirl": 716}
    TRACE = {"fireboy": "fb_767", "watergirl": "wg_767"}
    LABELS = {
        "fireboy": [(270, "lever platform"), (475, "on lift"), (625, "on platform"), (651, "diamond"), (702, "door")],
        "watergirl": [(475, "on lift"), (619, "jump"), (674, "diamond"), (716, "door")],
    }
    OFF = {("fireboy", 270): (55, 14), ("fireboy", 475): (-170, 48), ("fireboy", 625): (24, 70),
           ("fireboy", 651): (-215, -40), ("fireboy", 702): (-55, 70), ("watergirl", 475): (-190, 48),
           ("watergirl", 619): (34, 60), ("watergirl", 674): (70, -62), ("watergirl", 716): (-48, 112)}


def load(name):
    with open(ROOT / "data" / f"trace_{TRACE[name]}.txt") as f:
        return [tuple(map(float, line.split()[:2])) for line in f][: END[name]]


def level(ax):
    with open(ROOT / "data" / "geom.txt") as f:
        for line in f:
            a = list(map(float, line.split()))
            pts = [(a[1 + 2 * k], a[2 + 2 * k]) for k in range(int(a[0]))]
            ax.add_patch(Polygon(pts, closed=True, fc="#d8d6d0", ec="#d8d6d0", lw=0.3))
    movers = [("lever", 64, 833.9, 96), ("lift", 896, 705.9, -160), ("top", 672, 193.9, 160),
              ("top", 256, 193.9, 160), ("gate", 770, 928, 96)]
    for name, x, top, dy in movers:
        h, w = (96, 28) if name == "gate" else (28.2, 96)
        ax.add_patch(Rectangle((x, top), w, h, fill=False, ec=MUTED, lw=0.7))
        ax.add_patch(Rectangle((x, top + dy), w, h, fill=False, ec=MUTED, lw=0.5, ls=(0, (2, 2))))
        ax.text(x + w / 2, top + (40 if name == "gate" else h / 2), name, ha="center", va="center",
                fontsize=6, color=MUTED, rotation=90 if name == "gate" else 0)
    for x, col in [(720, C["fireboy"]), (304, C["watergirl"])]:
        ax.plot(x, 144, marker="D", ms=6, color=col, mec="white", mew=0.8, zorder=5)
    for x, col in [(928, C["fireboy"]), (96, C["watergirl"])]:
        ax.add_patch(Rectangle((x - 32, 96), 64, 68, fill=False, ec=col, lw=1.2))
        ax.text(x, 82, "door", ha="center", va="bottom", fontsize=6, color=col)
    ax.set_xlim(0, 1024)
    ax.set_ylim(1040, 40)
    ax.set_aspect("equal")
    ax.set_xticks([])
    ax.set_yticks([])
    for s in ax.spines.values():
        s.set_color("#bbbbbb")


def main():
    plt.rcParams.update({"font.family": "serif", "mathtext.fontset": "cm", "font.size": 8})
    fig, axes = plt.subplots(1, 2, figsize=(6.9, 4.05))
    for ax, name in zip(axes, ["fireboy", "watergirl"]):
        level(ax)
        tr = load(name)
        ax.plot([p[0] for p in tr], [p[1] for p in tr], color=C[name], lw=1.6,
                solid_capstyle="round", zorder=4)
        ax.plot(START[name], 988.55, "o", ms=6, color=C[name], mec="white", mew=0.8, zorder=6)
        ax.text(START[name], 1012, "start", ha="center", va="center", fontsize=6.5, color=INK)
        for tick, txt in LABELS[name]:
            p = tr[tick - 1]
            dx, dy = OFF[(name, tick)]
            ax.plot(p[0], p[1], "o", ms=4, color=C[name], mec="white", mew=0.8, zorder=6)
            ax.annotate(f"{txt} {tick / 60:.1f} s", (p[0], p[1]), (p[0] + dx, p[1] + dy), fontsize=6.5,
                        color=INK, zorder=7, arrowprops=dict(arrowstyle="-", color=MUTED, lw=0.5),
                        bbox=dict(boxstyle="round,pad=0.15", fc="white", ec="none", alpha=0.85))
        ax.set_title(name.capitalize(), fontsize=9, color=INK, loc="left")
    fig.tight_layout(pad=0.3, w_pad=0.8)
    if not SUFFIX:
        fig.savefig(ROOT / "paper" / "route.pdf")
    fig.savefig(ROOT / "media" / f"route{SUFFIX}.png", dpi=200)


if __name__ == "__main__":
    main()
