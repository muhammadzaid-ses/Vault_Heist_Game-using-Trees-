#ifndef MAX_HEAP_HPP
#define MAX_HEAP_HPP

#include <iostream>
#include "EventLog.hpp"

// Zero-based array heap. Layout of the array:
//   [0, heapSize)         -> active heap
//   [heapSize, arrayLen)  -> sorted region (extracted maxima, ascending towards the end)
class MaxHeap {
private:
    int* data;
    int capacity;
    int heapSize;
    int arrayLen;
    EventLog* log;
    long comparisons;
    long swaps;

    void emit(int t, int a = 0, int b = 0, int c = 0, int d = 0) const {
        if (log) log->add(t, a, b, c, d);
    }

    void ensure(int need) {
        if (need <= capacity) return;
        int newCap = capacity * 2;
        while (newCap < need) newCap *= 2;
        int* nd = new int[newCap];
        for (int i = 0; i < arrayLen; i++) nd[i] = data[i];
        delete[] data;
        data = nd;
        capacity = newCap;
    }

public:
    MaxHeap(int cap = 100) {
        capacity = cap < 4 ? 4 : cap;
        heapSize = 0;
        arrayLen = 0;
        data = new int[capacity];
        log = nullptr;
        comparisons = 0;
        swaps = 0;
    }
    ~MaxHeap() { delete[] data; }
    MaxHeap(const MaxHeap&) = delete;
    MaxHeap& operator=(const MaxHeap&) = delete;

    void setLog(EventLog* l) { log = l; }
    int getHeapSize() const { return heapSize; }
    int getArrayLen() const { return arrayLen; }
    int* getData() const { return data; }
    long getComparisons() const { return comparisons; }
    long getSwaps() const { return swaps; }
    void resetCounters() { comparisons = 0; swaps = 0; }

    // Loads raw state without heapifying (used by levels, undo and load)
    void setState(const int* arr, int n, int activeSize) {
        ensure(n);
        for (int i = 0; i < n; i++) data[i] = arr[i];
        arrayLen = n;
        heapSize = activeSize;
    }
    void clear() { heapSize = 0; arrayLen = 0; }

    // Swap two array cells (the only way elements move) - emits HEAP_SWAP
    void swapIdx(int i, int j) {
        emit(EV_HEAP_SWAP, i, j, data[i], data[j]);
        int t = data[i]; data[i] = data[j]; data[j] = t;
        swaps++;
    }

    void siftDown(int i, int currentHeapSize) {
        emit(EV_HEAPIFY_START, i, currentHeapSize);
        while (true) {
            int l = 2 * i + 1, r = 2 * i + 2, largest = i;
            if (l < currentHeapSize) { comparisons++; if (data[l] > data[largest]) largest = l; }
            if (r < currentHeapSize) { comparisons++; if (data[r] > data[largest]) largest = r; }
            if (largest == i) break;
            swapIdx(i, largest);
            i = largest;
        }
        emit(EV_HEAPIFY_DONE, i, currentHeapSize);
    }

    void siftUp(int i) {
        while (i > 0) {
            int parent = (i - 1) / 2;
            comparisons++;
            if (data[parent] < data[i]) { swapIdx(i, parent); i = parent; }
            else break;
        }
    }

    // Appends to the active heap. Any sorted region is discarded first.
    void insert(int value) {
        arrayLen = heapSize;
        ensure(arrayLen + 1);
        data[heapSize] = value;
        heapSize++;
        arrayLen++;
        siftUp(heapSize - 1);
    }

    // Bottom-up O(n) construction. inputArray may alias the internal buffer.
    void buildMaxHeap(const int* inputArray, int size) {
        emit(EV_HEAP_BUILD, size, size / 2 - 1);
        if (inputArray != data) {
            ensure(size);
            for (int i = 0; i < size; i++) data[i] = inputArray[i];
        }
        arrayLen = size;
        heapSize = size;
        for (int i = (heapSize / 2) - 1; i >= 0; i--) siftDown(i, heapSize);
    }

    // Swaps root with last active element, shrinks the heap, optionally repairs it.
    int extractMax(bool repair = true) {
        if (heapSize <= 0) return -999999;
        int rootVal = data[0];
        emit(EV_EXTRACT_MAX, rootVal, 0, heapSize);
        if (heapSize > 1) swapIdx(0, heapSize - 1);
        emit(EV_MARK_SORTED, heapSize - 1, rootVal);
        emit(EV_HEAP_SIZE_CHANGE, heapSize, heapSize - 1);
        heapSize--;
        if (repair && heapSize > 0) siftDown(0, heapSize);
        return rootVal;
    }

    // Sorts arr ascending in place (uses this object's internal buffer + events).
    void heapSort(int* arr, int size) {
        buildMaxHeap(arr, size);
        while (heapSize > 0) extractMax(true);
        for (int i = 0; i < size; i++) arr[i] = data[i];
        emit(EV_HEAP_SORT_COMPLETE);
    }

    // Standalone fast version for benchmarks (no events, counts work done)
    static void heapSortArray(int* a, int n, long& comps, long& swapCount) {
        comps = 0; swapCount = 0;
        for (int start = n / 2 - 1; start >= 0; start--) siftDownArr(a, start, n, comps, swapCount);
        for (int end = n - 1; end > 0; end--) {
            int t = a[0]; a[0] = a[end]; a[end] = t; swapCount++;
            siftDownArr(a, 0, end, comps, swapCount);
        }
    }
    // Bottom-up build only (benchmark of O(n) construction)
    static void buildArray(int* a, int n, long& comps, long& swapCount) {
        comps = 0; swapCount = 0;
        for (int start = n / 2 - 1; start >= 0; start--) siftDownArr(a, start, n, comps, swapCount);
    }
    static void siftDownArr(int* a, int i, int n, long& comps, long& swapCount) {
        while (true) {
            int l = 2 * i + 1, r = 2 * i + 2, largest = i;
            if (l < n) { comps++; if (a[l] > a[largest]) largest = l; }
            if (r < n) { comps++; if (a[r] > a[largest]) largest = r; }
            if (largest == i) return;
            int t = a[i]; a[i] = a[largest]; a[largest] = t; swapCount++;
            i = largest;
        }
    }

    bool isMaxHeap() const {
        for (int i = 0; i < heapSize; i++) {
            int l = 2 * i + 1, r = 2 * i + 2;
            if (l < heapSize && data[i] < data[l]) return false;
            if (r < heapSize && data[i] < data[r]) return false;
        }
        return true;
    }

    // true when the whole array is sorted ascending and nothing remains in the heap
    bool isFullySorted() const {
        if (heapSize != 0) return false;
        for (int i = 1; i < arrayLen; i++) if (data[i - 1] > data[i]) return false;
        return true;
    }
};

#endif
