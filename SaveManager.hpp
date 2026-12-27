#ifndef SAVE_MANAGER_HPP
#define SAVE_MANAGER_HPP

#include <fstream>
#include "Util.hpp"
#include "BST.hpp"
#include "AVLTree.hpp"
#include "MaxHeap.hpp"
#include "Validator.hpp"

const int TOTAL_LEVELS = 20;

// Campaign progress + endless-mode state.
// File format (text):
//   stars s0 s1 ... s19
//   scores sc0 sc1 ... sc19
//   speed <animation speed x100>
//   seed <endless seed>
//   best <endless best seconds>0
//   tree <preorder with # markers>           (endless BST/AVL state, may be empty)
//   heap <n> <activeSize> <a0> <a1> ...       (heap array + active size)
class Progress {
private:
    // Pure C++ prefix comparison (replaces std::strncmp)
    static bool startsWith(const char* str, const char* prefix, int count) {
        for (int i = 0; i < count; i++) {
            if (str[i] == '\0' || str[i] != prefix[i]) {
                return false;
            }
        }
        return true;
    }

    // Pure C++ string length (replaces std::strlen)
    static int strLength(const char* str) {
        int len = 0;
        while (str[len] != '\0') {
            len++;
        }
        return len;
    }

    // Pure C++ safe string copy (replaces copyStr if it relied on C headers)
    static void pureCopyStr(char* dst, int maxLen, const char* src) {
        if (maxLen <= 0) return;
        int i = 0;
        while (src[i] != '\0' && i < maxLen - 1) {
            dst[i] = src[i];
            i++;
        }
        dst[i] = '\0';
    }

    // Pure C++ space-separated integer parser (replaces parseInts if it relied on C headers)
    static int pureParseInts(const char* str, int* outArr, int maxCount) {
        int count = 0;
        int i = 0;
        while (str[i] != '\0' && count < maxCount) {
            while (str[i] == ' ' || str[i] == '\t' || str[i] == '\r' || str[i] == '\n') {
                i++;
            }
            if (str[i] == '\0') break;

            bool neg = false;
            if (str[i] == '-') {
                neg = true;
                i++;
            }
            else if (str[i] == '+') {
                i++;
            }

            if (str[i] < '0' || str[i] > '9') {
                while (str[i] != '\0' && str[i] != ' ' && str[i] != '\t') i++;
                continue;
            }

            int val = 0;
            while (str[i] >= '0' && str[i] <= '9') {
                val = (val * 10) + (str[i] - '0');
                i++;
            }
            outArr[count++] = neg ? -val : val;
        }
        return count;
    }

public:
    int stars[TOTAL_LEVELS];
    int bestScore[TOTAL_LEVELS];
    int animSpeed100;      // 100 = normal speed
    int animEnabled;       // 1 = animations on, 0 = off (steps resolve instantly)
    int musicVol;          // 0..10
    int sfxVol;            // 0..10
    int dailyDate;         // YYYYMMDD of the last Daily Challenge played (0 = never)
    int dailyBest;         // best seconds survived on that day's Daily Challenge
    int endlessSeed;
    int endlessBest;
    char endlessTree[1024];
    int heapN;
    int heapActive;
    int heapData[64];

    Progress() { reset(); }

    void reset() {
        for (int i = 0; i < TOTAL_LEVELS; i++) {
            stars[i] = 0;
            bestScore[i] = 0;
        }
        animSpeed100 = 100;
        animEnabled = 1;
        musicVol = 4;
        sfxVol = 8;
        dailyDate = 0;
        dailyBest = 0;
        endlessSeed = 1;
        endlessBest = 0;
        endlessTree[0] = '\0';
        heapN = 0;
        heapActive = 0;
    }

    bool isUnlocked(int levelIndex) const {
        if (levelIndex <= 0) return true;
        return stars[levelIndex - 1] > 0;
    }

    void recordResult(int levelIndex, int starCount, int score) {
        if (levelIndex < 0 || levelIndex >= TOTAL_LEVELS) return;
        if (starCount > stars[levelIndex]) stars[levelIndex] = starCount;
        if (score > bestScore[levelIndex]) bestScore[levelIndex] = score;
    }

    int totalStars() const {
        int s = 0;
        for (int i = 0; i < TOTAL_LEVELS; i++) s += stars[i];
        return s;
    }

    void captureTree(const BinaryTree& t) {
        t.serialize(endlessTree, 1024);
    }

    void captureHeap(const MaxHeap& h) {
        heapN = h.getArrayLen() < 64 ? h.getArrayLen() : 64;
        heapActive = h.getHeapSize() < heapN ? h.getHeapSize() : heapN;
        for (int i = 0; i < heapN; i++) {
            heapData[i] = h.getData()[i];
        }
    }

