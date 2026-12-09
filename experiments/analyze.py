"""Aggregate sweep results -> scores, tables, significance tests, figures."""
import sys, json, os
import numpy as np, pandas as pd
from scipy.stats import wilcoxon
import matplotlib; matplotlib.use("Agg")
import matplotlib.pyplot as plt

IN = sys.argv[1]; OUT = sys.argv[2]; os.makedirs(OUT, exist_ok=True)
df = pd.DataFrame([json.loads(l) for l in open(IN)])
for c in ["prm_a", "prm_b", "prm_p", "prm_s"]:
    if c not in df: df[c] = np.nan

def label(r):
    if r.rule == "none": return "cross-dissolve (no lines)"
    if r.rule in ("bn", "bn_norm"):
        return f"{r.density} | {r.rule} a={r.prm_a:g} b={r.prm_b:g} p={r.prm_p:g}"
    return f"{r.density} | {r.rule} s={r.prm_s:g} p={r.prm_p:g}"
df["config"] = df.apply(label, axis=1)
npairs = df.pair.nunique()

D_KEYS = ["D_fold_pct", "D_conf_mean", "D_area_dev", "D_bend"]
G_KEYS = ["G_lmk_pct_iod", "G_edge_pct", "G_dssim"]
EXTRA = ["D_conf_p95", "D_bend_p99", "D_fold_full_pct", "D_oob_pct", "D_lmk_err_pct_iod", "inv_converged_pct", "n_lines"]
DEFAULT = "dense | bn a=0.001 b=2 p=0.5"
XD = "cross-dissolve (no lines)"

g = df.groupby("config")
summ = g[D_KEYS + G_KEYS + EXTRA].mean()
sem = g[D_KEYS + G_KEYS].sem()
meta = g[["exp", "density", "rule", "prm_a", "prm_b", "prm_p", "prm_s"]].first()
summ = meta.join(summ)
summ["n_pairs"] = g.size()

dref = summ.loc[DEFAULT, D_KEYS]; gref = summ.loc[XD, G_KEYS]
summ["D_score"] = 100 * (summ[D_KEYS] / dref).mean(axis=1)                 # app default = 100
# primary ghosting score: held-out landmark misalignment, plain cross-dissolve = 100, perfect alignment = 0
summ["G_score"] = 100 * summ["G_lmk_pct_iod"] / gref["G_lmk_pct_iod"]
# secondary, image-based ghosting (content-dependent, compressed range): edge + SSIM, cross-dissolve = 100
summ["G_img_score"] = 100 * (summ[["G_edge_pct", "G_dssim"]] / gref[["G_edge_pct", "G_dssim"]]).mean(axis=1)
d_def, g_def = summ.loc[DEFAULT, "D_score"], summ.loc[DEFAULT, "G_score"]
summ["Q_vs_default"] = 0.5 * summ["D_score"] / d_def + 0.5 * summ["G_score"] / g_def   # 1.0 = current app
summ["ghost_ok"] = summ["G_score"] <= g_def * 1.05
summ = summ.sort_values("Q_vs_default")
summ.round(4).to_csv(f"{OUT}/config_summary.csv")

# ---- per-pair scores for significance tests
pp = df.set_index(["config", "pair"])
def paired(c1, c2, key):
    x = pp.loc[c1][key]; y = pp.loc[c2][key]; j = x.index.intersection(y.index)
    d = (x[j] - y[j])
    try: p = wilcoxon(x[j], y[j]).pvalue
    except ValueError: p = 1.0
    return float(x[j].mean()), float(y[j].mean()), float((d < 0).mean() * 100), p

tests = []
best = summ.drop(XD).index[0]
constrained = summ[summ.ghost_ok].sort_values("D_score").index[0]
cmp = [("sparse | bn a=0.001 b=2 p=0.5", DEFAULT), ("medium | bn a=0.001 b=2 p=0.5", DEFAULT),
       (best, DEFAULT), (constrained, DEFAULT)]
for c1, c2 in cmp:
    for k in D_KEYS + G_KEYS:
        m1, m2, win, p = paired(c1, c2, k)
        tests.append(dict(A=c1, B=c2, metric=k, mean_A=m1, mean_B=m2, pct_pairs_A_lower=win, wilcoxon_p=p))
pd.DataFrame(tests).round(5).to_csv(f"{OUT}/paired_tests.csv", index=False)

# ---- figures
COL = {"sparse": "#257de0", "medium": "#f47230", "dense": "#00b894"}
MARK = {"bn": "o", "gauss": "s", "exp": "^", "bn_norm": "D"}
plt.rcParams.update({"font.size": 10, "axes.spines.top": False, "axes.spines.right": False,
                     "axes.grid": True, "grid.color": "#e6e6e6", "grid.linewidth": 0.6})

# Pareto
fig, ax = plt.subplots(figsize=(8.5, 6))
s = summ.drop(XD)
s = s[s.density.isin(COL)]
for (dens, rule), sub in s.groupby(["density", "rule"]):
    ax.scatter(sub.D_score, sub.G_score, c=COL[dens], marker=MARK[rule], s=46,
               edgecolors="white", linewidths=1.2, label=f"{dens} · {rule}", zorder=3)
