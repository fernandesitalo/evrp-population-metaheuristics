#!/usr/bin/env python3
"""Summarize Phase 3 EVRP experiments: tables, stats, and publication plots."""

from __future__ import annotations

import argparse
import json
import shutil
import subprocess
from datetime import datetime, timezone
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
import pandas as pd
from scipy import stats

BKS_FOOTNOTE = (
    "Gaps are reported against the official 2020 IEEE WCCI competition minima "
    "(\\texttt{gap\\_2020\\_pct}) and the strictly verified 2022--2026 BKS table "
    "(\\texttt{gap\\_bks\\_updated\\_pct}). TAMLS (Chen et al., 2024) and BHGA "
    "(Feng et al., 2024) were paywalled on IEEE Xplore, so their per-instance "
    "values could not be re-read. Woller et al. (2025) and Qin et al. (2026, "
    "b-LAHC) are arXiv preprints."
)

CORE_LABELS = {
    ("brkga-simple", "greedy", "none"): "BRKGA-Simple",
    ("brkga-dp", "greedy", "none"): "BRKGA-DP",
    ("brkga-opt", "greedy", "none"): "BRKGA-Opt",
    ("brkga-opt", "hybrid", "rvnd"): "BRKGA-Opt+RVND",
    ("ga", "greedy", "none"): "GA",
    ("gsga", "greedy", "none"): "GSGA",
    ("gsga-rvnd", "greedy", "rvnd"): "GSGA-RVND",
    ("gsga-rvnd", "hybrid", "rvnd"): "GSGA-RVND-Hybrid",
}

CORE_ORDER = list(CORE_LABELS.values())
SHORT_LABELS = {
    "BRKGA-Simple": "BRKGA-S",
    "BRKGA-DP": "BRKGA-DP",
    "BRKGA-Opt": "BRKGA-O",
    "BRKGA-Opt+RVND": "BRKGA-O+R",
    "GA": "GA",
    "GSGA": "GSGA",
    "GSGA-RVND": "GSGA-R",
    "GSGA-RVND-Hybrid": "GSGA-R-H",
}
INSTANCE_ORDER = [
    "E-n22-k4", "E-n23-k3", "E-n30-k3", "E-n33-k4", "E-n51-k5", "E-n76-k7", "E-n101-k8",
    "X-n143-k7", "X-n214-k11", "X-n351-k40", "X-n459-k26", "X-n573-k30", "X-n685-k75",
    "X-n749-k98", "X-n819-k171", "X-n916-k207", "X-n1001-k43",
]
ABLATION_ORDER = [
    "E-n22-k4", "E-n23-k3", "E-n30-k3", "E-n33-k4", "E-n51-k5", "E-n76-k7", "E-n101-k8",
    "X-n143-k7", "X-n214-k11", "X-n459-k26",
]
STRATEGY_ORDER = ["greedy", "dp", "dijkstra", "hybrid"]
STRATEGY_HEADERS = {"greedy": "Gulosa", "dp": "PD", "dijkstra": "Dijkstra", "hybrid": "Híbrida"}


def config_label(row: pd.Series) -> str:
    key = (row["algorithm"], row["cs_strategy"], row["local_search"])
    return CORE_LABELS.get(key, f"{row['algorithm']}|{row['cs_strategy']}|{row['local_search']}")


def holm_adjust(pvalues: list[float]) -> list[float]:
    m = len(pvalues)
    order = np.argsort(pvalues)
    adjusted = [0.0] * m
    running = 0.0
    for rank, idx in enumerate(order):
        value = min(1.0, (m - rank) * pvalues[idx])
        running = max(running, value)
        adjusted[idx] = running
    return adjusted


def load_bks(path: Path) -> pd.DataFrame:
    bks = pd.read_csv(path)
    required = {"instance", "bks_2020", "bks_updated"}
    missing = required - set(bks.columns)
    if missing:
        raise SystemExit(f"BKS table is missing columns: {sorted(missing)}")
    return bks


def attach_reference_gaps(df: pd.DataFrame, bks: pd.DataFrame) -> pd.DataFrame:
    merged = df.merge(bks[["instance", "bks_2020", "bks_updated"]], on="instance", how="left")
    if merged["bks_2020"].isna().any() or merged["bks_updated"].isna().any():
        unknown = sorted(merged.loc[merged["bks_2020"].isna(), "instance"].unique())
        raise SystemExit(f"missing BKS rows for instances: {unknown}")
    merged["gap_2020_pct"] = 100.0 * (merged["best_fitness"] - merged["bks_2020"]) / merged["bks_2020"]
    merged["gap_bks_updated_pct"] = (
        100.0 * (merged["best_fitness"] - merged["bks_updated"]) / merged["bks_updated"]
    )
    return merged


