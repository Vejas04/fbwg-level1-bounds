# How fast can Fireboy and Watergirl finish Level 1?

Reachability lower bounds and a tool-assisted upper bound for Level 1 of
*Fireboy & Watergirl: Fairy Tales* (all diamonds, both exits, two players).

**[Read the paper (PDF)](paper/fbwg_level1.pdf)** ·
**[Watch the run (MP4)](media/fbwg_level1_tool_assisted.mp4)**

## Result

| Bound on the best possible time | Value | What backs it |
|---|---|---|
| Lower | **7.07 s** | grid reachability computation, under stated assumptions (mainly: horizontal speed at most 420 px/s) |
| Upper | **15.68 s** (game timer 17) | a scripted, frame-by-frame run in the real game |

**The optimum is not determined and the run is not proven optimal.** The two bounds are 8.6 s apart.

This is a **tool-assisted** run. It also drags a fairy that the game marks as locked, which may count
as exploiting a bug. It is not a human record. Please do not submit it, or runs made with this code,
to any leaderboard as human play.

![Paths of both characters](media/route.png)

## The idea in three lines

1. Make the motion *more* generous than the game: any slower speed is allowed, devices switch whenever it helps.
2. Then only the **largest upward speed** at each position matters, so one number per grid cell is enough.
3. Propagate that number tick by tick. The first tick at which the door is reached cannot be beaten.

## Reproduce the lower bound

Needs a C++17 compiler and about 1 GB of memory.

```sh
g++ -O3 -march=native -std=c++17 src/lower_bound.cpp -o lower_bound
cd data
../lower_bound who=fb v=420 k=5 ero=1.0      # Fireboy:   door 5.30 s
../lower_bound who=wg v=420 k=5 ero=1.0      # Watergirl: door 6.23 s
```

The bound for the level is the later door time plus 50 ticks of door rise: **7.07 s**.

Check that the paths recorded in the real game lie inside the computed sets (several minutes each):

```sh
../lower_bound who=fb v=420 k=5 ero=1.0 check=trace_fireboy.txt
../lower_bound who=wg v=420 k=5 ero=1.0 check=trace_watergirl.txt
```

Each run prints two tests. The last one, `exact test: 0 ticks not covered`, checks the covering lemma
of the paper at every recorded tick. The outputs are in [`results/`](results/).

## Contents

| Path | What it is |
|---|---|
| `paper/` | the paper, LaTeX source and figure |
| `src/lower_bound.cpp` | the lower-bound solver and path test |
| `data/geom.txt` | fixed collision polygons of the level (one per line: n, then x y pairs) |
| `data/trace_*.txt` | recorded run, one line per tick: x, y, vertical speed, diamond collected |
| `data/run_inputs.json` | key inputs per tick, fairy controller settings, random seed |
| `tools/harness.js` | the in-page functions that drove the game (**reference only**, they do not run on their own) |
| `tools/plot_route.py` | draws the route figure |
| `media/` | video of the run and route picture |

The search that first found the route is not included.

## Who did what

The author set the question and objective, chose the control model, directed the work and published it.
**Claude**, an AI model made by Anthropic, wrote the solver and scripts, ran the experiments, derived the
bounds and drafted the paper. Neither the argument nor the code has been independently peer reviewed.
Corrections are welcome: please open an issue.

## Disclaimer and licence

An unofficial, non-commercial study, not affiliated with or endorsed by the developer or publisher of
*Fireboy & Watergirl*. No game code or art assets are distributed. The video and picture of the game show
artwork and level design that belong to their owners and are not covered by the licences below.

- Code (`src/`, `tools/`): [MIT](LICENSE)
- Text and figures of the paper: [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)
