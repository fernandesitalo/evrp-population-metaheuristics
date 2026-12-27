#!/usr/bin/env python3
"""Multi-seed factorial runner for the IEEE WCCI 2020 EVRP suite."""

from __future__ import annotations

import argparse
import csv
import os
import re
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor, as_completed
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from protocol import (  # noqa: E402
    ABLATION_INSTANCES,
    CHAMPION_CONFIG,
    CORE_CONFIGS,
    CSV_FIELDS,
    INSTANCES,
    instance_budget,
    load_bks_tables,
    official_max_evals,
    parse_seeds,
    shard_instances,
)


def parse_report(text: str) -> dict:
    def grab(pattern: str, default: str = "") -> str:
        match = re.search(pattern, text, flags=re.MULTILINE)
        return match.group(1) if match else default

    fitness = grab(r"^FITNESS\s+([0-9.eE+-]+)", "")
    official = grab(r"^OFFICIAL_DISTANCE\s+([0-9.eE+-]+)", fitness or "inf")
    feasible = grab(r"^OFFICIAL_FEASIBLE\s+(\w+)", grab(r"^FEASIBLE\s+(\w+)", "no"))
    return {
        "best_fitness": float(official if official else fitness or "inf"),
        "feasible": feasible,
        "routes": int(grab(r"^ROUTES\s+(\d+)", "0")),
        "fleet_limit": int(grab(r"^FLEET_LIMIT\s+(\d+)", "0")),
        "runtime_sec": float(grab(r"^TIME_MS\s+([0-9.eE+-]+)", "0")) / 1000.0,
        "official_feasible": grab(r"^OFFICIAL_FEASIBLE\s+(\w+)", "no"),
        "official_distance": float(official if official else "inf"),
        "evals": int(float(grab(r"^EVALS\s+([0-9.eE+-]+)", "0"))),
        "max_evals": int(float(grab(r"^MAX_EVALS\s+([0-9.eE+-]+)", "0"))),
    }


def run_one(binary: Path, repo: Path, instance: str, config: dict, seed: int,
            output_dir: Path, dump_dir: Path | None,
            bks_2020: dict[str, float], bks_updated: dict[str, float],
            protocol: str) -> dict:
    time_limit, population = instance_budget(instance)
    instance_path = repo / "instances/2020Contest/adapted" / f"{instance}.evrp"
    run_dir = output_dir / "logs" / config["suite"] / (
        f"{config['algorithm']}_{config['cs_strategy']}_{config['local_search']}"
    )
    run_dir.mkdir(parents=True, exist_ok=True)
    dump_path = None
    cmd = [
        str(binary),
        "--algorithm", config["algorithm"],
        "--instance", str(instance_path),
        "--seed", str(seed),
        "--population", str(population),
        "--cs-strategy", config["cs_strategy"],
        "--local-search", config["local_search"],
        "--output-dir", str(run_dir),
        "--protocol", protocol,
    ]
    if protocol == "official":
        cmd.extend(["--max-evals", str(official_max_evals(repo, instance))])
    else:
        cmd.extend(["--time-limit", str(time_limit)])
    if config["local_search"] == "rvnd" and config["algorithm"].startswith("brkga"):
        cmd.append("--brkga-rvnd")
    if dump_dir is not None and instance == "X-n1001-k43":
        dump_dir.mkdir(parents=True, exist_ok=True)
        dump_path = dump_dir / (
            f"{config['algorithm']}_{config['cs_strategy']}_{config['local_search']}_seed{seed}.sol"
        )
        cmd.extend(["--dump-solution", str(dump_path)])

    started = time.time()
    subprocess.check_call(cmd, stdout=subprocess.DEVNULL, cwd=str(repo))
    wall = time.time() - started
    generations = 1000000
    report_name = f"{instance}.evrp_{generations}_iterations_{population}_popSize_seed{seed}"
    text = (run_dir / report_name).read_text()
    parsed = parse_report(text)
    bks = bks_2020[instance]
    gap = 100.0 * (parsed["best_fitness"] - bks) / bks
    gap_updated = 100.0 * (parsed["best_fitness"] - bks_updated[instance]) / bks_updated[instance]
    row = {
        "instance": instance,
        "algorithm": config["algorithm"],
        "cs_strategy": config["cs_strategy"],
        "local_search": config["local_search"],
        "seed": seed,
        "best_fitness": parsed["best_fitness"],
        "feasible": parsed["feasible"],
        "routes": parsed["routes"],
        "fleet_limit": parsed["fleet_limit"],
        "runtime_sec": parsed["runtime_sec"] if parsed["runtime_sec"] > 0 else wall,
        "gap_2020_pct": gap,
        "gap_bks_updated_pct": gap_updated,
        "suite": config["suite"],
        "official_feasible": parsed["official_feasible"],
        "official_distance": parsed["official_distance"],
        "evals": parsed["evals"],
        "max_evals": parsed["max_evals"],
        "protocol": protocol,
    }
    if dump_path is not None:
        row["dump_solution"] = str(dump_path)
    return row


