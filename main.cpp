// ============================================================================
//  DAA Assignment - Experimental Performance Analysis of
//  Searching and Sorting Algorithms
//
//  Single self-contained program:
//    - 7 algorithms (Linear/Binary Search, Bubble/Selection/Insertion/Quick/Merge Sort)
//    - pins itself to ONE CPU core (so the OS does not migrate it mid-run)
//    - runs each algorithm k times per input size and averages
//    - writes sort_results.csv and search_results.csv
//
//  Compile (MinGW g++):  g++ -O2 -std=c++17 main.cpp -o benchmark.exe
//  Run:                  .\benchmark.exe
// ============================================================================

#include <iostream>
#include <fstream>
#include <vector>
#include <random>
#include <chrono>
#include <algorithm>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;
using namespace std::chrono;

// A "sink" the optimizer cannot remove. We feed results of every sort/search
// into it so that g++ -O2 does NOT delete our work as "unused" and give us
// fake near-zero timings.
volatile long long g_sink = 0;

// ======================= SEARCHING ALGORITHMS =======================

int linearSearch(const vector<int>& a, int key) {
    for (int i = 0; i < (int)a.size(); ++i)
        if (a[i] == key) return i;
    return -1;
}

// Requires 'a' to be sorted ascending.
int binarySearch(const vector<int>& a, int key) {
    int lo = 0, hi = (int)a.size() - 1;
    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;
        if (a[mid] == key)      return mid;
        else if (a[mid] < key)  lo = mid + 1;
        else                    hi = mid - 1;
    }
    return -1;
}

// ======================= SORTING ALGORITHMS =======================

void bubbleSort(vector<int>& a) {
    int n = (int)a.size();
    for (int i = 0; i < n - 1; ++i) {
        bool swapped = false;
        for (int j = 0; j < n - 1 - i; ++j)
            if (a[j] > a[j + 1]) { swap(a[j], a[j + 1]); swapped = true; }
        if (!swapped) break;            // already sorted, stop early
    }
}

void selectionSort(vector<int>& a) {
    int n = (int)a.size();
    for (int i = 0; i < n - 1; ++i) {
        int minIdx = i;
        for (int j = i + 1; j < n; ++j)
            if (a[j] < a[minIdx]) minIdx = j;
        swap(a[i], a[minIdx]);
    }
}

void insertionSort(vector<int>& a) {
    int n = (int)a.size();
    for (int i = 1; i < n; ++i) {
        int key = a[i];
        int j = i - 1;
        while (j >= 0 && a[j] > key) { a[j + 1] = a[j]; --j; }
        a[j + 1] = key;
    }
}

int partitionLomuto(vector<int>& a, int low, int high) {
    int pivot = a[high];
    int i = low - 1;
    for (int j = low; j < high; ++j)
        if (a[j] < pivot) { ++i; swap(a[i], a[j]); }
    swap(a[i + 1], a[high]);
    return i + 1;
}
void quickSortRec(vector<int>& a, int low, int high) {
    if (low < high) {
        int p = partitionLomuto(a, low, high);
        quickSortRec(a, low, p - 1);
        quickSortRec(a, p + 1, high);
    }
}
void quickSort(vector<int>& a) {
    if (!a.empty()) quickSortRec(a, 0, (int)a.size() - 1);
}

void mergeHalves(vector<int>& a, int l, int m, int r) {
    vector<int> left(a.begin() + l, a.begin() + m + 1);
    vector<int> right(a.begin() + m + 1, a.begin() + r + 1);
    int i = 0, j = 0, k = l;
    while (i < (int)left.size() && j < (int)right.size())
        a[k++] = (left[i] <= right[j]) ? left[i++] : right[j++];
    while (i < (int)left.size())  a[k++] = left[i++];
    while (j < (int)right.size()) a[k++] = right[j++];
}
void mergeSortRec(vector<int>& a, int l, int r) {
    if (l < r) {
        int m = l + (r - l) / 2;
        mergeSortRec(a, l, m);
        mergeSortRec(a, m + 1, r);
        mergeHalves(a, l, m, r);
    }
}
void mergeSort(vector<int>& a) {
    if (!a.empty()) mergeSortRec(a, 0, (int)a.size() - 1);
}

// ======================= HELPERS =======================

