#ifndef LEVEL_MANAGER_HPP
#define LEVEL_MANAGER_HPP

#include <fstream>
#include "Util.hpp"
#include "SaveManager.hpp"

// Level type codes (integer constants, no enums)
constexpr int LT_TRAVERSAL = 0;
const int LT_RECONSTRUCT = 1;
const int LT_HEIGHTS = 2;
const int LT_LCA = 3;
const int LT_MIRROR = 4;
const int LT_BST_SEARCH = 5;
const int LT_BST_INSERT = 6;
const int LT_BST_DELETE = 7;
const int LT_BST_RANGE = 8;
const int LT_BST_BOSS = 9;
const int LT_AVL_BADGES = 10;
const int LT_AVL_SINGLE = 11;
const int LT_AVL_DOUBLE = 12;
const int LT_AVL_PREDICT = 13;
const int LT_AVL_KTH = 14;
const int LT_HEAP_BUILD = 15;
const int LT_HEAP_REPAIR = 16;
const int LT_HEAP_EXTRACT = 17;
const int LT_HEAP_RACE = 18;
const int LT_HEAP_BOSS = 19;
const int LT_COUNT = 20;

const char* levelTypeName(int t) {
    static const char* names[LT_COUNT] = {
        "traversal", "reconstruct", "heights", "lca", "mirror",
        "bst_search", "bst_insert", "bst_delete", "bst_range", "bst_boss",
        "avl_badges", "avl_single", "avl_double", "avl_predict", "avl_kth",
        "heap_build", "heap_repair", "heap_extract", "heap_race", "heap_boss"
    };
    return (t >= 0 && t < LT_COUNT) ? names[t] : "";
}

// One level, fully described by data
struct LevelDef {
    char id[8];          // "1.1"
    char title[64];
    char brief[240];
    int act;             // 1..4
    int type;            // LT_*
    int seed;            // seeds random generation
    int size;            // number of nodes / elements for generated data
    int p1, p2, p3;      // type specific parameters
    int capacity;        // 0 = computed from optimal steps, otherwise fixed
    char tree[256];      // optional hand-made tree: preorder with '#'
    char values[160];    // optional hand-made integer list

    LevelDef() { clear(); }

    void clear() {
        id[0] = title[0] = brief[0] = tree[0] = values[0] = '\0';
        act = 1;
        type = 0;
        seed = 1;
        size = 8;
        p1 = p2 = p3 = 0;
        capacity = 0;
    }
};

class LevelManager {
private:
    LevelDef levels[TOTAL_LEVELS];
    int count;
    char error[96];

    // Pure C++ string equality check (replaces std::strcmp)
    static bool strEqual(const char* a, const char* b) {
        int i = 0;
        while (a[i] != '\0' && b[i] != '\0') {
            if (a[i] != b[i]) return false;
            i++;
        }
        return a[i] == b[i];
    }

    // Pure C++ safe string copy (in case copyStr in Util.hpp used C functions)
    static void pureCopyStr(char* dst, int maxLen, const char* src) {
        if (maxLen <= 0) return;
        int i = 0;
        while (src[i] != '\0' && i < maxLen - 1) {
            dst[i] = src[i];
            i++;
        }
        dst[i] = '\0';
    }

    // Pure C++ string append helper (replaces snprintf formatting)
    static void appendStr(char* dst, int maxLen, const char* src) {
        int len = 0;
        while (len < maxLen - 1 && dst[len] != '\0') {
            len++;
        }
        int i = 0;
        while (src[i] != '\0' && len < maxLen - 1) {
            dst[len++] = src[i++];
        }
        dst[len] = '\0';
    }

    // Pure C++ integer append helper (replaces snprintf %d)
    static void appendInt(char* dst, int maxLen, int val) {
        char numBuf[16];
        int n = 0;
        if (val == 0) {
            numBuf[n++] = '0';
        }
        else {
            bool neg = false;
            long v = val;
            if (v < 0) {
                neg = true;
                v = -v;
            }
            char rev[16];
            int r = 0;
            while (v > 0) {
                rev[r++] = static_cast<char>('0' + (v % 10));
                v /= 10;
            }
            if (neg) numBuf[n++] = '-';
            while (r > 0) {
                numBuf[n++] = rev[--r];
            }
        }
        numBuf[n] = '\0';
        appendStr(dst, maxLen, numBuf);
    }

    // Pure C++ integer parser (replaces std::strtol)
    static bool parseLongAt(const char* text, int& index, long& outVal) {
        int i = index;
        bool neg = false;
        if (text[i] == '-') {
            neg = true;
            i++;
        }
        else if (text[i] == '+') {
            i++;
        }

        if (text[i] < '0' || text[i] > '9') {
            return false;
        }

        long res = 0;
        while (text[i] >= '0' && text[i] <= '9') {
            res = (res * 10) + (text[i] - '0');
            i++;
        }

        outVal = neg ? -res : res;
        index = i;
        return true;
    }