def selected_instances(suite: str, requested: list[str] | None) -> list[str]:
    if requested:
        unknown = [name for name in requested if name not in INSTANCES]
        if unknown:
            raise SystemExit(f"unknown instances: {unknown}")
        pool = requested
    elif suite == "cs_ablation":
        pool = list(ABLATION_INSTANCES)
    else:
        pool = list(INSTANCES)
    return pool


def build_jobs(seeds: list[int], suite: str, instances: list[str]) -> list[tuple[str, dict, int]]:
    jobs = []
    factorial_instances = [name for name in instances if name in INSTANCES]
    ablation_instances = [name for name in instances if name in ABLATION_INSTANCES]
    if suite in {"factorial", "all"}:
        for instance in factorial_instances:
            for config in CORE_CONFIGS:
                tagged = dict(config)
                tagged["suite"] = "core"
                for seed in seeds:
                    jobs.append((instance, tagged, seed))
    if suite in {"cs_ablation", "all"}:
        for instance in ablation_instances:
            for strategy in ("greedy", "dp", "dijkstra", "hybrid"):
                tagged = {
                    "algorithm": "gsga-rvnd",
                    "cs_strategy": strategy,
                    "local_search": "rvnd",
                    "suite": "cs-ablation",
                }
                for seed in seeds:
                    jobs.append((instance, tagged, seed))
    if suite == "champion_only":
        for instance in factorial_instances:
            tagged = dict(CHAMPION_CONFIG)
            tagged["suite"] = "core"
            for seed in seeds:
                jobs.append((instance, tagged, seed))
    return jobs


def collect_rows_from_logs(output_dir: Path, bks_2020: dict[str, float],
                          bks_updated: dict[str, float], protocol: str) -> list[dict]:
    rows = []
    for suite in ("core", "cs-ablation"):
        suite_dir = output_dir / "logs" / suite
        if not suite_dir.exists():
            continue
        for run_dir in sorted(suite_dir.iterdir()):
            if not run_dir.is_dir():
                continue
            algorithm, cs_strategy, local_search = run_dir.name.split("_", 2)
            for report in sorted(run_dir.glob("*.evrp_*")):
                text = report.read_text(errors="ignore")
                if "FITNESS " not in text:
                    continue
                parsed = parse_report(text)
                name = report.name
                instance = name.split(".evrp_")[0]
                seed = int(name.rsplit("seed", 1)[1])
                bks = bks_2020[instance]
                rows.append({
                    "instance": instance,
                    "algorithm": algorithm,
                    "cs_strategy": cs_strategy,
                    "local_search": local_search,
                    "seed": seed,
                    "best_fitness": parsed["best_fitness"],
                    "feasible": parsed["feasible"],
                    "routes": parsed["routes"],
                    "fleet_limit": parsed["fleet_limit"],
                    "runtime_sec": parsed["runtime_sec"],
                    "gap_2020_pct": 100.0 * (parsed["best_fitness"] - bks) / bks,
                    "gap_bks_updated_pct": 100.0 * (parsed["best_fitness"] - bks_updated[instance]) / bks_updated[instance],
                    "suite": suite,
                    "official_feasible": parsed["official_feasible"],
                    "official_distance": parsed["official_distance"],
                    "evals": parsed["evals"],
                    "max_evals": parsed["max_evals"],
                    "protocol": protocol,
                })
    return rows