def summarize(df: pd.DataFrame) -> pd.DataFrame:
    grouped = df.groupby(["instance", "config"], as_index=False).agg(
        best=("best_fitness", "min"),
        mean=("best_fitness", "mean"),
        std=("best_fitness", "std"),
        median=("best_fitness", "median"),
        feasibility_pct=("feasible_flag", "mean"),
        mean_runtime=("runtime_sec", "mean"),
        mean_gap_2020=("gap_2020_pct", "mean"),
        best_gap_2020=("gap_2020_pct", "min"),
        mean_gap_bks_updated=("gap_bks_updated_pct", "mean"),
        best_gap_bks_updated=("gap_bks_updated_pct", "min"),
        n=("seed", "count"),
    )
    grouped["feasibility_pct"] *= 100.0
    grouped["std"] = grouped["std"].fillna(0.0)
    return grouped


def friedman_and_wilcoxon(core: pd.DataFrame) -> tuple[str, pd.DataFrame, dict]:
    pivot = (
        core.groupby(["instance", "config"])["best_fitness"]
        .mean()
        .unstack("config")
        .sort_index()
    )
    configs = list(pivot.columns)
    arrays = [pivot[col].to_numpy() for col in configs]
    friedman_stat, friedman_p = stats.friedmanchisquare(*arrays)

    pairs = []
    raw_p = []
    for i, left in enumerate(configs):
        for right in configs[i + 1 :]:
            diff = pivot[left] - pivot[right]
            if np.allclose(diff, 0.0):
                stat, pvalue = 0.0, 1.0
            else:
                stat, pvalue = stats.wilcoxon(pivot[left], pivot[right], zero_method="wilcox")
            pairs.append((left, right, float(stat), float(pvalue)))
            raw_p.append(float(pvalue))
    adjusted = holm_adjust(raw_p)
    wilcoxon = pd.DataFrame(
        [
            {
                "left": left,
                "right": right,
                "statistic": stat,
                "p_raw": p_raw,
                "p_holm": p_holm,
            }
            for (left, right, stat, p_raw), p_holm in zip(pairs, adjusted)
        ]
    )
    ranks = pivot.rank(axis=1, method="average")
    mean_ranks = ranks.mean().sort_values()
    summary = {
        "friedman_stat": float(friedman_stat),
        "friedman_p": float(friedman_p),
        "n_instances": int(pivot.shape[0]),
        "n_configs": int(pivot.shape[1]),
        "mean_ranks": mean_ranks.to_dict(),
    }
    text = []
    text.append("# Phase 3 statistical summary\n")
    text.append(
        f"Friedman test across {summary['n_configs']} configurations on "
        f"{summary['n_instances']} instances: "
        f"chi^2 = {friedman_stat:.4f}, p = {friedman_p:.6g}.\n"
    )
    text.append("Mean ranks (lower is better):\n")
    for name, rank in mean_ranks.items():
        text.append(f"- {name}: {rank:.3f}")
    text.append("\nPairwise Wilcoxon signed-rank tests with Holm-Bonferroni correction:\n")
    text.append("| A | B | W | p raw | p Holm |")
    text.append("|---|---|---:|---:|---:|")
    for row in wilcoxon.itertuples(index=False):
        text.append(
            f"| {row.left} | {row.right} | {row.statistic:.3f} | {row.p_raw:.4g} | {row.p_holm:.4g} |"
        )
    return "\n".join(text) + "\n", wilcoxon, summary


def latex_escape(value: str) -> str:
    return value.replace("_", "\\_").replace("%", "\\%")


def write_main_table(summary: pd.DataFrame, path: Path) -> None:
    lines = [
        "% Auto-generated Phase 3 main results.",
        "\\begin{tabular}{llrrrrrrr}",
        "\\toprule",
        "Instance & Config & Best & Mean & Std & Feas. \\% & Gap 2020 \\% & Gap BKS \\% & Time (s) \\\\",
        "\\midrule",
    ]
    for row in summary.itertuples(index=False):
        lines.append(
            f"{latex_escape(row.instance)} & {latex_escape(row.config)} & "
            f"{row.best:.2f} & {row.mean:.2f} & {row.std:.2f} & "
            f"{row.feasibility_pct:.0f} & {row.mean_gap_2020:.2f} & "
            f"{row.mean_gap_bks_updated:.2f} & {row.mean_runtime:.2f} \\\\"
        )
    lines.extend([
        "\\bottomrule",
        "\\end{tabular}",
        "",
        f"\\textit{{Note.}} {BKS_FOOTNOTE}",
        "",
    ])
    path.write_text("\n".join(lines))


def write_ablation_table(summary: pd.DataFrame, path: Path) -> None:
    lines = [
        "% Auto-generated Phase 3 charging-station ablation.",
        "\\begin{tabular}{llrrrrrr}",
        "\\toprule",
        "Instance & CS strategy & Best & Gap 2020 \\% & Gap BKS \\% & Feas. \\% & Time (s) \\\\",
        "\\midrule",
    ]
    for row in summary.itertuples(index=False):
        lines.append(
            f"{latex_escape(row.instance)} & {latex_escape(row.cs_strategy)} & "
            f"{row.best:.2f} & {row.mean_gap_2020:.2f} & {row.mean_gap_bks_updated:.2f} & "
            f"{row.feasibility_pct:.0f} & {row.mean_runtime:.2f} \\\\"
        )
    lines.extend([
        "\\bottomrule",
        "\\end{tabular}",
        "",
        f"\\textit{{Note.}} {BKS_FOOTNOTE}",
        "",
    ])
    path.write_text("\n".join(lines))