    static int typeFromName(const char* n) {
        for (int i = 0; i < LT_COUNT; i++) {
            if (strEqual(levelTypeName(i), n)) return i;
        }
        return -1;
    }

    void applyField(LevelDef& d, const char* key, const char* sval, long nval, bool isStr) {
        if (strEqual(key, "id") && isStr) pureCopyStr(d.id, 8, sval);
        else if (strEqual(key, "title") && isStr) pureCopyStr(d.title, 64, sval);
        else if (strEqual(key, "brief") && isStr) pureCopyStr(d.brief, 240, sval);
        else if (strEqual(key, "tree") && isStr) pureCopyStr(d.tree, 256, sval);
        else if (strEqual(key, "values") && isStr) pureCopyStr(d.values, 160, sval);
        else if (strEqual(key, "type") && isStr) {
            int t = typeFromName(sval);
            if (t >= 0) d.type = t;
        }
        else if (strEqual(key, "act") && !isStr) d.act = static_cast<int>(nval);
        else if (strEqual(key, "seed") && !isStr) d.seed = static_cast<int>(nval);
        else if (strEqual(key, "size") && !isStr) d.size = static_cast<int>(nval);
        else if (strEqual(key, "p1") && !isStr) d.p1 = static_cast<int>(nval);
        else if (strEqual(key, "p2") && !isStr) d.p2 = static_cast<int>(nval);
        else if (strEqual(key, "p3") && !isStr) d.p3 = static_cast<int>(nval);
        else if (strEqual(key, "capacity") && !isStr) d.capacity = static_cast<int>(nval);
    }

public:
    LevelManager() : count(0) {
        error[0] = '\0';
    }

    int getCount() const { return count; }
    const char* getError() const { return error; }
    const LevelDef& get(int i) const { return levels[i]; }

    // Pure C++ JSON parser
    bool parse(const char* text) {
        count = 0;
        int i = 0;
        while (text[i] != '\0' && count < TOTAL_LEVELS) {
            while (text[i] != '\0' && text[i] != '{') i++;
            if (text[i] == '\0') break;
            i++;

            LevelDef d;
            while (text[i] != '\0' && text[i] != '}') {
                while (text[i] != '\0' && text[i] != '"' && text[i] != '}') i++;
                if (text[i] != '"') break;
                i++;

                char key[32];
                int k = 0;
                while (text[i] != '\0' && text[i] != '"' && k < 31) {
                    key[k++] = text[i++];
                }
                key[k] = '\0';
                if (text[i] == '"') i++;

                while (text[i] != '\0' && text[i] != ':') i++;
                if (text[i] == ':') i++;

                while (text[i] == ' ' || text[i] == '\n' || text[i] == '\r' || text[i] == '\t') i++;

                if (text[i] == '"') {
                    i++;
                    char val[300];
                    int v = 0;
                    while (text[i] != '\0' && text[i] != '"' && v < 299) {
                        if (text[i] == '\\' && text[i + 1] != '\0') i++;
                        val[v++] = text[i++];
                    }
                    val[v] = '\0';
                    if (text[i] == '"') i++;
                    applyField(d, key, val, 0, true);
                }
                else {
                    long n = 0;
                    if (!parseLongAt(text, i, n)) {
                        i++;
                        continue;
                    }
                    applyField(d, key, "", n, false);
                }
            }

            if (text[i] == '}') i++;
            if (d.id[0] != '\0') levels[count++] = d;
        }

        if (count != TOTAL_LEVELS) {
            error[0] = '\0';
            appendStr(error, 96, "levels file has ");
            appendInt(error, 96, count);
            appendStr(error, 96, " levels (expected ");
            appendInt(error, 96, TOTAL_LEVELS);
            appendStr(error, 96, ")");
            return false;
        }
        return true;
    }

    // Pure C++ file reading via std::ifstream (replaces fopen / fread / fclose)
    bool loadFile(const char* path) {
        std::ifstream file(path, std::ios::in | std::ios::binary);
        if (!file.is_open()) {
            error[0] = '\0';
            appendStr(error, 96, "cannot open ");
            appendStr(error, 96, path);
            return false;
        }

        static char buf[65536];
        file.read(buf, 65535);
        int bytesRead = static_cast<int>(file.gcount());
        buf[bytesRead] = '\0';
        file.close();

        return parse(buf);
    }

    bool loadDefault() {
        const char* paths[4] = {
            "data/levels.json",
            "levels.json",
            "../data/levels.json",
            "../../data/levels.json"
        };
        for (int i = 0; i < 4; i++) {
            if (loadFile(paths[i])) return true;
        }
        pureCopyStr(error, 96, "data/levels.json not found");
        return false;
    }
};

#endif