pts = s[["D_score", "G_score"]].values; order = np.argsort(pts[:, 0]); front = []; bestg = np.inf
for i in order:
    if pts[i, 1] < bestg: front.append(i); bestg = pts[i, 1]
ax.plot(pts[front, 0], pts[front, 1], color="#666666", lw=1, ls="--", zorder=2, label="Pareto front")
dd = summ.loc[DEFAULT]
ax.annotate("app default\n(dense, a=0.001 b=2 p=0.5)", (dd.D_score, dd.G_score), xytext=(12, 12),
            textcoords="offset points", fontsize=8.5, color="#191919", arrowprops=dict(arrowstyle="-", color="#666"))
ax.set_xscale("log")
ax.set_xlabel("Distortion score (app default = 100, log scale; lower is better)")
ax.set_ylabel("Ghosting: landmark misalignment\n(% of cross-dissolve; lower is better)")
ax.set_title(f"Distortion vs ghosting trade-off, {len(s)} configurations × {npairs} pairs, t = 0.5", loc="left")
ax.legend(fontsize=7.5, ncol=3, frameon=False, loc="upper right")
fig.tight_layout(); fig.savefig(f"{OUT}/fig1_pareto.png", dpi=160); plt.close(fig)

# a x b heatmaps per density (p=0.5)
e1 = summ[summ.exp == "E1_bn_ab"]
fig, axes = plt.subplots(2, 3, figsize=(11, 6.2))
for j, dens in enumerate(["sparse", "medium", "dense"]):
    sub = e1[e1.density == dens]
    for i, (key, title) in enumerate([("D_score", "Distortion score"), ("G_score", "Ghosting (lmk, % of x-dissolve)")]):
        piv = sub.pivot_table(index="prm_a", columns="prm_b", values=key)
        ax = axes[i, j]; ax.grid(False)
        im = ax.imshow(piv.values, cmap="Blues", aspect="auto")
        ax.set_xticks(range(len(piv.columns)), [f"{v:g}" for v in piv.columns])
        ax.set_yticks(range(len(piv.index)), [f"{v:g}" for v in piv.index])
        for (r, c), v in np.ndenumerate(piv.values):
            ax.text(c, r, f"{v:.0f}" if key == "D_score" else f"{v:.1f}", ha="center", va="center", fontsize=8.5,
                    color="white" if v > np.nanpercentile(piv.values, 60) else "#191919")
        ax.set_title(f"{dens}: {title}", fontsize=9.5, loc="left")
        if j == 0: ax.set_ylabel("a")
        if i == 1: ax.set_xlabel("b")
fig.suptitle("Beier–Neely a × b grid (p = 0.5); darker = worse", x=0.01, ha="left")
fig.tight_layout(); fig.savefig(f"{OUT}/fig2_ab_heatmaps.png", dpi=160); plt.close(fig)

# number of lines
fig, axes = plt.subplots(1, 2, figsize=(10, 4))
e4 = summ[(summ.exp == "E4_nlines") | ((summ.index.str.endswith("bn a=0.001 b=2 p=0.5")) & summ.density.isin(COL))]
e4 = e4.sort_values("n_lines")
for ax, key, yl in [(axes[0], "G_lmk_pct_iod", "Landmark misalignment (% IOD)"), (axes[1], "D_score", "Distortion score")]:
    rnd = e4[e4.exp == "E4_nlines"]
    err = df[df.config.isin(rnd.index)].groupby("config")[key].sem().reindex(rnd.index) if key in df else None
    ax.errorbar(rnd.n_lines, rnd[key], yerr=None if err is None else 1.96 * err, color="#6a4ce2", marker="o",
                lw=2, ms=6, capsize=3, label="random subsets of dense lines")
    for dens in COL:
        r = e4[e4.density == dens]
        ax.scatter(r.n_lines, r[key], color=COL[dens], s=70, zorder=4, edgecolors="white", linewidths=1.5)
        ax.annotate(dens, (r.n_lines.iloc[0], r[key].iloc[0]), xytext=(6, 4), textcoords="offset points", fontsize=8.5)
    ax.set_xlabel("number of feature lines"); ax.set_title(yl, loc="left", fontsize=10)
axes[0].legend(frameon=False, fontsize=8)
fig.suptitle("Effect of line count (app default weights a=0.001, b=2, p=0.5)", x=0.01, ha="left")
fig.tight_layout(); fig.savefig(f"{OUT}/fig3_nlines.png", dpi=160); plt.close(fig)
print("best Q:", best, "| constrained:", constrained)
print(summ[["n_pairs", "D_score", "G_score", "G_img_score", "Q_vs_default"] + D_KEYS + G_KEYS].round(3).head(15).to_string())
print("...\n", summ.loc[[DEFAULT, XD], ["D_score", "G_score", "G_img_score", "Q_vs_default"]])
