#!/usr/bin/env python3
"""Merge benchmark shards and regenerate summaries, statistics, tables, and figures."""

from __future__ import annotations

import argparse
import subprocess
import sys
from pathlib import Path


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--shards-dir", default="experiments/results/shards")
    parser.add_argument("--output-dir", default="experiments/results")
    parser.add_argument("--protocol", default="official")
    parser.add_argument("--suite", default="all")
    parser.add_argument("--seeds", default="1-20")
    parser.add_argument("--dissertation", action="store_true", default=True)
    parser.add_argument("--no-dissertation", action="store_false", dest="dissertation")
    parser.add_argument("--merge-existing", default="",
                        help="existing raw CSV kept as base; shard rows replace rows with the same key")
    parser.add_argument("--merge-shards-dir", default="",
                        help="extra directory of shard CSVs (e.g. from a previous run) merged before --shards-dir")
    parser.add_argument("--dissertation-dir", default="",
                        help="write dissertation tables/figures under <dir>/{tabelas,imagens}")
    args = parser.parse_args()

    repo = Path(__file__).resolve().parents[1]
    cmd = [
        sys.executable,
        str(repo / "experiments" / "analyze_phase3.py"),
        "--shards-dir", args.shards_dir,
        "--output-dir", args.output_dir,
        "--protocol", args.protocol,
        "--suite", args.suite,
        "--seeds", args.seeds,
    ]
    if args.dissertation:
        cmd.append("--dissertation")
    if args.dissertation_dir:
        cmd.extend(["--dissertation-dir", args.dissertation_dir])
    if args.merge_existing:
        cmd.extend(["--merge-existing", args.merge_existing])
    if args.merge_shards_dir:
        cmd.extend(["--merge-shards-dir", args.merge_shards_dir])
    subprocess.check_call(cmd, cwd=str(repo))


if __name__ == "__main__":
    main()
