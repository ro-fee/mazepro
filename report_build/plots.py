# -*- coding: utf-8 -*-
"""plots.py — 读取 bench 生成的 CSV，产出矢量 PDF + PNG 预览。
输出到 cjc_report/figures/。中文用黑体避免乱码。"""
import os
import pandas as pd
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib import rcParams

# ---- 中文字体 ----
rcParams["font.sans-serif"] = ["SimHei", "Microsoft YaHei", "DejaVu Sans"]
rcParams["axes.unicode_minus"] = False
rcParams["font.size"] = 11
rcParams["axes.grid"] = True
rcParams["grid.alpha"] = 0.3
rcParams["grid.linestyle"] = "--"

HERE = os.path.dirname(os.path.abspath(__file__))
DATA = os.path.join(HERE, "bench", "data")
OUT = os.path.join(HERE, "cjc_report", "figures")
os.makedirs(OUT, exist_ok=True)

# 统一配色（四种生成算法）
COLORS = {"DFS": "#2C6FBB", "Kruskal": "#D1495B",
          "Divide": "#3B9C5A", "BranchBound": "#E08A1E"}
LABELS = {"DFS": "回溯法(DFS)", "Kruskal": "贪心(Kruskal)",
          "Divide": "分治法", "BranchBound": "分支限界(生长树)"}
MARKERS = {"DFS": "o", "Kruskal": "s", "Divide": "^", "BranchBound": "D"}

def save(fig, name):
    for ext in ("pdf", "png"):
        fig.savefig(os.path.join(OUT, f"{name}.{ext}"),
                    bbox_inches="tight", dpi=150)
    plt.close(fig)
    print(f"  saved {name}.pdf / .png")

# ---- 图1：生成时间 vs 尺寸 ----
def fig_gen_time():
    df = pd.read_csv(os.path.join(DATA, "gen_time.csv"))
    fig, ax = plt.subplots(figsize=(5.2, 3.6))
    for algo in ["DFS", "Kruskal", "Divide", "BranchBound"]:
        ax.plot(df["size"], df[algo], marker=MARKERS[algo], color=COLORS[algo],
                label=LABELS[algo], linewidth=1.6, markersize=5)
    ax.set_xlabel("迷宫边长 n")
    ax.set_ylabel("生成时间 / ms")
    ax.set_title("四种生成算法的耗时随迷宫规模变化")
    ax.legend(fontsize=9)
    save(fig, "fig_gen_time")

# ---- 图2：结构质量指标（死胡同 / 岔路口 分组柱状 + 路径长度折线）----
def fig_gen_quality():
    df = pd.read_csv(os.path.join(DATA, "gen_quality.csv")).set_index("algo")
    algos = ["DFS", "Kruskal", "Divide", "BranchBound"]
    xs = range(len(algos))
    fig, ax = plt.subplots(figsize=(5.6, 3.6))
    w = 0.38
    de = [df.loc[a, "dead_ends"] for a in algos]
    jc = [df.loc[a, "junctions"] for a in algos]
    b1 = ax.bar([x - w/2 for x in xs], de, w, label="死胡同数(度=1)", color="#D1495B")
    b2 = ax.bar([x + w/2 for x in xs], jc, w, label="岔路口数(度≥3)", color="#2C6FBB")
    ax.set_xticks(list(xs))
    ax.set_xticklabels([LABELS[a] for a in algos], fontsize=9, rotation=12)
    ax.set_ylabel("格子数量（41×41，均值）")
    ax.set_title("生成算法的迷宫结构特征对比")
    # 右轴叠加路径长度
    ax2 = ax.twinx()
    ax2.grid(False)
    pl = [df.loc[a, "path_len"] for a in algos]
    ax2.plot(list(xs), pl, "o-", color="#3B9C5A", linewidth=1.8,
             markersize=6, label="起点→终点最短路径长")
    ax2.set_ylabel("最短路径长度")
    h1, l1 = ax.get_legend_handles_labels()
    h2, l2 = ax2.get_legend_handles_labels()
    ax.legend(h1 + h2, l1 + l2, fontsize=8, loc="upper left")
    save(fig, "fig_gen_quality")

# ---- 图3：DP 求解时间 vs 尺寸 ----
def fig_dp_time():
    df = pd.read_csv(os.path.join(DATA, "dp_time.csv"))
    fig, ax = plt.subplots(figsize=(5.2, 3.6))
    ax.plot(df["size"], df["dp_time_ms"], "o-", color="#2C6FBB",
            linewidth=1.8, markersize=5, label="树形 DP 求解时间")
    ax.set_xlabel("迷宫边长 n")
    ax.set_ylabel("求解时间 / ms")
    ax.set_title("树形动态规划最优资源路径的求解耗时")
    # 标注：单趟后序遍历，代价线性于树节点数（≈非墙格数，O(V)=O(n^2)）
    ax.text(0.05, 0.92, "单趟后序遍历，O(V)=O(n^2) 线性",
            transform=ax.transAxes, fontsize=9,
            bbox=dict(boxstyle="round", fc="#FFF3CD", ec="#E0A800"))
    ax.legend(fontsize=9)
    save(fig, "fig_dp_time")

# ---- 图4：Boss 分支限界 vs 暴力 扩展结点数（对数轴）----
def fig_boss_pruning():
    df = pd.read_csv(os.path.join(DATA, "boss_bb.csv"))
    fig, ax = plt.subplots(figsize=(5.4, 3.6))
    ax.plot(df["boss_hp"], df["brute_expanded"], "s--", color="#D1495B",
            linewidth=1.6, markersize=5, label="朴素技能序列穷举")
    ax.plot(df["boss_hp"], df["bb_expanded"], "o-", color="#2C6FBB",
            linewidth=1.8, markersize=5, label="状态空间BFS(下界剪枝)")
    ax.set_yscale("log")
    ax.set_xlabel("Boss 血量 HP")
    ax.set_ylabel("扩展结点数（对数轴）")
    ax.set_title("状态空间BFS与朴素穷举的搜索规模对比")
    ax.legend(fontsize=9)
    save(fig, "fig_boss_pruning")

if __name__ == "__main__":
    print("generating figures ->", OUT)
    fig_gen_time()
    fig_gen_quality()
    fig_dp_time()
    fig_boss_pruning()
    print("ALL FIGURES DONE")