def write_stats_table(wilcoxon: pd.DataFrame, summary: dict, path: Path) -> None:
    lines = [
        "% Auto-generated Phase 3 Friedman / Wilcoxon summary.",
        f"% Friedman chi^2 = {summary['friedman_stat']:.4f}, p = {summary['friedman_p']:.6g}",
        "\\begin{tabular}{llrrr}",
        "\\toprule",
        "A & B & W & $p$ raw & $p$ Holm \\\\",
        "\\midrule",
    ]
    for row in wilcoxon.itertuples(index=False):
        lines.append(
            f"{latex_escape(row.left)} & {latex_escape(row.right)} & "
            f"{row.statistic:.2f} & {row.p_raw:.4g} & {row.p_holm:.4g} \\\\"
        )
    lines.extend([
        "\\bottomrule",
        "\\end{tabular}",
        "",
        f"\\textit{{Note.}} {BKS_FOOTNOTE}",
        "",
    ])
    path.write_text("\n".join(lines))


def save_fig(fig: plt.Figure, figures: Path, stem: str) -> None:
    figures.mkdir(parents=True, exist_ok=True)
    fig.tight_layout()
    fig.savefig(figures / f"{stem}.png", dpi=300)
    fig.savefig(figures / f"{stem}.pdf")
    plt.close(fig)


def plot_gaps(core: pd.DataFrame, figures: Path) -> None:
    core = core.copy()
    core["family"] = np.where(core["instance"].str.startswith("E-"), "E", "X")
    for family in ("E", "X"):
        subset = core[core["family"] == family]
        fig, ax = plt.subplots(figsize=(11, 5.5))
        configs = list(CORE_LABELS.values())
        data = [subset.loc[subset["config"] == name, "gap_2020_pct"].to_numpy() for name in configs]
        try:
            ax.boxplot(data, tick_labels=configs, showfliers=False)
        except TypeError:
            ax.boxplot(data, labels=configs, showfliers=False)
        ax.set_ylabel("Gap vs 2020 IEEE WCCI minimum (%)")
        ax.set_title(f"Phase 3 gap distribution on {family}-instances")
        ax.tick_params(axis="x", rotation=25)
        save_fig(fig, figures, f"gap_boxplot_{family}")

        means = (
            subset.groupby("config")["gap_2020_pct"].mean().reindex(configs)
        )
        fig, ax = plt.subplots(figsize=(10, 5))
        ax.bar(configs, means.to_numpy())
        ax.set_ylabel("Mean gap vs 2020 minimum (%)")
        ax.set_title(f"Mean Phase 3 gap on {family}-instances")
        ax.tick_params(axis="x", rotation=25)
        save_fig(fig, figures, f"gap_bar_{family}")

        data_updated = [
            subset.loc[subset["config"] == name, "gap_bks_updated_pct"].to_numpy()
            for name in configs
        ]
        fig, ax = plt.subplots(figsize=(11, 5.5))
        try:
            ax.boxplot(data_updated, tick_labels=configs, showfliers=False)
        except TypeError:
            ax.boxplot(data_updated, labels=configs, showfliers=False)
        ax.set_ylabel("Gap vs updated 2022--2026 BKS (%)")
        ax.set_title(f"Phase 3 updated-BKS gap distribution on {family}-instances")
        ax.tick_params(axis="x", rotation=25)
        save_fig(fig, figures, f"gap_bks_boxplot_{family}")


def plot_ablation(ablation: pd.DataFrame, figures: Path) -> None:
    grouped = ablation.groupby("cs_strategy", as_index=False).agg(
        mean_gap=("gap_2020_pct", "mean"),
        mean_gap_bks=("gap_bks_updated_pct", "mean"),
        mean_runtime=("runtime_sec", "mean"),
        mean_fitness=("best_fitness", "mean"),
    )
    fig, ax = plt.subplots(figsize=(7, 5.5))
    for row in grouped.itertuples(index=False):
        ax.scatter(row.mean_runtime, row.mean_gap, s=80)
        ax.annotate(row.cs_strategy, (row.mean_runtime, row.mean_gap),
                    textcoords="offset points", xytext=(6, 4))
    ax.set_xlabel("Mean runtime (s)")
    ax.set_ylabel("Mean gap vs 2020 minimum (%)")
    ax.set_title("Charging-station strategy: quality vs runtime")
    save_fig(fig, figures, "cs_ablation_pareto")

    fig, ax = plt.subplots(figsize=(7, 5.5))
    for row in grouped.itertuples(index=False):
        ax.scatter(row.mean_runtime, row.mean_gap_bks, s=80)
        ax.annotate(row.cs_strategy, (row.mean_runtime, row.mean_gap_bks),
                    textcoords="offset points", xytext=(6, 4))
    ax.set_xlabel("Mean runtime (s)")
    ax.set_ylabel("Mean gap vs updated 2022--2026 BKS (%)")
    ax.set_title("Charging-station strategy vs updated BKS")
    save_fig(fig, figures, "cs_ablation_pareto_bks")


