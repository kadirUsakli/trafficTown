import csv
import sys
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

folder = sys.argv[1]
mode = sys.argv[2]
names = {"tek-sabah-test": "Tek kavşak", "koridor-sabah-test": "Koridor (3)", "izgara-sabah-test": "3x3 ızgara (9)", "kasaba-sabah-test": "Kasaba (5)*"}
scenarios = list(names.keys())
controllers = ["Sabit zamanli 20/20 sn", "Webster", "Q-learning"]


def value(rows, scenario, controller, column):
    return float(next(r for r in rows if r["scenario"] == scenario and r["controller"] == controller)[column])


def groupedbars(series, labels, colors, output, ylabel="Ort. bekleme (sn)"):
    fig, ax = plt.subplots(figsize=(7.2, 3.3), dpi=200)
    width = 0.8 / len(series)
    for i, (means, errors) in enumerate(series):
        xs = [k + (i - (len(series) - 1) / 2) * width for k in range(len(scenarios))]
        ax.bar(xs, means, width, yerr=errors, capsize=2, color=colors[i], label=labels[i])
    ax.set_xticks(range(len(scenarios)))
    ax.set_xticklabels([names[s] for s in scenarios], fontsize=8)
    ax.set_ylabel(ylabel, fontsize=8)
    ax.tick_params(axis="y", labelsize=8)
    ax.legend(fontsize=7, frameon=False, ncol=3, loc="lower center", bbox_to_anchor=(0.5, 1.0))
    ax.spines[["top", "right"]].set_visible(False)
    fig.tight_layout()
    fig.savefig(folder + "/" + output)


if mode == "comparison":
    rows = list(csv.DictReader(open(folder + "/results.csv")))
    series = [([value(rows, s, c, "wait_mean") for s in scenarios], [value(rows, s, c, "wait_ci") for s in scenarios]) for c in controllers]
    groupedbars(series, ["Sabit zamanlı", "Webster", "Q-learning"], ["#9e9e9e", "#d08c3c", "#3b7dc4"], "bekleme.png")

if mode == "ablation":
    variants = sys.argv[3].split(",")
    labels = sys.argv[4].split(",")
    series = []
    for variant in variants:
        rows = list(csv.DictReader(open(folder + "/" + variant)))
        series.append(([value(rows, s, "Q-learning", "wait_mean") for s in scenarios], [value(rows, s, "Q-learning", "wait_ci") for s in scenarios]))
    rows = list(csv.DictReader(open(folder + "/results.csv")))
    series.append(([value(rows, s, "Webster", "wait_mean") for s in scenarios], [value(rows, s, "Webster", "wait_ci") for s in scenarios]))
    labels.append("Webster")
    colors = ["#c9d9ee", "#9dbde3", "#6f9fd6", "#3b7dc4", "#1d4f86", "#d08c3c"][-len(series):] if len(series) < 6 else ["#c9d9ee", "#9dbde3", "#6f9fd6", "#3b7dc4", "#1d4f86", "#d08c3c"]
    groupedbars(series, labels, colors, sys.argv[5])
if mode == "comparison4":
    rows = list(csv.DictReader(open(folder + "/results.csv")))
    all4 = controllers + ["DQN"]
    series = [([value(rows, s, c, "wait_mean") for s in scenarios], [value(rows, s, c, "wait_ci") for s in scenarios]) for c in all4]
    groupedbars(series, ["Sabit zamanlı", "Webster", "Q-learning", "DQN"], ["#9e9e9e", "#d08c3c", "#3b7dc4", "#2e8b57"], sys.argv[3])
print("ok", mode)
