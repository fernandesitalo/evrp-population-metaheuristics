#!/usr/bin/env python3
"""Shared IEEE WCCI 2020 EVRP experiment protocol helpers."""

from __future__ import annotations

import csv
from pathlib import Path

OFFICIAL_EVALS_PER_NODE = 25000

BKS_2020 = {
    "E-n22-k4": 384.67,
    "E-n23-k3": 571.94,
    "E-n30-k3": 509.47,
    "E-n33-k4": 840.14,
    "E-n51-k5": 529.90,
    "E-n76-k7": 692.64,
    "E-n101-k8": 839.29,
    "X-n143-k7": 16028.05,
    "X-n214-k11": 11323.56,
    "X-n351-k40": 27064.88,
    "X-n459-k26": 25370.80,
    "X-n573-k30": 51929.24,
    "X-n685-k75": 71345.40,
    "X-n749-k98": 81002.01,
    "X-n819-k171": 164289.95,
    "X-n916-k207": 341649.91,
    "X-n1001-k43": 77476.36,
}

INSTANCES = list(BKS_2020.keys())
E_INSTANCES = [name for name in INSTANCES if name.startswith("E-")]
ABLATION_INSTANCES = E_INSTANCES + ["X-n143-k7", "X-n214-k11", "X-n459-k26"]

CORE_CONFIGS = [
    {"algorithm": "brkga-simple", "cs_strategy": "greedy", "local_search": "none"},
    {"algorithm": "brkga-dp", "cs_strategy": "greedy", "local_search": "none"},
    {"algorithm": "brkga-opt", "cs_strategy": "greedy", "local_search": "none"},
    {"algorithm": "brkga-opt", "cs_strategy": "hybrid", "local_search": "rvnd"},
    {"algorithm": "ga", "cs_strategy": "greedy", "local_search": "none"},
    {"algorithm": "gsga", "cs_strategy": "greedy", "local_search": "none"},
    {"algorithm": "gsga-rvnd", "cs_strategy": "greedy", "local_search": "rvnd"},
    {"algorithm": "gsga-rvnd", "cs_strategy": "hybrid", "local_search": "rvnd"},
]

CHAMPION_CONFIG = {
    "algorithm": "gsga-rvnd",
    "cs_strategy": "hybrid",
    "local_search": "rvnd",
}

CSV_FIELDS = [
    "instance",
    "algorithm",
    "cs_strategy",
    "local_search",
    "seed",
    "best_fitness",
    "feasible",
    "routes",
    "fleet_limit",
    "runtime_sec",
    "gap_2020_pct",
    "gap_bks_updated_pct",
    "suite",
    "official_feasible",
    "official_distance",
    "evals",
    "max_evals",
    "protocol",
]


def parse_seeds(spec: str) -> list[int]:
    seeds: list[int] = []
    for token in spec.split(","):
        token = token.strip()
        if not token:
            continue
        if "-" in token:
            start_s, end_s = token.split("-", 1)
            start, end = int(start_s), int(end_s)
            if end < start:
                raise ValueError(f"invalid seed range: {token}")
            seeds.extend(range(start, end + 1))
        else:
            seeds.append(int(token))
    if not seeds:
        raise ValueError("no seeds provided")
    return seeds


def load_bks_tables(repo: Path) -> tuple[dict[str, float], dict[str, float]]:
    path = repo / "experiments" / "bks_2020_2026.csv"
    bks_2020: dict[str, float] = {}
    bks_updated: dict[str, float] = {}
    with path.open() as handle:
        reader = csv.DictReader(handle)
        for row in reader:
            bks_2020[row["instance"]] = float(row["bks_2020"])
            bks_updated[row["instance"]] = float(row["bks_updated"])
    return bks_2020, bks_updated


def official_problem_size(repo: Path, instance: str) -> int:
    """n = |I| + 1 + |F| from the adapted contest file node list."""
    path = repo / "instances/2020Contest/adapted" / f"{instance}.evrp"
    customers = stations = depots = 0
    with path.open() as handle:
        next(handle)
        for line in handle:
            if line.startswith("Q "):
                break
            parts = line.split()
            if len(parts) < 2:
                continue
            kind = parts[1]
            if kind == "c":
                customers += 1
            elif kind == "f":
                stations += 1
            elif kind == "d":
                depots += 1
    return customers + depots + stations


def official_max_evals(repo: Path, instance: str) -> int:
    return OFFICIAL_EVALS_PER_NODE * official_problem_size(repo, instance)


def instance_budget(name: str) -> tuple[float, int]:
    if name.startswith("E-"):
        return 2.0, 16
    if name in {"X-n143-k7", "X-n214-k11"}:
        return 6.0, 12
    return 8.0, 10


def shard_instances(instances: list[str], shard_index: int, shard_count: int) -> list[str]:
    if shard_count <= 1:
        return instances
    if shard_index < 0 or shard_index >= shard_count:
        raise ValueError("shard-index must be in [0, shard-count)")
    return [name for i, name in enumerate(instances) if i % shard_count == shard_index]
