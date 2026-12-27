#ifndef VALIDATOR_HPP
#define VALIDATOR_HPP

#include "BST.hpp"
#include "AVLTree.hpp"
#include "MaxHeap.hpp"

// Checks invariants. Every check returns true when valid; lastError names the first failure.
class Validator {
private:
    char lastError[96];

    void fail(const char* msg) { copyMsg(msg); }
    void copyMsg(const char* m) { int i = 0; while (m[i] && i < 95) { lastError[i] = m[i]; i++; } lastError[i] = '\0'; }

    bool isBSTRecursive(TreeNode* node, long long minVal, long long maxVal) {
        if (!node) return true;
        if (node->value <= minVal || node->value >= maxVal) { fail("BST ordering violated"); return false; }
        return isBSTRecursive(node->left, minVal, node->value) &&
            isBSTRecursive(node->right, node->value, maxVal);
    }

    bool parentsRec(TreeNode* n, TreeNode* parent) {
        if (!n) return true;
        if (n->parent != parent) { fail("parent pointer inconsistent"); return false; }
        return parentsRec(n->left, n) && parentsRec(n->right, n);
    }

    // returns recomputed height, checks stored height/size/balance
    int avlRec(TreeNode* n, bool& ok, int& sizeOut, bool checkBalance) {
        if (!n) { sizeOut = 0; return 0; }
        int ls = 0, rs = 0;
        int lh = avlRec(n->left, ok, ls, checkBalance);
        int rh = avlRec(n->right, ok, rs, checkBalance);
        int h = (lh > rh ? lh : rh) + 1;
        sizeOut = ls + rs + 1;
        if (n->height != h) { ok = false; fail("stored height differs from recomputed height"); }
        if (n->size != sizeOut) { ok = false; fail("stored size differs from recomputed size"); }
        int bf = lh - rh;
        if (checkBalance && (bf < -1 || bf > 1)) { ok = false; fail("|balance factor| > 1"); }
        return h;
    }

    // Bounded walk: detects cycles / shared nodes by comparing count with a limit
    bool countBounded(TreeNode* n, int& cnt, int limit) {
        if (!n) return true;
        if (++cnt > limit) return false;
        return countBounded(n->left, cnt, limit) && countBounded(n->right, cnt, limit);
    }

public:
    Validator() { lastError[0] = '\0'; }
    const char* getLastError() const { return lastError; }

    bool validateBST(const BST& bst) {
        lastError[0] = '\0';
        return isBSTRecursive(bst.getRoot(), -2000000000LL, 2000000000LL);
    }

    bool validateParents(const BinaryTree& t) {
        lastError[0] = '\0';
        return parentsRec(t.getRoot(), nullptr);
    }

    bool validateNoCycles(const BinaryTree& t, int limit) {
        lastError[0] = '\0';
        int cnt = 0;
        if (!countBounded(t.getRoot(), cnt, limit)) { fail("cycle or shared node detected"); return false; }
        int ids[4096]; int n = 0;
        if (cnt <= 4096) { t.preorder(ids, n); if (n != cnt) { fail("traversal count differs from node count"); return false; } }
        return true;
    }

    bool validateHeightsAndSizes(const BinaryTree& t) {
        lastError[0] = '\0';
        bool ok = true; int s = 0;
        avlRec(t.getRoot(), ok, s, false);
        return ok;
    }

    bool validateAVL(const AVLTree& avl) {
        if (!validateBST(avl)) return false;
        if (!validateParents(avl)) return false;
        bool ok = true; int s = 0;
        avlRec(avl.getRoot(), ok, s, true);
        return ok;
    }

    bool validateMaxHeap(const MaxHeap& heap) {
        lastError[0] = '\0';
        int* data = heap.getData();
        int size = heap.getHeapSize();
        for (int i = 0; i < size; i++) {
            int left = 2 * i + 1, right = 2 * i + 2;
            if (left < size && data[i] < data[left]) { fail("heap property violated (left child)"); return false; }
            if (right < size && data[i] < data[right]) { fail("heap property violated (right child)"); return false; }
        }
        // sorted region consistency
        int len = heap.getArrayLen();
        if (size < 0 || size > len) { fail("heap size exceeds array length"); return false; }
        for (int i = size + 1; i < len; i++) if (data[i - 1] > data[i]) { fail("sorted region not ascending"); return false; }
        if (size > 0 && size < len) {
            for (int i = 0; i < size; i++) if (data[i] > data[size]) { fail("active element larger than sorted region"); return false; }
        }
        return true;
    }
};

#endif