def plot_ranks(mean_ranks: dict, figures: Path) -> None:
    names = list(mean_ranks.keys())
    values = [mean_ranks[name] for name in names]
    fig, ax = plt.subplots(figsize=(9, 5))
    ax.barh(names[::-1], values[::-1])
    ax.set_xlabel("Mean Friedman rank (lower is better)")
    ax.set_title("Phase 3 configuration ranks")
    save_fig(fig, figures, "rank_summary")


def pt_num(value: float, digits: int = 2) -> str:
    return f"{value:.{digits}f}".replace(".", ",")


def pt_sci(value: float) -> str:
    if value >= 0.001:
        return pt_num(value, 4)
    formatted = f"{value:.2e}"
    mantissa, exponent = formatted.split("e")
    return f"${pt_num(float(mantissa), 2)} \\times 10^{{{int(exponent)}}}$"


def merge_shard_csvs(shards_dir: Path, output_csv: Path, merge_existing: str = "",
                     merge_shards_dir: str = "") -> Path:
    frames = []
    if merge_existing:
        base = Path(merge_existing)
        if base.is_file():
            frames.append(pd.read_csv(base))
    if merge_shards_dir:
        for path in sorted(Path(merge_shards_dir).glob("*.csv")):
            frames.append(pd.read_csv(path))
    shard_frames = [pd.read_csv(path) for path in sorted(shards_dir.glob("*.csv"))]
    if not shard_frames:
        raise SystemExit(f"no shard CSV files found in {shards_dir}")
    frames.extend(shard_frames)
    merged = pd.concat(frames, ignore_index=True)
    merged = merged.drop_duplicates(
        subset=["suite", "instance", "algorithm", "cs_strategy", "local_search", "seed"],
        keep="last",
    )
    output_csv.parent.mkdir(parents=True, exist_ok=True)
    merged.to_csv(output_csv, index=False)
    return output_csv


def write_dissertation_factorial(core_summary: pd.DataFrame, friedman: dict, path: Path,
                                 n_seeds: int, protocol: str) -> None:
    budget_note = (
        "orçamento oficial IEEE WCCI 2020 de $25000 \\times n$ avaliações"
        if protocol == "official"
        else "orçamento de tempo adotado"
    )
    lines = [
        "\\begin{table}[htbp]",
        "\\centering",
        f"\\caption{{Desvio percentual médio em relação aos mínimos da competição IEEE WCCI 2020 "
        f"({n_seeds} sementes por configuração) para as oito configurações avaliadas nas 17 instâncias. "
        f"Instâncias marcadas com $\\dagger$ apresentaram $0\\%$ de factibilidade por excederem o limite "
        f"de frota \\texttt{{VEHICLES}} sob o {budget_note}.}}",
        "\\label{tab:res-fatorial-gaps}",
        "\\resizebox{\\textwidth}{!}{%",
        "\\begin{tabular}{lrrrrrrrr}",
        "\\toprule",
        "Instância & BRKGA-S & BRKGA-DP & BRKGA-O & BRKGA-O+R & GA & GSGA & GSGA-R & GSGA-R-H \\\\",
        "\\midrule",
    ]
    pivot = core_summary.pivot(index="instance", columns="config", values="mean_gap_2020")
    feas = core_summary.pivot(index="instance", columns="config", values="feasibility_pct")
    present = [name for name in INSTANCE_ORDER if name in pivot.index]
    e_done = False
    for instance in present:
        if instance.startswith("X-") and not e_done:
            lines.append("\\midrule")
            e_done = True
        values = []
        row_vals = [float(pivot.loc[instance, cfg]) if cfg in pivot.columns else float("nan")
                    for cfg in CORE_ORDER]
        finite = [v for v in row_vals if pd.notna(v)]
        best = min(finite) if finite else None
        infeasible = all(
            float(feas.loc[instance, cfg]) <= 0.0
            for cfg in CORE_ORDER if cfg in feas.columns
        ) if instance in feas.index else False
        label = instance + ("$^\\dagger$" if infeasible else "")
        for cfg, value in zip(CORE_ORDER, row_vals):
            if pd.isna(value):
                values.append("---")
            elif best is not None and abs(value - best) < 1e-9:
                values.append(f"\\textbf{{{pt_num(value)}}}")
            else:
                values.append(pt_num(value))
        lines.append(label + " & " + " & ".join(values) + " \\\\")

    def mean_for(mask) -> list[str]:
        cells = []
        for cfg in CORE_ORDER:
            subset = core_summary[(core_summary["config"] == cfg) & mask]
            cells.append(pt_num(float(subset["mean_gap_2020"].mean())) if not subset.empty else "---")
        return cells

    e_mask = core_summary["instance"].str.startswith("E-")
    x_feas_instances = [
        inst for inst in present
        if inst.startswith("X-") and float(feas.loc[inst].max()) > 0.0
    ]
    feas_instances = [inst for inst in present if float(feas.loc[inst].max()) > 0.0]
    lines.append("\\midrule")
    lines.append("Média \\texttt{E-*} (7) & " + " & ".join(mean_for(e_mask)) + " \\\\")
    lines.append(
        f"Média \\texttt{{X-*}} fact. ({len(x_feas_instances)}) & "
        + " & ".join(mean_for(core_summary["instance"].isin(x_feas_instances)))
        + " \\\\"
    )
    lines.append(
        f"Média {len(feas_instances)} fact. & "
        + " & ".join(mean_for(core_summary["instance"].isin(feas_instances)))
        + " \\\\"
    )
    rank_cells = [pt_num(float(friedman["mean_ranks"].get(cfg, float("nan")))) for cfg in CORE_ORDER]
    lines.append("Posto Friedman & " + " & ".join(rank_cells) + " \\\\")
    lines.extend([
        "\\bottomrule",
        "\\end{tabular}%",
        "}",
        "\\par\\smallskip",
        "\\footnotesize{\\textit{Legenda:} BRKGA-S = \\texttt{BRKGA-Simple}; BRKGA-O = \\texttt{BRKGA-Opt}; "
        "BRKGA-O+R = \\texttt{BRKGA-Opt+RVND}; GSGA-R = \\texttt{GSGA-RVND} (guloso); "
        "GSGA-R-H = \\texttt{GSGA-RVND-Hybrid}. Valores em negrito indicam o menor desvio médio na instância.}",
        "\\end{table}",
        "",
    ])
    path.write_text("\n".join(lines))


