#ifndef UTIL_HPP
#define UTIL_HPP


// Deterministic LCG so seeded levels are reproducible on every platform.
struct Rng {
    unsigned int s;
    Rng(unsigned int seed = 1) : s(seed ? seed : 1) {}
    unsigned int next() { s = s * 1664525u + 1013904223u; return s >> 8; }
    int range(int lo, int hi) { return lo + (int)(next() % (unsigned int)(hi - lo + 1)); }
};

void shuffleInts(int* a, int n, Rng& r) {
    for (int i = n - 1; i > 0; i--) {
        int j = r.range(0, i);
        int t = a[i]; a[i] = a[j]; a[j] = t;
    }
}

void copyStr(char* dst, int cap, const char* src) {
    int i = 0;
    while (src[i] && i < cap - 1) { dst[i] = src[i]; i++; }
    dst[i] = '\0';
}

// Parses up to maxOut integers separated by spaces/commas. Returns the count.
int parseInts(const char* s, int* out, int maxOut) {
    int n = 0, i = 0;
    while (s[i] && n < maxOut) {
        while (s[i] && !((s[i] >= '0' && s[i] <= '9') || s[i] == '-')) i++;
        if (!s[i]) break;
        bool neg = false;
        if (s[i] == '-') { neg = true; i++; }
        if (!(s[i] >= '0' && s[i] <= '9')) continue;
        long v = 0;
        while (s[i] >= '0' && s[i] <= '9') { v = v * 10 + (s[i] - '0'); i++; if (v > 1000000000L) v = 1000000000L; }
        out[n++] = (int)(neg ? -v : v);
    }
    return n;
}

#endif