    // Loads the saved endless tree into 'avl' and runs the validator first.
    // Returns false when no saved tree exists or it fails validation.
    bool restoreTree(AVLTree& avl, bool requireBalanced) const {
        if (endlessTree[0] == '\0') return false;
        if (!avl.deserialize(endlessTree, true)) return false;
        Validator v;
        bool ok = v.validateBST(avl) && v.validateParents(avl) && v.validateHeightsAndSizes(avl);
        if (ok && requireBalanced) ok = v.validateAVL(avl);
        if (!ok) avl.clear();
        return ok;
    }

    bool restoreHeap(MaxHeap& h) const {
        if (heapN <= 0) return false;
        h.setState(heapData, heapN, heapActive);
        Validator v;
        if (!v.validateMaxHeap(h)) {
            h.clear();
            return false;
        }
        return true;
    }

    // Pure C++ file saving via std::ofstream (replaces fopen / fprintf / fclose)
    bool save(const char* path) const {
        std::ofstream out(path, std::ios::out);
        if (!out.is_open()) return false;

        out << "stars";
        for (int i = 0; i < TOTAL_LEVELS; i++) {
            out << ' ' << stars[i];
        }

        out << "\nscores";
        for (int i = 0; i < TOTAL_LEVELS; i++) {
            out << ' ' << bestScore[i];
        }

        out << "\nspeed " << animSpeed100
            << "\nanim " << animEnabled
            << "\nvol " << musicVol << ' ' << sfxVol
            << "\ndaily " << dailyDate << ' ' << dailyBest
            << "\nseed " << endlessSeed
            << "\nbest " << endlessBest
            << "\ntree " << endlessTree
            << "\nheap " << heapN << ' ' << heapActive;

        for (int i = 0; i < heapN; i++) {
            out << ' ' << heapData[i];
        }
        out << '\n';

        out.close();
        return true;
    }

    // Pure C++ file loading via std::ifstream (replaces fopen / fgets / fclose)
    bool load(const char* path) {
        reset();
        std::ifstream in(path, std::ios::in);
        if (!in.is_open()) return false;

        char line[2048];
        while (in.getline(line, 2048)) {
            int len = strLength(line);
            while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
                line[--len] = '\0';
            }

            int v[80];
            if (startsWith(line, "stars ", 6)) {
                int n = pureParseInts(line + 6, v, TOTAL_LEVELS);
                for (int i = 0; i < n; i++) {
                    stars[i] = v[i] < 0 ? 0 : (v[i] > 3 ? 3 : v[i]);
                }
            }
            else if (startsWith(line, "scores ", 7)) {
                int n = pureParseInts(line + 7, v, TOTAL_LEVELS);
                for (int i = 0; i < n; i++) {
                    bestScore[i] = v[i];
                }
            }
            else if (startsWith(line, "speed ", 6)) {
                if (pureParseInts(line + 6, v, 1) == 1) {
                    animSpeed100 = v[0] < 25 ? 25 : (v[0] > 400 ? 400 : v[0]);
                }
            }
            else if (startsWith(line, "anim ", 5)) {
                if (pureParseInts(line + 5, v, 1) == 1) animEnabled = v[0] ? 1 : 0;
            }
            else if (startsWith(line, "vol ", 4)) {
                if (pureParseInts(line + 4, v, 2) == 2) {
                    musicVol = v[0] < 0 ? 0 : (v[0] > 10 ? 10 : v[0]);
                    sfxVol = v[1] < 0 ? 0 : (v[1] > 10 ? 10 : v[1]);
                }
            }
            else if (startsWith(line, "daily ", 6)) {
                if (pureParseInts(line + 6, v, 2) == 2) { dailyDate = v[0]; dailyBest = v[1]; }
            }
            else if (startsWith(line, "seed ", 5)) {
                if (pureParseInts(line + 5, v, 1) == 1) {
                    endlessSeed = v[0];
                }
            }
            else if (startsWith(line, "best ", 5)) {
                if (pureParseInts(line + 5, v, 1) == 1) {
                    endlessBest = v[0];
                }
            }
            else if (startsWith(line, "tree ", 5)) {
                pureCopyStr(endlessTree, 1024, line + 5);
            }
            else if (startsWith(line, "heap ", 5)) {
                int n = pureParseInts(line + 5, v, 80);
                if (n >= 2) {
                    heapN = v[0] < 0 ? 0 : (v[0] > 64 ? 64 : v[0]);
                    heapActive = v[1];
                    if (heapActive > heapN) heapActive = heapN;
                    if (heapActive < 0) heapActive = 0;
                    for (int i = 0; i < heapN && i + 2 < n; i++) {
                        heapData[i] = v[i + 2];
                    }
                }
            }
        }

        in.close();
        return true;
    }
};

#endif