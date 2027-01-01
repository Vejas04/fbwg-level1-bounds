# How fast can Fireboy and Watergirl finish Level 1?

Lower bounds and tool-assisted runs for Level 1 of *Fireboy & Watergirl: Fairy Tales*
(all diamonds, both exits, two players).

**[Watch the best run (MP4, 12.47 s)](media/fbwg_level1_748_tool_assisted.mp4)** ·
**[Read the newest paper: Certificates and critical chains](paper/certificates.pdf)**

## Result

| Bound on the best possible time | Value | What backs it |
|---|---|---|
| Upper | **12.47 s** (748 ticks) | a scripted, frame-by-frame run in the real game |
| Lower | **7.27 s** (436 ticks) | grid reachability computation, horizontal speed at most 420 px/s, start gate opened no earlier than the fairy travel lemma allows (tick 17) |
| Lower, only for runs that never exceed 300 px/s | 9.27 s (556 ticks) | the same with a speed limit of 300 px/s |
| Lower, only for runs that never exceed 300 px/s | 10.72 s (643 ticks) | gate and platforms move no earlier than in the best run |

> **Correction, 1 January 2027.** Earlier versions gave 545 or 556 ticks as the lower bound. They assume that no
> character exceeds 300 px/s. That is false: in the first recorded run (`data/trace_fireboy.txt`) both characters
> move at 366 px/s for about 30 ticks. Hitting the corner of a ledge in a jump turns upward speed into sideways
> speed. Those numbers therefore hold only for runs that stay below 300 px/s, and the general floor is 436 ticks.
> The limit of 420 px/s is above every speed seen so far, but it is not proven either.

**The optimum is not determined and the run is not proven optimal.** A faster run may well exist: only
the last third of the best run has been searched broadly. The lower bounds also rest on assumptions about the game engine that were tested on
recorded runs, not proven.

This is a **tool-assisted** run. It also drags a fairy that the game marks as locked, which may count
as exploiting a bug. It is not a human record. Please do not submit it, or runs made with this code,
to any leaderboard as human play.

![Paths of both characters in the best run](media/route_748.png)

## Videos

Each clip shows the game's own timer at the top and ends on the game's end screen.

| Run | Both doors open | Time on the game's clock |
|---|---|---|
| [748 ticks (best)](media/fbwg_level1_748_tool_assisted.mp4) | 12.47 s | 00:14 |
| [767 ticks](media/fbwg_level1_767_tool_assisted.mp4) | 12.78 s | 00:14 |
| [771 ticks](media/fbwg_level1_771_tool_assisted.mp4) | 12.85 s | 00:14 |
| [829 ticks](media/fbwg_level1_829_tool_assisted.mp4) | 13.82 s | 00:15 |
| [842 ticks](media/fbwg_level1_842_tool_assisted.mp4) | 14.03 s | 00:16 |
| [941 ticks (first run)](media/fbwg_level1_tool_assisted.mp4) | 15.68 s | 00:17 |

All other times in this README are measured until both doors are open. The game's clock shows whole seconds
(rounded) and runs on for about 1.6 s, until the exit animation ends, so it cannot tell the 748-tick,
767-tick and 771-tick runs apart. All clips are tool-assisted replays made frame by frame, not human play.

## How the run got shorter

The first scripted run took 15.68 s. Treating a run as a chain of time windows brought it to 14.03 s.
The largest later step, from 13.82 s to 12.85 s, was predicted from the critical chain before it was
built: if the purple fairy, unused until then, runs the lift, the white fairy can release the right
top platform 60 ticks sooner. The chain of the 12.85 s run then named the next link to shorten,
Fireboy's way to the right platform. Shortening it by four ticks, and speeding Watergirl up to match,
gave 12.78 s. In the 12.47 s run Fireboy jumps onto the right platform straight from its right-hand side
instead of going round it, so the white fairy can leave 19 ticks earlier, and Watergirl jumps for the left
platform sooner.

## The maths in five lines

1. **Lower bound.** Make the motion *more* generous than the game. Then only the **largest upward speed**
   at each position matters, so one number per grid cell can be propagated tick by tick.
2. **A proof** is a function that never drops by more than one per tick and is zero at the finish.
3. **Timetables.** For each *order* of fairy jobs, only the earliest possible platform timetable has to be checked.
4. **Critical chain.** Only the longest chain of events decides the finishing time. At a platform that
   has to be charged in advance, a tick saved can be worth only half a tick.
