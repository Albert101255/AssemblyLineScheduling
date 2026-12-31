#!/usr/bin/env python3
"""Generate reports/performance_graph.png from reports/benchmark_results.csv."""

import csv
from pathlib import Path

import matplotlib.pyplot as plt


def load_results(csv_path: Path):
    sizes = []
    data = {"ArrayQueue": {}, "LinkedQueue": {}}
    with csv_path.open("r", newline="") as f:
        reader = csv.DictReader(f)
        for row in reader:
            n = int(row["dataset_size"])
            qtype = row["queue_type"]
            if n not in sizes:
                sizes.append(n)
            data[qtype][n] = {
                "enqueue_ms": float(row["enqueue_ms"]),
                "traverse_ms": float(row["traverse_ms"]),
                "cancel_search_ms": float(row["cancel_search_ms"]),
                "dequeue_ms": float(row["dequeue_ms"]),
                "total_ms": float(row["total_ms"]),
                "memory_kb": float(row["estimated_structural_memory_bytes"]) / 1024.0,
            }
    sizes.sort()
    return sizes, data


def main():
    root = Path(__file__).resolve().parent.parent
    csv_path = root / "reports" / "benchmark_results.csv"
    out_path = root / "reports" / "performance_graph.png"

    sizes, data = load_results(csv_path)
    x = list(range(len(sizes)))
    labels = [f"{n:,}" for n in sizes]
    width = 0.36

    fig, axes = plt.subplots(2, 2, figsize=(12, 8))
    fig.suptitle(
        "ArrayQueue (Circular Array) vs LinkedQueue (Singly Linked List)",
        fontsize=14,
        fontweight="bold",
    )

    panels = [
        (axes[0, 0], "total_ms", "Total Execution Time", "Time (ms)"),
        (axes[0, 1], "enqueue_ms", "Enqueue Time", "Time (ms)"),
        (axes[1, 0], "cancel_search_ms", "Search & Cancel Time (<=200 ops)", "Time (ms)"),
        (axes[1, 1], "memory_kb", "Est. Structural Memory (excl. string heap)", "Memory (KB)"),
    ]

    for ax, key, title, ylabel in panels:
        arr_vals = [data["ArrayQueue"][n][key] for n in sizes]
        lnk_vals = [data["LinkedQueue"][n][key] for n in sizes]
        ax.bar([i - width / 2 for i in x], arr_vals, width, label="ArrayQueue", color="#2563eb")
        ax.bar([i + width / 2 for i in x], lnk_vals, width, label="LinkedQueue", color="#ea580c")
        ax.set_title(title, fontsize=11, fontweight="bold")
        ax.set_xlabel("Dataset Size (Orders)")
        ax.set_ylabel(ylabel)
        ax.set_xticks(x)
        ax.set_xticklabels(labels)
        ax.grid(axis="y", linestyle="--", alpha=0.4)
        ax.legend()

    plt.tight_layout(rect=[0, 0.02, 1, 0.95])
    fig.text(
        0.5,
        0.005,
        "Median of repeated trials after warm-up (std::chrono::steady_clock, C++17 -O2).",
        ha="center",
        fontsize=8,
        color="#555555",
    )
    plt.savefig(out_path, dpi=150)
    print(f"Saved graph to {out_path}")


if __name__ == "__main__":
    main()