vector<int> randomVector(int n, mt19937& rng) {
    uniform_int_distribution<int> dist(0, 1'000'000'000);
    vector<int> v(n);
    for (int& x : v) x = dist(rng);
    return v;
}

// Times a sort by copying 'base' (so every algorithm sorts identical data),
// sorting the copy, and returning milliseconds. Feeds the sorted result into
// g_sink so the optimizer keeps the work.
template <typename SortFn>
double timeSort(SortFn sortFn, const vector<int>& base) {
    vector<int> a = base;
    auto t0 = steady_clock::now();
    sortFn(a);
    auto t1 = steady_clock::now();
    g_sink += a.front() + a[a.size() / 2] + a.back();
    return duration<double, milli>(t1 - t0).count();
}

// ======================= MAIN =======================

int main() {
#ifdef _WIN32
    // ---- Pin this process to ONE core (core 7). ----
    // mask bit 7 -> 1 << 7 -> 0x80. This stops the OS from bouncing the
    // process between cores mid-run, which is the real source of timing noise.
    DWORD_PTR mask = (DWORD_PTR)1 << 7;       // core 7
    if (SetProcessAffinityMask(GetCurrentProcess(), mask))
        cout << "Process pinned to CPU core 7." << endl;
    else
        cout << "Warning: could not set CPU affinity." << endl;

    // Ask the scheduler to prioritise us so background tasks interfere less.
    SetPriorityClass(GetCurrentProcess(), HIGH_PRIORITY_CLASS);
#endif

    // Fixed seed -> the whole experiment is reproducible. Re-running gives the
    // same datasets and therefore comparable numbers.
    mt19937 rng(42);

    // -------------------- SORTING EXPERIMENT --------------------
    // These sizes are safe for the O(n^2) sorts (Bubble/Selection/Insertion).
    vector<int> sortSizes = {1000, 2000, 3000, 4000, 5000,
                             6000, 7000, 8000, 9000, 10000};
    const int SORT_TRIALS = 5;   // average over 5 runs per size

    ofstream sf("sort_results.csv");
    sf << "size,bubble_ms,selection_ms,insertion_ms,quick_ms,merge_ms\n";
    cout << "\n--- Sorting experiment ---\n";
    for (int n : sortSizes) {
        double bub = 0, sel = 0, ins = 0, qck = 0, mrg = 0;
        for (int t = 0; t < SORT_TRIALS; ++t) {
            vector<int> base = randomVector(n, rng);
            bub += timeSort([](vector<int>& v){ bubbleSort(v);    }, base);
            sel += timeSort([](vector<int>& v){ selectionSort(v); }, base);
            ins += timeSort([](vector<int>& v){ insertionSort(v); }, base);
            qck += timeSort([](vector<int>& v){ quickSort(v);     }, base);
            mrg += timeSort([](vector<int>& v){ mergeSort(v);     }, base);
        }
        bub /= SORT_TRIALS; sel /= SORT_TRIALS; ins /= SORT_TRIALS;
        qck /= SORT_TRIALS; mrg /= SORT_TRIALS;
        sf << n << "," << bub << "," << sel << "," << ins << ","
           << qck << "," << mrg << "\n";
        cout << "  n=" << n << " done\n";
    }
    sf.close();

    // -------------------- SEARCHING EXPERIMENT --------------------
    // Both searches are fast, so we can use larger sizes. For each size we run
    // NUM_QUERIES lookups in a loop and time the whole loop (a single lookup is
    // too fast to measure reliably).
    vector<int> searchSizes = {5000, 10000, 15000, 20000, 25000,
                               30000, 35000, 40000, 45000, 50000};
    const int SEARCH_TRIALS = 5;
    const int NUM_QUERIES   = 10000;

    ofstream ef("search_results.csv");
    ef << "size,linear_ms,binary_ms\n";
    cout << "\n--- Searching experiment ---\n";
    uniform_int_distribution<int> qdist(0, 1'000'000'000);

    for (int n : searchSizes) {
        vector<int> base = randomVector(n, rng);
        sort(base.begin(), base.end());        // binary search needs sorted data

        vector<int> queries(NUM_QUERIES);
        for (int& q : queries) q = qdist(rng);

        double lin = 0, bin = 0;
        for (int t = 0; t < SEARCH_TRIALS; ++t) {
            long long s1 = 0;
            auto t0 = steady_clock::now();
            for (int q : queries) s1 += linearSearch(base, q);
            auto t1 = steady_clock::now();
            lin += duration<double, milli>(t1 - t0).count();
            g_sink += s1;

            long long s2 = 0;
            auto t2 = steady_clock::now();
            for (int q : queries) s2 += binarySearch(base, q);
            auto t3 = steady_clock::now();
            bin += duration<double, milli>(t3 - t2).count();
            g_sink += s2;
        }
        lin /= SEARCH_TRIALS; bin /= SEARCH_TRIALS;
        ef << n << "," << lin << "," << bin << "\n";
        cout << "  n=" << n << " done\n";
    }
    ef.close();

    cout << "\nAll experiments complete.\n";
    cout << "Wrote sort_results.csv and search_results.csv\n";
    cout << "(verification checksum: " << g_sink << ")\n";
    return 0;
}