5. **Timetable theorem.** In general the chain is a walk back from the finish that tosses a coin at a
   charged platform (the value of a Markov decision process).

## Reproduce the lower bounds

(Values for `v=300` apply only to runs that never exceed 300 px/s, see the correction above.)

Needs a C++17 compiler, about 1.1 GB of memory and a few minutes per run.

```sh
g++ -O3 -march=native -std=c++17 src/lower_bound_v2.cpp -o lower_bound_v2
cd data
../lower_bound_v2 who=fb v=300 k=5 ero=1.0     # Fireboy:    door at tick 407
../lower_bound_v2 who=wg v=300 k=5 ero=1.0     # Watergirl:  door at tick 495
```

The bound for the level is the later door tick plus 50 ticks of door rise: **545 ticks = 9.08 s**.

* Adding `gate.act=17` (no fairy can reach the gate switch sooner, by the fairy travel lemma in the newest
  paper) gives doors at ticks 418 and 506, so **556 ticks = 9.27 s**.

* `v=420` gives doors at ticks 320 and 375, so 425 ticks = 7.08 s. With `gate.act=17` they are 331 and 386,
  so **436 ticks = 7.27 s**, the general floor.
* Adding `gate.act=39 teal.act=178 lift.act=354 red.act=386 blue.act=570` (devices no earlier than in
  the best run) gives doors at ticks 506 and 593, so 643 ticks = 10.72 s.
* Adding `profile=trace_fb_748.txt` (or `trace_wg_748.txt`) prints, for every tick `j` of the recorded
  run, the first tick `e` at which the model covers its state. `e <= j` everywhere (except the final
  tick) is the soundness test. The outputs for the 767-tick run are in [`results/profile/`](results/profile/), and
  `python3 tools/plot_lead.py results/profile paper/lead.pdf` draws them.

The first paper's bound of 7.07 s came from `src/lower_bound.cpp`. One of its assumptions turned out to be
false (a corner of a sinking platform can give free lift). The corrected solver gives 7.08 s for the same
speed limit; see "Two corrections" in the new paper.

## Replay the best run

[`tools/replay.js`](tools/replay.js) replays [`results/run_748.json`](results/run_748.json) tick by tick inside
the web build of the game. The instructions are at the top of the file. The game itself is not included.

## Contents

| Path | What it is |
|---|---|
| `paper/certificates.pdf` | newest paper: what a proof needs, lower bounds, critical chain, the 767-tick run, and an addendum on the 748-tick run |
| `paper/neighbourhood_theory.pdf` | time windows and critical chains, runs from 886 down to 842 ticks |
| `paper/fbwg_level1.pdf` | first paper: the reachability bound and the first run (15.68 s) |
| `src/lower_bound_v2.cpp` | current lower-bound solver (`lower_bound.cpp` is the first version) |
| `results/run_748.json` | best run: key inputs per tick and mouse events for the fairies (`run_767.json`, `run_771.json`, `run_829.json`: earlier runs) |
| `results/run_886.json`, `run_849.json`, `run_842.json` | records of older runs in a compact format that `tools/replay.js` does not read |
| `results/profile/` | when the relaxed game covers each state of the 767-tick run |
| `data/geom.txt` | fixed collision polygons of the level (one per line: n, then x y pairs) |
| `data/trace_*.txt` | recorded runs, one line per tick: x, y, vertical speed, diamond collected (`fireboy`, `watergirl`: first run) |
| `tools/` | replay script, figure scripts, and the in-page functions of the first run (`harness.js`, reference only) |
| `media/` | videos of the runs (see [Videos](#videos)) and route pictures |

The searches that found the runs are not included.

## Who did what

The author set the question and objective, chose the control model, suggested treating a run as
overlapping states, directed the work and published it. **Claude**, an AI model made by Anthropic,
developed the arguments, wrote the solvers and scripts, ran the experiments and drafted the papers.
Neither the arguments nor the code have been independently peer reviewed. Corrections are welcome:
please open an issue.

## Disclaimer and licence

An unofficial, non-commercial study, not affiliated with or endorsed by the developer or publisher of
*Fireboy & Watergirl*. No game code or art assets are distributed. The videos and pictures of the game show
artwork and level design that belong to their owners and are not covered by the licences below.

- Code (`src/`, `tools/`): [MIT](LICENSE)
- Text and figures of the papers: [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)