def write_csv(path: Path, rows: list[dict]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("w", newline="") as handle:
        writer = csv.DictWriter(handle, fieldnames=CSV_FIELDS, extrasaction="ignore")
        writer.writeheader()
        writer.writerows(rows)


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--binary", default="build/MasterDegree")
    parser.add_argument("--output-dir", default="experiments/results")
    parser.add_argument("--seeds", default="1,2,3,4,5,6,7,8,9,10")
    parser.add_argument("--jobs", type=int, default=max(1, os.cpu_count() or 1))
    parser.add_argument("--limit", type=int, default=0, help="optional cap for smoke tests")
    parser.add_argument("--resume", action="store_true",
                        help="skip jobs whose logs already contain a FITNESS line")
    parser.add_argument("--protocol", choices=("fast", "official"), default="fast")
    parser.add_argument("--suite", choices=("factorial", "cs_ablation", "champion_only", "all"),
                        default="all")
    parser.add_argument("--instances", default="",
                        help="comma-separated instance names; default depends on --suite")
    parser.add_argument("--algorithm", default="",
                        help="optional algorithm filter for sharded official runs")
    parser.add_argument("--cs-strategy", default="",
                        help="optional charging-station strategy filter")
    parser.add_argument("--local-search", default="",
                        help="optional local-search filter")
    parser.add_argument("--shard-index", type=int, default=0)
    parser.add_argument("--shard-count", type=int, default=1)
    parser.add_argument("--shard-csv", default="",
                        help="optional CSV path for this shard; default is phase3_raw.csv")
    args = parser.parse_args()

    repo = Path(__file__).resolve().parents[1]
    binary = (repo / args.binary).resolve()
    output_dir = (repo / args.output_dir).resolve()
    output_dir.mkdir(parents=True, exist_ok=True)
    seeds = parse_seeds(args.seeds)
    requested = [name.strip() for name in args.instances.split(",") if name.strip()]
    instances = selected_instances(args.suite, requested or None)
    instances = shard_instances(instances, args.shard_index, args.shard_count)
    jobs = build_jobs(seeds, args.suite, instances)
    if args.algorithm:
        jobs = [job for job in jobs if job[1]["algorithm"] == args.algorithm]
    if args.cs_strategy:
        jobs = [job for job in jobs if job[1]["cs_strategy"] == args.cs_strategy]
    if args.local_search:
        jobs = [job for job in jobs if job[1]["local_search"] == args.local_search]
    if args.limit > 0:
        jobs = jobs[: args.limit]
    if args.resume:
        kept = []
        for instance, config, seed in jobs:
            _, population = instance_budget(instance)
            run_dir = output_dir / "logs" / config["suite"] / (
                f"{config['algorithm']}_{config['cs_strategy']}_{config['local_search']}"
            )
            report = run_dir / f"{instance}.evrp_1000000_iterations_{population}_popSize_seed{seed}"
            if report.exists() and "FITNESS " in report.read_text(errors="ignore"):
                continue
            kept.append((instance, config, seed))
        print(f"resume: {len(jobs) - len(kept)} finished, {len(kept)} remaining", flush=True)
        jobs = kept

    dump_dir = output_dir / "solutions" / "X-n1001-k43"
    bks_2020, bks_updated = load_bks_tables(repo)
    rows = []
    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        futures = [
            pool.submit(
                run_one, binary, repo, instance, config, seed, output_dir, dump_dir,
                bks_2020, bks_updated, args.protocol,
            )
            for instance, config, seed in jobs
        ]
        for future in as_completed(futures):
            row = future.result()
            rows.append(row)
            print(
                f"{row['suite']:12} {row['algorithm']:12} {row['cs_strategy']:8} "
                f"{row['local_search']:4} {row['instance']:12} seed {row['seed']:2} "
                f"fit {row['best_fitness']:.3f} gap {row['gap_2020_pct']:.2f}% "
                f"feas {row['feasible']} evals {row['evals']} t {row['runtime_sec']:.2f}s",
                flush=True,
            )

    if args.resume:
        rows = collect_rows_from_logs(output_dir, bks_2020, bks_updated, args.protocol)
    rows.sort(key=lambda r: (r["suite"], r["instance"], r["algorithm"], r["cs_strategy"],
                             r["local_search"], r["seed"]))
    csv_path = Path(args.shard_csv) if args.shard_csv else output_dir / "phase3_raw.csv"
    if not csv_path.is_absolute():
        csv_path = (repo / csv_path).resolve()
    write_csv(csv_path, rows)
    print(f"wrote {csv_path} ({len(rows)} runs)")


if __name__ == "__main__":
    main()
