#!/usr/bin/env python3
"""Quick legacy vs normalized penalty comparison. Not a dissertation benchmark."""

from __future__ import annotations

import argparse
import os
import re
import statistics
import subprocess
import sys
from pathlib import Path


INSTANCES = [
    "E-n22-k4",
    "E-n23-k3",
    "E-n30-k3",
    "E-n33-k4",
    "E-n51-k5",
    "X-n143-k7",
]
ALGORITHMS = ["brkga-simple", "brkga-dp"]
PENALTIES = ["legacy", "normalized"]


def parse_report(text: str) -> tuple[float, bool]:
    distance = None
    feasible = None
    for line in text.splitlines():
        if line.startswith("OFFICIAL_DISTANCE "):
            distance = float(line.split()[1])
        elif line.startswith("OFFICIAL_FEASIBLE "):
            feasible = line.split()[1] == "yes"
    if distance is None or feasible is None:
        raise RuntimeError("missing official verifier fields:\n" + text)
    return distance, feasible


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--bin", default="build/MasterDegree")
    parser.add_argument("--seeds", default="1,2,3,4,5")
    parser.add_argument("--max-evals", type=int, default=1500)
    parser.add_argument("--population", type=int, default=24)
    parser.add_argument("--output-dir", default="/tmp/penalty-sanity")
    args = parser.parse_args()

    root = Path(__file__).resolve().parents[1]
    binary = Path(args.bin)
    if not binary.is_absolute():
        binary = root / binary
    seeds = [int(s) for s in args.seeds.split(",") if s]
    out_dir = Path(args.output_dir)
    out_dir.mkdir(parents=True, exist_ok=True)

    rows = []
    for algorithm in ALGORITHMS:
        for instance in INSTANCES:
            for penalty in PENALTIES:
                distances = []
                feasible_count = 0
                for seed in seeds:
                    cmd = [
                        str(binary),
                        "--algorithm", algorithm,
                        "--instance", str(root / "instances/2020Contest/adapted" / f"{instance}.evrp"),
                        "--seed", str(seed),
                        "--population", str(args.population),
                        "--max-evals", str(args.max_evals),
                        "--penalty", penalty,
                        "--output-dir", str(out_dir),
                    ]
                    subprocess.run(cmd, cwd=root, check=True, stdout=subprocess.DEVNULL)
                    report_name = f"{instance}.evrp_1000000_iterations_{args.population}_popSize_seed{seed}"
                    report = (out_dir / report_name).read_text()
                    distance, feasible = parse_report(report)
                    distances.append(distance)
                    feasible_count += int(feasible)
                    print(
                        f"{algorithm} {instance} {penalty} seed={seed} "
                        f"dist={distance:.2f} feasible={feasible}",
                        flush=True,
                    )
                rows.append({
                    "algorithm": algorithm,
                    "instance": instance,
                    "penalty": penalty,
                    "best": min(distances),
                    "mean": statistics.mean(distances),
                    "feasible_pct": 100.0 * feasible_count / len(seeds),
                })

    print()
    print("| Algorithm | Instance | Penalty | Best | Mean | Feasible % |")
    print("|---|---|---|---:|---:|---:|")
    for row in rows:
        print(
            f"| {row['algorithm']} | {row['instance']} | {row['penalty']} | "
            f"{row['best']:.2f} | {row['mean']:.2f} | {row['feasible_pct']:.0f} |"
        )
    return 0


if __name__ == "__main__":
    sys.exit(main())