def write_dissertation_champion(core: pd.DataFrame, bks: pd.DataFrame, path: Path,
                                n_seeds: int) -> None:
    champion = core[core["config"] == "GSGA-RVND-Hybrid"]
    if champion.empty:
        champion = core[core["config"] == core["config"].iloc[0]]
    vehicles = dict(zip(bks["instance"], bks["vehicles"])) if "vehicles" in bks.columns else {}
    bks_2020 = dict(zip(bks["instance"], bks["bks_2020"]))
    bks_updated = dict(zip(bks["instance"], bks["bks_updated"]))
    lines = [
        "\\begin{table}[htbp]",
        "\\centering",
        f"\\caption{{Desempenho detalhado da configuração vencedora (\\texttt{{GSGA-RVND-Hybrid}}, {n_seeds} sementes) "
        "nas 17 instâncias do benchmark IEEE WCCI 2020, comparando os resultados contra os mínimos oficiais da "
        "competição de 2020 e os melhores valores conhecidos verificados de 2022--2026 (BKS).}",
        "\\label{tab:res-melhor-config}",
        "\\resizebox{\\textwidth}{!}{%",
        "\\begin{tabular}{lcrrrrrrrrr}",
        "\\toprule",
        "Instância & $k$ & Mín. 2020 & BKS 22--26 & Melhor & Média & DP & Gap 2020 (\\%) & Gap BKS (\\%) & Fact. (\\%) & Tempo (s) \\\\",
        "\\midrule",
    ]
    present = [name for name in INSTANCE_ORDER if name in set(champion["instance"])]
    e_done = False
    for instance in present:
        if instance.startswith("X-") and not e_done:
            lines.append("\\midrule")
            e_done = True
        subset = champion[champion["instance"] == instance]
        best = float(subset["best_fitness"].min())
        mean = float(subset["best_fitness"].mean())
        std = float(subset["best_fitness"].std(ddof=1)) if len(subset) > 1 else 0.0
        feas = 100.0 * float(subset["feasible_flag"].mean())
        runtime = float(subset["runtime_sec"].mean())
        gap_2020 = 100.0 * (best - float(bks_2020[instance])) / float(bks_2020[instance])
        gap_bks = 100.0 * (best - float(bks_updated[instance])) / float(bks_updated[instance])
        k = int(vehicles.get(instance, subset["fleet_limit"].iloc[0]))
        dagger = "$^\\dagger$" if feas <= 0.0 else ""
        lines.append(
            f"{instance}{dagger} & {k} & {pt_num(float(bks_2020[instance]))} & "
            f"{pt_num(float(bks_updated[instance]))} & {pt_num(best)} & {pt_num(mean)} & "
            f"{pt_num(std)} & {pt_num(gap_2020)} & {pt_num(gap_bks)} & {feas:.0f} & {pt_num(runtime)} \\\\"
        )
    lines.extend([
        "\\bottomrule",
        "\\end{tabular}%",
        "}",
        "\\par\\smallskip",
        "\\footnotesize{\\textit{Notas:} $k$ corresponde ao campo \\texttt{VEHICLES} do cabeçalho oficial "
        "(note-se $k=4$ em \\texttt{E-n30-k3}). Gap 2020 e Gap BKS referem-se ao melhor valor obtido dentre as "
        f"{n_seeds} sementes. Os BKS 2022--2026 incorporam resultados de HHASA-TS~\\cite{{rodriguezesparza2024hhasa}}, "
        "Woller et al.~\\cite{woller2025vns} e b-LAHC~\\cite{qin2026blahc}.}",
        "\\end{table}",
        "",
    ])
    path.write_text("\n".join(lines))


