#!/usr/bin/env python3
"""Reproducible Phase 2 vs Phase 2.5 comparison on the 2020 EVRP contest set."""

from __future__ import annotations

import argparse
import csv
import os
import re
import subprocess
import time
from concurrent.futures import ThreadPoolExecutor, as_completed
from pathlib import Path

# Best minima reported by the 2020 IEEE WCCI EVRP competition.
# X-n351-k40 in this repository corresponds to contest instance X-n352-k40.
# X-n573-k30 uses the best competition min across the three winning teams (51929.24).
BKS = {
    "E-n22-k4.evrp": 384.67,
    "E-n23-k3.evrp": 571.94,
    "E-n30-k3.evrp": 509.47,
    "E-n33-k4.evrp": 840.14,
    "E-n51-k5.evrp": 529.90,
    "E-n76-k7.evrp": 692.64,
    "E-n101-k8.evrp": 839.29,
    "X-n143-k7.evrp": 16028.05,
    "X-n214-k11.evrp": 11323.56,
    "X-n351-k40.evrp": 27064.88,
    "X-n459-k26.evrp": 25370.80,
    "X-n573-k30.evrp": 51929.24,
    "X-n1001-k43.evrp": 77476.36,
}

E_INSTANCES = [
    "E-n22-k4.evrp",
    "E-n23-k3.evrp",
    "E-n30-k3.evrp",
    "E-n33-k4.evrp",
    "E-n51-k5.evrp",
    "E-n76-k7.evrp",
    "E-n101-k8.evrp",
]
X_INSTANCES = [
    "X-n143-k7.evrp",
    "X-n214-k11.evrp",
    "X-n351-k40.evrp",
    "X-n459-k26.evrp",
    "X-n573-k30.evrp",
    "X-n1001-k43.evrp",
]


def parse_report(text: str) -> dict:
    def grab(pattern: str, default: str = "") -> str:
        match = re.search(pattern, text, flags=re.MULTILINE)
        return match.group(1) if match else default

    fitness = grab(r"^FITNESS\s+([0-9.eE+-]+)", "")
    if not fitness:
        fitness = grab(r"improved [^:]+:\s+([0-9.eE+-]+)", "inf")
    return {
        "fitness": float(fitness),
        "routes": int(grab(r"^ROUTES\s+(\d+)", grab(r"number routes\s+:\s+(\d+)", "0"))),
        "feasible": grab(r"^FEASIBLE\s+(\w+)", "no"),
        "capacity": grab(r"^CAPACITY\s+(\w+)", "no"),
        "battery": grab(r"^BATTERY\s+(\w+)", "no"),
        "fleet": grab(r"^FLEET\s+(\w+)", "no"),
        "time_ms": float(grab(r"^TIME_MS\s+([0-9.eE+-]+)", "0")),
    }


def run_one(binary: Path, instance: Path, label: str, seed: int, generations: int,
            population: int, extra_flags: list[str], output_dir: Path) -> dict:
    output_dir.mkdir(parents=True, exist_ok=True)
    cmd = [
        str(binary),
        "--algorithm", "gsga-rvnd",
        "--instance", str(instance),
        "--seed", str(seed),
        "--generations", str(generations),
        "--population", str(population),
        "--output-dir", str(output_dir),
        *extra_flags,
    ]
    started = time.time()
    subprocess.check_call(cmd, stdout=subprocess.DEVNULL)
    wall = time.time() - started
    report_name = f"{instance.name}_{generations}_iterations_{population}_popSize_seed{seed}"
    text = (output_dir / report_name).read_text()
    parsed = parse_report(text)
    parsed.update({
        "instance": instance.name,
        "label": label,
        "seed": seed,
        "generations": generations,
        "population": population,
        "wall_s": wall,
        "bks": BKS[instance.name],
        "gap_pct": 100.0 * (parsed["fitness"] - BKS[instance.name]) / BKS[instance.name],
    })
    return parsed


def budgets(instance_name: str) -> tuple[int, int, float]:
    if instance_name.startswith("E-"):
        return 30, 16, 0.40
    if instance_name.startswith("X-n143"):
        return 16, 12, 0.60
    if instance_name.startswith("X-n214"):
        return 16, 12, 0.70
    if instance_name.startswith("X-n351"):
        return 24, 12, 1.00
    if instance_name.startswith("X-n459"):
        return 10, 8, 0.80
    if instance_name.startswith("X-n573"):
        return 10, 8, 0.80
    return 8, 8, 0.80


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--binary", default="build/MasterDegree")
    parser.add_argument("--instances-dir", default="instances/2020Contest/adapted")
    parser.add_argument("--output-dir", default="outputs/phase2_5-benchmark")
    parser.add_argument("--seeds", default="1,2,3")
    parser.add_argument("--jobs", type=int, default=max(1, os.cpu_count() or 1))
    parser.add_argument("--skip-e", action="store_true")
    parser.add_argument("--skip-x", action="store_true")
    args = parser.parse_args()

    repo = Path(__file__).resolve().parents[1]
    binary = (repo / args.binary).resolve()
    instances_dir = (repo / args.instances_dir).resolve()
    output_dir = (repo / args.output_dir).resolve()
    seeds = [int(s) for s in args.seeds.split(",") if s]

    instances = []
    if not args.skip_e:
        instances.extend(E_INSTANCES)
    if not args.skip_x:
        instances.extend(X_INSTANCES)

    configs = {
        "phase2": [
            "--cs-strategy", "greedy",
            "--constructive-init", "off",
            "--granular", "off",
        ],
        "phase2_5": [
            "--cs-strategy", "hybrid",
            "--constructive-init", "auto",
            "--granular", "on",
        ],
    }

    jobs = []
    for name in instances:
        generations, population, rvnd_rate = budgets(name)
        for seed in seeds:
            for label, flags in configs.items():
                jobs.append((name, label, seed, generations, population, flags + ["--rvnd-rate", str(rvnd_rate)]))

    results = []
    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        futures = []
        for name, label, seed, generations, population, flags in jobs:
            run_dir = output_dir / label
            futures.append(pool.submit(
                run_one, binary, instances_dir / name, label, seed,
                generations, population, flags, run_dir
            ))
        for future in as_completed(futures):
            row = future.result()
            results.append(row)
            print(
                f"{row['label']:8} {row['instance']:16} seed {row['seed']} "
                f"fitness {row['fitness']:.3f} gap {row['gap_pct']:.2f}% "
                f"feasible {row['feasible']} routes {row['routes']} "
                f"time {row['time_ms']:.0f}ms",
                flush=True,
            )

    results.sort(key=lambda r: (r["instance"], r["label"], r["seed"]))
    csv_path = output_dir / "phase2_5_runs.csv"
    output_dir.mkdir(parents=True, exist_ok=True)
    with csv_path.open("w", newline="") as handle:
        writer = csv.DictWriter(handle, fieldnames=list(results[0].keys()))
        writer.writeheader()
        writer.writerows(results)
    print(f"wrote {csv_path}")


if __name__ == "__main__":
    main()
