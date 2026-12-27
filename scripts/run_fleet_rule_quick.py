#!/usr/bin/env python3
"""Short cap vs official fleet-rule check. Not a dissertation benchmark."""

from __future__ import annotations

import argparse
import statistics
import subprocess
import sys
from pathlib import Path


INSTANCES = [
    "E-n22-k4",
    "E-n30-k3",
    "X-n143-k7",
    "X-n214-k11",
    "X-n459-k26",
]
CONFIGS = [
    ("gsga-rvnd", ["--cs-strategy", "hybrid", "--algorithm", "gsga-rvnd"]),
    ("brkga-opt-rvnd", ["--algorithm", "brkga-opt", "--brkga-rvnd", "--cs-strategy", "greedy"]),
]
RULES = ["cap", "official"]


def parse_report(text: str) -> tuple[float, int, int, bool]:
    distance = routes = fleet = None
    feasible = None
    for line in text.splitlines():
        if line.startswith("OFFICIAL_DISTANCE "):
            distance = float(line.split()[1])
        elif line.startswith("OFFICIAL_ROUTES "):
            routes = int(line.split()[1])
        elif line.startswith("FLEET_LIMIT "):
            fleet = int(line.split()[1])
        elif line.startswith("OFFICIAL_FEASIBLE "):
            feasible = line.split()[1] == "yes"
        elif line.startswith("ROUTES ") and routes is None:
            routes = int(line.split()[1])
    if None in (distance, routes, fleet, feasible):
        raise RuntimeError("missing report fields:\n" + text)
    return distance, routes, fleet, feasible


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--bin", default="build/MasterDegree")
    parser.add_argument("--seeds", default="1,2,3")
    parser.add_argument("--max-evals", type=int, default=800)
    parser.add_argument("--population", type=int, default=16)
    parser.add_argument("--output-dir", default="/tmp/fleet-rule-quick")
    args = parser.parse_args()

    root = Path(__file__).resolve().parents[1]
    binary = Path(args.bin)
    if not binary.is_absolute():
        binary = root / binary
    seeds = [int(s) for s in args.seeds.split(",") if s]
    out_dir = Path(args.output_dir)
    out_dir.mkdir(parents=True, exist_ok=True)

    rows = []
    for label, extra in CONFIGS:
        for instance in INSTANCES:
            for rule in RULES:
                distances = []
                routes_used = []
                feasible_count = 0
                fleet_limit = None
                for seed in seeds:
                    cmd = [
                        str(binary),
                        *extra,
                        "--instance", str(root / "instances/2020Contest/adapted" / f"{instance}.evrp"),
                        "--seed", str(seed),
                        "--population", str(args.population),
                        "--max-evals", str(args.max_evals),
                        "--fleet-rule", rule,
                        "--penalty", "normalized",
                        "--output-dir", str(out_dir),
                    ]
                    subprocess.run(cmd, cwd=root, check=True, stdout=subprocess.DEVNULL)
                    report_name = f"{instance}.evrp_1000000_iterations_{args.population}_popSize_seed{seed}"
                    report = (out_dir / report_name).read_text()
                    distance, routes, fleet, feasible = parse_report(report)
                    distances.append(distance)
                    routes_used.append(routes)
                    feasible_count += int(feasible)
                    fleet_limit = fleet
                    print(
                        f"{label} {instance} {rule} seed={seed} "
                        f"dist={distance:.2f} routes={routes}/{fleet} feasible={feasible}",
                        flush=True,
                    )
                rows.append({
                    "config": label,
                    "instance": instance,
                    "rule": rule,
                    "vehicles": fleet_limit,
                    "best": min(distances),
                    "mean": statistics.mean(distances),
                    "routes_mean": statistics.mean(routes_used),
                    "routes_max": max(routes_used),
                    "feasible_pct": 100.0 * feasible_count / len(seeds),
                })

    print()
    print("| Config | Instance | Rule | VEHICLES | Best | Mean | Mean routes | Max routes | Feasible % |")
    print("|---|---|---|---:|---:|---:|---:|---:|---:|")
    for row in rows:
        print(
            f"| {row['config']} | {row['instance']} | {row['rule']} | {row['vehicles']} | "
            f"{row['best']:.2f} | {row['mean']:.2f} | {row['routes_mean']:.1f} | "
            f"{row['routes_max']} | {row['feasible_pct']:.0f} |"
        )
    return 0


if __name__ == "__main__":
    sys.exit(main())