def write_dissertation_ablation(ablation: pd.DataFrame, path: Path, n_seeds: int) -> None:
    lines = [
        "\\begin{table}[htbp]",
        "\\centering",
        f"\\caption{{Ablação das estratégias de inserção de estações de recarga no \\texttt{{GSGA-RVND}} "
        f"({n_seeds} sementes por instância) nas dez instâncias de avaliação, reportando o desvio médio em "
        "relação aos mínimos de 2020 (\\%) e o tempo médio de execução (s).}",
        "\\label{tab:res-ablacao-cs}",
        "\\resizebox{\\textwidth}{!}{%",
        "\\begin{tabular}{lrrrrrrrr}",
        "\\toprule",
        " & \\multicolumn{2}{c}{Gulosa} & \\multicolumn{2}{c}{PD} & \\multicolumn{2}{c}{Dijkstra} & \\multicolumn{2}{c}{Híbrida} \\\\",
        "\\cmidrule(lr){2-3} \\cmidrule(lr){4-5} \\cmidrule(lr){6-7} \\cmidrule(lr){8-9}",
        "Instância & Gap (\\%) & Tempo (s) & Gap (\\%) & Tempo (s) & Gap (\\%) & Tempo (s) & Gap (\\%) & Tempo (s) \\\\",
        "\\midrule",
    ]
    grouped = ablation.groupby(["instance", "cs_strategy"], as_index=False).agg(
        mean_gap=("gap_2020_pct", "mean"),
        mean_runtime=("runtime_sec", "mean"),
        feasibility_pct=("feasible_flag", "mean"),
        mean_gap_bks=("gap_bks_updated_pct", "mean"),
    )
    present = [name for name in ABLATION_ORDER if name in set(grouped["instance"])]
    e_done = False
    for instance in present:
        if instance.startswith("X-") and not e_done:
            lines.append("\\midrule")
            e_done = True
        cells = []
        gaps = []
        for strategy in STRATEGY_ORDER:
            row = grouped[(grouped["instance"] == instance) & (grouped["cs_strategy"] == strategy)]
            if row.empty:
                cells.extend(["---", "---"])
                gaps.append(float("nan"))
            else:
                gaps.append(float(row["mean_gap"].iloc[0]))
                cells.append(pt_num(float(row["mean_gap"].iloc[0])))
                cells.append(pt_num(float(row["mean_runtime"].iloc[0])))
        finite = [g for g in gaps if pd.notna(g)]
        best = min(finite) if finite else None
        rendered = []
        for i, strategy in enumerate(STRATEGY_ORDER):
            gap_cell, time_cell = cells[2 * i], cells[2 * i + 1]
            if best is not None and pd.notna(gaps[i]) and abs(gaps[i] - best) < 1e-9:
                gap_cell = f"\\textbf{{{gap_cell}}}"
            rendered.extend([gap_cell, time_cell])
        lines.append(instance + " & " + " & ".join(rendered) + " \\\\")
    lines.append("\\midrule")
    mean_2020 = []
    mean_bks = []
    feas_cells = []
    for strategy in STRATEGY_ORDER:
        subset = grouped[grouped["cs_strategy"] == strategy]
        mean_2020.extend([pt_num(float(subset["mean_gap"].mean())), pt_num(float(subset["mean_runtime"].mean()))])
        mean_bks.extend([pt_num(float(subset["mean_gap_bks"].mean())), "---"])
        feas_cells.extend([pt_num(100.0 * float(subset["feasibility_pct"].mean()), 1), "---"])
    lines.append("Média (2020) & " + " & ".join(mean_2020) + " \\\\")
    lines.append("Média (BKS 22--26) & " + " & ".join(mean_bks) + " \\\\")
    lines.append("Factibilidade (\\%) & " + " & ".join(feas_cells) + " \\\\")
    lines.extend([
        "\\bottomrule",
        "\\end{tabular}%",
        "}",
        "\\par\\smallskip",
        "\\footnotesize{\\textit{Nota:} Os desvios são médias sobre as sementes de cada par instância--estratégia.}",
        "\\end{table}",
        "",
    ])
    path.write_text("\n".join(lines))


