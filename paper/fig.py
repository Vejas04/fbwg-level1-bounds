import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
plt.rcParams.update({"font.family":"serif","mathtext.fontset":"cm","font.size":9,"pdf.fonttype":42})
rows=[("recorded before",618,686,813,22,886),
      ("+ hold still at door",618,686,813,0,864),
      ("+ red released earlier",600,671,798,0,849),
      ("+ faster fairy",600,664,791,0,842)]
x0=560
cols={"wait":"#d9d9d9","fly":"#257de0","wg":"#00b894","over":"#f47230","door":"#6a4ce2"}
fig,ax=plt.subplots(figsize=(6.5,2.55))
for i,(name,R,blue,touch,over,end) in enumerate(rows):
    y=len(rows)-1-i
    segs=[(x0,R,"wait",str(R)),(R,blue,"fly",str(blue-R)),(blue,touch,"wg",str(touch-blue)),
          (touch,touch+over,"over",str(over) if over else ""),(touch+over,end,"door","51")]
    for a,b,k,lab in segs:
        if b<=a: continue
        ax.barh(y,b-a,left=a,height=0.62,color=cols[k],edgecolor="white",linewidth=1.4)
        if k=="wait":
            ax.text(b-4,y,str(R),ha="right",va="center",color="#191919",fontsize=8)
        else:
            ax.text((a+b)/2,y,lab,ha="center",va="center",color="white" if k in("fly","door") else "#0b0b0b",fontsize=8)
    ax.text(end+5,y,f"{end}  ({end/60:.2f} s)",ha="left",va="center",color="#191919",fontsize=8.5,fontweight="bold" if i==3 else "normal")
ax.set_yticks(range(len(rows)))
ax.set_yticklabels([r[0] for r in rows][::-1])
ax.set_xlim(x0,948); ax.set_xlabel("game time in ticks (60 ticks = 1 s); left part cut off")
for s in ("top","right","left"): ax.spines[s].set_visible(False)
ax.tick_params(axis="y",length=0)
ax.set_xticks([600,650,700,750,800,850])
from matplotlib.patches import Patch
h=[Patch(color=cols["wait"],label="until red released"),Patch(color=cols["fly"],label="fairy to blue button"),Patch(color=cols["wg"],label="Watergirl: blue starts → at door"),
   Patch(color=cols["over"],label="overshoot"),Patch(color=cols["door"],label="door opens")]
ax.legend(handles=h,ncol=3,loc="lower center",bbox_to_anchor=(0.42,1.0),frameon=False,fontsize=7.8,handlelength=1.2,columnspacing=1.0)
plt.tight_layout()
plt.savefig("chain.pdf"); plt.savefig("chain.png",dpi=170)
