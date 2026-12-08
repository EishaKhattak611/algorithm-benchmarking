# Algorithm Benchmarking

Experimental comparison of seven searching and sorting algorithms in C++, testing how
closely measured run times follow their theoretical time complexities. Group project for
Design and Analysis of Algorithms at IMSciences, Peshawar, by Eisha Khattak (group leader),
Munazza Sana and Muhammad Ghani.

## Algorithms

| Algorithm | Average time complexity |
| --- | --- |
| Linear Search | O(n) |
| Binary Search | O(log n) |
| Bubble Sort (with early exit) | O(n²) |
| Selection Sort | O(n²) |
| Insertion Sort | O(n²) |
| Quick Sort (Lomuto partition) | O(n log n) |
| Merge Sort | O(n log n) |

## Key results

For a tenfold increase in input size:
- The quadratic sorts slowed by about 100x (Selection 105x, Insertion 100x, Bubble 132x)
- Quick Sort slowed by 13.4x, against the 13.3x predicted for O(n log n)
- Linear Search slowed by 10x, while Binary Search slowed by only about 1.2x
- Quick Sort was about 3x faster than Merge Sort at n = 10,000, a constant-factor
  difference from its in-place partitioning

The full analysis, tables and graphs are in `DAA_Report.pdf`.

## Method
- Sorting tested at n = 1,000 to 10,000; searching at n = 5,000 to 50,000
  (10,000 lookups per measurement)
- 5 trials per size, averaged, with a fixed random seed (42) so runs are reproducible
- Timed with `std::chrono::steady_clock`, compiled with `-O2`
- Process pinned to one CPU core at high priority to reduce timing noise

## Files
- `main.cpp`: the algorithms and the benchmark; writes `sort_results.csv` and `search_results.csv`
- `plot.py`: turns the CSV results into graphs
- `graphs/`: the three generated graphs
- `DAA_Report.pdf`: the full report

## How to run
Needs g++ (C++17) and Python 3. Windows only, because `main.cpp` uses the Windows API
to pin itself to one CPU core.

1. Compile: `g++ -O2 -std=c++17 main.cpp -o benchmark.exe`
2. Run: `.\benchmark.exe` (writes the two CSV files)
3. Plot: `pip install pandas matplotlib`, then `python plot.py` (saves 3 graphs to `graphs/`)

For consistent timings, keep the laptop plugged in, use the High Performance power plan
and close other apps first. The program pins itself to logical processor 7, so it expects
at least 8 logical cores; on a machine with fewer, change the affinity mask in `main.cpp`.