def write_dissertation_wilcoxon(wilcoxon: pd.DataFrame, friedman: dict, path: Path) -> None:
    rows = list(wilcoxon.itertuples(index=False))
    half = (len(rows) + 1) // 2
    left_rows = rows[:half]
    right_rows = rows[half:]
    chi = pt_num(friedman["friedman_stat"])
    pvalue = pt_sci(friedman["friedman_p"])
    lines = [
        "\\begin{table}[htbp]",
        "\\centering",
        f"\\caption{{Comparações pareadas pelo teste de postos sinalizados de Wilcoxon com correção de "
        f"Holm-Bonferroni entre as oito configurações nas 17 instâncias (teste global de Friedman: "
        f"$\\chi^2 = {chi}$, $p = {pvalue}$).}}",
        "\\label{tab:res-wilcoxon}",
        "\\resizebox{\\textwidth}{!}{%",
        "\\begin{tabular}{llrr@{\\qquad}llrr}",
        "\\toprule",
        "Par (A vs. B) & $W$ & $p$ bruto & $p$ Holm & Par (A vs. B) & $W$ & $p$ bruto & $p$ Holm \\\\",
        "\\midrule",
    ]

    def cell(row) -> str:
        holm = pt_sci(row.p_holm) if row.p_holm < 0.001 else pt_num(row.p_holm, 4)
        raw = pt_sci(row.p_raw) if row.p_raw < 0.001 else pt_num(row.p_raw, 4)
        if row.p_holm < 0.05:
            holm = f"\\textbf{{{holm}}}"
        left = SHORT_LABELS.get(row.left, row.left)
        right = SHORT_LABELS.get(row.right, row.right)
        return f"{left} vs. {right} & {pt_num(row.statistic, 1)} & {raw} & {holm}"

    for i in range(half):
        left = cell(left_rows[i])
        right = cell(right_rows[i]) if i < len(right_rows) else " & & & "
        lines.append(left + " & " + right + " \\\\")
    lines.extend([
        "\\bottomrule",
        "\\end{tabular}%",
        "}",
        "\\par\\smallskip",
        "\\footnotesize{\\textit{Nota:} Valores de $p$ ajustados por Holm-Bonferroni em negrito indicam diferença estatisticamente significativa ao nível $\\alpha = 0{,}05$.}",
        "\\end{table}",
        "",
    ])
    path.write_text("\n".join(lines))


def copy_dissertation_figures(figures: Path, dest: Path) -> None:
    dest.mkdir(parents=True, exist_ok=True)
    for stem in (
        "gap_boxplot_E",
        "gap_boxplot_X",
        "gap_bks_boxplot_E",
        "gap_bks_boxplot_X",
        "cs_ablation_pareto",
        "rank_summary",
        "gap_bar_E",
        "gap_bar_X",
        "cs_ablation_pareto_bks",
    ):
        src = figures / f"{stem}.pdf"
        if src.exists():
            shutil.copy2(src, dest / f"{stem}.pdf")


def git_sha(repo: Path) -> str:
    try:
        return subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=repo, text=True).strip()
    except (subprocess.CalledProcessError, FileNotFoundError):
        return "unknown"


def write_run_metadata(repo: Path, output_dir: Path, protocol: str, seeds: list[int],
                       suite: str, raw_csv: Path) -> None:
    compiler = "unknown"
    try:
        compiler = subprocess.check_output(["g++", "--version"], text=True).splitlines()[0]
    except (subprocess.CalledProcessError, FileNotFoundError, IndexError):
        pass
    payload = {
        "git_commit_sha": git_sha(repo),
        "compiler": compiler,
        "compiler_flags": "-O3",
        "cmake_build_type": "Release",
        "protocol": protocol,
        "suite": suite,
        "seed_range": seeds,
        "utc_timestamp": datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ"),
        "raw_csv": str(raw_csv),
        "official_formula": "25000 * n, n = |I| + 1 + |F| = customers + depot + charging stations",
    }
    (output_dir / "run_metadata.json").write_text(json.dumps(payload, indent=2) + "\n")


