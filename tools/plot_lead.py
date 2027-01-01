# Lead of the relaxed model over the recorded 767-tick run, tick by tick (the figure of
# paper/certificates.tex).  Needs numpy and matplotlib.
# Usage, from the repository root:  python3 tools/plot_lead.py results/profile paper/lead.pdf
import sys, numpy as np, matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt

DOOR = {'fb': 702, 'wg': 716}            # tick at which each character reaches its door in the run
MOVES = [(39, 'gate'), (178, 'lever'), (354, 'lift'), (386, 'right top'), (592, 'left top')]


def load(f, last):
    d = np.array([(int(a), int(b)) for _, a, b in (l.split() for l in open(f) if l.startswith('P '))])
    d = d[:last]
    j, e = d[:, 0], d[:, 1].astype(float)
    e[e < 0] = np.nan
    return j, j - e


base = sys.argv[1]
plt.rcParams.update({'font.size': 8.5, 'font.family': 'serif', 'mathtext.fontset': 'cm',
                     'axes.linewidth': 0.6, 'pdf.fonttype': 42})
fig, ax = plt.subplots(2, 1, figsize=(6.5, 4.3), sharex=True, sharey=True)
col = {'wg': '#1f6fb4', 'fb': '#c2452d'}
for a, (who, name) in zip(ax, (('wg', 'Watergirl (arrives last, so she sets the finishing time)'), ('fb', 'Fireboy'))):
    for x, lab in MOVES:
        a.axvline(x, color='#c9c9c9', lw=0.6, zorder=0)
        if who == 'wg':
            a.text(x + 4, 318, lab, fontsize=7, color='#6b6b6b', va='top')
    for kind, style, lab in (('def', '-', 'platforms may move from the start'),
                             ('dev', (0, (3.5, 1.5)), 'platforms move no earlier than in the run')):
        j, g = load(f'{base}/q_{who}_{kind}.txt', DOOR[who])
        a.plot(j, g, color=col[who], lw=1.5 if kind == 'def' else 1.3, ls=style, label=lab)
        a.plot(j[-1], g[-1], 'o', color=col[who], ms=3.5)
        a.annotate(f'{g[-1]:.0f}', (j[-1], g[-1]), xytext=(5, -3), textcoords='offset points', fontsize=7.5)
    a.set_title(name, fontsize=8.5, loc='left')
    a.set_ylabel('lead (ticks)')
    a.set_ylim(-8, 325)
    for s in ('top', 'right'):
        a.spines[s].set_visible(False)
ax[0].legend(frameon=False, fontsize=7.5, loc='upper left', bbox_to_anchor=(0.0, 0.88))
ax[1].set_xlabel('time in the recorded run (ticks; 60 ticks = 1 second)')
ax[1].set_xlim(0, 775)
fig.tight_layout(h_pad=0.8)
fig.savefig(sys.argv[2])
print('ok')
