# ============================================================================
#  plot.py - reads the CSVs produced by benchmark.exe and makes the graphs.
#
#  Run AFTER benchmark.exe has produced sort_results.csv and search_results.csv
#
#  Setup (once):   pip install pandas matplotlib
#  Run:            python plot.py
# ============================================================================

import os
import pandas as pd
import matplotlib.pyplot as plt

os.makedirs("graphs", exist_ok=True)

sort = pd.read_csv("sort_results.csv")
search = pd.read_csv("search_results.csv")

sort_cols = [
    ("bubble_ms",    "Bubble Sort"),
    ("selection_ms", "Selection Sort"),
    ("insertion_ms", "Insertion Sort"),
    ("quick_ms",     "Quick Sort"),
    ("merge_ms",     "Merge Sort"),
]

# ---- Graph 1: all 5 sorts, linear y-axis (shows the dramatic divergence) ----
plt.figure(figsize=(9, 6))
for col, label in sort_cols:
    plt.plot(sort["size"], sort[col], marker="o", label=label)
plt.xlabel("Input size (n)")
plt.ylabel("Execution time (ms)")
plt.title("Sorting Algorithms: Execution Time vs Input Size")
plt.legend()
plt.grid(True, alpha=0.3)
plt.savefig("graphs/sort_comparison.png", dpi=150, bbox_inches="tight")
plt.close()

# ---- Graph 2: same data, logarithmic y-axis (all 5 visible together) ----
plt.figure(figsize=(9, 6))
for col, label in sort_cols:
    plt.plot(sort["size"], sort[col], marker="o", label=label)
plt.yscale("log")
plt.xlabel("Input size (n)")
plt.ylabel("Execution time (ms, log scale)")
plt.title("Sorting Algorithms: Execution Time vs Input Size (log scale)")
plt.legend()
plt.grid(True, alpha=0.3, which="both")
plt.savefig("graphs/sort_comparison_log.png", dpi=150, bbox_inches="tight")
plt.close()

# ---- Graph 3: the two searches ----
plt.figure(figsize=(9, 6))
plt.plot(search["size"], search["linear_ms"], marker="o", label="Linear Search")
plt.plot(search["size"], search["binary_ms"], marker="o", label="Binary Search")
plt.xlabel("Input size (n)")
plt.ylabel(f"Time for 10,000 searches (ms)")
plt.title("Searching Algorithms: Execution Time vs Input Size")
plt.legend()
plt.grid(True, alpha=0.3)
plt.savefig("graphs/search_comparison.png", dpi=150, bbox_inches="tight")
plt.close()

print("Saved 3 graphs in the graphs/ folder:")
print("  graphs/sort_comparison.png")
print("  graphs/sort_comparison_log.png")
print("  graphs/search_comparison.png")