def write_instance_summary(core_summary: pd.DataFrame, path: Path) -> None:
    best = (
        core_summary.sort_values(["instance", "best"])
        .groupby("instance", as_index=False)
        .first()
    )
    lines = [
        "| Instance | Best config | Best | Gap 2020 % | Gap updated BKS % | Feasible % |",
        "|---|---|---:|---:|---:|---:|",
    ]
    for row in best.itertuples(index=False):
        lines.append(
            f"| {row.instance} | {row.config} | {row.best:.3f} | "
            f"{row.best_gap_2020:.2f} | {row.best_gap_bks_updated:.2f} | {row.feasibility_pct:.0f} |"
        )
    path.write_text("\n".join(lines) + "\n")


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--raw", default="experiments/results/phase3_raw.csv")
    parser.add_argument("--bks", default="experiments/bks_2020_2026.csv")
    parser.add_argument("--output-dir", default="experiments/results")
    parser.add_argument("--shards-dir", default="",
                        help="optional directory of shard CSVs to merge before analysis")
    parser.add_argument("--merge-existing", default="",
                        help="existing raw CSV kept as base when merging shards (partial reruns)")
    parser.add_argument("--merge-shards-dir", default="",
                        help="extra shard CSV directory merged before --shards-dir")
    parser.add_argument("--protocol", default="fast")
    parser.add_argument("--suite", default="all")
    parser.add_argument("--seeds", default="")
    parser.add_argument("--dissertation", action="store_true",
                        help="also regenerate dissertation tables and vector figures")
    parser.add_argument("--dissertation-dir", default="",
                        help="write dissertation tables to <dir>/tabelas and figures to <dir>/imagens "
                             "(e.g. a clone of the dissertation repository); implies --dissertation")
    args = parser.parse_args()

    repo = Path(__file__).resolve().parents[1]
    output_dir = (repo / args.output_dir).resolve()
    figures = output_dir / "figures"
    output_dir.mkdir(parents=True, exist_ok=True)
    raw_path = (repo / args.raw).resolve()
    if args.shards_dir:
        shards_dir = (repo / args.shards_dir).resolve()
        raw_path = merge_shard_csvs(shards_dir, output_dir / "phase3_raw.csv",
                                   args.merge_existing, args.merge_shards_dir)

    df = pd.read_csv(raw_path)
    bks = load_bks((repo / args.bks).resolve())
    df = attach_reference_gaps(df, bks)
    df["feasible_flag"] = df["feasible"].astype(str).str.lower().isin(["yes", "true", "1"])
    if "official_feasible" in df.columns:
        df["feasible_flag"] = df["official_feasible"].astype(str).str.lower().isin(["yes", "true", "1"])
    df["config"] = df.apply(config_label, axis=1)
    df.to_csv(output_dir / "phase3_raw_with_bks.csv", index=False)

    core = df[df["suite"] == "core"].copy()
    ablation = df[df["suite"] == "cs-ablation"].copy()
    n_seeds = int(df["seed"].nunique()) if not df.empty else 0
    protocol = args.protocol
    if "protocol" in df.columns and df["protocol"].notna().any():
        protocol = str(df["protocol"].dropna().iloc[0])

    if args.dissertation_dir:
        args.dissertation = True
        dissertation_root = Path(args.dissertation_dir)
        if not dissertation_root.is_absolute():
            dissertation_root = repo / dissertation_root
        dissertation_tables = dissertation_root / "tabelas"
        dissertation_figures = dissertation_root / "imagens"
        dissertation_tables.mkdir(parents=True, exist_ok=True)
        dissertation_figures.mkdir(parents=True, exist_ok=True)
    else:
        dissertation_tables = repo / "dissertation" / "estrutura" / "tabelas"
        dissertation_figures = repo / "dissertation" / "estrutura" / "imagens"
    if args.dissertation and not args.dissertation_dir and not (repo / "dissertation").is_dir():
        print("dissertation/ not found; skipping dissertation tables and figures")
        args.dissertation = False

    if not core.empty:
        core_summary = summarize(core)
        core_summary.to_csv(output_dir / "phase3_core_summary.csv", index=False)
        write_main_table(core_summary, output_dir / "table_main_results.tex")
        write_instance_summary(core_summary, output_dir / "instance_best_summary.md")
        plot_gaps(core, figures)
        if core["config"].nunique() >= 3 and core["instance"].nunique() >= 3:
            stats_md, wilcoxon, friedman = friedman_and_wilcoxon(core)
            (output_dir / "stats_summary.md").write_text(stats_md)
            write_stats_table(wilcoxon, friedman, output_dir / "stats_summary.tex")
            write_stats_table(wilcoxon, friedman, output_dir / "table_stats.tex")
            plot_ranks(friedman["mean_ranks"], figures)
            print(stats_md)
            if args.dissertation:
                write_dissertation_factorial(core_summary, friedman, dissertation_tables / "tab_fatorial_gaps.tex",
                                             n_seeds, protocol)
                write_dissertation_champion(core, bks, dissertation_tables / "tab_melhor_config.tex", n_seeds)
                write_dissertation_wilcoxon(wilcoxon, friedman, dissertation_tables / "tab_wilcoxon.tex")
        elif args.dissertation:
            write_dissertation_champion(core, bks, dissertation_tables / "tab_melhor_config.tex", n_seeds)

    if not ablation.empty:
        ablation_summary = (
            ablation.groupby(["instance", "cs_strategy"], as_index=False).agg(
                best=("best_fitness", "min"),
                mean=("best_fitness", "mean"),
                std=("best_fitness", "std"),
                feasibility_pct=("feasible_flag", "mean"),
                mean_runtime=("runtime_sec", "mean"),
                mean_gap_2020=("gap_2020_pct", "mean"),
                mean_gap_bks_updated=("gap_bks_updated_pct", "mean"),
            )
        )
        ablation_summary["feasibility_pct"] *= 100.0
        ablation_summary.to_csv(output_dir / "phase3_cs_ablation_summary.csv", index=False)
        write_ablation_table(ablation_summary, output_dir / "table_cs_ablation.tex")
        plot_ablation(ablation, figures)
        if args.dissertation:
            write_dissertation_ablation(ablation, dissertation_tables / "tab_ablacao_cs.tex", n_seeds)

    if args.dissertation:
        copy_dissertation_figures(figures, dissertation_figures)

    seeds = sorted(int(s) for s in df["seed"].unique()) if not df.empty else []
    if args.seeds:
        from protocol import parse_seeds
        seeds = parse_seeds(args.seeds)
    write_run_metadata(repo, output_dir, protocol, seeds, args.suite, raw_path)
    print(f"wrote analysis under {output_dir}")


if __name__ == "__main__":
    main()
